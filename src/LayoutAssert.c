/// \file LayoutAssert.c
/// The layout assertions of a translation unit and its bit-field objects, two outputs of one walk
/// over the declarations. The members of anonymous members and of unnamed structures and unions
/// are reached by recursion, which the parser's limit on the nesting of braces bounds.

#include "LayoutAssert.h"

#include "Decl.h"
#include "RecordLayout.h"
#include "UintptrVoidTable.h"

#include <assert.h>
#include <inttypes.h>
#include <stdint.h>

/// The state of the walk over a translation unit.
typedef struct Asserter {
  /// The compilation.
  Sema *s_;
  /// The text.
  StringBuffer *out_;
  /// Whether to write the bit-field objects instead of the assertions.
  bool bitFields_;
  /// The structures and unions without a tag whose members are visited already, by their first
  /// declaration (TagType_decl()).
  UintptrVoidTable done_;
  /// For each enumeration whose constants have been looked at, by its first declaration, its
  /// first constant of another type than `int`, or NULL (see wideConstant()).
  UintptrVoidTable wide_;
  /// The name of the type being visited.
  StringBuffer name_;
  /// The path of the member being visited, from the type named.
  StringBuffer path_;
  /// The length of the start of \c path_ that leads to the innermost array element the member is
  /// in, up to its last `[0]`; 0 if it is in none.
  size_t elementLength_;
  /// The offset of that element in the type named, in bits; 0 if there is none.
  uint64_t elementOffset_;
  /// The number of bit-fields written.
  unsigned bitFieldCount_;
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

/// Note that the members of the structure or union \p t are visited.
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

/// Append the assertion of the offset of the member \c path_ of the type named \c name_.
///
/// \param a The state.
/// \param offset The offset in the type named, in bits.
static void assertOffset(Asserter *a, uint64_t offset) {
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(__builtin_offsetof(%s, %s) == %" PRIu64 ", \"offsetof %s %s\");\n",
      a->name_.data,
      a->path_.data,
      offset / 8,
      a->name_.data,
      a->path_.data);
}

/// Append the start of an object for the bit-field \c path_ of the type named \c name_, up to its
/// value: `const TYPE NAME = {.DESIGNATOR = `. The type is the one named or, if the bit-field is
/// in an array of unnamed records, that of the element.
///
/// \param a The state.
/// \param bit The bit the object sets, or -1 for the object that sets all of them.
static void startObject(Asserter *a, int bit) {
  const char *path = a->path_.data;
  StringBuffer_append(a->out_, "const ");
  if (a->elementLength_)
    StringBuffer_appendSprintf(
        a->out_, "__typeof__(((%s *)0)->%.*s)", a->name_.data, (int)a->elementLength_, path);
  else
    StringBuffer_append(a->out_, a->name_.data);
  if (bit < 0)
    StringBuffer_appendSprintf(a->out_, " subc_ones_%u", a->bitFieldCount_);
  else
    StringBuffer_appendSprintf(a->out_, " subc_bit_%u_%d", a->bitFieldCount_, bit);
  // The path after an element starts with the `.` of its member.
  StringBuffer_appendSprintf(
      a->out_, " = {%s%s = ", a->elementLength_ ? "" : ".", path + a->elementLength_);
}

/// Append the objects of the bit-field \c path_ of the type named \c name_.
///
/// \param a The state.
/// \param offset The offset of its lowest bit in the type named, in bits.
/// \param width Its width.
static void printBitField(Asserter *a, uint64_t offset, int width) {
  startObject(a, -1);
  StringBuffer_appendSprintf(
      a->out_,
      "-1}; /* %" PRIu64 " %d %s %s */\n",
      offset - a->elementOffset_,
      width,
      a->name_.data,
      a->path_.data);
  for (int bit = 0; bit < width; ++bit) {
    startObject(a, bit);
    StringBuffer_appendSprintf(a->out_, "(unsigned __int128)1 << %d};\n", bit);
  }
  ++a->bitFieldCount_;
}

/// Append what the members of a structure or union give, in the type named \c name_, the path to
/// the structure or union in \c path_ (empty, or ending in `.`): the assertions of their offsets,
/// or the objects of the bit-fields.
///
/// \param a The state.
/// \param record A complete structure or union type.
/// \param base The offset of the structure or union in the type named, in bits.
static void visitMembers(Asserter *a, QualType record, uint64_t base) {
  size_t count = RecordType_memberCount(record);
  for (size_t i = 0; i < count; ++i) {
    const RecordMember *m = RecordType_member(record, i);
    bool isBitField = m->bitWidth >= 0;
    if (isBitField && (!m->name || !a->bitFields_))
      continue;
    uint64_t offset = base + RecordType_memberBitOffset(record, i);
    if (!m->name) {
      // An anonymous member: offsetof and designators take the names of its members directly.
      if (QualType_isComplete(m->type))
        visitMembers(a, m->type, offset);
      continue;
    }
    size_t pathLength = a->path_.length;
    StringBuffer_append(&a->path_, m->name->str.data);
    if (isBitField)
      printBitField(a, offset, m->bitWidth);
    else if (!a->bitFields_)
      assertOffset(a, offset);
    // The members of an unnamed structure or union through this member, at its first element
    // if it is an array, unless another name or path reaches them.
    size_t elementLength = a->elementLength_;
    uint64_t elementOffset = a->elementOffset_;
    QualType inner = m->type;
    while (QualType_kind(inner) == TY_ARRAY) {
      inner = ArrayType_element(inner);
      StringBuffer_append(&a->path_, "[0]");
      a->elementLength_ = a->path_.length;
      a->elementOffset_ = offset;
    }
    if (isUnnamedRecord(inner) && QualType_isComplete(inner) && markDone(a, inner)) {
      StringBuffer_pushBack(&a->path_, '.');
      visitMembers(a, inner, offset);
    }
    a->elementLength_ = elementLength;
    a->elementOffset_ = elementOffset;
    StringBuffer_remove(&a->path_, pathLength, a->path_.length - pathLength);
  }
}

/// Append what a type named \c name_ gives: the assertions of its size and its alignment, and if
/// \p members, what its members give.
///
/// \param a The state.
/// \param t The type, of which hasLayout() is true.
/// \param members Whether to visit the members of \p t, a structure or union.
static void visitType(Asserter *a, QualType t, bool members) {
  if (!a->bitFields_)
    assertSizeAlign(a, t);
  if (members) {
    StringBuffer_clear(&a->path_);
    visitMembers(a, t, 0);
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

/// Append what a file-scope declaration gives, if anything.
///
/// \param a The state.
/// \param d The declaration, neither implicit nor invalid.
static void visitDecl(Asserter *a, const Decl *d) {
  switch (d->kind) {
  case DECL_ENUM_CONST:
    if (!a->bitFields_)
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
    visitType(a, d->type, record);
    return;
  }
  case DECL_TYPEDEF: {
    if (d->first != d || !hasLayout(d->type))
      return;
    StringBuffer_clear(&a->name_);
    StringBuffer_append(&a->name_, Decl_name(d));
    // The members of a structure or union without a tag, through its first typedef name.
    bool members = isUnnamedRecord(d->type) && markDone(a, d->type);
    visitType(a, d->type, members);
    return;
  }
  default:
    return;
  }
}

/// Append one of the two outputs for the translation unit \p s has parsed to \p out; nothing if
/// an error was reported.
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit().
/// \param out Receives the text.
/// \param bitFields Whether to write the bit-field objects instead of the assertions.
static void printOutput(Sema *s, StringBuffer *out, bool bitFields) {
  if (SourceMgr_hasErrors(s->sm))
    return;
  Asserter a;
  a.s_ = s;
  a.out_ = out;
  a.bitFields_ = bitFields;
  a.elementLength_ = 0;
  a.elementOffset_ = 0;
  a.bitFieldCount_ = 0;
  UintptrVoidTable_initWithCapacity(&a.done_, 8);
  UintptrVoidTable_initWithCapacity(&a.wide_, 8);
  StringBuffer_init(&a.name_);
  StringBuffer_init(&a.path_);

  StringBuffer_append(out, bitFields ? "# 1 \"subc-bit-fields\"\n" : "# 1 \"subc-assertions\"\n");
  size_t count = Scope_fileDeclCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_fileDecl(&s->scopes, i);
    if (!d->implicit && !d->invalid)
      visitDecl(&a, d);
  }

  StringBuffer_done(&a.path_);
  StringBuffer_done(&a.name_);
  UintptrVoidTable_done(&a.wide_);
  UintptrVoidTable_done(&a.done_);
}

void LayoutAssert_print(Sema *s, StringBuffer *out) {
  printOutput(s, out, false);
}

void LayoutAssert_printBitFields(Sema *s, StringBuffer *out) {
  printOutput(s, out, true);
}
