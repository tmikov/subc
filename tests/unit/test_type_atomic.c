/// \file test_type_atomic.c
/// Unit tests for atomic types: their uniqueness and accessors, the kinds of type they are not,
/// their layout on the four targets, their completion after they were made, compatibility and
/// composites, variably modified ones and the folding of their bounds, and printing.

#include "RecordLayout.h"
#include "SemaExpr.h"
#include "Type.h"

#include "SemaFixture.h"
#include "TypeInternal.h"
#include "test_common.h"

#include <string.h>

/// The four targets, in the order of the per-target columns below.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// \param target An index in kTargetNames.
/// \return whether layout follows Clang on that target.
static bool isMacos(size_t target) {
  return target >= 2;
}

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType builtin(SemaFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param f The fixture.
/// \param value The type to wrap.
/// \return the type `_Atomic(value)`.
static QualType atomic(SemaFixture *f, QualType value) {
  return TypeTable_atomic(&f->tt, value);
}

/// \param t A type.
/// \return \p t with `const`.
static QualType constOf(QualType t) {
  return QualType_withQuals(t, QUAL_CONST);
}

/// \param f The fixture.
/// \param pointee The pointee.
/// \return the pointer type `pointee *`.
static QualType ptr(SemaFixture *f, QualType pointee) {
  return TypeTable_pointer(&f->tt, pointee);
}

/// \param f The fixture.
/// \param elem The element type.
/// \param size The number of elements.
/// \return the array type `elem[size]`.
static QualType arrayOf(SemaFixture *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The fixture.
/// \param elem The element type.
/// \return the array type `elem[]`.
static QualType arrayUnknown(SemaFixture *f, QualType elem) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_UNKNOWN, 0, NULL);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param param The type of the one parameter.
/// \return the function type `ret (param)`.
static QualType proto1(SemaFixture *f, QualType ret, QualType param) {
  return TypeTable_function(&f->tt, ret, &param, 1, false, true);
}

/// \param f The fixture.
/// \param ret The return type.
/// \return the function type `ret (void)`.
static QualType protoVoid(SemaFixture *f, QualType ret) {
  return TypeTable_function(&f->tt, ret, NULL, 0, false, true);
}

/// \param f The fixture.
/// \param ret The return type.
/// \return the unprototyped function type `ret ()`.
static QualType noProto(SemaFixture *f, QualType ret) {
  return TypeTable_function(&f->tt, ret, NULL, 0, false, false);
}

/// \param type The type of a member.
/// \return an unnamed member of that type, without attributes.
static RecordMember member(QualType type) {
  return (RecordMember){.type = type, .bitWidth = -1};
}

/// \param f The fixture.
/// \param tag The tag; NULL for none.
/// \return a new incomplete structure type.
static QualType newStruct(SemaFixture *f, const char *tag) {
  const UniqString *name =
      tag ? StringTable_getString(&f->strings, StringRef_fromCString(tag)) : NULL;
  return TypeTable_newRecord(&f->tt, false, name);
}

/// \param f The fixture.
/// \param members The types of the members.
/// \param count Their number.
/// \param packed Whether the structure is packed.
/// \param aligned 0, or the structure's `aligned` attribute.
/// \return a new complete structure type.
static QualType
structWith(SemaFixture *f, const QualType *members, size_t count, bool packed, unsigned aligned) {
  RecordMember m[4];
  TEST_ASSERT(count <= 4, "few members");
  for (size_t i = 0; i < count; ++i)
    m[i] = member(members[i]);
  RecordAttrs attrs = {.packed = packed, .alignedAttr = aligned};
  QualType s = newStruct(f, NULL);
  TypeTable_completeRecord(&f->tt, s, m, count, &attrs);
  return s;
}

/// Check the size and the alignment of a type.
///
/// \param t The type.
/// \param size The expected size.
/// \param align The expected alignment.
/// \param target The target, for the message.
static void expectLayout(QualType t, uint64_t size, unsigned align, const char *target) {
  TEST_ASSERT(QualType_isComplete(t) && QualType_hasConstantSize(t), "complete");
  uint64_t s = QualType_sizeOf(t);
  unsigned a = QualType_alignOf(t);
  if (s == size && a == align)
    return;
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  printf(
      "  %s: '%s' is %llu/%u, expected %llu/%u\n",
      target,
      sb.data,
      (unsigned long long)s,
      a,
      (unsigned long long)size,
      align);
  StringBuffer_done(&sb);
  TEST_FAIL("the size and the alignment");
}

/// Check that QualType_printQuoted() spells \p t as \p expected.
///
/// \param t The type.
/// \param expected The spelling, with the quotes.
static void expectQuoted(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(t, &sb);
  if (strcmp(sb.data, expected) != 0) {
    printf("  printed %s, expected %s\n", sb.data, expected);
    TEST_FAIL("QualType_printQuoted spells the type as Clang does");
  }
  StringBuffer_done(&sb);
}

/// One atomic type per wrapped type, however it is named; the wrapped type as it is written and
/// canonical; the kinds that lookups by structure must tell apart even in one hash bucket.
static void testUnique(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  TypeTable_done(&f.tt);
  TypeTable_init(
      &f.tt, Target_find(StringRef_fromCString("x86_64-linux-gnu")), &f.alloc, &f.strings);
  TypeTable_setDegenerateHash(&f.tt);
  QualType intT = builtin(&f, TY_INT);
  QualType a = atomic(&f, intT);
  TEST_ASSERT(QualType_equals(a, atomic(&f, intT)), "the same type twice");
  TEST_ASSERT(QualType_equals(a, QualType_canonical(a)), "_Atomic(int) is canonical");
  TEST_ASSERT(QualType_kind(a) == TY_ATOMIC && QualType_typeKind(a) == TY_ATOMIC, "its kind");
  TEST_ASSERT(!QualType_isSame(a, intT), "not int");
  TEST_ASSERT(!QualType_isSame(a, ptr(&f, intT)), "not a pointer");
  TEST_ASSERT(!QualType_isSame(a, atomic(&f, builtin(&f, TY_UINT))), "not _Atomic(unsigned)");

  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  QualType at = atomic(&f, t);
  TEST_ASSERT(!QualType_equals(at, a), "the typedef is kept");
  TEST_ASSERT(QualType_isSame(at, a), "one canonical type");
  TEST_ASSERT(QualType_equals(AtomicType_valueAsWritten(at), t), "wraps T as written");
  TEST_ASSERT(QualType_equals(AtomicType_value(at), intT), "wraps int, canonical");
  QualType named = SemaFixture_typedef(&f, "AT", at, 0);
  TEST_ASSERT(QualType_equals(AtomicType_valueAsWritten(constOf(named)), t), "through a typedef");
  TEST_ASSERT(QualType_equals(AtomicType_value(constOf(named)), intT), "canonical, through one");
  QualType lowered = SemaFixture_typedef(&f, "AT2", at, 2);
  TEST_ASSERT(QualType_equals(AtomicType_valueAsWritten(lowered), t), "through an aligned one");
  TEST_ASSERT(QualType_equals(AtomicType_value(lowered), intT), "canonical, through that");
  TEST_ASSERT(
      QualType_equals(AtomicType_valueAsWritten(QualType_canonical(lowered)), intT),
      "of its canonical form");

  // What an atomic type may not wrap.
  TEST_ASSERT_ABORTS(atomic(&f, a), "an atomic type");
  TEST_ASSERT_ABORTS(atomic(&f, constOf(intT)), "a qualified type");
  TEST_ASSERT_ABORTS(
      atomic(&f, SemaFixture_typedef(&f, "CI", constOf(intT), 0)), "one a typedef qualifies");
  TEST_ASSERT_ABORTS(atomic(&f, arrayOf(&f, intT, 3)), "an array");
  TEST_ASSERT_ABORTS(atomic(&f, noProto(&f, intT)), "a function");
  SemaFixture_done(&f);
}

/// The alignment an `aligned` typedef gave the wrapped type is part of the atomic type, but for
/// what looks through such alignments.
static void testAlignedValue(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  QualType plain = atomic(&f, intT);
  QualType a16 = atomic(&f, SemaFixture_typedef(&f, "A", intT, 16));
  QualType b16 = atomic(&f, SemaFixture_typedef(&f, "B", intT, 16));
  TEST_ASSERT(QualType_isSame(a16, b16), "the same alignment");
  TEST_ASSERT(!QualType_isSame(a16, plain), "another alignment");
  TEST_ASSERT(QualType_alignedAttr(AtomicType_value(a16)) == 16, "in the wrapped type");
  TEST_ASSERT(QualType_alignedAttr(a16) == 0, "not on the atomic type");
  TEST_ASSERT(QualType_isSameIgnoringAlignment(a16, plain), "the same, alignment aside");
  TEST_ASSERT(QualType_isSameIgnoringAlignment(ptr(&f, plain), ptr(&f, a16)), "under a pointer");
  TEST_ASSERT(QualType_compatible(a16, plain), "compatible");
  TEST_ASSERT(QualType_equals(TypeTable_composite(&f.tt, a16, plain), plain), "the one preferred");
  TEST_ASSERT(QualType_equals(TypeTable_composite(&f.tt, plain, a16), a16), "the other order");
  TEST_ASSERT(!QualType_isSameIgnoringAlignment(plain, intT), "not the wrapped type");
  TEST_ASSERT(
      !QualType_isSameIgnoringAlignment(plain, atomic(&f, builtin(&f, TY_UINT))),
      "not of another type");
  TEST_ASSERT(!QualType_isSameIgnoringAlignment(plain, constOf(plain)), "nor qualified");
  SemaFixture_done(&f);
}

/// Without qualifiers the atomic type stays; the type of a value is the wrapped type.
static void testUnqualifiedAndValue(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  QualType a = atomic(&f, intT);
  QualType cv = QualType_withQuals(a, QUAL_CONST | QUAL_VOLATILE);
  TEST_ASSERT(QualType_quals(cv) == (QUAL_CONST | QUAL_VOLATILE), "the qualifiers");
  TEST_ASSERT(QualType_quals(a) == 0, "none");
  TEST_ASSERT(QualType_hasElementQual(arrayOf(&f, cv, 2), QUAL_CONST), "of an element");
  TEST_ASSERT(QualType_equals(QualType_unqualified(cv), a), "_Atomic(int) stays");
  QualType ca = SemaFixture_typedef(&f, "CA", constOf(a), 0);
  TEST_ASSERT(QualType_equals(QualType_unqualified(ca), a), "a typedef's qualifiers go");

  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  QualType ci = SemaFixture_typedef(&f, "CI", constOf(intT), 0);
  TEST_ASSERT(QualType_equals(QualType_valueType(cv), intT), "of const volatile _Atomic(int)");
  TEST_ASSERT(QualType_equals(QualType_valueType(ca), intT), "of a typedef of it");
  TEST_ASSERT(QualType_equals(QualType_valueType(atomic(&f, t)), t), "the sugar is kept");
  TEST_ASSERT(
      QualType_equals(
          QualType_valueType(constOf(SemaFixture_typedef(&f, "AT", atomic(&f, t), 0))), t),
      "under a typedef too");
  TEST_ASSERT(QualType_equals(QualType_valueType(constOf(intT)), intT), "of const int");
  TEST_ASSERT(QualType_equals(QualType_valueType(ci), intT), "of a typedef of const int");
  TEST_ASSERT(QualType_equals(QualType_valueType(constOf(t)), t), "of const T");
  QualType pa = ptr(&f, a);
  TEST_ASSERT(QualType_equals(QualType_valueType(constOf(pa)), pa), "only the top is atomic");
  SemaFixture_done(&f);
}

/// An atomic type is none of the kinds of type it wraps.
static void testNotArithmetic(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    for (TypeKind k = TY_VOID; k <= TY_LDOUBLE; ++k) {
      QualType a = constOf(SemaFixture_typedef(&f, "A", atomic(&f, builtin(&f, k)), 0));
      TEST_ASSERT(!QualType_isIntegerType(a), "not an integer type");
      TEST_ASSERT(!QualType_isRealFloatingType(a), "not a real floating type");
      TEST_ASSERT(!QualType_isArithmeticType(a), "not an arithmetic type");
      TEST_ASSERT(!TypeTable_isSignedInteger(&f.tt, a), "not a signed integer type");
      TEST_ASSERT(QualType_equals(TypeTable_promote(&f.tt, a), a), "not promoted");
    }
    QualType c = atomic(&f, TypeTable_complex(&f.tt, TY_DOUBLE));
    TEST_ASSERT(!QualType_isArithmeticType(c), "nor of a complex type");
    TEST_ASSERT(!RecordType_isTransparentUnion(c), "nor a union");
    SemaFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Layout

/// The layout of the atomic type of a scalar or complex type.
typedef struct ScalarRow {
  /// The kind, or that of the element of a complex type.
  TypeKind kind;
  /// Whether the type is the complex type of \c kind.
  bool isComplex;
  /// The size on each target.
  unsigned size[4];
  /// The alignment on each target.
  unsigned align[4];
} ScalarRow;

/// Measured with GCC 13 on Linux and Clang 18 on macOS.
static const ScalarRow kScalarRows[] = {
    {TY_BOOL, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_CHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_SCHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_UCHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_SHORT, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_USHORT, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_INT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_UINT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_LONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_ULONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_LLONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_ULLONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_INT128, false, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_UINT128, false, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_FLOAT16, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_FLOAT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_DOUBLE, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_LDOUBLE, false, {16, 16, 8, 16}, {16, 16, 8, 16}},
    {TY_CHAR, true, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_SCHAR, true, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_UCHAR, true, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_SHORT, true, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_USHORT, true, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_INT, true, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_UINT, true, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_LONG, true, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_ULONG, true, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_LLONG, true, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_ULLONG, true, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_INT128, true, {32, 32, 32, 32}, {16, 16, 16, 16}},
    {TY_UINT128, true, {32, 32, 32, 32}, {16, 16, 16, 16}},
    {TY_FLOAT16, true, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_FLOAT, true, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_DOUBLE, true, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_LDOUBLE, true, {32, 32, 16, 32}, {16, 16, 16, 16}},
};

/// The layout of each scalar and complex type, of pointers and of enumerations.
///
/// \param f The fixture.
/// \param target The index of its target.
static void checkScalars(SemaFixture *f, size_t target) {
  const char *name = kTargetNames[target];
  for (size_t i = 0; i < sizeof(kScalarRows) / sizeof(kScalarRows[0]); ++i) {
    const ScalarRow *r = &kScalarRows[i];
    QualType t = r->isComplex ? TypeTable_complex(&f->tt, r->kind) : builtin(f, r->kind);
    expectLayout(atomic(f, t), r->size[target], r->align[target], name);
  }
  QualType intT = builtin(f, TY_INT);
  expectLayout(atomic(f, ptr(f, intT)), 8, 8, name);
  expectLayout(atomic(f, ptr(f, noProto(f, intT))), 8, 8, name);
  expectLayout(atomic(f, TypeTable_blockPointer(&f->tt, noProto(f, intT))), 8, 8, name);
  // `enum { A }`, and `enum __attribute__((aligned(16))) { A }`, whose alignment GCC ignores and
  // Clang sets back to its size.
  static const unsigned aligned[2] = {0, 16};
  for (size_t i = 0; i < 2; ++i) {
    EnumValue zero = {0, 0, false, false}, value;
    QualType type, e = TypeTable_newEnum(&f->tt, NULL);
    StringBuffer warning;
    StringBuffer_init(&warning);
    TypeTable_completeEnum(&f->tt, e, &zero, 1, false, aligned[i], &type, &value, &warning);
    StringBuffer_done(&warning);
    expectLayout(atomic(f, e), 4, 4, name);
  }
}

/// The layout of the atomic type of `T` after `typedef struct { elem a[count]; } T;`, or `typedef
/// elem T;`, with attributes.
typedef struct LayoutRow {
  /// The kind of the element.
  TypeKind elem;
  /// The number of elements of the member; -1 for no structure, `elem` alone.
  int count;
  /// Whether the structure is packed.
  bool packed;
  /// 0, or the structure's `aligned` attribute.
  unsigned aligned;
  /// 0, or the typedef's `aligned` attribute.
  unsigned typedefAligned;
  /// The size and the alignment on the Linux targets.
  unsigned linuxSize, linuxAlign;
  /// The size and the alignment on the macOS targets.
  unsigned macSize, macAlign;
} LayoutRow;

/// Measured with GCC 13 on Linux and Clang 18 on macOS.
static const LayoutRow kLayoutRows[] = {
    // Structures by size, their alignment natural.
    {TY_CHAR, 0, false, 0, 0, 0, 1, 1, 1},
    {TY_INT, 0, false, 0, 0, 0, 4, 1, 4},
    {TY_LLONG, 0, false, 0, 0, 0, 8, 1, 8},
    {TY_CHAR, 1, false, 0, 0, 1, 1, 1, 1},
    {TY_CHAR, 2, false, 0, 0, 2, 2, 2, 2},
    {TY_CHAR, 3, false, 0, 0, 3, 1, 4, 4},
    {TY_SHORT, 2, false, 0, 0, 4, 4, 4, 4},
    {TY_CHAR, 5, false, 0, 0, 5, 1, 8, 8},
    {TY_SHORT, 3, false, 0, 0, 6, 2, 8, 8},
    {TY_CHAR, 8, false, 0, 0, 8, 8, 8, 8},
    {TY_INT, 2, false, 0, 0, 8, 8, 8, 8},
    {TY_CHAR, 9, false, 0, 0, 9, 1, 16, 16},
    {TY_INT, 3, false, 0, 0, 12, 4, 16, 16},
    {TY_CHAR, 15, false, 0, 0, 15, 1, 16, 16},
    {TY_CHAR, 16, false, 0, 0, 16, 16, 16, 16},
    {TY_LLONG, 2, false, 0, 0, 16, 16, 16, 16},
    {TY_CHAR, 17, false, 0, 0, 17, 1, 17, 1},
    {TY_SHORT, 9, false, 0, 0, 18, 2, 18, 2},
    {TY_LLONG, 3, false, 0, 0, 24, 8, 24, 8},
    {TY_INT, 8, false, 0, 0, 32, 4, 32, 4},
    // Over-aligned and packed structures.
    {TY_CHAR, 0, false, 32, 0, 0, 32, 1, 32},
    {TY_CHAR, 12, false, 2, 0, 12, 2, 16, 16},
    {TY_CHAR, 3, false, 16, 0, 16, 16, 16, 16},
    {TY_CHAR, 3, false, 32, 0, 32, 32, 32, 32},
    {TY_CHAR, 33, false, 32, 0, 64, 32, 64, 32},
    {TY_INT, 1, true, 0, 0, 4, 4, 4, 4},
    {TY_LLONG, 2, true, 0, 0, 16, 16, 16, 16},
    {TY_LLONG, 3, true, 0, 0, 24, 1, 24, 1},
    // `aligned` typedefs.
    {TY_INT, -1, false, 0, 1, 4, 4, 4, 4},
    {TY_INT, -1, false, 0, 2, 4, 4, 4, 4},
    {TY_INT, -1, false, 0, 8, 4, 8, 4, 4},
    {TY_INT, -1, false, 0, 16, 4, 16, 4, 4},
    {TY_CHAR, -1, false, 0, 2, 1, 2, 1, 1},
    {TY_LLONG, -1, false, 0, 4, 8, 8, 8, 8},
    {TY_LLONG, -1, false, 0, 16, 8, 16, 8, 8},
    {TY_CHAR, 0, false, 0, 16, 0, 16, 1, 16},
    {TY_INT, 0, false, 0, 1, 0, 1, 1, 1},
    {TY_CHAR, 3, false, 0, 2, 3, 2, 4, 4},
    {TY_CHAR, 3, false, 0, 8, 3, 8, 4, 4},
    {TY_INT, 3, false, 0, 32, 12, 32, 16, 16},
    {TY_CHAR, 17, false, 0, 32, 17, 32, 17, 32},
    {TY_INT, 5, false, 0, 2, 20, 2, 20, 2},
    {TY_LLONG, 3, false, 0, 2, 24, 2, 24, 2},
};

/// The layout of structures and of `aligned` typedefs under `_Atomic( )`.
///
/// \param f The fixture.
/// \param target The index of its target.
static void checkRows(SemaFixture *f, size_t target) {
  const char *name = kTargetNames[target];
  for (size_t i = 0; i < sizeof(kLayoutRows) / sizeof(kLayoutRows[0]); ++i) {
    const LayoutRow *r = &kLayoutRows[i];
    QualType t = builtin(f, r->elem);
    if (r->count >= 0) {
      t = arrayOf(f, t, (uint64_t)r->count);
      t = structWith(f, &t, 1, r->packed, r->aligned);
    }
    if (r->typedefAligned)
      t = SemaFixture_typedef(f, "T", t, r->typedefAligned);
    unsigned size = isMacos(target) ? r->macSize : r->linuxSize;
    unsigned align = isMacos(target) ? r->macAlign : r->linuxAlign;
    expectLayout(atomic(f, t), size, align, name);
    expectLayout(constOf(atomic(f, t)), size, align, name);
    expectLayout(QualType_canonical(atomic(f, t)), size, align, name);
  }
  // `aligned` typedefs of `long double`, which is 8 bytes on arm64 macOS alone.
  static const unsigned size[4] = {16, 16, 8, 16};
  static const unsigned raised[4] = {32, 32, 8, 16};
  static const unsigned complexSize[4] = {32, 32, 16, 32};
  static const unsigned complexLowered[4] = {4, 4, 16, 4};
  QualType ldouble = builtin(f, TY_LDOUBLE);
  QualType complexLdouble = TypeTable_complex(&f->tt, TY_LDOUBLE);
  QualType l1 = SemaFixture_typedef(f, "L1", ldouble, 1);
  QualType l32 = SemaFixture_typedef(f, "L32", ldouble, 32);
  QualType cl4 = SemaFixture_typedef(f, "CL4", complexLdouble, 4);
  expectLayout(atomic(f, l1), size[target], size[target], name);
  expectLayout(atomic(f, l32), size[target], raised[target], name);
  expectLayout(atomic(f, cl4), complexSize[target], complexLowered[target], name);
}

/// The layout of arrays of atomic types, of `aligned` typedefs of atomic types and of atomic
/// members.
///
/// \param f The fixture.
/// \param target The index of its target.
static void checkDerived(SemaFixture *f, size_t target) {
  const char *name = kTargetNames[target];
  bool mac = isMacos(target);
  QualType intT = builtin(f, TY_INT);
  QualType charT = builtin(f, TY_CHAR);
  QualType int2 = arrayOf(f, intT, 2);
  QualType char3 = arrayOf(f, charT, 3);
  QualType a8 = atomic(f, structWith(f, &int2, 1, false, 0));
  QualType a3 = atomic(f, structWith(f, &char3, 1, false, 0));
  // An array is aligned as its atomic elements are.
  expectLayout(arrayOf(f, a8, 2), 16, 8, name);
  expectLayout(arrayOf(f, arrayOf(f, constOf(a8), 2), 3), 48, 8, name);
  TEST_ASSERT(QualType_alignOf(arrayUnknown(f, a8)) == 8, "of unknown bound too");
  expectLayout(arrayOf(f, a3, 3), mac ? 12 : 9, mac ? 4 : 1, name);
  expectLayout(arrayOf(f, atomic(f, structWith(f, NULL, 0, false, 0)), 3), mac ? 3 : 0, 1, name);
  QualType int2Aligned = SemaFixture_typedef(f, "A2", intT, 2);
  expectLayout(arrayOf(f, atomic(f, int2Aligned), 2), 8, 4, name);

  // Outside, `aligned` sets the alignment; qualifiers keep it.
  QualType b2 = SemaFixture_typedef(f, "B2", atomic(f, intT), 2);
  expectLayout(b2, 4, 2, name);
  expectLayout(constOf(b2), 4, 2, name);
  expectLayout(arrayOf(f, b2, 3), 12, 2, name);
  expectLayout(SemaFixture_typedef(f, "B16", atomic(f, intT), 16), 4, 16, name);
  expectLayout(SemaFixture_typedef(f, "C2", a3, 2), mac ? 4 : 3, 2, name);

  QualType llong = atomic(f, builtin(f, TY_LLONG));
  QualType members[] = {charT, llong, charT};
  QualType s = structWith(f, members, 3, false, 0);
  expectLayout(s, 24, 8, name);
  TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 64, "at 8");
  expectLayout(structWith(f, members, 3, true, 0), 10, 1, name);
  members[1] = a3;
  s = structWith(f, members, 3, false, 0);
  expectLayout(s, mac ? 12 : 5, mac ? 4 : 1, name);
  TEST_ASSERT(RecordType_memberBitOffset(s, 1) == (mac ? 32 : 8), "at 4 or 1");
  members[1] = arrayOf(f, a8, 2);
  s = structWith(f, members, 2, false, 0);
  expectLayout(s, 24, 8, name);
  TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 64, "an array of atomics at 8");
}

/// The layout on the four targets.
static void testLayout(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    checkScalars(&f, i);
    checkRows(&f, i);
    checkDerived(&f, i);
    SemaFixture_done(&f);
  }
}

/// Check that a type is not complete, asking everything that could record it.
///
/// \param t The type.
static void expectIncomplete(QualType t) {
  TEST_ASSERT(!QualType_isComplete(t), "incomplete");
  TEST_ASSERT(!QualType_hasConstantSize(t), "without a size");
  TEST_ASSERT(!QualType_isTooLarge(t), "not too large");
}

/// An atomic type made before the type it wraps is completed is complete with it, and so are the
/// types made from it before.
static void testCompletion(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    const char *name = kTargetNames[i];
    bool mac = isMacos(i);
    QualType s = newStruct(&f, "S");
    QualType a = atomic(&f, s);
    QualType array = arrayOf(&f, a, 3);
    QualType open = arrayUnknown(&f, a);
    QualType pointer = ptr(&f, a);
    QualType aligned = SemaFixture_typedef(&f, "A16", a, 16);
    QualType inside = atomic(&f, SemaFixture_typedef(&f, "S2", s, 2));
    const QualType before[] = {a, constOf(a), array, open, aligned, inside, arrayOf(&f, array, 2)};
    for (size_t k = 0; k < sizeof(before) / sizeof(before[0]); ++k)
      expectIncomplete(before[k]);
    expectLayout(pointer, 8, 8, name);
    // `struct S { char c[3]; _Atomic(struct S) *self; }` packed: 11 bytes.
    RecordMember members[2] = {member(arrayOf(&f, builtin(&f, TY_CHAR), 3)), member(pointer)};
    RecordAttrs attrs = {.packed = true};
    TypeTable_completeRecord(&f.tt, s, members, 2, &attrs);
    expectLayout(s, 11, 1, name);
    expectLayout(a, mac ? 16 : 11, mac ? 16 : 1, name);
    expectLayout(constOf(a), mac ? 16 : 11, mac ? 16 : 1, name);
    expectLayout(array, mac ? 48 : 33, mac ? 16 : 1, name);
    expectLayout(arrayOf(&f, array, 2), mac ? 96 : 66, mac ? 16 : 1, name);
    expectLayout(PointerType_pointee(pointer), mac ? 16 : 11, mac ? 16 : 1, name);
    expectLayout(aligned, mac ? 16 : 11, 16, name);
    expectLayout(inside, mac ? 16 : 11, mac ? 16 : 2, name);
    TEST_ASSERT(QualType_alignOf(open) == (mac ? 16u : 1u), "of the array of unknown bound");
    TEST_ASSERT(!QualType_isComplete(open), "whose size stays unknown");
    TEST_ASSERT(QualType_equals(atomic(&f, s), a), "still the same type");

    QualType e = TypeTable_newEnum(&f.tt, NULL);
    QualType ae = atomic(&f, e);
    QualType enums = arrayOf(&f, ae, 3);
    expectIncomplete(ae);
    expectIncomplete(enums);
    EnumValue big = {UINT64_C(1) << 40, 0, false, false}, value;
    QualType type;
    StringBuffer warning;
    StringBuffer_init(&warning);
    TypeTable_completeEnum(&f.tt, e, &big, 1, false, 0, &type, &value, &warning);
    StringBuffer_done(&warning);
    expectLayout(ae, 8, 8, name);
    expectLayout(enums, 24, 8, name);

    expectIncomplete(atomic(&f, builtin(&f, TY_VOID)));
    SemaFixture_done(&f);
  }
}

/// An atomic type is too large when the wrapped type is.
static void testTooLarge(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    QualType big = arrayOf(&f, builtin(&f, TY_SHORT), TYPE_SIZE_LIMIT / 2 - 1);
    QualType most = atomic(&f, structWith(&f, &big, 1, false, 0));
    TEST_ASSERT(!QualType_isTooLarge(most), "just below the limit");
    expectLayout(most, TYPE_SIZE_LIMIT - 2, 2, kTargetNames[i]);
    TEST_ASSERT(QualType_isTooLarge(arrayOf(&f, most, 2)), "two of them");
    QualType over[2] = {big, big};
    QualType a = atomic(&f, structWith(&f, over, 2, false, 0));
    TEST_ASSERT(QualType_isTooLarge(a), "of a structure too large");
    TEST_ASSERT(QualType_isComplete(a) && QualType_hasConstantSize(a), "but complete");
    TEST_ASSERT(QualType_alignOf(a) == 2, "with an alignment");
    TEST_ASSERT(QualType_isTooLarge(arrayOf(&f, a, 0)), "an array of them");
    TEST_ASSERT(QualType_isTooLarge(SemaFixture_typedef(&f, "A", a, 16)), "an aligned one");
    SemaFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Compatible and composite types

/// Check that QualType_compatible() says \p expected for \p a and \p b, in both directions, and
/// that the hashes of compatible types are equal: the reduced ones, and the full ones unless
/// either type is a wildcard.
///
/// \param a A type.
/// \param b A type.
/// \param expected Whether they are compatible.
static void expectCompatible(QualType a, QualType b, bool expected) {
  uint64_t fullA, reducedA, fullB, reducedB;
  bool wildA = QualType_compatibilityHashes(a, &fullA, &reducedA);
  bool wildB = QualType_compatibilityHashes(b, &fullB, &reducedB);
  bool hashed = !expected || (reducedA == reducedB && (wildA || wildB || fullA == fullB));
  if (hashed && QualType_compatible(a, b) == expected && QualType_compatible(b, a) == expected)
    return;
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(a, &sb);
  StringBuffer_append(&sb, " and ");
  QualType_printQuoted(b, &sb);
  printf("  %s: expected %s\n", sb.data, expected ? "compatible, with equal hashes" : "not");
  StringBuffer_done(&sb);
  TEST_FAIL("QualType_compatible");
}

/// Check that the composite type of \p a and \p b (the one preferred) is \p expected, the same
/// QualType.
///
/// \param f The fixture.
/// \param a A type.
/// \param b The type preferred.
/// \param expected The composite type.
static void expectComposite(SemaFixture *f, QualType a, QualType b, QualType expected) {
  expectCompatible(a, b, true);
  QualType c = TypeTable_composite(&f->tt, a, b);
  if (!QualType_equals(c, expected)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_print(c, &sb);
    printf("  composite '%s'\n", sb.data);
    StringBuffer_done(&sb);
    TEST_FAIL("TypeTable_composite");
  }
}

/// Two atomic types are compatible when the types they wrap are; an atomic type and one that is
/// not never are.
static void testCompatible(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  QualType uintT = builtin(&f, TY_UINT);
  QualType voidT = builtin(&f, TY_VOID);
  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  QualType a = atomic(&f, intT);
  expectCompatible(a, a, true);
  expectCompatible(a, intT, false);
  expectCompatible(a, atomic(&f, t), true);
  expectCompatible(a, atomic(&f, uintT), false);
  expectCompatible(a, constOf(a), false);
  expectCompatible(ptr(&f, a), ptr(&f, atomic(&f, t)), true);
  expectCompatible(ptr(&f, a), ptr(&f, intT), false);
  expectCompatible(ptr(&f, a), ptr(&f, constOf(a)), false);
  expectCompatible(atomic(&f, ptr(&f, intT)), ptr(&f, intT), false);
  expectCompatible(atomic(&f, ptr(&f, intT)), atomic(&f, ptr(&f, constOf(intT))), false);
  expectCompatible(arrayOf(&f, a, 3), arrayOf(&f, intT, 3), false);
  expectCompatible(arrayOf(&f, a, 3), arrayUnknown(&f, atomic(&f, t)), true);
  QualType s = newStruct(&f, "S");
  expectCompatible(atomic(&f, s), atomic(&f, s), true);
  expectCompatible(atomic(&f, s), s, false);
  expectCompatible(atomic(&f, s), atomic(&f, newStruct(&f, "S")), false);

  // A parameter's own qualifiers are not part of the function's type; `_Atomic` is.
  expectCompatible(proto1(&f, voidT, a), proto1(&f, voidT, intT), false);
  expectCompatible(proto1(&f, voidT, a), proto1(&f, voidT, constOf(a)), true);
  TEST_ASSERT(
      QualType_isSame(proto1(&f, voidT, a), proto1(&f, voidT, constOf(a))), "the same type");
  expectCompatible(protoVoid(&f, a), protoVoid(&f, intT), false);
  expectCompatible(
      atomic(&f, ptr(&f, noProto(&f, intT))), atomic(&f, ptr(&f, proto1(&f, intT, intT))), true);

  // The hashes tell the types apart, not only the compatible ones alike.
  uint64_t full, reduced, fullInt, reducedInt;
  QualType_compatibilityHashes(a, &full, &reduced);
  QualType_compatibilityHashes(intT, &fullInt, &reducedInt);
  TEST_ASSERT(full != fullInt && reduced != reducedInt, "_Atomic(int) and int");
  QualType_compatibilityHashes(atomic(&f, uintT), &fullInt, &reducedInt);
  TEST_ASSERT(full != fullInt && reduced != reducedInt, "_Atomic(int) and _Atomic(unsigned)");
  SemaFixture_done(&f);
}

/// A prototype is compatible with a function without one only if the default argument promotions
/// leave the types its atomic parameters wrap unchanged.
static void testPromotedParams(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType voidT = builtin(&f, TY_VOID);
  QualType none = noProto(&f, voidT);
  for (TypeKind k = TY_BOOL; k <= TY_LDOUBLE; ++k) {
    bool promoted = k < TY_INT || k == TY_FLOAT;
    expectCompatible(none, proto1(&f, voidT, atomic(&f, builtin(&f, k))), !promoted);
  }
  QualType charAligned = SemaFixture_typedef(&f, "C4", builtin(&f, TY_CHAR), 4);
  expectCompatible(none, proto1(&f, voidT, atomic(&f, charAligned)), false);
  expectCompatible(none, proto1(&f, voidT, atomic(&f, ptr(&f, voidT))), true);
  expectCompatible(none, proto1(&f, voidT, atomic(&f, newStruct(&f, "S"))), true);
  expectCompatible(none, proto1(&f, voidT, atomic(&f, TypeTable_newEnum(&f.tt, NULL))), false);
  expectCompatible(
      none,
      proto1(&f, voidT, atomic(&f, TypeTable_newFixedEnum(&f.tt, NULL, builtin(&f, TY_SHORT)))),
      false);
  expectCompatible(
      none,
      proto1(&f, voidT, atomic(&f, TypeTable_newFixedEnum(&f.tt, NULL, builtin(&f, TY_LONG)))),
      true);
  SemaFixture_done(&f);
}

/// The composite of two atomic types is the atomic type of the composite.
static void testComposite(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  QualType uintT = builtin(&f, TY_UINT);
  QualType pu = ptr(&f, arrayUnknown(&f, intT));
  QualType p3 = ptr(&f, arrayOf(&f, intT, 3));
  QualType au = atomic(&f, pu);
  QualType a3 = atomic(&f, p3);
  expectComposite(&f, au, a3, a3);
  expectComposite(&f, a3, au, a3);
  expectComposite(&f, constOf(au), constOf(a3), constOf(a3));
  expectComposite(&f, ptr(&f, a3), ptr(&f, au), ptr(&f, a3));
  expectComposite(&f, arrayOf(&f, au, 2), arrayUnknown(&f, a3), arrayOf(&f, a3, 2));
  expectComposite(&f, proto1(&f, a3, au), proto1(&f, au, a3), proto1(&f, a3, a3));

  // Neither side is the composite: a new atomic type, with the qualifiers of the two.
  QualType u3[2] = {pu, p3}, threeU[2] = {p3, pu}, both[2] = {p3, p3};
  QualType fu3 = ptr(&f, TypeTable_function(&f.tt, intT, u3, 2, false, true));
  QualType f3u = ptr(&f, TypeTable_function(&f.tt, intT, threeU, 2, false, true));
  QualType f33 = ptr(&f, TypeTable_function(&f.tt, intT, both, 2, false, true));
  expectComposite(&f, atomic(&f, fu3), atomic(&f, f3u), atomic(&f, f33));
  expectComposite(&f, constOf(atomic(&f, fu3)), constOf(atomic(&f, f3u)), constOf(atomic(&f, f33)));

  // Of an enumeration and its compatible type, that type; of two names, the one preferred.
  QualType e = TypeTable_newFixedEnum(&f.tt, NULL, uintT);
  expectComposite(&f, atomic(&f, e), atomic(&f, uintT), atomic(&f, uintT));
  expectComposite(&f, atomic(&f, uintT), atomic(&f, e), atomic(&f, uintT));
  expectCompatible(atomic(&f, e), uintT, false);
  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  expectComposite(&f, atomic(&f, intT), atomic(&f, t), atomic(&f, t));
  expectComposite(&f, atomic(&f, t), atomic(&f, intT), atomic(&f, intT));
  // The side whose part already is the composite part is the composite, with its name.
  QualType named = SemaFixture_typedef(&f, "A3", a3, 0);
  expectComposite(&f, named, au, named);
  expectComposite(&f, au, named, named);
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Variably modified types

/// An atomic type is variably modified when the type it wraps is, and so are the types derived
/// from it; it has a constant size all the same.
static void testVariablyModified(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  int e = 0;
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType a = atomic(&f, ptr(&f, vla));
  const QualType modified[] = {
      a,
      constOf(a),
      QualType_canonical(atomic(&f, SemaFixture_typedef(&f, "P", ptr(&f, vla), 0))),
      SemaFixture_typedef(&f, "A", a, 16),
      ptr(&f, a),
      arrayOf(&f, a, 3),
      atomic(&f, ptr(&f, a)),
  };
  for (size_t i = 0; i < sizeof(modified) / sizeof(modified[0]); ++i) {
    TEST_ASSERT(QualType_isVariablyModified(modified[i]), "variably modified");
    TEST_ASSERT(QualType_hasConstantSize(modified[i]), "of constant size");
  }
  expectLayout(a, 8, 8, "x86_64-linux-gnu");
  TEST_ASSERT(!QualType_isVariablyModified(atomic(&f, intT)), "not _Atomic(int)");
  QualType p3 = atomic(&f, ptr(&f, arrayOf(&f, intT, 3)));
  TEST_ASSERT(!QualType_isVariablyModified(p3), "not of a pointer to a constant array");
  SemaFixture_done(&f);
}

/// The folding of variable bounds keeps the atomic types above them, with their qualifiers.
static void testFolded(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "3");
  QualType intT = builtin(&f, TY_INT);
  SMRange range = {SemaFixture_at(&f, 1, 1), SemaFixture_at(&f, 1, 2)};
  Expr *three = Expr_create(&f.alloc, EXPR_INT_LITERAL, intT, range, range.start);
  three->u.intLiteral.value = Int128_fromU64(3);
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, three);
  QualType a = atomic(&f, ptr(&f, vla));
  QualType atomicInt = atomic(&f, intT);
  QualType atomicVla = TypeTable_array(&f.tt, atomicInt, ARRAY_BOUND_VARIABLE, 0, three);
  const struct {
    /// The type.
    QualType type;
    /// The spelling of the type with constant bounds.
    const char *folded;
  } rows[] = {
      {a, "_Atomic(int (*)[3])"},
      {constOf(a), "const _Atomic(int (*)[3])"},
      {QualType_withQuals(ptr(&f, a), QUAL_VOLATILE), "_Atomic(int (*)[3]) *volatile"},
      {arrayOf(&f, constOf(a), 2), "const _Atomic(int (*)[3])[2]"},
      {TypeTable_array(&f.tt, a, ARRAY_BOUND_VARIABLE, 0, three), "_Atomic(int (*)[3])[3]"},
      {constOf(atomic(&f, ptr(&f, a))), "const _Atomic(_Atomic(int (*)[3]) *)"},
      {atomicVla, "_Atomic(int)[3]"},
      {atomic(&f, ptr(&f, atomicVla)), "_Atomic(_Atomic(int) (*)[3])"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    QualType fixed;
    ConstValue bound;
    VMFold fold = Sema_foldVariablyModified(&f.sema, rows[i].type, &fixed, &bound);
    ROW_ASSERT(rows[i].folded, fold == VM_FOLD_FOLDED, "every bound folds");
    ROW_ASSERT(rows[i].folded, SemaFixture_spelled(fixed, rows[i].folded), "its spelling");
    ROW_ASSERT(rows[i].folded, !QualType_isVariablyModified(fixed), "no bound left");
  }
  QualType fixed;
  ConstValue bound;
  TEST_ASSERT(
      Sema_foldVariablyModified(&f.sema, atomicInt, &fixed, &bound) == VM_FOLD_NONE,
      "nothing to fold");
  SemaFixture_expectNoDiags(&f);
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Printing

/// \param decl A declaration of a tag.
/// \return true: every tag can be named.
static bool everyTagNamed(const struct Decl *decl) {
  (void)decl;
  return true;
}

/// Check QualType_printTypeName().
///
/// \param t The type.
/// \param expected The type name.
/// \param named Whether it is a type name of C.
static void expectTypeName(QualType t, const char *expected, bool named) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  bool result = QualType_printTypeName(t, everyTagNamed, &sb);
  if (strcmp(sb.data, expected) != 0)
    printf("  printed %s, expected %s\n", sb.data, expected);
  TEST_ASSERT(strcmp(sb.data, expected) == 0, "the type name");
  TEST_ASSERT(result == named, "whether it is C");
  StringBuffer_done(&sb);
}

/// The spellings of Clang 18: the qualifiers outside, the wrapped type inside as written, which
/// is not looked through after "aka".
static void testPrint(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  TypeTable *tt = &f.tt;
  QualType intT = builtin(&f, TY_INT);
  QualType voidT = builtin(&f, TY_VOID);
  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  QualType a = atomic(&f, intT);
  QualType at = atomic(&f, t);
  QualType s = newStruct(&f, "S");
  QualType e = TypeTable_newEnum(tt, StringTable_getString(&f.strings, StringRef_fromCString("E")));
  QualType anon = newStruct(&f, NULL);
  TagType_setWhere(anon, "t.c:1:9");
  const unsigned cv = QUAL_CONST | QUAL_VOLATILE;

  expectQuoted(QualType_valueType(a), "'int'");
  expectQuoted(ptr(&f, a), "'_Atomic(int) *'");
  expectQuoted(ptr(&f, constOf(a)), "'const _Atomic(int) *'");
  expectQuoted(ptr(&f, QualType_withQuals(a, cv)), "'const volatile _Atomic(int) *'");
  expectQuoted(ptr(&f, at), "'_Atomic(T) *'");
  expectQuoted(QualType_valueType(at), "'T' (aka 'int')");
  expectQuoted(ptr(&f, atomic(&f, s)), "'_Atomic(struct S) *'");
  expectQuoted(ptr(&f, atomic(&f, SemaFixture_typedef(&f, "ST", s, 0))), "'_Atomic(ST) *'");
  expectQuoted(ptr(&f, atomic(&f, e)), "'_Atomic(enum E) *'");
  expectQuoted(ptr(&f, atomic(&f, anon)), "'_Atomic(struct (unnamed struct at t.c:1:9)) *'");
  expectQuoted(
      arrayOf(&f, atomic(&f, anon), 2), "'_Atomic(struct (unnamed struct at t.c:1:9))[2]'");

  // Typedefs of atomic types.
  QualType ai = SemaFixture_typedef(&f, "AI", a, 0);
  QualType cai = SemaFixture_typedef(&f, "CAI", constOf(a), 0);
  expectQuoted(ai, "'AI' (aka '_Atomic(int)')");
  expectQuoted(ptr(&f, ai), "'AI *' (aka '_Atomic(int) *')");
  expectQuoted(ptr(&f, constOf(ai)), "'const AI *' (aka 'const _Atomic(int) *')");
  expectQuoted(
      ptr(&f, QualType_withQuals(ai, QUAL_VOLATILE)),
      "'volatile AI *' (aka 'volatile _Atomic(int) *')");
  expectQuoted(ptr(&f, SemaFixture_typedef(&f, "AT", at, 0)), "'AT *' (aka '_Atomic(T) *')");
  expectQuoted(ptr(&f, cai), "'CAI *' (aka 'const _Atomic(int) *')");
  expectQuoted(ptr(&f, constOf(cai)), "'const CAI *' (aka 'const _Atomic(int) *')");
  expectQuoted(ptr(&f, arrayOf(&f, ai, 3)), "'AI (*)[3]' (aka '_Atomic(int) (*)[3]')");

  // Pointers.
  QualType api = atomic(&f, ptr(&f, intT));
  expectQuoted(ptr(&f, api), "'_Atomic(int *) *'");
  expectQuoted(ptr(&f, constOf(api)), "'const _Atomic(int *) *'");
  expectQuoted(ptr(&f, atomic(&f, ptr(&f, a))), "'_Atomic(_Atomic(int) *) *'");
  expectQuoted(ptr(&f, constOf(atomic(&f, ptr(&f, ai)))), "'const _Atomic(AI *) *'");
  expectQuoted(
      ptr(&f, atomic(&f, SemaFixture_typedef(&f, "IP", ptr(&f, intT), 0))), "'_Atomic(IP) *'");
  expectQuoted(atomic(&f, ptr(&f, t)), "'_Atomic(T *)'");
  expectQuoted(atomic(&f, ptr(&f, constOf(intT))), "'_Atomic(const int *)'");
  expectQuoted(atomic(&f, QualType_unqualified(constOf(ptr(&f, voidT)))), "'_Atomic(void *)'");

  // Functions and arrays, inside and outside.
  expectQuoted(ptr(&f, atomic(&f, ptr(&f, protoVoid(&f, intT)))), "'_Atomic(int (*)(void)) *'");
  expectQuoted(ptr(&f, atomic(&f, ptr(&f, proto1(&f, intT, t)))), "'_Atomic(int (*)(T)) *'");
  expectQuoted(ptr(&f, atomic(&f, ptr(&f, arrayOf(&f, intT, 3)))), "'_Atomic(int (*)[3]) *'");
  expectQuoted(arrayOf(&f, a, 3), "'_Atomic(int)[3]'");
  expectQuoted(ptr(&f, arrayOf(&f, a, 3)), "'_Atomic(int) (*)[3]'");
  expectQuoted(ptr(&f, arrayOf(&f, constOf(a), 3)), "'const _Atomic(int) (*)[3]'");
  QualType params[2] = {a, at};
  expectQuoted(
      ptr(&f, TypeTable_function(tt, a, params, 2, false, true)),
      "'_Atomic(int) (*)(_Atomic(int), _Atomic(T))'");
  params[1] = atomic(&f, s);
  expectQuoted(
      ptr(&f, TypeTable_function(tt, a, params, 2, false, true)),
      "'_Atomic(int) (*)(_Atomic(int), _Atomic(struct S))'");
  expectQuoted(ptr(&f, protoVoid(&f, at)), "'_Atomic(T) (*)(void)'");
  expectQuoted(ptr(&f, proto1(&f, voidT, constOf(a))), "'void (*)(const _Atomic(int))'");
  expectQuoted(ptr(&f, proto1(&f, voidT, api)), "'void (*)(_Atomic(int *))'");
  // What is outside the atomic type is still looked through, before it and after it.
  expectQuoted(ptr(&f, proto1(&f, at, t)), "'_Atomic(T) (*)(T)' (aka '_Atomic(T) (*)(int)')");
  params[0] = at;
  params[1] = t;
  expectQuoted(
      TypeTable_function(tt, voidT, params, 2, false, true),
      "'void (_Atomic(T), T)' (aka 'void (_Atomic(T), int)')");

  // `__typeof__`.
  QualType typeofX = TypeTable_typeofExpr(tt, a, "(x)");
  expectQuoted(ptr(&f, typeofX), "'typeof (x) *' (aka '_Atomic(int) *')");
  expectQuoted(ptr(&f, constOf(typeofX)), "'const typeof (x) *' (aka 'const _Atomic(int) *')");
  expectQuoted(ptr(&f, TypeTable_typeof(tt, a)), "'typeof(_Atomic(int)) *' (aka '_Atomic(int) *')");
  expectQuoted(
      ptr(&f, atomic(&f, TypeTable_typeofExpr(tt, intT, "(1)"))), "'_Atomic(typeof (1)) *'");

  // Other built-in types.
  expectQuoted(
      ptr(&f, atomic(&f, TypeTable_complex(tt, TY_DOUBLE))), "'_Atomic(_Complex double) *'");
  expectQuoted(ptr(&f, atomic(&f, builtin(&f, TY_BOOL))), "'_Atomic(_Bool) *'");
  expectQuoted(ptr(&f, atomic(&f, builtin(&f, TY_ULONG))), "'_Atomic(unsigned long) *'");
  expectQuoted(ptr(&f, atomic(&f, builtin(&f, TY_INT128))), "'_Atomic(__int128) *'");

  // Type names of C: a tag is found inside, and `__typeof__` looked through.
  expectTypeName(constOf(at), "const _Atomic(T)", true);
  expectTypeName(ptr(&f, atomic(&f, anon)), "_Atomic(struct (unnamed)) *", false);
  expectTypeName(atomic(&f, TypeTable_typeofExpr(tt, t, "(1)")), "_Atomic(T)", true);
  SemaFixture_done(&f);
}

/// A type of very many atomic pointers is made, measured and printed without recursion.
static void testDeep(void) {
  enum { DEPTH = 100000 };
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType t = builtin(&f, TY_INT);
  bool ok = true;
  for (size_t i = 0; i < DEPTH; ++i) {
    t = atomic(&f, ptr(&f, t));
    ok = ok && QualType_sizeOf(t) == 8 && !QualType_isVariablyModified(t);
  }
  TEST_ASSERT(ok, "each is a pointer's size");
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  // `_Atomic(_Atomic(... int *) *)`.
  TEST_ASSERT(sb.length == 3 + DEPTH * strlen("_Atomic( *)"), "its length");
  TEST_ASSERT(strncmp(sb.data, "_Atomic(_Atomic(", 16) == 0, "its start");
  TEST_ASSERT(strncmp(sb.data + DEPTH * 8, "int *) *) *)", 12) == 0, "its middle");
  TEST_ASSERT(strcmp(sb.data + sb.length - 6, " *) *)") == 0, "its end");
  StringBuffer_done(&sb);
  SemaFixture_done(&f);
}

int test_type_atomic_main(void) {
  testUnique();
  testAlignedValue();
  testUnqualifiedAndValue();
  testNotArithmetic();
  testLayout();
  testCompletion();
  testTooLarge();
  testCompatible();
  testPromotedParams();
  testComposite();
  testVariablyModified();
  testFolded();
  testPrint();
  testDeep();
  TEST_PASS();
  return 0;
}
