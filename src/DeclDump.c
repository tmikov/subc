/// \file DeclDump.c
/// The text dump of the declarations of a translation unit. The initializer trees are walked
/// off the machine stack; the members of anonymous members are reached by recursion, which the
/// parser's limit on the nesting of braces bounds.

#include "DeclDump.h"

#include "Decl.h"
#include "Expr.h"
#include "GrowableBuffer.h"
#include "Init.h"
#include "RecordLayout.h"
#include "UintptrVoidTable.h"

#include <inttypes.h>
#include <stdint.h>
#include <string.h>

/// The state of a dump.
typedef struct Dump {
  /// The compilation.
  Sema *s_;
  /// The text.
  StringBuffer *out_;
  /// The numbered nodes written already (see isNumbered()), each with its number.
  UintptrVoidTable numbers_;
  /// The number of nodes numbered.
  size_t numberCount_;
  /// The numbered list referToLists() looked at last, for each previousKey().
  UintptrVoidTable previous_;
  /// The latest numbered list referToLists() looked at with each subobject, under its
  /// holderKey().
  UintptrVoidTable holders_;
  /// The declarations whose contents the lines of another show (see noteShownElsewhere()): the
  /// constants of the enumerations and the definitions of the types of anonymous members.
  UintptrVoidTable shownElsewhere_;
  /// The stack of the walk of an initializer (InitLine), the next line on top.
  GrowableBuffer lines_;
  /// The subobjects of the list being walked (InitLine), in layout order.
  GrowableBuffer children_;
} Dump;

/// The prefix of the line of a subobject.
typedef enum Label {
  /// None: the initializer of an object, the base and the changes of an update, the expression
  /// of a braced scalar.
  LABEL_NONE,
  /// `[first]` or `[first...last]`.
  LABEL_ELEMENT,
  /// `.name` or `.name...lastName`.
  LABEL_MEMBER,
} Label;

/// What an entry of the stack of the walk of an initializer is.
typedef enum LineKind {
  /// The line of a node, or of a hole.
  LINE_NODE,
  /// The line of subobjects that hold what those of a numbered list do.
  LINE_AS,
  /// The lines under a list, an update or an INIT_ATOMIC, to be collected once what precedes them
  /// is written.
  LINE_BODY,
} LineKind;

/// An entry of the stack of the walk of an initializer.
typedef struct InitLine {
  /// What it is.
  LineKind kind;
  /// The node; NULL for a hole.
  const Init *init;
  /// The levels of indentation.
  unsigned depth;
  /// The prefix.
  Label label;
  /// LABEL_ELEMENT and LABEL_MEMBER: the first and the last element or member.
  uint64_t first, last;
  /// LABEL_MEMBER: the first and the last member, NULL for an anonymous one.
  const UniqString *name, *lastName;
  /// The list whose subobject it is, or NULL; for a list under an INIT_ATOMIC, that of the atomic
  /// subobject.
  const Init *list;
  /// LINE_AS: the number of the list referred to.
  size_t number;
} InitLine;

/// Start a line.
///
/// \param d The dump.
/// \param depth The levels of indentation.
static void indent(Dump *d, unsigned depth) {
  for (unsigned i = 0; i < depth; ++i)
    StringBuffer_append(d->out_, "  ");
}

/// Append a space and a type, quoted.
///
/// \param d The dump.
/// \param t The type.
static void appendType(Dump *d, QualType t) {
  StringBuffer_pushBack(d->out_, ' ');
  QualType_printQuoted(t, d->out_);
}

/// \param t A type.
/// \return whether it has a size and an alignment to show.
static bool hasLayout(QualType t) {
  return QualType_isComplete(t) && QualType_hasConstantSize(t) && !QualType_isTooLarge(t);
}

/// Append the value of an enumeration constant.
///
/// \param d The dump.
/// \param c The constant.
static void appendValue(Dump *d, const Decl *c) {
  ConstValue v;
  Decl_enumValue(c, d->s_->types, &v);
  StringBuffer_append(d->out_, " = ");
  ConstValue_format(d->s_->types, &v, d->out_);
}

/// \param m A member.
/// \return whether it is an anonymous structure or union, whose members are listed under it.
static bool isAnonymousRecord(const RecordMember *m) {
  TypeKind k = QualType_kind(m->type);
  return !m->name && m->bitWidth < 0 && (k == TY_STRUCT || k == TY_UNION) &&
      QualType_isComplete(m->type);
}

/// Append the lines of the members of a structure or union, those of anonymous members indented
/// under them.
///
/// \param d The dump.
/// \param record A complete structure or union type.
/// \param depth The levels of indentation.
/// \param base The offset of the structure or union in the outermost one, in bits.
static void dumpMembers(Dump *d, QualType record, unsigned depth, uint64_t base) {
  size_t count = RecordType_memberCount(record);
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(record, i);
    // A record too large for a size has no offsets either.
    bool placed = !QualType_isTooLarge(record);
    uint64_t offset = placed ? base + RecordType_memberBitOffset(record, i) : 0;
    bool anonymous = !m->name && m->bitWidth < 0;
    indent(d, depth);
    StringBuffer_append(d->out_, "member ");
    StringBuffer_append(
        d->out_,
        m->name         ? m->name->str.data
            : anonymous ? "(anonymous)"
                        : "(unnamed bit-field)");
    appendType(d, m->type);
    if (placed && m->bitWidth >= 0)
      StringBuffer_appendSprintf(d->out_, " bit-offset=%" PRIu64 " width=%d", offset, m->bitWidth);
    else if (placed)
      StringBuffer_appendSprintf(d->out_, " offset=%" PRIu64, offset / 8);
    if (m->decl && m->decl->invalid)
      StringBuffer_append(d->out_, " invalid");
    StringBuffer_pushBack(d->out_, '\n');
    if (isAnonymousRecord(m))
      dumpMembers(d, m->type, depth + 1, offset);
  }
}

/// Add a subobject of the list being walked.
///
/// \param d The dump.
/// \param line The line.
static void addChild(Dump *d, const InitLine *line) {
  GrowableBuffer_append(&d->children_, line, sizeof(*line));
}

/// \param d The dump.
/// \param depth The levels of indentation.
/// \param label The prefix.
/// \return a line of a node, the rest of it to be filled.
static InitLine nodeLine(const Init *init, unsigned depth, Label label) {
  InitLine line;
  memset(&line, 0, sizeof(line));
  line.kind = LINE_NODE;
  line.init = init;
  line.depth = depth;
  line.label = label;
  return line;
}

/// Collect the lines of the members of a structure's list, a hole between two initialized
/// members one line. An unnamed bit-field is no subobject.
///
/// \param d The dump.
/// \param init A list of a structure.
/// \param depth The levels of indentation of the lines.
static void collectMembers(Dump *d, const Init *init, unsigned depth) {
  size_t count = RecordType_memberCount(init->type);
  InitLine hole = nodeLine(NULL, depth, LABEL_MEMBER);
  hole.list = init;
  bool anyHole = false, anySet = false;
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(init->type, i);
    if (!m->name && m->bitWidth >= 0)
      continue;
    const Init *slot = Init_slot(init, i);
    if (!slot) {
      if (!anyHole) {
        hole.first = i;
        hole.name = m->name;
      }
      hole.last = i;
      hole.lastName = m->name;
      anyHole = true;
      continue;
    }
    if (anyHole && anySet && !init->keepHoles)
      addChild(d, &hole);
    anyHole = false;
    anySet = true;
    InitLine line = nodeLine(slot, depth, LABEL_MEMBER);
    line.list = init;
    line.first = line.last = i;
    line.name = line.lastName = m->name;
    addChild(d, &line);
  }
}

/// Collect the lines of the elements of a list of an array, a complex value or a braced scalar:
/// consecutive elements that hold one node one line, and so a hole between two of them.
///
/// \param d The dump.
/// \param init The list.
/// \param depth The levels of indentation of the lines.
static void collectElements(Dump *d, const Init *init, unsigned depth) {
  TypeKind k = QualType_kind(init->type);
  Label label = k == TY_ARRAY || k == TY_COMPLEX ? LABEL_ELEMENT : LABEL_NONE;
  InitLine run = nodeLine(NULL, depth, label);
  run.list = init;
  uint64_t count = Init_entryCount(init);
  for (uint64_t e = 0; e < count; ++e) {
    uint64_t first, last;
    const Init *slot = Init_entry(init, e, &first, &last);
    if (!slot)
      continue;
    if (run.init == slot && first == run.last + 1) {
      run.last = last;
      continue;
    }
    if (run.init) {
      addChild(d, &run);
      if (first > run.last + 1 && !init->keepHoles) {
        InitLine hole = nodeLine(NULL, depth, label);
        hole.list = init;
        hole.first = run.last + 1;
        hole.last = first - 1;
        addChild(d, &hole);
      }
    }
    run.init = slot;
    run.first = first;
    run.last = last;
  }
  if (run.init)
    addChild(d, &run);
}

/// \param line The line of a node.
/// \return whether the node is given a number when it is written, so that a later line may refer
///   to it: several places hold it, or it is a list, or the changes of an update, that holds a
///   node several places hold. The list of an object itself is never referred to.
static bool isNumbered(const InitLine *line) {
  const Init *init = line->init;
  if (Init_isShared(init))
    return true;
  if (init->kind != INIT_LIST || !line->list)
    return false;
  uint64_t count = Init_entryCount(init);
  for (uint64_t i = 0; i < count; ++i) {
    const Init *slot = Init_entry(init, i, NULL, NULL);
    if (slot && Init_isShared(slot))
      return true;
  }
  return false;
}

/// \param d The dump.
/// \param init A node, or NULL.
/// \return the number it was written with, or 0 if it was not written or has none.
static size_t writtenNumber(Dump *d, const Init *init) {
  if (!init)
    return 0;
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&d->numbers_, (uintptr_t)init);
  return entry ? (size_t)(uintptr_t)entry->value : 0;
}

/// \param list A list.
/// \param first An element or member.
/// \param last Another, not below \p first.
/// \param node A node, or NULL for a hole.
/// \return whether each from \p first to \p last holds \p node in \p list.
static bool holdsThroughout(const Init *list, uint64_t first, uint64_t last, const Init *node) {
  for (uint64_t i = first;;) {
    if (!list->sparse && i >= list->u.list.count)
      return !node;
    uint64_t end;
    if (Init_stretch(list, i, &end) != node)
      return false;
    if (end >= last)
      return true;
    i = end + 1;
  }
}

/// How far the lines of a list agree with another list.
///
/// \param lines The lines of the list, in layout order.
/// \param count Their number.
/// \param at The first line to compare, of a node.
/// \param other The other list.
/// \return the last line of a node up to which every element or member from the first of line
///   \p at on, those between the lines included, holds in \p other what it holds in the list; \p at
///   - 1 if line \p at does not.
static size_t agreement(const InitLine *lines, size_t count, size_t at, const Init *other) {
  size_t end = at - 1;
  for (size_t i = at; i < count; ++i) {
    // Those between two lines are holes of the list.
    if (i > at && lines[i].first > lines[i - 1].last + 1 &&
        !holdsThroughout(other, lines[i - 1].last + 1, lines[i].first - 1, NULL))
      break;
    if (!holdsThroughout(other, lines[i].first, lines[i].last, lines[i].init))
      break;
    if (lines[i].init)
      end = i;
  }
  return end;
}

/// \param d The dump.
/// \param list A list.
/// \param other A list, or NULL.
/// \return whether the lines of \p list may refer to \p other: a written, numbered list of the
///   same type, whose holes mean what those of \p list mean.
static bool mayReferTo(Dump *d, const Init *list, const Init *other) {
  return other && other != list && other->kind == INIT_LIST &&
      other->type.type == list->type.type && other->type.quals == list->type.quals &&
      other->keepHoles == list->keepHoles && writtenNumber(d, other);
}

/// \param list A list.
/// \return its key in \c previous_: its type, and whether its holes keep values.
static uintptr_t previousKey(const Init *list) {
  // Types are aligned, so the lowest bit is free.
  return (uintptr_t)list->type.type | (uintptr_t)list->keepHoles;
}

/// \param list A list.
/// \param line The line of one of its subobjects.
/// \return the key in \c holders_ of what \p list holds there. Two different ones may have one
///   key, which only makes referToLists() try a list that agrees less.
static uintptr_t holderKey(const Init *list, const InitLine *line) {
  uint64_t h = (previousKey(list) ^ line->first) * UINT64_C(0x9E3779B97F4A7C15);
  h = (h ^ (uintptr_t)line->init) * UINT64_C(0xC2B2AE3D27D4EB4F);
  // Neither of the two keys the table reserves (0 and all ones).
  return ((uintptr_t)h | 2) & ~(uintptr_t)1;
}

/// Put one line in the place of consecutive subobjects that hold what the same ones of one
/// numbered list do. Two lists are tried, and the longer run kept:
/// - the one of the same type looked at before this one: elements that ranges overrode differ
///   little from their neighbours;
/// - of the latest lists that held what each subobject of this one holds, the one written first:
///   where the elements of an array fall into several kinds, one of this list's kind, whose
///   holes are where its own are.
///
/// \param d The dump, the lines of \p list collected.
/// \param list A list of a structure or an array.
static void referToLists(Dump *d, const Init *list) {
  InitLine *lines = (InitLine *)d->children_.data;
  size_t count = d->children_.used / sizeof(InitLine);
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&d->previous_, previousKey(list));
  const Init *candidates[2] = {entry ? entry->value : NULL, NULL};
  size_t oldest = 0;
  for (size_t i = 0; i < count; ++i) {
    entry = UintptrVoidTable_find(&d->holders_, holderKey(list, &lines[i]));
    if (!entry || !mayReferTo(d, list, entry->value))
      continue;
    size_t number = writtenNumber(d, entry->value);
    if (!oldest || number < oldest) {
      oldest = number;
      candidates[1] = entry->value;
    }
  }
  if (writtenNumber(d, list)) {
    UintptrVoidTable_set(&d->previous_, previousKey(list), (void *)list);
    for (size_t i = 0; i < count; ++i)
      UintptrVoidTable_set(&d->holders_, holderKey(list, &lines[i]), (void *)list);
  }

  size_t kept = 0;
  for (size_t i = 0; i < count; ++i) {
    InitLine line = lines[i];
    if (writtenNumber(d, line.init)) {
      // One subobject alone is named by its node, so a run must reach past the first.
      size_t end = i;
      const Init *other = NULL;
      for (unsigned c = 0; c < 2; ++c) {
        if (!mayReferTo(d, list, candidates[c]))
          continue;
        size_t reach = agreement(lines, count, i, candidates[c]);
        if (reach != i - 1 && reach > end) {
          end = reach;
          other = candidates[c];
        }
      }
      if (other) {
        line.kind = LINE_AS;
        line.number = writtenNumber(d, other);
        line.last = lines[end].last;
        line.lastName = lines[end].lastName;
        i = end;
      }
    }
    lines[kept++] = line;
  }
  d->children_.used = kept * sizeof(InitLine);
}

/// Put the lines under a node on the stack of the walk, the first one on top.
///
/// \param d The dump.
/// \param init A list, an update or an INIT_ATOMIC.
/// \param list The list \p init is a subobject of, or NULL.
/// \param depth The levels of indentation of the lines.
static void pushChildren(Dump *d, const Init *init, const Init *list, unsigned depth) {
  d->children_.used = 0;
  if (init->kind == INIT_UPDATE) {
    InitLine base = nodeLine(init->u.update.base, depth, LABEL_NONE);
    InitLine updater = nodeLine(init->u.update.updater, depth, LABEL_NONE);
    updater.list = init;
    addChild(d, &base);
    addChild(d, &updater);
  } else if (init->kind == INIT_ATOMIC) {
    InitLine value = nodeLine(init->u.atomic.value, depth, LABEL_NONE);
    value.list = list;
    addChild(d, &value);
  } else if (QualType_kind(init->type) == TY_STRUCT) {
    collectMembers(d, init, depth);
    referToLists(d, init);
  } else if (QualType_kind(init->type) == TY_UNION) {
    size_t i = init->u.list.unionMember;
    const Init *slot = i == SIZE_MAX ? NULL : Init_slot(init, i);
    if (slot) {
      InitLine line = nodeLine(slot, depth, LABEL_MEMBER);
      line.list = init;
      line.first = line.last = i;
      line.name = line.lastName = RecordType_member(init->type, i)->name;
      addChild(d, &line);
    }
  } else {
    collectElements(d, init, depth);
    if (QualType_kind(init->type) == TY_ARRAY)
      referToLists(d, init);
  }
  for (size_t at = d->children_.used; at; at -= sizeof(InitLine))
    GrowableBuffer_append(&d->lines_, d->children_.data + at - sizeof(InitLine), sizeof(InitLine));
}

/// \param name The name of a member, NULL for an anonymous one.
/// \return what a designator writes for it.
static const char *memberName(const UniqString *name) {
  return name ? name->str.data : "(anonymous)";
}

/// Append the prefix of a line, with the space after it.
///
/// \param d The dump.
/// \param line The line.
static void appendLabel(Dump *d, const InitLine *line) {
  switch (line->label) {
  case LABEL_NONE:
    return;
  case LABEL_ELEMENT:
    StringBuffer_appendSprintf(d->out_, "[%" PRIu64, line->first);
    if (line->last != line->first)
      StringBuffer_appendSprintf(d->out_, "...%" PRIu64, line->last);
    StringBuffer_append(d->out_, "] ");
    return;
  case LABEL_MEMBER:
    StringBuffer_appendSprintf(d->out_, ".%s", memberName(line->name));
    if (line->last != line->first)
      StringBuffer_appendSprintf(d->out_, "...%s", memberName(line->lastName));
    StringBuffer_pushBack(d->out_, ' ');
    return;
  }
}

/// \param line The line of a node.
/// \return whether the node is a list (under an INIT_ATOMIC, perhaps) among the changes of an
///   update, but keeps nothing of the value updated: its holes are zero.
static bool startsFromZero(const InitLine *line) {
  const Init *parent = line->list, *init = Init_valueNode(line->init);
  TypeKind k = QualType_kind(init->type);
  return parent && parent->kind == INIT_LIST && parent->keepHoles && init->kind == INIT_LIST &&
      !init->keepHoles && (k == TY_STRUCT || k == TY_UNION || k == TY_ARRAY);
}

/// Write the line of a node, and put what belongs under it on the stack.
///
/// \param d The dump.
/// \param line The line, taken off the stack; its indentation and prefix are written.
static void writeNode(Dump *d, const InitLine *line) {
  const Init *n = line->init;
  if (!n) {
    StringBuffer_append(d->out_, "zero\n");
    return;
  }
  size_t number = writtenNumber(d, n);
  if (number) {
    StringBuffer_appendSprintf(
        d->out_, "-> #%zu%s\n", number, startsFromZero(line) ? " from zero" : "");
    return;
  }
  switch (n->kind) {
  case INIT_EXPR:
    StringBuffer_append(d->out_, "init ");
    Expr_print(n->u.expr, d->s_->types, false, d->out_);
    break;
  case INIT_STRING:
    StringBuffer_append(d->out_, "string ");
    Expr_print(n->u.string.literal, d->s_->types, false, d->out_);
    StringBuffer_appendSprintf(d->out_, " length=%" PRIu64, n->u.string.length);
    break;
  case INIT_LIST:
    StringBuffer_append(d->out_, "init-list");
    appendType(d, n->type);
    if (startsFromZero(line))
      StringBuffer_append(d->out_, " from zero");
    break;
  case INIT_UPDATE:
    StringBuffer_append(d->out_, n->u.update.elided ? "update elided" : "update");
    break;
  case INIT_ATOMIC:
    StringBuffer_append(d->out_, "atomic");
    appendType(d, n->type);
    break;
  }
  if (isNumbered(line)) {
    number = ++d->numberCount_;
    UintptrVoidTable_set(&d->numbers_, (uintptr_t)n, (void *)(uintptr_t)number);
    StringBuffer_appendSprintf(d->out_, " #%zu", number);
  }
  StringBuffer_pushBack(d->out_, '\n');
  if (n->kind == INIT_EXPR || n->kind == INIT_STRING)
    return;
  InitLine body = nodeLine(n, line->depth + 1, LABEL_NONE);
  body.kind = LINE_BODY;
  body.list = line->list;
  GrowableBuffer_append(&d->lines_, &body, sizeof(body));
}

/// Append the lines of an initializer.
///
/// \param d The dump.
/// \param init The tree.
/// \param depth The levels of indentation of its first line.
static void dumpInit(Dump *d, const Init *init, unsigned depth) {
  InitLine root = nodeLine(init, depth, LABEL_NONE);
  d->lines_.used = 0;
  GrowableBuffer_append(&d->lines_, &root, sizeof(root));
  while (d->lines_.used) {
    d->lines_.used -= sizeof(InitLine);
    InitLine line;
    memcpy(&line, d->lines_.data + d->lines_.used, sizeof(line));
    if (line.kind == LINE_BODY) {
      pushChildren(d, line.init, line.list, line.depth);
      continue;
    }
    indent(d, line.depth);
    appendLabel(d, &line);
    if (line.kind == LINE_AS)
      StringBuffer_appendSprintf(d->out_, "as in #%zu\n", line.number);
    else
      writeNode(d, &line);
  }
}

/// Append an asm label, `"`, `\` and non-printable bytes escaped.
///
/// \param d The dump.
/// \param label The label.
static void appendAsmLabel(Dump *d, StringRef label) {
  StringBuffer_append(d->out_, " asm=\"");
  for (size_t i = 0; i < label.length; ++i) {
    unsigned char c = (unsigned char)label.data[i];
    if (c == '"' || c == '\\') {
      StringBuffer_pushBack(d->out_, '\\');
      StringBuffer_pushBack(d->out_, (char)c);
    } else if (c < 0x20 || c >= 0x7f) {
      StringBuffer_appendSprintf(d->out_, "\\%03o", c);
    } else {
      StringBuffer_pushBack(d->out_, (char)c);
    }
  }
  StringBuffer_pushBack(d->out_, '"');
}

/// Append the line and the column of the name of \p decl, as Clang counts them in a diagnostic.
///
/// \param d The dump.
/// \param decl A declaration written in the source.
static void appendPlace(Dump *d, const Decl *decl) {
  SMLoc loc = SourceMgr_getFileLoc(d->s_->sm, decl->nameRange.start);
  SourceBufferLineInfo info;
  if (SourceMgr_getLineInfo(d->s_->sm, loc, &info))
    StringBuffer_appendSprintf(
        d->out_, " %zu:%zu", info.logicalLineNo, (size_t)(loc - info.lineContents.data) + 1);
}

/// \param decl A file-scope declaration.
/// \return the first word of its line.
static const char *kindWord(const Decl *decl) {
  switch (decl->kind) {
  case DECL_VAR:
    return "var";
  case DECL_FUNCTION:
    return "function";
  case DECL_TYPEDEF:
    return "typedef";
  case DECL_ENUM_CONST:
    return "enum-const";
  case DECL_TAG:
    return TypeKind_tagKeyword(QualType_kind(decl->type));
  case DECL_STATIC_ASSERT:
    return "static-assert";
  case DECL_PARAM:
  case DECL_FIELD:
    break;
  }
  assert(false && "not a declaration of the file scope");
  return "";
}

/// Append the size and the alignment on the line of \p decl, or `incomplete`.
///
/// \param d The dump.
/// \param decl A file-scope declaration.
static void appendLayout(Dump *d, const Decl *decl) {
  QualType t = decl->type;
  unsigned align = 0;
  if (decl->kind == DECL_TAG) {
    if (!decl->first->u.tag.definition) {
      StringBuffer_append(d->out_, " incomplete");
      return;
    }
    if (decl->first->u.tag.definition != decl || !hasLayout(t))
      return;
    align = QualType_alignOf(t);
  } else if (decl->kind == DECL_TYPEDEF && hasLayout(t)) {
    align = QualType_alignOf(t);
  } else if (decl->kind == DECL_VAR && hasLayout(t)) {
    align = TypeTable_objectAlign(d->s_->types, t, decl->alignedAttr, decl->alignAs);
  } else {
    return;
  }
  StringBuffer_appendSprintf(d->out_, " size=%" PRIu64 " align=%u", QualType_sizeOf(t), align);
}

/// Append the line of a file-scope declaration and the lines under it.
///
/// \param d The dump.
/// \param decl The declaration.
static void dumpDecl(Dump *d, const Decl *decl) {
  StringBuffer *out = d->out_;
  StringBuffer_appendSprintf(
      out, "%s %s", kindWord(decl), decl->ident ? Decl_name(decl) : "(unnamed)");
  // The type a typedef name stands for, not the name again.
  QualType t = decl->type;
  if (decl->kind == DECL_TYPEDEF && QualType_typeKind(t) == TY_TYPEDEF)
    t = TypedefType_underlying(t);
  appendType(d, t);
  if (decl->storage & SC_EXTERN)
    StringBuffer_append(out, " extern");
  if (decl->storage & SC_STATIC)
    StringBuffer_append(out, " static");
  StringBuffer_append(
      out,
      decl->linkage == LINKAGE_EXTERNAL       ? " external"
          : decl->linkage == LINKAGE_INTERNAL ? " internal"
                                              : " none");
  if (decl->definition != DEF_NONE)
    StringBuffer_append(out, decl->definition == DEF_FULL ? " definition" : " tentative");
  if (decl->invalid)
    StringBuffer_append(out, " invalid");
  if (decl->packed)
    StringBuffer_append(out, " packed");
  unsigned aligned = decl->alignedAttr > decl->alignAs ? decl->alignedAttr : decl->alignAs;
  if (aligned)
    StringBuffer_appendSprintf(out, " aligned=%u", aligned);
  if (Decl_extra(decl)->asmLabel.data)
    appendAsmLabel(d, Decl_extra(decl)->asmLabel);
  appendPlace(d, decl);
  appendLayout(d, decl);
  if (decl->kind == DECL_ENUM_CONST)
    appendValue(d, decl);
  StringBuffer_pushBack(out, '\n');

  switch (decl->kind) {
  case DECL_VAR:
    if (decl->u.var.init)
      dumpInit(d, decl->u.var.init, 1);
    break;
  case DECL_FUNCTION:
    for (unsigned i = 0; i < decl->u.function.paramCount; ++i) {
      const Decl *p = decl->u.function.params[i];
      StringBuffer_appendSprintf(out, "  param %s", p->ident ? Decl_name(p) : "(unnamed)");
      appendType(d, p->type);
      StringBuffer_append(out, p->invalid ? " invalid\n" : "\n");
    }
    // Declared with no parameters written (through a typedef of a function type, or with `()`
    // after a prototype): those of its type.
    if (!decl->u.function.paramCount && QualType_kind(decl->type) == TY_FUNCTION) {
      size_t count = FunctionType_paramCount(decl->type);
      for (size_t i = 0; i < count; ++i) {
        StringBuffer_append(out, "  param (unnamed)");
        appendType(d, FunctionType_paramAsWritten(decl->type, i));
        StringBuffer_pushBack(out, '\n');
      }
    }
    break;
  case DECL_TAG:
    if (decl->first->u.tag.definition != decl)
      break;
    if (QualType_kind(decl->type) != TY_ENUM) {
      if (QualType_isComplete(decl->type) &&
          !UintptrVoidTable_find(&d->shownElsewhere_, (uintptr_t)decl))
        dumpMembers(d, decl->type, 1, 0);
      break;
    }
    for (unsigned i = 0; i < decl->u.tag.childCount; ++i) {
      const Decl *c = decl->u.tag.children[i];
      StringBuffer_appendSprintf(out, "  enum-const %s", Decl_name(c));
      appendType(d, c->type);
      appendValue(d, c);
      StringBuffer_append(out, c->invalid ? " invalid\n" : "\n");
    }
    break;
  default:
    break;
  }
}

/// Note the declarations of the file scope whose contents the lines of another show: the
/// constants each definition of an enumeration lists, and the definition of the type of each
/// anonymous member, whose members its structure or union lists.
///
/// \param d The dump.
/// \param count The number of declarations of the file scope.
static void noteShownElsewhere(Dump *d, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    const Decl *decl = Scope_fileDecl(&d->s_->scopes, i);
    if (decl->kind != DECL_TAG || decl->first->u.tag.definition != decl)
      continue;
    if (QualType_kind(decl->type) == TY_ENUM) {
      for (unsigned c = 0; c < decl->u.tag.childCount; ++c)
        UintptrVoidTable_set(&d->shownElsewhere_, (uintptr_t)decl->u.tag.children[c], NULL);
      continue;
    }
    if (!QualType_isComplete(decl->type))
      continue;
    size_t members = RecordType_memberCount(decl->type);
    for (size_t m = 0; m < members; ++m) {
      const RecordMember *member = RecordType_member(decl->type, m);
      if (isAnonymousRecord(member)) {
        const Decl *nested = TagType_decl(member->type)->u.tag.definition;
        UintptrVoidTable_set(&d->shownElsewhere_, (uintptr_t)nested, NULL);
      }
    }
  }
}

void DeclDump_print(Sema *s, StringBuffer *out) {
  Dump d;
  d.s_ = s;
  d.out_ = out;
  UintptrVoidTable_initWithCapacity(&d.numbers_, 8);
  d.numberCount_ = 0;
  UintptrVoidTable_initWithCapacity(&d.previous_, 8);
  UintptrVoidTable_initWithCapacity(&d.holders_, 8);
  UintptrVoidTable_initWithCapacity(&d.shownElsewhere_, 8);
  GrowableBuffer_init(&d.lines_, 16 * sizeof(InitLine));
  GrowableBuffer_init(&d.children_, 16 * sizeof(InitLine));

  size_t count = Scope_fileDeclCount(&s->scopes);
  noteShownElsewhere(&d, count);
  for (size_t i = 0; i < count; ++i) {
    const Decl *decl = Scope_fileDecl(&s->scopes, i);
    if (decl->implicit)
      continue;
    if (decl->kind == DECL_ENUM_CONST && UintptrVoidTable_find(&d.shownElsewhere_, (uintptr_t)decl))
      continue;
    dumpDecl(&d, decl);
  }

  GrowableBuffer_done(&d.children_);
  GrowableBuffer_done(&d.lines_);
  UintptrVoidTable_done(&d.shownElsewhere_);
  UintptrVoidTable_done(&d.holders_);
  UintptrVoidTable_done(&d.previous_);
  UintptrVoidTable_done(&d.numbers_);
}
