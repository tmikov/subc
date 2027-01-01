/// \file DeclDump.c
/// The text dump of the declarations of a translation unit. Their initializers are InitDump.c's;
/// the members of anonymous members are reached by recursion, which the parser's limit on the
/// nesting of braces bounds.

#include "DeclDump.h"

#include "Decl.h"
#include "DeclDumpInternal.h"
#include "RecordLayout.h"

#include <inttypes.h>

void Dump_indent(Dump *d, unsigned depth) {
  for (unsigned i = 0; i < depth; ++i)
    StringBuffer_append(d->out_, "  ");
}

void Dump_appendType(Dump *d, QualType t) {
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

/// Append the marks of a declaration that say something about calls: ` pure`, ` const` and
/// ` warn_unused_result`.
///
/// \param decl The declaration.
/// \param out Receives them.
static void appendCallMarks(const Decl *decl, StringBuffer *out) {
  if (decl->isPure)
    StringBuffer_append(out, " pure");
  if (decl->isConst)
    StringBuffer_append(out, " const");
  if (decl->warnUnusedResult)
    StringBuffer_append(out, " warn_unused_result");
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
    Dump_indent(d, depth);
    StringBuffer_append(d->out_, "member ");
    StringBuffer_append(
        d->out_,
        m->name         ? m->name->str.data
            : anonymous ? "(anonymous)"
                        : "(unnamed bit-field)");
    Dump_appendType(d, m->type);
    if (placed && m->bitWidth >= 0)
      StringBuffer_appendSprintf(d->out_, " bit-offset=%" PRIu64 " width=%d", offset, m->bitWidth);
    else if (placed)
      StringBuffer_appendSprintf(d->out_, " offset=%" PRIu64, offset / 8);
    if (m->decl && m->decl->invalid)
      StringBuffer_append(d->out_, " invalid");
    if (m->decl)
      appendCallMarks(m->decl, d->out_);
    StringBuffer_pushBack(d->out_, '\n');
    if (isAnonymousRecord(m))
      dumpMembers(d, m->type, depth + 1, offset);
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

void Dump_appendPlace(const SourceMgr *sm, SMLoc loc, StringBuffer *out) {
  loc = SourceMgr_getFileLoc(sm, loc);
  SourceBufferLineInfo info;
  if (SourceMgr_getLineInfo(sm, loc, &info))
    StringBuffer_appendSprintf(
        out, " %zu:%zu", info.logicalLineNo, (size_t)(loc - info.lineContents.data) + 1);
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
  case DECL_LABEL:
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

/// Append the lines of what a variably modified type evaluates where the declaration that writes it
/// is reached, in Clang's order: the bounds and the operands of `__typeof__`, from the outside in.
/// What a typedef name stands for was evaluated at its own declaration, and what is in the operand
/// of a `__typeof__` is evaluated with it.
///
/// \param d The dump.
/// \param t The type as written.
/// \param depth The levels of indentation.
static void appendEvaluated(Dump *d, QualType t, unsigned depth) {
  while (QualType_isVariablyModified(t)) {
    const char *what = "bound";
    const Expr *e = NULL;
    bool last = false;
    switch (QualType_typeKind(t)) {
    case TY_TYPEOF:
      what = "typeof";
      e = Type_typeofOperand(t.type);
      last = e != NULL;
      t = TypeofType_underlying(t);
      break;
    case TY_ARRAY:
      if (ArrayType_bound(t) == ARRAY_BOUND_VARIABLE ||
          ArrayType_bound(t) == ARRAY_BOUND_NOT_COMPUTED)
        e = ArrayType_sizeExpr(t);
      t = ArrayType_elementAsWritten(t);
      break;
    case TY_POINTER:
      t = PointerType_pointeeAsWritten(t);
      break;
    case TY_BLOCK_POINTER:
      t = BlockPointerType_pointeeAsWritten(t);
      break;
    case TY_FUNCTION:
      t = FunctionType_returnAsWritten(t);
      break;
    case TY_ATOMIC:
      t = AtomicType_valueAsWritten(t);
      break;
    default:
      return;
    }
    if (e) {
      Dump_indent(d, depth);
      StringBuffer_appendSprintf(d->out_, "%s ", what);
      Expr_print(e, d->s_->types, false, d->out_);
      StringBuffer_pushBack(d->out_, '\n');
    }
    if (last)
      return;
  }
}

void Dump_appendDecl(Dump *d, const Decl *decl, unsigned depth) {
  StringBuffer *out = d->out_;
  Dump_indent(d, depth);
  StringBuffer_appendSprintf(
      out, "%s %s", kindWord(decl), decl->ident ? Decl_name(decl) : "(unnamed)");
  // The type a typedef name stands for, not the name again.
  QualType t = decl->type;
  if (decl->kind == DECL_TYPEDEF && QualType_typeKind(t) == TY_TYPEDEF)
    t = TypedefType_underlying(t);
  Dump_appendType(d, t);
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
  appendCallMarks(decl, out);
  if (Decl_extra(decl)->cleanup)
    StringBuffer_appendSprintf(out, " cleanup=%s", Decl_name(Decl_extra(decl)->cleanup));
  unsigned aligned = decl->alignedAttr > decl->alignAs ? decl->alignedAttr : decl->alignAs;
  if (aligned)
    StringBuffer_appendSprintf(out, " aligned=%u", aligned);
  if (Decl_extra(decl)->asmLabel.data)
    appendAsmLabel(d, Decl_extra(decl)->asmLabel);
  Dump_appendPlace(d->s_->sm, decl->nameRange.start, out);
  appendLayout(d, decl);
  if (decl->kind == DECL_ENUM_CONST)
    appendValue(d, decl);
  StringBuffer_pushBack(out, '\n');

  const char *body =
      decl->kind == DECL_FUNCTION && d->bodies_ ? BodyDump_find(d->bodies_, decl) : NULL;
  switch (decl->kind) {
  case DECL_TYPEDEF:
    appendEvaluated(d, t, depth + 1);
    break;
  case DECL_VAR:
    appendEvaluated(d, t, depth + 1);
    if (decl->u.var.init)
      Dump_appendInit(d, decl->u.var.init, depth + 1);
    break;
  case DECL_FUNCTION:
    for (unsigned i = 0; i < decl->u.function.paramCount; ++i) {
      const Decl *p = decl->u.function.params[i];
      Dump_indent(d, depth + 1);
      StringBuffer_appendSprintf(out, "param %s", p->ident ? Decl_name(p) : "(unnamed)");
      Dump_appendType(d, p->type);
      if (p->invalid)
        StringBuffer_append(out, " invalid");
      appendCallMarks(p, out);
      StringBuffer_pushBack(out, '\n');
      if (body)
        appendEvaluated(d, p->u.param.writtenType, depth + 2);
    }
    // Declared with no parameters written (through a typedef of a function type, or with `()`
    // after a prototype): those of its type.
    if (!decl->u.function.paramCount && QualType_kind(decl->type) == TY_FUNCTION) {
      size_t count = FunctionType_paramCount(decl->type);
      for (size_t i = 0; i < count; ++i) {
        Dump_indent(d, depth + 1);
        StringBuffer_append(out, "param (unnamed)");
        Dump_appendType(d, FunctionType_paramAsWritten(decl->type, i));
        StringBuffer_pushBack(out, '\n');
      }
    }
    if (body)
      StringBuffer_append(out, body);
    break;
  case DECL_TAG:
    if (decl->first->u.tag.definition != decl)
      break;
    if (QualType_kind(decl->type) != TY_ENUM) {
      if (QualType_isComplete(decl->type) &&
          !UintptrVoidTable_find(&d->shownElsewhere_, (uintptr_t)decl))
        dumpMembers(d, decl->type, depth + 1, 0);
      break;
    }
    for (unsigned i = 0; i < decl->u.tag.childCount; ++i) {
      const Decl *c = decl->u.tag.children[i];
      Dump_indent(d, depth + 1);
      StringBuffer_appendSprintf(out, "enum-const %s", Decl_name(c));
      Dump_appendType(d, c->type);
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

void Dump_init(Dump *d, Sema *s, BodyDump *bodies, StringBuffer *out) {
  d->s_ = s;
  d->out_ = out;
  d->bodies_ = bodies;
  UintptrVoidTable_initWithCapacity(&d->numbers_, 8);
  d->numberCount_ = 0;
  UintptrVoidTable_initWithCapacity(&d->previous_, 8);
  UintptrVoidTable_initWithCapacity(&d->holders_, 8);
  UintptrVoidTable_initWithCapacity(&d->shownElsewhere_, 8);
  GrowableBuffer_init(&d->lines_, 1024);
  GrowableBuffer_init(&d->children_, 1024);
}

void Dump_done(Dump *d) {
  GrowableBuffer_done(&d->children_);
  GrowableBuffer_done(&d->lines_);
  UintptrVoidTable_done(&d->shownElsewhere_);
  UintptrVoidTable_done(&d->holders_);
  UintptrVoidTable_done(&d->previous_);
  UintptrVoidTable_done(&d->numbers_);
}

void DeclDump_print(Sema *s, BodyDump *bodies, StringBuffer *out) {
  Dump d;
  Dump_init(&d, s, bodies, out);

  size_t count = Scope_fileDeclCount(&s->scopes);
  noteShownElsewhere(&d, count);
  for (size_t i = 0; i < count; ++i) {
    const Decl *decl = Scope_fileDecl(&s->scopes, i);
    if (decl->implicit)
      continue;
    if (decl->kind == DECL_ENUM_CONST && UintptrVoidTable_find(&d.shownElsewhere_, (uintptr_t)decl))
      continue;
    Dump_appendDecl(&d, decl, 0);
  }

  Dump_done(&d);
}
