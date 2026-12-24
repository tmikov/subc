/// \file test_type_atomic_layout.c
/// Unit tests for the layout of atomic types on the four targets: scalar types, structures and
/// `aligned` typedefs under them, what is made from them, their completion after they were made,
/// and their size limit.

#include "Type.h"

#include "SemaFixture.h"
#include "test_common.h"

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

/// Measured with GCC 13 on Linux and Clang 18 on macOS, but for the complex `__int128` and
/// `unsigned __int128` on macOS: Clang rejects those types, and their columns there follow its
/// rule for a type of 32 bytes, which keeps its size and alignment.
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

/// The alignment of a typedef of a qualified type, which `_Atomic` as a qualifier looks through:
/// GCC keeps it, Clang does not; that of a typedef of a type without qualifiers is kept by both.
static void testQualifiedAlignedTypedef(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    bool gcc = i < 2;
    QualType intT = builtin(&f, TY_INT);
    QualType constInt = QualType_withQuals(intT, QUAL_CONST);
    QualType t = SemaFixture_typedef(&f, "T", intT, 16);
    QualType ct = SemaFixture_typedef(&f, "CT", constInt, 16);
    QualType low = SemaFixture_typedef(&f, "CL", constInt, 1);
    // The atomic type of a size of 4 has at least that alignment on Linux, exactly it on macOS.
    expectLayout(TypeTable_atomicQualified(&f.tt, t), 4, gcc ? 16 : 4, kTargetNames[i]);
    expectLayout(TypeTable_atomicQualified(&f.tt, ct), 4, gcc ? 16 : 4, kTargetNames[i]);
    expectLayout(TypeTable_atomicQualified(&f.tt, low), 4, 4, kTargetNames[i]);
    QualType big = arrayOf(&f, builtin(&f, TY_CHAR), 20);
    QualType s = structWith(&f, &big, 1, false, 0);
    QualType cs = SemaFixture_typedef(&f, "CS", QualType_withQuals(s, QUAL_CONST), 32);
    QualType us = SemaFixture_typedef(&f, "US", s, 32);
    expectLayout(TypeTable_atomicQualified(&f.tt, cs), 20, gcc ? 32 : 1, kTargetNames[i]);
    expectLayout(TypeTable_atomicQualified(&f.tt, us), 20, 32, kTargetNames[i]);
    SemaFixture_done(&f);
  }
}

/// The type of an anonymous `_Atomic struct`: the structure, on Linux with the alignment of its
/// atomic type.
static void testAnonymous(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    QualType chars[2] = {arrayOf(&f, builtin(&f, TY_CHAR), 3), builtin(&f, TY_CHAR)};
    QualType four = structWith(&f, chars, 2, false, 0);
    QualType three = structWith(&f, chars, 1, false, 0);
    QualType a = TypeTable_anonymousAtomic(&f.tt, four);
    TEST_ASSERT(QualType_isSameIgnoringAlignment(a, four), "the structure");
    expectLayout(a, 4, i < 2 ? 4 : 1, kTargetNames[i]);
    a = TypeTable_anonymousAtomic(&f.tt, three);
    TEST_ASSERT(QualType_equals(a, three), "of a size that is not rounded: itself");
    expectLayout(a, 3, 1, kTargetNames[i]);
    SemaFixture_done(&f);
  }
}

/// An array of atomic elements that an `aligned` typedef aligns to more than, or not to a divisor
/// of, their size.
typedef struct ElementRow {
  /// The number of characters of the structure in the element; 0 for the element `int`.
  unsigned chars;
  /// The typedef's `aligned` attribute.
  unsigned aligned;
  /// The alignment of the atomic type alone, on Linux and on macOS.
  unsigned linuxOne, macOne;
  /// The alignment of its arrays, on Linux and on macOS.
  unsigned linuxArray, macArray;
} ElementRow;

/// Measured with GCC 13 on Linux and Clang 18 on macOS, but for the arrays on Linux of a size that
/// is a power of two: GCC aligns those of structures to 1, subc as Clang does.
static const ElementRow kElementRows[] = {
    {0, 16, 16, 4, 4, 4},
    {0, 8, 8, 4, 4, 4},
    {1, 2, 2, 1, 1, 1},
    {2, 16, 16, 2, 2, 2},
    {3, 2, 2, 4, 1, 4},
    {3, 8, 8, 4, 1, 4},
    {5, 4, 4, 8, 1, 8},
    {8, 16, 16, 8, 8, 8},
    {12, 8, 8, 16, 1, 16},
    {16, 32, 32, 16, 16, 16},
    // The size is a multiple of the alignment, which is kept.
    {0, 4, 4, 4, 4, 4},
    {8, 4, 8, 8, 8, 8},
    {12, 4, 4, 16, 4, 16},
    {16, 16, 16, 16, 16, 16},
    // Above 16 bytes the alignment is kept: no such array is made from source.
    {17, 32, 32, 32, 32, 32},
    {32, 64, 64, 64, 64, 64},
};

/// The alignment of arrays whose atomic elements are over-aligned by a typedef of the wrapped type,
/// however the array is made and named.
static void testOverAlignedElements(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    const char *name = kTargetNames[i];
    QualType charT = builtin(&f, TY_CHAR);
    for (size_t k = 0; k < sizeof(kElementRows) / sizeof(kElementRows[0]); ++k) {
      const ElementRow *r = &kElementRows[k];
      unsigned one = isMacos(i) ? r->macOne : r->linuxOne;
      unsigned align = isMacos(i) ? r->macArray : r->linuxArray;
      QualType t = builtin(&f, TY_INT), early = t;
      if (r->chars) {
        QualType chars = arrayOf(&f, charT, r->chars);
        t = structWith(&f, &chars, 1, false, 0);
        // The atomic type and its array made before the structure is complete.
        QualType s = newStruct(&f, "S");
        early = arrayOf(&f, atomic(&f, SemaFixture_typedef(&f, "E", s, r->aligned)), 2);
        RecordMember m = member(chars);
        RecordAttrs attrs = {0};
        TypeTable_completeRecord(&f.tt, s, &m, 1, &attrs);
      } else {
        early = arrayOf(&f, atomic(&f, SemaFixture_typedef(&f, "E", t, r->aligned)), 2);
      }
      QualType a = atomic(&f, SemaFixture_typedef(&f, "T", t, r->aligned));
      uint64_t size = QualType_sizeOf(a);
      QualType two = arrayOf(&f, a, 2);
      expectLayout(a, size, one, name);
      expectLayout(two, 2 * size, align, name);
      expectLayout(early, 2 * size, align, name);
      expectLayout(QualType_canonical(two), 2 * size, align, name);
      expectLayout(constOf(two), 2 * size, align, name);
      expectLayout(arrayOf(&f, constOf(a), 0), 0, align, name);
      expectLayout(arrayOf(&f, arrayOf(&f, two, 3), 5), 30 * size, align, name);
      QualType named = SemaFixture_typedef(&f, "A", a, 0);
      expectLayout(arrayOf(&f, named, 2), 2 * size, align, name);
      TEST_ASSERT(QualType_alignOf(arrayUnknown(&f, a)) == align, "of unknown bound");
      TEST_ASSERT(QualType_elementAlignOf(constOf(a)) == align, "of an element");
      // In a structure, the array is where its own alignment puts it.
      QualType members[2] = {charT, two};
      QualType s = structWith(&f, members, 2, false, 0);
      TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 8 * align, "the offset of the array");
      TEST_ASSERT(QualType_alignOf(s) == align, "the alignment of the structure");
      members[1] = a;
      s = structWith(&f, members, 2, false, 0);
      TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 8 * one, "the offset of a single one");
      // An alignment outside the array, or outside the atomic type, is another matter.
      QualType outside = SemaFixture_typedef(&f, "O", two, 64);
      expectLayout(arrayOf(&f, outside, 2), 4 * size, 64, name);
      outside = SemaFixture_typedef(&f, "O", a, 64);
      TEST_ASSERT(QualType_alignOf(arrayOf(&f, outside, 2)) == 64, "of the atomic type");
    }
    // The elements that are not atomic keep what the typedef gave them.
    QualType plain = SemaFixture_typedef(&f, "P", builtin(&f, TY_INT), 16);
    TEST_ASSERT(QualType_alignOf(arrayOf(&f, plain, 2)) == 16, "of a plain element");
    SemaFixture_done(&f);
  }
}

int test_type_atomic_layout_main(void) {
  testOverAlignedElements();
  testQualifiedAlignedTypedef();
  testAnonymous();
  testLayout();
  testCompletion();
  testTooLarge();
  TEST_PASS();
  return 0;
}
