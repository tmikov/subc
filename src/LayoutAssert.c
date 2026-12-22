/// \file LayoutAssert.c
/// The layout assertions of a translation unit. The members of anonymous members and of
/// unnamed structures and unions are reached by recursion, which the parser's limit on the
/// nesting of braces bounds.

#include "LayoutAssert.h"

#include "Decl.h"
#include "RecordLayout.h"
#include "UintptrVoidTable.h"

#include <assert.h>
#include <inttypes.h>
#include <stdint.h>

/// The state of the assertions of a translation unit.
typedef struct Asserter {
  /// The compilation.
  Sema *s_;
  /// The text.
  StringBuffer *out_;
  /// The structures and unions without a tag whose members are asserted already, by their first
  /// declaration (TagType_decl()).
  UintptrVoidTable done_;
  /// For each enumeration whose constants have been looked at, by its first declaration, its
  /// first constant of another type than `int`, or NULL (see wideConstant()).
  UintptrVoidTable wide_;
  /// The name of the type being asserted.
  StringBuffer name_;
  /// The path of the member being asserted, from the type named.
  StringBuffer path_;
} Asserter;

/// \param t A type.
/// \return whether it has a size and an alignment to assert: a complete object type of constant
///   size, not too large, not a structure or union that was completed invalid.
static bool hasLayout(QualType t) {
  if (!QualType_isComplete(t) || !QualType_hasConstantSize(t) || QualType_isTooLarge(t))
    return false;
  TypeKind k = QualType_kind(t);
  return !((k == TY_STRUCT || k == TY_UNION) && RecordType_isInvalid(t));
}

/// \param t A type.
/// \return whether it is a structure or union type without a tag.
static bool isUnnamedRecord(QualType t) {
  TypeKind k = QualType_kind(t);
  return (k == TY_STRUCT || k == TY_UNION) && !TagType_tag(t);
}

/// Note that the members of the structure or union \p t are asserted.
///
/// \param a The state.
/// \param t A structure or union type.
/// \return false if they were already.
static bool markDone(Asserter *a, QualType t) {
  uintptr_t key = (uintptr_t)TagType_decl(t);
  assert(key && "a structure or union type has its declaration");
  if (UintptrVoidTable_find(&a->done_, key))
    return false;
  UintptrVoidTable_set(&a->done_, key, NULL);
  return true;
}

/// Append the assertions of the size and the alignment of the type named \c name_.
///
/// \param a The state.
/// \param t The type.
static void assertSizeAlign(Asserter *a, QualType t) {
  const char *name = a->name_.data;
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(sizeof(%s) == %" PRIu64 ", \"sizeof %s\");\n",
      name,
      QualType_sizeOf(t),
      name);
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(_Alignof(%s) == %u, \"_Alignof %s\");\n",
      name,
      QualType_alignOf(t),
      name);
}

/// Append the assertions of the offsets of the members of a structure or union, in the type
/// named \c name_, the path to the structure or union in \c path_ (empty, or ending in `.`).
///
/// \param a The state.
/// \param record A complete structure or union type.
/// \param base The offset of the structure or union in the type named, in bits.
static void assertMembers(Asserter *a, QualType record, uint64_t base) {
  size_t count = RecordType_memberCount(record);
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(record, i);
    if (m->bitWidth >= 0)
      continue;
    uint64_t offset = base + RecordType_memberBitOffset(record, i);
    if (!m->name) {
      // An anonymous member: offsetof takes the names of its members directly.
      if (QualType_isComplete(m->type))
        assertMembers(a, m->type, offset);
      continue;
    }
    size_t pathLength = a->path_.length;
    StringBuffer_append(&a->path_, m->name->str.data);
    StringBuffer_appendSprintf(
        a->out_,
        "_Static_assert(__builtin_offsetof(%s, %s) == %" PRIu64 ", \"offsetof %s %s\");\n",
        a->name_.data,
        a->path_.data,
        offset / 8,
        a->name_.data,
        a->path_.data);
    // The members of an unnamed structure or union through this member, at its first element
    // if it is an array, unless another name or path asserts them.
    QualType inner = m->type;
    while (QualType_kind(inner) == TY_ARRAY) {
      inner = ArrayType_element(inner);
      StringBuffer_append(&a->path_, "[0]");
    }
    if (isUnnamedRecord(inner) && QualType_isComplete(inner) && markDone(a, inner)) {
      StringBuffer_pushBack(&a->path_, '.');
      assertMembers(a, inner, offset);
    }
    StringBuffer_remove(&a->path_, pathLength, a->path_.length - pathLength);
  }
}

/// Append the assertions of a type, named \c name_: its size, its alignment and, if \p members,
/// the offsets of its members.
///
/// \param a The state.
/// \param t The type, of which hasLayout() is true.
/// \param members Whether to assert the offsets of the members of \p t, a structure or union.
static void assertType(Asserter *a, QualType t, bool members) {
  assertSizeAlign(a, t);
  if (members) {
    StringBuffer_clear(&a->path_);
    assertMembers(a, t, 0);
  }
}

/// \param t An integer type.
/// \return its name, or NULL if it is not one of the types an enumeration constant takes
///   without a fixed underlying type.
static const char *constantTypeName(QualType t) {
  switch (QualType_kind(t)) {
  case TY_INT:
    return "int";
  case TY_UINT:
    return "unsigned int";
  case TY_LONG:
    return "long";
  case TY_ULONG:
    return "unsigned long";
  case TY_LLONG:
    return "long long";
  case TY_ULLONG:
    return "unsigned long long";
  default:
    return NULL;
  }
}

/// Append the assertion of the type of an enumeration constant.
///
/// \param a The state.
/// \param name The name of the constant.
/// \param t The type.
/// \param mark The start of the message: the Clangs the assertion is for.
static void assertConstantType(Asserter *a, const char *name, QualType t, const char *mark) {
  StringBuffer_appendSprintf(a->out_, "_Static_assert(_Generic(%s, ", name);
  const char *typeName = constantTypeName(t);
  if (typeName)
    StringBuffer_append(a->out_, typeName);
  else
    // A fixed underlying type gives its constants that type (`enum E : short` gives `short`),
    // whose canonical spelling is valid C.
    QualType_print(QualType_canonical(t), a->out_);
  StringBuffer_appendSprintf(a->out_, ": 1, default: 0), \"%s: type %s\");\n", mark, name);
}

/// \param a The state.
/// \param en A complete enumeration type.
/// \return its first constant of another type than `int`, or NULL if there is none. The type of
///   that constant is the one Clang chooses for the enumeration, which every constant that does
///   not fit `int` has, or the fixed underlying type, which every constant has.
static const Decl *wideConstant(Asserter *a, QualType en) {
  Decl *first = TagType_decl(en);
  assert(first && first->u.tag.definition && "an enumeration has its definition");
  bool inserted;
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&a->wide_, (uintptr_t)first, &inserted);
  if (inserted) {
    entry->value = NULL;
    const Decl *def = first->u.tag.definition;
    for (unsigned i = 0; i < def->u.tag.childCount && !entry->value; ++i) {
      if (QualType_kind(def->u.tag.children[i]->type) != TY_INT)
        entry->value = def->u.tag.children[i];
    }
  }
  return entry->value;
}

/// Append the assertions of the value and the type of an enumeration constant.
///
/// \param a The state.
/// \param c The constant.
static void assertConstant(Asserter *a, const Decl *c) {
  const char *name = Decl_name(c);
  Int128 v = c->u.enumConst.value;
  bool atMostZero = Int128_isZero(v) ||
      (TypeTable_isSignedInteger(a->s_->types, c->type) && Int128_isNegative(v));
  // Beyond 64 bits GCC keeps the values that Clang truncates; past the largest type it keeps
  // incrementing where Clang wraps.
  QualType compatible = EnumType_compatibleType(c->u.enumConst.enumType);
  const char *prefix = QualType_sizeOf(compatible) > 8 || c->u.enumConst.wrapped ? "clang: " : "";
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert((unsigned long long)(%s) == 0x%" PRIx64
      "ULL && ((%s) <= 0) == %d, "
      "\"%svalue %s\");\n",
      name,
      v.lo,
      name,
      atMostZero,
      prefix,
      name);
  const Decl *wide = wideConstant(a, c->u.enumConst.enumType);
  if (!wide || QualType_kind(wide->type) == QualType_kind(c->type)) {
    assertConstantType(a, name, c->type, "clang");
    return;
  }
  assertConstantType(a, name, c->type, "clang18");
  assertConstantType(a, name, wide->type, "clang23");
}

/// Append the assertions a file-scope declaration gives, if any.
///
/// \param a The state.
/// \param d The declaration, neither implicit nor invalid.
static void assertDecl(Asserter *a, const Decl *d) {
  switch (d->kind) {
  case DECL_ENUM_CONST:
    assertConstant(a, d);
    return;
  case DECL_TAG: {
    // Once, at the definition; one without a tag only through a typedef name or a member.
    const UniqString *tag = TagType_tag(d->type);
    if (d->first->u.tag.definition != d || !tag || !hasLayout(d->type))
      return;
    TypeKind k = QualType_kind(d->type);
    StringBuffer_clear(&a->name_);
    StringBuffer_appendSprintf(&a->name_, "%s %s", TypeKind_tagKeyword(k), tag->str.data);
    bool record = k != TY_ENUM;
    if (record)
      markDone(a, d->type);
    assertType(a, d->type, record);
    return;
  }
  case DECL_TYPEDEF: {
    if (d->first != d || !hasLayout(d->type))
      return;
    StringBuffer_clear(&a->name_);
    StringBuffer_append(&a->name_, Decl_name(d));
    // The members of a structure or union without a tag, through its first typedef name.
    bool members = isUnnamedRecord(d->type) && markDone(a, d->type);
    assertType(a, d->type, members);
    return;
  }
  default:
    return;
  }
}

void LayoutAssert_print(Sema *s, StringBuffer *out) {
  if (SourceMgr_hasErrors(s->sm))
    return;
  Asserter a;
  a.s_ = s;
  a.out_ = out;
  UintptrVoidTable_initWithCapacity(&a.done_, 8);
  UintptrVoidTable_initWithCapacity(&a.wide_, 8);
  StringBuffer_init(&a.name_);
  StringBuffer_init(&a.path_);

  StringBuffer_append(out, "# 1 \"subc-assertions\"\n");
  size_t count = Scope_fileDeclCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_fileDecl(&s->scopes, i);
    if (!d->implicit && !d->invalid)
      assertDecl(&a, d);
  }

  StringBuffer_done(&a.path_);
  StringBuffer_done(&a.name_);
  UintptrVoidTable_done(&a.wide_);
  UintptrVoidTable_done(&a.done_);
}
