/// \file LayoutAssert.c
/// The layout assertions of a translation unit and its bit-field objects, two outputs of one walk
/// over the declarations: a first pass over what a tag, a typedef name or a path of members names,
/// and one over the records that only a typedef name of an array, a pointer or an atomic type or an
/// object reaches, whose element, target or value `__typeof__` names. The members of anonymous
/// members and of unnamed structures and unions are reached by recursion, which the parser's limit
/// on the nesting of braces bounds.

#include "LayoutAssert.h"

#include "Decl.h"
#include "RecordLayout.h"
#include "UintptrVoidTable.h"

#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>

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
  /// The canonical types the second pass has been through (see leadsToNewRecord()).
  UintptrVoidTable seen_;
  /// The EnumFacts of each enumeration whose constants have been looked at, by its first
  /// declaration (see enumFacts()).
  UintptrVoidTable enumFacts_;
  /// The name of the type being visited, for the messages; of the typedef name or the object, if
  /// only that leads to it.
  StringBuffer name_;
  /// The type being visited, in C: \c name_, or a `__typeof__`.
  StringBuffer type_;
  /// The path of the member being visited, from \c name_.
  StringBuffer path_;
  /// The length of the start of \c path_ that leads to the type \c type_, `[0].` or `*.` with one
  /// `[0]` or `*` for each array or pointer and a `@` for an atomic type, or to the last atomic
  /// member, `m@.`; 0 if \c name_ is it.
  size_t prefixLength_;
  /// The length of the start of \c path_ that leads to the innermost array element the member is
  /// in, up to its last `[0]`; 0 if it is in none.
  size_t elementLength_;
  /// The offset of that element in the type \c type_, in bits; 0 if there is none.
  uint64_t elementOffset_;
  /// The number of bit-fields written.
  unsigned bitFieldCount_;
} Asserter;

/// \param t A type.
/// \return whether it has a size and an alignment to assert: a complete object type of constant
///   size, not too large, not a structure or union that was completed invalid nor its atomic type.
static bool hasLayout(QualType t) {
  if (!QualType_isComplete(t) || !QualType_hasConstantSize(t) || QualType_isTooLarge(t))
    return false;
  QualType value = QualType_valueType(t);
  TypeKind k = QualType_kind(value);
  return !((k == TY_STRUCT || k == TY_UNION) && RecordType_isInvalid(value));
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

/// \param tag The first declaration of a tag.
/// \return whether the tag names its type at the end of the translation unit: not if it is one of
///   a prototype.
static bool isFileScopeTag(const Decl *tag) {
  const Decl *visible = Scope_lookup(tag->ident, NS_TAG);
  return visible && visible->first == tag;
}

/// Append the assertion that the member \c path_ of the type \c type_ has the type \p t; nothing
/// if that type cannot be written.
///
/// \param a The state.
/// \param t The type as declared.
static void assertMemberType(Asserter *a, QualType t) {
  size_t start = a->out_->length;
  const char *path = a->path_.data;
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(__builtin_types_compatible_p(__typeof__(((%s *)0)->%s), ",
      a->type_.data,
      path + a->prefixLength_);
  if (QualType_printTypeName(t, isFileScopeTag, a->out_))
    StringBuffer_appendSprintf(a->out_, "), \"type %s %s\");\n", a->name_.data, path);
  else
    StringBuffer_remove(a->out_, start, a->out_->length - start);
}

/// Write the type that a typedef name, an object or a function is compared with. An attribute
/// `noreturn` of a function type itself is left out: the two types are compatible.
///
/// \param a The state.
/// \param t The type as declared.
/// \param type Receives the type compared with (initialized, empty).
/// \param whole Receives \p t (initialized, empty) if \p type is not all of it, or if there is
///   none.
/// \return whether there is one: that \p type is C.
static bool printCompared(Asserter *a, QualType t, StringBuffer *type, StringBuffer *whole) {
  if (QualType_printTypeName(t, isFileScopeTag, type))
    return true;
  StringBuffer_appendStringBuffer(whole, type);
  if (!Type_isNoReturn(t.type))
    return false;
  StringBuffer_clear(type);
  return QualType_printTypeName(
      TypeTable_withNoReturn(a->s_->types, t, false), isFileScopeTag, type);
}

/// Append the assertion that the typedef name \c name_ is the type \p t, or if that type cannot be
/// written, one that it is a type at all; with \p t in a comment, unless the assertion has it.
///
/// \param a The state.
/// \param t The type as declared.
static void assertTypedef(Asserter *a, QualType t) {
  const char *name = a->name_.data;
  StringBuffer type, whole;
  StringBuffer_init(&type);
  StringBuffer_init(&whole);
  bool isC = printCompared(a, t, &type, &whole);
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(__builtin_types_compatible_p(%s, %s), \"%s %s\");",
      name,
      isC ? type.data : name,
      isC ? "type" : "name",
      name);
  if (whole.length)
    StringBuffer_appendSprintf(a->out_, " /* %s */", whole.data);
  StringBuffer_pushBack(a->out_, '\n');
  StringBuffer_done(&whole);
  StringBuffer_done(&type);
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

/// Append the assertion of the offset of the member \c path_ in the type \c type_.
///
/// \param a The state.
/// \param offset The offset, in bits.
static void assertOffset(Asserter *a, uint64_t offset) {
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(__builtin_offsetof(%s, %s) == %" PRIu64 ", \"offsetof %s %s\");\n",
      a->type_.data,
      a->path_.data + a->prefixLength_,
      offset / 8,
      a->name_.data,
      a->path_.data);
}

/// Append the start of an object for the bit-field \c path_, up to its value: `const TYPE NAME =
/// {.DESIGNATOR = `. The type is \c type_ or, if the bit-field is in an array of unnamed records in
/// it, that of the element.
///
/// \param a The state.
/// \param bit The bit the object sets, or -1 for the object that sets all of them.
static void startObject(Asserter *a, int bit) {
  const char *path = a->path_.data;
  // The path after an element starts with the `.` of its member.
  const char *designator = path + (a->elementLength_ ? a->elementLength_ : a->prefixLength_);
  StringBuffer_append(a->out_, "const ");
  if (a->elementLength_)
    StringBuffer_appendSprintf(
        a->out_,
        "__typeof__(((%s *)0)->%.*s)",
        a->type_.data,
        (int)(a->elementLength_ - a->prefixLength_),
        path + a->prefixLength_);
  else
    StringBuffer_append(a->out_, a->type_.data);
  if (bit < 0)
    StringBuffer_appendSprintf(a->out_, " subc_ones_%u", a->bitFieldCount_);
  else
    StringBuffer_appendSprintf(a->out_, " subc_bit_%u_%d", a->bitFieldCount_, bit);
  StringBuffer_appendSprintf(a->out_, " = {%s%s = ", a->elementLength_ ? "" : ".", designator);
}

/// Append the objects of the bit-field \c path_.
///
/// \param a The state.
/// \param t Its type as declared.
/// \param offset The offset of its lowest bit in the type \c type_, in bits.
/// \param width Its width.
static void printBitField(Asserter *a, QualType t, uint64_t offset, int width) {
  startObject(a, -1);
  StringBuffer_appendSprintf(
      a->out_,
      "-1}; /* %" PRIu64 " %d %s %s: ",
      offset - a->elementOffset_,
      width,
      a->name_.data,
      a->path_.data);
  QualType_printTypeName(t, isFileScopeTag, a->out_);
  StringBuffer_append(a->out_, " */\n");
  for (int bit = 0; bit < width; ++bit) {
    startObject(a, bit);
    StringBuffer_appendSprintf(a->out_, "(unsigned __int128)1 << %d};\n", bit);
  }
  ++a->bitFieldCount_;
}

static void visitMembers(Asserter *a, QualType record, uint64_t base);

/// Append what the members of an unnamed structure or union give that the member \c path_, or its
/// first element if it is an array, is an atomic type of. No path of \c type_ may go through an
/// atomic member (it is undefined behavior, and Clang's error -Watomic-access), so the type of a
/// value read from it is \c type_ meanwhile, and the offsets are in that.
///
/// \param a The state.
/// \param record The structure or union type, complete.
static void visitAtomicMember(Asserter *a, QualType record) {
  char *outer = StringBuffer_steal(&a->type_, NULL);
  size_t prefixLength = a->prefixLength_;
  StringBuffer_appendSprintf(
      &a->type_, "__typeof__((0, ((%s *)0)->%s))", outer, a->path_.data + prefixLength);
  StringBuffer_append(&a->path_, "@.");
  a->prefixLength_ = a->path_.length;
  a->elementLength_ = 0;
  a->elementOffset_ = 0;
  visitMembers(a, record, 0);
  StringBuffer_clear(&a->type_);
  StringBuffer_append(&a->type_, outer);
  free(outer);
  a->prefixLength_ = prefixLength;
}

/// Append what the members of a structure or union give, in the type \c type_, the path to the
/// structure or union in \c path_ (empty, or ending in `.`): the assertions of their offsets and
/// their types, or the objects of the bit-fields.
///
/// \param a The state.
/// \param record A complete structure or union type.
/// \param base The offset of the structure or union in the type \c type_, in bits.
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
    if (isBitField) {
      printBitField(a, m->type, offset, m->bitWidth);
    } else if (!a->bitFields_) {
      assertOffset(a, offset);
      assertMemberType(a, m->type);
    }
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
    QualType value = QualType_valueType(inner);
    if (isUnnamedRecord(value) && QualType_isComplete(value) && markDone(a, value)) {
      if (QualType_kind(inner) == TY_ATOMIC) {
        visitAtomicMember(a, value);
      } else {
        StringBuffer_pushBack(&a->path_, '.');
        visitMembers(a, inner, offset);
      }
    }
    a->elementLength_ = elementLength;
    a->elementOffset_ = elementOffset;
    StringBuffer_remove(&a->path_, pathLength, a->path_.length - pathLength);
  }
}

/// Append what the members of the structure or union \p t give, from the path in \c path_.
///
/// \param a The state.
/// \param t The structure or union, complete, named by \c type_.
static void visitRecord(Asserter *a, QualType t) {
  a->prefixLength_ = a->path_.length;
  visitMembers(a, t, 0);
  StringBuffer_clear(&a->path_);
  a->prefixLength_ = 0;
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
/// \param mark The start of the message: the compilers the assertion is for.
static void assertConstantType(Asserter *a, const char *name, QualType t, const char *mark) {
  StringBuffer_appendSprintf(a->out_, "_Static_assert(_Generic(%s, ", name);
  const char *typeName = constantTypeName(t);
  if (typeName)
    StringBuffer_append(a->out_, typeName);
  else
    // A fixed underlying type gives its constants that type (`enum E : short` gives `short`),
    // whose canonical spelling is valid C.
    QualType_print(QualType_canonical(t), a->out_);
  StringBuffer_appendSprintf(a->out_, ": 1, default: 0), \"%stype %s\");\n", mark, name);
}

/// What the constants of an enumeration say together (flags; see enumFacts()).
typedef enum EnumFacts {
  /// A constant wrapped past the largest type, or follows one that did.
  ENUM_FACT_WRAPPED = 1 << 0,
  /// GCC's compatible type is unsigned and subc's, which is Clang's, signed: `mode` gives a signed
  /// type, which GCC makes unsigned if no constant is negative.
  ENUM_FACT_GCC_UNSIGNED = 1 << 1,
  /// The conversion to its type changed a constant.
  ENUM_FACT_TRUNCATED = 1 << 2,
} EnumFacts;

/// \param a The state.
/// \param en A complete enumeration type.
/// \return its EnumFacts, found by one walk over its constants.
static unsigned enumFacts(Asserter *a, QualType en) {
  Decl *first = TagType_decl(en);
  assert(first && first->u.tag.definition && "an enumeration has its definition");
  bool inserted;
  UintptrVoidTableEntry *entry =
      UintptrVoidTable_insertKey(&a->enumFacts_, (uintptr_t)first, &inserted);
  if (!inserted)
    return (unsigned)(uintptr_t)entry->value;
  // Without `mode` and without a fixed type, only a negative constant makes the type signed.
  unsigned facts = 0;
  if (!EnumType_isFixed(en) && TypeTable_isSignedInteger(a->s_->types, EnumType_compatibleType(en)))
    facts = ENUM_FACT_GCC_UNSIGNED;
  const Decl *def = first->u.tag.definition;
  for (unsigned i = 0; i < def->u.tag.childCount; ++i) {
    const Decl *c = def->u.tag.children[i];
    if (c->u.enumConst.wrapped)
      facts |= ENUM_FACT_WRAPPED;
    if (c->u.enumConst.truncated)
      facts |= ENUM_FACT_TRUNCATED;
    if (c->u.enumConst.negative)
      facts &= ~(unsigned)ENUM_FACT_GCC_UNSIGNED;
  }
  entry->value = (void *)(uintptr_t)facts;
  return facts;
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
  // Beyond 64 bits, and with `mode`, GCC keeps the values that Clang truncates; past the largest
  // type it keeps incrementing where Clang wraps.
  QualType compatible = EnumType_compatibleType(c->u.enumConst.enumType);
  bool otherValue =
      QualType_sizeOf(compatible) > 8 || c->u.enumConst.wrapped || c->u.enumConst.truncated;
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert((unsigned long long)(%s) == 0x%" PRIx64
      "ULL && ((%s) <= 0) == %d, "
      "\"%svalue %s\");\n",
      name,
      v.lo,
      name,
      atMostZero,
      otherValue ? "clang: " : "",
      name);
  // Clang 18 gives `int` to each constant that fits it as written, unless the underlying type is
  // fixed.
  bool fitsInt = Int128_isNegative(v) && atMostZero
      ? Int128_scmp(v, Int128_fromS64(INT32_MIN)) >= 0
      : Int128_ucmp(v, Int128_fromU64(INT32_MAX)) <= 0;
  bool c23 = fitsInt && !c->u.enumConst.truncated && QualType_kind(c->type) != TY_INT &&
      !EnumType_isFixed(c->u.enumConst.enumType);
  // Past 64 bits GCC's constants are 128 bits wide; one that wrapped or was truncated has another
  // value in GCC.
  unsigned facts = enumFacts(a, c->u.enumConst.enumType);
  bool clangOnly = QualType_sizeOf(compatible) > 8 ||
      (facts & (ENUM_FACT_WRAPPED | ENUM_FACT_TRUNCATED)) != 0 ||
      ((facts & ENUM_FACT_GCC_UNSIGNED) != 0 && QualType_kind(c->type) != TY_INT);
  assertConstantType(
      a, name, c->type, clangOnly ? (c23 ? "clang23: " : "clang: ") : (c23 ? "c23: " : ""));
}

/// Make \c type_ the type that \c name_ names.
///
/// \param a The state.
static void setTypeToName(Asserter *a) {
  StringBuffer_clear(&a->type_);
  StringBuffer_append(&a->type_, a->name_.data);
}

/// Append the assertion of the signedness of an enumeration, the type named \c name_; nothing if
/// a constant of it wrapped, for which subc follows neither GCC nor Clang in all cases.
///
/// \param a The state.
/// \param d The definition of the enumeration.
static void assertSignedness(Asserter *a, const Decl *d) {
  unsigned facts = enumFacts(a, d->type);
  if (facts & ENUM_FACT_WRAPPED)
    return;
  StringBuffer_appendSprintf(
      a->out_,
      "_Static_assert(((%s)-1 < 0) == %d, \"%ssignedness %s\");\n",
      a->name_.data,
      TypeTable_isSignedInteger(a->s_->types, EnumType_compatibleType(d->type)),
      facts & ENUM_FACT_GCC_UNSIGNED ? "clang: " : "",
      a->name_.data);
}

/// Append what a tag gives at its definition, the only one of its declarations that gives
/// anything: the assertions of its size, its alignment and, for an enumeration, its signedness, and
/// what its members give.
///
/// \param a The state.
/// \param d A tag's declaration.
static void visitTag(Asserter *a, const Decl *d) {
  // One without a tag only through another name.
  const UniqString *tag = TagType_tag(d->type);
  if (d->first->u.tag.definition != d || !tag || !hasLayout(d->type))
    return;
  TypeKind k = QualType_kind(d->type);
  StringBuffer_clear(&a->name_);
  StringBuffer_appendSprintf(&a->name_, "%s %s", TypeKind_tagKeyword(k), tag->str.data);
  setTypeToName(a);
  if (!a->bitFields_)
    assertSizeAlign(a, d->type);
  if (k != TY_ENUM) {
    markDone(a, d->type);
    visitRecord(a, d->type);
  } else if (!a->bitFields_) {
    assertSignedness(a, d);
  }
}

/// Append what a typedef name gives at its first declaration: the assertions of its size, its
/// alignment and its type, and what the members of a structure or union without a tag give, if it
/// is the first name of it.
///
/// \param a The state.
/// \param d A typedef name's declaration.
static void visitTypedef(Asserter *a, const Decl *d) {
  if (d->first != d)
    return;
  StringBuffer_clear(&a->name_);
  StringBuffer_append(&a->name_, Decl_name(d));
  setTypeToName(a);
  bool layout = hasLayout(d->type);
  if (!a->bitFields_) {
    if (layout)
      assertSizeAlign(a, d->type);
    assertTypedef(a, TypedefType_underlying(d->type));
  }
  if (layout && isUnnamedRecord(d->type) && markDone(a, d->type))
    visitRecord(a, d->type);
}

/// Append the declaration of an object or a function once more, with its type, at the last of its
/// declarations, or if that type cannot be written, with the type it has; with the type in the
/// comment, unless the declaration has it; nothing for an `overloadable` function, whose every
/// declaration needs the attribute.
///
/// \param a The state.
/// \param d The declaration of an object or a function.
static void redeclare(Asserter *a, const Decl *d) {
  if (Decl_defs(d)->latest != d || d->overloadable)
    return;
  const char *name = Decl_name(d);
  const char *specifiers = d->storage & SC_THREAD_LOCAL ? "extern _Thread_local" : "extern";
  StringBuffer type, whole;
  StringBuffer_init(&type);
  StringBuffer_init(&whole);
  bool isC = printCompared(a, d->type, &type, &whole);
  StringBuffer_appendSprintf(
      a->out_,
      "%s __typeof__(%s) %s; /* %s %s",
      specifiers,
      isC ? type.data : name,
      name,
      isC ? "type" : "name",
      name);
  if (whole.length)
    StringBuffer_appendSprintf(a->out_, ": %s", whole.data);
  StringBuffer_append(a->out_, " */\n");
  StringBuffer_done(&whole);
  StringBuffer_done(&type);
}

/// Append what a file-scope declaration gives by its own name, if anything.
///
/// \param a The state.
/// \param d The declaration, neither implicit nor invalid.
static void visitDecl(Asserter *a, const Decl *d) {
  switch (d->kind) {
  case DECL_ENUM_CONST:
    if (!a->bitFields_)
      assertConstant(a, d);
    return;
  case DECL_TAG:
    visitTag(a, d);
    return;
  case DECL_TYPEDEF:
    visitTypedef(a, d);
    return;
  case DECL_VAR:
  case DECL_FUNCTION:
    if (!a->bitFields_)
      redeclare(a, d);
    return;
  default:
    return;
  }
}

/// \param t A type.
/// \param next Receives the type of the elements, the target or the value.
/// \return whether it is an array, a pointer or an atomic type.
static bool leadsOn(QualType t, QualType *next) {
  TypeKind k = QualType_kind(t);
  if (k == TY_ARRAY)
    *next = ArrayType_element(t);
  else if (k == TY_POINTER)
    *next = PointerType_pointee(t);
  else if (k == TY_ATOMIC)
    *next = AtomicType_value(t);
  else
    return false;
  return true;
}

/// Tell whether a type leads to a structure or union without a tag whose members are not visited
/// yet, which the caller then does. So a type seen before leads to none, and all the calls together
/// take time linear in the number of types: in a chain `typedef int *T0; typedef T0 *T1; ...` each
/// name leads through all those before it.
///
/// \param a The state.
/// \param t A type.
/// \return whether \p t is such a structure or union with a layout, or leads to it through arrays,
///   pointers and atomic types.
static bool leadsToNewRecord(Asserter *a, QualType t) {
  do {
    uintptr_t key = (uintptr_t)QualType_canonical(t).type;
    if (UintptrVoidTable_find(&a->seen_, key))
      return false;
    UintptrVoidTable_set(&a->seen_, key, NULL);
  } while (leadsOn(t, &t));
  return isUnnamedRecord(t) && hasLayout(t) && markDone(a, t);
}

/// Append what the members of a structure or union without a tag give, if only the declaration of a
/// typedef name of arrays of it, pointers to it or its atomic type, or of an object of it or of
/// those, leads to it.
///
/// \param a The state, every declaration visited by visitDecl().
/// \param d The declaration, neither implicit nor invalid.
static void visitThroughDecl(Asserter *a, const Decl *d) {
  if (d->kind != DECL_TYPEDEF && d->kind != DECL_VAR)
    return;
  QualType t = d->type;
  if (!leadsToNewRecord(a, t))
    return;
  // The expression that reaches the structure or union: what each step adds before it, from the
  // innermost, and after it. One that starts with an operator, which binds less than `[0]`, needs
  // parentheses before that.
  const char *name = Decl_name(d);
  StringBuffer before, after;
  StringBuffer_init(&before);
  StringBuffer_init(&after);
  bool isTypedef = d->kind == DECL_TYPEDEF;
  bool isUnary = isTypedef;
  if (isTypedef && QualType_kind(t) != TY_POINTER)
    StringBuffer_pushBack(&before, '*');
  for (QualType next; leadsOn(t, &next); t = next) {
    if (QualType_kind(t) == TY_POINTER) {
      StringBuffer_pushBack(&before, '*');
      StringBuffer_pushBack(&a->path_, '*');
      isUnary = true;
      continue;
    }
    if (QualType_kind(t) == TY_ATOMIC) {
      // A value read from it, which the right operand of a comma is, has the type without it.
      StringBuffer_append(&before, " ,0(");
      StringBuffer_pushBack(&after, ')');
      StringBuffer_pushBack(&a->path_, '@');
      isUnary = false;
      continue;
    }
    if (isUnary) {
      StringBuffer_pushBack(&before, '(');
      StringBuffer_pushBack(&after, ')');
    }
    StringBuffer_append(&after, "[0]");
    StringBuffer_append(&a->path_, "[0]");
    isUnary = false;
  }
  if (a->path_.length)
    StringBuffer_pushBack(&a->path_, '.');

  StringBuffer_clear(&a->name_);
  StringBuffer_append(&a->name_, name);
  StringBuffer_clear(&a->type_);
  StringBuffer_append(&a->type_, "__typeof__(");
  for (size_t i = before.length; i > 0; --i)
    StringBuffer_pushBack(&a->type_, before.data[i - 1]);
  if (!isTypedef)
    StringBuffer_append(&a->type_, name);
  else
    StringBuffer_appendSprintf(
        &a->type_, QualType_kind(d->type) == TY_POINTER ? "(%s)0" : "(%s *)0", name);
  StringBuffer_appendStringBuffer(&a->type_, &after);
  StringBuffer_pushBack(&a->type_, ')');
  StringBuffer_done(&after);
  StringBuffer_done(&before);
  visitRecord(a, t);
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
  a.prefixLength_ = 0;
  a.elementLength_ = 0;
  a.elementOffset_ = 0;
  a.bitFieldCount_ = 0;
  UintptrVoidTable_initWithCapacity(&a.done_, 8);
  UintptrVoidTable_initWithCapacity(&a.seen_, 8);
  UintptrVoidTable_initWithCapacity(&a.enumFacts_, 8);
  StringBuffer_init(&a.name_);
  StringBuffer_init(&a.type_);
  StringBuffer_init(&a.path_);

  StringBuffer_append(out, bitFields ? "# 1 \"subc-bit-fields\"\n" : "# 1 \"subc-assertions\"\n");
  size_t count = Scope_fileDeclCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_fileDecl(&s->scopes, i);
    if (!d->implicit && !d->invalid)
      visitDecl(&a, d);
  }
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_fileDecl(&s->scopes, i);
    if (!d->implicit && !d->invalid)
      visitThroughDecl(&a, d);
  }

  StringBuffer_done(&a.path_);
  StringBuffer_done(&a.type_);
  StringBuffer_done(&a.name_);
  UintptrVoidTable_done(&a.enumFacts_);
  UintptrVoidTable_done(&a.seen_);
  UintptrVoidTable_done(&a.done_);
}

void LayoutAssert_print(Sema *s, StringBuffer *out) {
  printOutput(s, out, false);
}

void LayoutAssert_printBitFields(Sema *s, StringBuffer *out) {
  printOutput(s, out, true);
}
