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
  /// The shared nodes written already, each with its number (see Init_isShared()).
  UintptrVoidTable shared_;
  /// The number of shared nodes written.
  size_t sharedCount_;
  /// The constants the definitions of the enumerations list.
  UintptrVoidTable listed_;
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

/// A line of an initializer still to be written.
typedef struct InitLine {
  /// The node; NULL for a hole, zero.
  const Init *init;
  /// The levels of indentation.
  unsigned depth;
  /// The prefix.
  Label label;
  /// LABEL_ELEMENT: the first and the last element.
  uint64_t first, last;
  /// LABEL_MEMBER: the first and the last member, NULL for an anonymous one.
  const UniqString *name, *lastName;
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
      StringBuffer_appendSprintf(
          d->out_, " bit-offset=%" PRIu64 " width=%d", offset, m->bitWidth);
    else if (placed)
      StringBuffer_appendSprintf(d->out_, " offset=%" PRIu64, offset / 8);
    if (m->decl && m->decl->invalid)
      StringBuffer_append(d->out_, " invalid");
    StringBuffer_pushBack(d->out_, '\n');
    TypeKind k = QualType_kind(m->type);
    if (anonymous && (k == TY_STRUCT || k == TY_UNION) && QualType_isComplete(m->type))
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

/// Collect the lines of the members of a structure's list, a hole between two initialized
/// members one line. An unnamed bit-field is no subobject.
///
/// \param d The dump.
/// \param init A list of a structure.
/// \param depth The levels of indentation of the lines.
static void collectMembers(Dump *d, const Init *init, unsigned depth) {
  size_t count = RecordType_memberCount(init->type);
  InitLine hole = {NULL, depth, LABEL_MEMBER, 0, 0, NULL, NULL};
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
    InitLine line = {slot, depth, LABEL_MEMBER, i, i, m->name, m->name};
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
  InitLine run = {NULL, depth, label, 0, 0, NULL, NULL};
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
        InitLine hole = {NULL, depth, label, run.last + 1, first - 1, NULL, NULL};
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

/// Put the lines under a node on the stack of the walk, the first one on top.
///
/// \param d The dump.
/// \param init A list or an update.
/// \param depth Their levels of indentation.
static void pushChildren(Dump *d, const Init *init, unsigned depth) {
  d->children_.used = 0;
  if (init->kind == INIT_UPDATE) {
    InitLine base = {init->u.update.base, depth, LABEL_NONE, 0, 0, NULL, NULL};
    InitLine updater = {init->u.update.updater, depth, LABEL_NONE, 0, 0, NULL, NULL};
    addChild(d, &base);
    addChild(d, &updater);
  } else if (QualType_kind(init->type) == TY_STRUCT) {
    collectMembers(d, init, depth);
  } else if (QualType_kind(init->type) == TY_UNION) {
    size_t i = init->u.list.unionMember;
    const Init *slot = i == SIZE_MAX ? NULL : Init_slot(init, i);
    if (slot) {
      const UniqString *name = RecordType_member(init->type, i)->name;
      InitLine line = {slot, depth, LABEL_MEMBER, i, i, name, name};
      addChild(d, &line);
    }
  } else {
    collectElements(d, init, depth);
  }
  for (size_t at = d->children_.used; at; at -= sizeof(InitLine))
    GrowableBuffer_append(
        &d->lines_, d->children_.data + at - sizeof(InitLine), sizeof(InitLine));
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

/// Append the lines of an initializer.
///
/// \param d The dump.
/// \param init The tree.
/// \param depth The levels of indentation of its first line.
static void dumpInit(Dump *d, const Init *init, unsigned depth) {
  InitLine root = {init, depth, LABEL_NONE, 0, 0, NULL, NULL};
  d->lines_.used = 0;
  GrowableBuffer_append(&d->lines_, &root, sizeof(root));
  while (d->lines_.used) {
    d->lines_.used -= sizeof(InitLine);
    InitLine line;
    memcpy(&line, d->lines_.data + d->lines_.used, sizeof(line));
    indent(d, line.depth);
    appendLabel(d, &line);
    const Init *n = line.init;
    if (!n) {
      StringBuffer_append(d->out_, "zero\n");
      continue;
    }
    size_t number = 0;
    if (Init_isShared(n)) {
      bool inserted;
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_insertKey(&d->shared_, (uintptr_t)n, &inserted);
      if (!inserted) {
        StringBuffer_appendSprintf(d->out_, "-> #%zu\n", (size_t)(uintptr_t)entry->value);
        continue;
      }
      number = ++d->sharedCount_;
      entry->value = (void *)(uintptr_t)number;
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
    if (number)
      StringBuffer_appendSprintf(d->out_, " #%zu", number);
    StringBuffer_pushBack(d->out_, '\n');
    if (n->kind == INIT_LIST || n->kind == INIT_UPDATE)
      pushChildren(d, n, line.depth + 1);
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
    break;
  case DECL_TAG:
    if (decl->first->u.tag.definition != decl)
      break;
    if (QualType_kind(decl->type) != TY_ENUM) {
      if (QualType_isComplete(decl->type))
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

/// Note the constants the definitions of the enumerations of the file scope list.
///
/// \param d The dump.
/// \param count The number of declarations of the file scope.
static void noteListedConstants(Dump *d, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    const Decl *decl = Scope_fileDecl(&d->s_->scopes, i);
    if (decl->kind != DECL_TAG || QualType_kind(decl->type) != TY_ENUM ||
        decl->first->u.tag.definition != decl)
      continue;
    for (unsigned c = 0; c < decl->u.tag.childCount; ++c)
      UintptrVoidTable_set(&d->listed_, (uintptr_t)decl->u.tag.children[c], NULL);
  }
}

void DeclDump_print(Sema *s, StringBuffer *out) {
  Dump d;
  d.s_ = s;
  d.out_ = out;
  d.sharedCount_ = 0;
  UintptrVoidTable_initWithCapacity(&d.shared_, 8);
  UintptrVoidTable_initWithCapacity(&d.listed_, 8);
  GrowableBuffer_init(&d.lines_, 16 * sizeof(InitLine));
  GrowableBuffer_init(&d.children_, 16 * sizeof(InitLine));

  size_t count = Scope_fileDeclCount(&s->scopes);
  noteListedConstants(&d, count);
  for (size_t i = 0; i < count; ++i) {
    const Decl *decl = Scope_fileDecl(&s->scopes, i);
    if (decl->implicit)
      continue;
    if (decl->kind == DECL_ENUM_CONST && UintptrVoidTable_find(&d.listed_, (uintptr_t)decl))
      continue;
    dumpDecl(&d, decl);
  }

  GrowableBuffer_done(&d.children_);
  GrowableBuffer_done(&d.lines_);
  UintptrVoidTable_done(&d.listed_);
  UintptrVoidTable_done(&d.shared_);
}
