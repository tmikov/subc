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
  /// The numbered nodes written already (see isNumbered()), each with its place in \c written_
  /// plus 1.
  UintptrVoidTable numbers_;
  /// What is known of each of them (Written), in the order of their numbers.
  GrowableBuffer written_;
  /// The declarations whose contents the lines of another show (see noteShownElsewhere()): the
  /// constants of the enumerations and the definitions of the types of anonymous members.
  UintptrVoidTable shownElsewhere_;
  /// The stack of the walk of an initializer (InitLine), the next line on top.
  GrowableBuffer lines_;
  /// The subobjects of the list being walked (InitLine), in layout order.
  GrowableBuffer children_;
} Dump;

/// A numbered node that was written.
typedef struct Written {
  /// The list in whose lines it was written first, or NULL.
  const Init *writer;
} Written;

/// The prefix of the line of a subobject.
typedef enum Label {
  /// None: the initializer of an object, the base and the changes of an update, the expression
  /// of a braced scalar.
  LABEL_NONE,
  /// `original`: the list the one above was copied from.
  LABEL_ORIGINAL,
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
  /// The lines under a list or an update, to be collected once what precedes them is written.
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
  /// The list whose subobject it is, or NULL.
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

/// \param init A node.
/// \return whether it is given a number when it is written: several places hold it, or it is a
///   copy or was copied, so that a later line may refer to it.
static bool isNumbered(const Init *init) {
  return Init_isShared(init) || init->copied || init->copiedFrom;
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

/// Put one line in the place of consecutive subobjects that hold what the same ones of one
/// numbered list do. The list tried is the one in which the node of the first of them was written
/// first: the list a copy was made from, written before it, or a copy that changed it.
///
/// \param d The dump, the lines of \p list collected.
/// \param list A list of a structure or an array.
static void referToLists(Dump *d, const Init *list) {
  InitLine *lines = (InitLine *)d->children_.data;
  size_t count = d->children_.used / sizeof(InitLine);
  size_t kept = 0;
  for (size_t i = 0; i < count; ++i) {
    InitLine line = lines[i];
    size_t number = writtenNumber(d, line.init);
    if (number) {
      const Init *other = ((const Written *)d->written_.data)[number - 1].writer;
      if (mayReferTo(d, list, other)) {
        size_t end = agreement(lines, count, i, other);
        // One subobject alone is named by its node.
        if (end != i - 1 && end > i) {
          line.kind = LINE_AS;
          line.number = writtenNumber(d, other);
          line.last = lines[end].last;
          line.lastName = lines[end].lastName;
          i = end;
        }
      }
    }
    lines[kept++] = line;
  }
  d->children_.used = kept * sizeof(InitLine);
}

/// Put the lines under a node on the stack of the walk, the first one on top.
///
/// \param d The dump.
/// \param init A list or an update.
/// \param depth Their levels of indentation.
static void pushChildren(Dump *d, const Init *init, unsigned depth) {
  d->children_.used = 0;
  if (init->kind == INIT_UPDATE) {
    InitLine base = nodeLine(init->u.update.base, depth, LABEL_NONE);
    InitLine updater = nodeLine(init->u.update.updater, depth, LABEL_NONE);
    addChild(d, &base);
    addChild(d, &updater);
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
  case LABEL_ORIGINAL:
    StringBuffer_append(d->out_, "original ");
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

/// The list to write before the lines of a copy that has no written list to refer to.
///
/// \param d The dump.
/// \param list A node just written.
/// \return the furthest list it was copied from that the initializers still hold, if none it was
///   copied from is written; else NULL.
static const Init *originalToWrite(Dump *d, const Init *list) {
  const Init *original = NULL;
  for (const Init *a = list->copiedFrom; a; a = a->copiedFrom) {
    if (writtenNumber(d, a))
      return NULL;
    if (a->refs && a->kind == INIT_LIST)
      original = a;
  }
  return original;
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
    StringBuffer_appendSprintf(d->out_, "-> #%zu\n", number);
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
    break;
  case INIT_UPDATE:
    StringBuffer_append(d->out_, "update");
    break;
  }
  if (isNumbered(n)) {
    Written w = {line->list};
    GrowableBuffer_append(&d->written_, &w, sizeof(w));
    number = d->written_.used / sizeof(Written);
    UintptrVoidTable_set(&d->numbers_, (uintptr_t)n, (void *)(uintptr_t)number);
    StringBuffer_appendSprintf(d->out_, " #%zu", number);
  }
  StringBuffer_pushBack(d->out_, '\n');
  if (n->kind != INIT_LIST && n->kind != INIT_UPDATE)
    return;
  InitLine body = nodeLine(n, line->depth + 1, LABEL_NONE);
  body.kind = LINE_BODY;
  GrowableBuffer_append(&d->lines_, &body, sizeof(body));
  const Init *original = originalToWrite(d, n);
  if (original) {
    InitLine first = nodeLine(original, line->depth + 1, LABEL_ORIGINAL);
    GrowableBuffer_append(&d->lines_, &first, sizeof(first));
  }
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
      pushChildren(d, line.init, line.depth);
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
  GrowableBuffer_init(&d.written_, 16 * sizeof(Written));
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
  GrowableBuffer_done(&d.written_);
  UintptrVoidTable_done(&d.numbers_);
}
