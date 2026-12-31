/// \file TreeDumpDecl.c
/// The lines of the dump of the trees for declarations and their attributes.

#include "TreeDumpInternal.h"

#include "Attr.h"
#include "SemaAttr.h"
#include "SemaExprInternal.h"

#include <assert.h>

// ---------------------------------------------------------------------------------------------
// Attributes

/// Write the line of an attribute with an alignment.
///
/// \param w The writer.
/// \param depth Its depth.
/// \param name Its name.
/// \param value The alignment.
static void writeAlignment(TreeWriter *w, unsigned depth, const char *name, Int128 value) {
  char digits[INT128_DECIMAL_SIZE];
  Int128_toDecimal(value, false, digits);
  TreeWriter_startLine(w, depth, "Attr");
  TreeDump_key(w->out, "name", name);
  TreeDump_key(w->out, "value", digits);
  StringBuffer_pushBack(w->out, '\n');
}

void TreeWriter_attrNamed(TreeWriter *w, unsigned depth, const char *name) {
  TreeWriter_startLine(w, depth, "Attr");
  TreeDump_key(w->out, "name", name);
  StringBuffer_pushBack(w->out, '\n');
}

/// \param w The writer.
/// \param a An `aligned` or `_Alignas`.
/// \return the alignment it asks for.
static Int128 alignmentOf(TreeWriter *w, const Attr *a) {
  Sema *s = w->d->s_;
  if (a->kind == ATTR_ALIGNED && !a->argCount)
    return (Int128){TypeTable_target(s->types)->defaultAttributeAligned, 0};
  const Expr *e = Attr_firstArg(a)->expr;
  if (!e)
    return (Int128){a->typeAlign, 0};
  ConstValue v;
  bool isConstant = Sema_evaluateConstant(s, e, &v);
  assert(isConstant && "one that is none is an error");
  (void)isConstant;
  return ConstValue_int(&v);
}

/// Write the line of an attribute that a declaration keeps (see DeclExtra::attrs).
///
/// \param w The writer.
/// \param depth Its depth.
/// \param a The attribute.
static void writeAttr(TreeWriter *w, unsigned depth, const Attr *a) {
  if (a->kind == ATTR_ALIGNED || a->kind == ATTR_ALIGNAS) {
    writeAlignment(w, depth, a->info ? a->info->name : "_Alignas", alignmentOf(w, a));
    return;
  }
  TreeWriter_startLine(w, depth, "Attr");
  TreeDump_key(w->out, "name", a->info->name);
  const AttrArg *arg = Attr_firstArg(a);
  if (arg->string.data) {
    StringBuffer_append(w->out, "\targument=");
    TreeDump_appendEscaped(w->out, arg->string.data, arg->string.length);
  }
  if (a->kind == ATTR_CLEANUP) {
    // Decl_extra() has the function of the first one alone.
    assert(arg->expr->kind == EXPR_DECL_REF && "sema has checked it");
    const Decl *function = arg->expr->u.declRef.decl;
    TreeDump_key(w->out, "function", Decl_name(function));
    TreeWriter_keyEntity(w, "decl", function);
  }
  StringBuffer_pushBack(w->out, '\n');
}

void TreeWriter_attrs(TreeWriter *w, unsigned depth, const Decl *decl) {
  const DeclExtra *extra = Decl_extra(decl);
  for (size_t i = 0; i < extra->attrCount; ++i) {
    // As in Clang, that of a typedef is the union's.
    if (extra->attrs[i]->kind != ATTR_TRANSPARENT_UNION)
      writeAttr(w, depth, extra->attrs[i]);
  }
  // Two that sema keeps as flags alone.
  if (decl->packed)
    TreeWriter_attrNamed(w, depth, "packed");
  if (decl->overloadable && !decl->implicitOverloadable)
    TreeWriter_attrNamed(w, depth, "overloadable");
  if (decl->ownAsmLabel) {
    TreeWriter_startLine(w, depth, "Attr\tname=asm\targument=");
    TreeDump_appendEscaped(w->out, extra->asmLabel.data, extra->asmLabel.length);
    StringBuffer_pushBack(w->out, '\n');
  }
}

/// Write the lines of the attributes of the definition of a tag, but for those that each
/// declaration of it keeps.
///
/// \param w The writer.
/// \param depth Their depth.
/// \param tag The declaration that defines it.
static void writeTagAttrs(TreeWriter *w, unsigned depth, const Decl *tag) {
  // In the order of the bits; `ms_struct` is an error on a definition.
  static const struct {
    /// The bit.
    unsigned bit;
    /// The name of the attribute.
    const char *name;
  } kAttrs[] = {
      {TAG_ATTR_PACKED, "packed"},
      {TAG_ATTR_ALIGNED, "aligned"},
      {TAG_ATTR_UNUSED, "unused"},
      {TAG_ATTR_MAY_ALIAS, "may_alias"},
      {TAG_ATTR_MODE, "mode"},
      {TAG_ATTR_WARN_UNUSED_RESULT, "warn_unused_result"},
      {TAG_ATTR_FLAG_ENUM, "flag_enum"},
      {TAG_ATTR_ENUM_EXTENSIBILITY, "enum_extensibility"},
  };
  unsigned bits = tag->first->u.tag.attrBits;
  for (size_t i = 0; i < sizeof(kAttrs) / sizeof(kAttrs[0]); ++i) {
    if (!(bits & kAttrs[i].bit))
      continue;
    if (kAttrs[i].bit == TAG_ATTR_ALIGNED)
      writeAlignment(w, depth, kAttrs[i].name, (Int128){tag->alignedAttr, 0});
    else
      TreeWriter_attrNamed(w, depth, kAttrs[i].name);
  }
  if (QualType_kind(tag->type) == TY_UNION && RecordType_isTransparentUnion(tag->type))
    TreeWriter_attrNamed(w, depth, "transparent_union");
}

// ---------------------------------------------------------------------------------------------
// Declarations

const char *TreeDump_declKind(const Decl *decl) {
  switch (decl->kind) {
  case DECL_VAR:
    return "VarDecl";
  case DECL_FUNCTION:
    return "FunctionDecl";
  case DECL_PARAM:
    return "ParmVarDecl";
  case DECL_TYPEDEF:
    return "TypedefDecl";
  case DECL_ENUM_CONST:
    return "EnumConstantDecl";
  case DECL_TAG:
    return QualType_kind(decl->type) == TY_ENUM ? "EnumDecl" : "RecordDecl";
  case DECL_FIELD:
    return "FieldDecl";
  case DECL_STATIC_ASSERT:
    return "StaticAssertDecl";
  case DECL_LABEL:
    return "LabelDecl";
  }
  assert(false && "unknown declaration kind");
  return "";
}

/// Append the storage-class specifiers of a declaration.
///
/// \param w The writer.
/// \param decl The declaration.
static void storageKeys(TreeWriter *w, const Decl *decl) {
  static const struct {
    /// The specifier.
    unsigned bit;
    /// Its spelling.
    const char *name;
  } kClasses[] = {
      {SC_EXTERN, "extern"},
      {SC_STATIC, "static"},
      {SC_AUTO, "auto"},
      {SC_REGISTER, "register"},
  };
  for (size_t i = 0; i < sizeof(kClasses) / sizeof(kClasses[0]); ++i) {
    if (decl->storage & kClasses[i].bit)
      TreeDump_key(w->out, "storage", kClasses[i].name);
  }
  TreeDump_keyFlag(w->out, "tls", decl->storage & SC_THREAD_LOCAL);
}

/// Append the presumed name of the file a declaration is in.
///
/// \param w The writer.
/// \param decl The declaration.
static void keyFile(TreeWriter *w, const Decl *decl) {
  const SourceMgr *sm = w->d->s_->sm;
  SMLoc loc = decl->nameRange.start ? decl->nameRange.start : decl->range.start;
  SourceBufferLineInfo info;
  bool found = SourceMgr_getLineInfo(sm, SourceMgr_getFileLoc(sm, loc), &info);
  assert(found && "what sema made itself has no line");
  (void)found;
  const UniqString *name = info.logicalFileName ? info.logicalFileName : info.physicalFileName;
  TreeDump_key(w->out, "file", name->data);
}

bool TreeDump_isTagDefinition(const Decl *decl) {
  return decl->kind == DECL_TAG && decl->first->u.tag.definition == decl;
}

/// Remember the widths of the bit-fields of a structure or union, for the lines of its members.
///
/// \param w The writer.
/// \param type The type, complete.
static void collectWidths(TreeWriter *w, QualType type) {
  size_t count = RecordType_memberCount(type);
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(type, i);
    if (m->decl && m->bitWidth >= 0)
      UintptrVoidTable_set(
          &w->widths, (uintptr_t)m->decl, (void *)(uintptr_t)((unsigned)m->bitWidth + 1));
  }
}

void TreeWriter_decl(TreeWriter *w, const Decl *decl, unsigned depth) {
  StringBuffer *out = w->out;
  TreeWriter_startLine(w, depth, TreeDump_declKind(decl));
  TreeWriter_keyName(w, decl);
  if (!depth)
    keyFile(w, decl);
  bool isTag = decl->kind == DECL_TAG;
  bool isAssert = decl->kind == DECL_STATIC_ASSERT;
  if (decl->kind == DECL_TYPEDEF)
    TreeWriter_typeKeys(w, TypedefType_underlying(decl->type));
  else if (isTag && !decl->ident)
    TreeDump_keyType(out, "type", decl->type);
  else if (!isTag && !isAssert && decl->kind != DECL_LABEL)
    TreeWriter_typeKeys(w, decl->type);
  storageKeys(w, decl);
  TreeDump_keyFlag(out, "inline", decl->isInline);
  TreeDump_keyFlag(out, "noreturn", decl->noreturn);
  if (!isAssert)
    TreeWriter_keyEntity(w, "decl", decl);
  TreeDump_keyFlag(out, "previous", decl->prev != NULL);

  if (decl->kind == DECL_ENUM_CONST)
    TreeWriter_keyInteger(w, "value", decl->type, decl->u.enumConst.value);
  if (decl->kind == DECL_FIELD) {
    const UintptrVoidTableEntry *width = UintptrVoidTable_find(&w->widths, (uintptr_t)decl);
    if (width)
      TreeDump_keyNumber(out, "width", (uintptr_t)width->value - 1);
  }
  if (isTag && QualType_kind(decl->type) != TY_ENUM)
    TreeDump_key(out, "tag", TypeKind_tagKeyword(QualType_kind(decl->type)));
  else if (isTag && EnumType_isFixed(decl->type))
    TreeDump_keyType(out, "underlying", EnumType_fixedType(decl->type));
  bool isDefinition = TreeDump_isTagDefinition(decl);
  TreeDump_keyFlag(out, "complete", isDefinition);
  TreeWriter_endNode(w);
  if (isTag) {
    const DeclExtra *extra = Decl_extra(decl);
    for (size_t i = 0; i < extra->attrCount; ++i)
      writeAttr(w, depth + 1, extra->attrs[i]);
  }
  if (!isDefinition)
    return;
  writeTagAttrs(w, depth + 1, decl);
  if (QualType_kind(decl->type) != TY_ENUM)
    collectWidths(w, decl->type);
}
