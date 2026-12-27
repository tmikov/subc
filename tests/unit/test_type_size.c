/// \file test_type_size.c
/// Unit tests for the alignment and the size of arrays whose elements an `aligned` typedef aligns:
/// what an array leaves out of the alignment on the Linux targets, and the size rounded up. (The
/// layout fixtures of test_record_layout.c have the measured layouts.) And whether arrays without a
/// constant size are complete.

#include "SemaFixture.h"

#include "test_common.h"

/// The names of the four targets, the Linux ones first.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// \param f The fixture.
/// \param elem The element type as written.
/// \param size The number of elements.
/// \return the array type of a declaration `elem x[size]`.
static QualType declared(SemaFixture *f, QualType elem, uint64_t size) {
  return TypeTable_declaredArray(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The fixture.
/// \param elem The element type as written.
/// \param size The number of elements.
/// \return the array type of \p elem whose bound an initializer gives.
static QualType completed(SemaFixture *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param t A type.
/// \param size A size in bytes.
/// \param align An alignment in bytes.
/// \return whether \p t and its canonical form have that size and alignment.
static bool hasLayout(QualType t, uint64_t size, unsigned align) {
  QualType c = QualType_canonical(t);
  return QualType_sizeOf(t) == size && QualType_alignOf(t) == align && QualType_sizeOf(c) == size &&
      QualType_alignOf(c) == align;
}

/// An array that leaves out the alignment of its elements: its forms leave it out too, it is the
/// same type as one that does not, and its elements keep it.
///
/// \param f The fixture.
/// \param align The alignment expected of an array that leaves out the 2 of its elements.
static void testLeftOut(SemaFixture *f, unsigned align) {
  TypeTable *tt = &f->tt;
  QualType intT = TypeTable_builtin(tt, TY_INT);
  QualType a = SemaFixture_typedef(f, "A", intT, 2);
  QualType ca = SemaFixture_typedef(f, "CA", QualType_withQuals(a, QUAL_CONST), 0);
  QualType two = declared(f, ca, 2);
  TEST_ASSERT(hasLayout(two, 8, align), "CA[2]");
  TEST_ASSERT(hasLayout(declared(f, two, 3), 24, align), "CA[3][2]");
  TEST_ASSERT(hasLayout(declared(f, QualType_withQuals(a, QUAL_CONST), 2), 8, 2), "const A[2]");
  TEST_ASSERT(hasLayout(declared(f, a, 2), 8, 2), "A[2]");
  TEST_ASSERT(hasLayout(completed(f, ca, 2), 8, 2), "CA[] with an initializer");
  TEST_ASSERT(QualType_alignOf(ArrayType_element(two)) == 2, "the element");
  TEST_ASSERT(QualType_alignOf(ArrayType_elementAsWritten(two)) == 2, "the element as written");

  // A qualifier the typedef does not have: the elements lose the alignment too, not the name.
  QualType added = declared(f, QualType_withQuals(ca, QUAL_VOLATILE), 2);
  TEST_ASSERT(hasLayout(added, 8, align), "volatile CA[2]");
  TEST_ASSERT(QualType_alignOf(ArrayType_element(added)) == align, "the element of volatile CA[2]");
  TEST_ASSERT(SemaFixture_spelled(added, "volatile CA[2]"), "the spelling of volatile CA[2]");
  TEST_ASSERT(
      hasLayout(completed(f, ArrayType_elementAsWritten(added), 2), 8, align),
      "volatile CA[] with an initializer");

  // The forms of the array.
  QualType vtwo = QualType_withQuals(two, QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(vtwo, 8, align), "volatile (CA[2])");
  TEST_ASSERT(
      hasLayout(QualType_withQuals(SemaFixture_typedef(f, "T", two, 0), QUAL_VOLATILE), 8, align),
      "volatile T");
  int e = 0;
  QualType vla = TypeTable_declaredArray(tt, ca, ARRAY_BOUND_VARIABLE, 0, &e);
  TEST_ASSERT(QualType_alignOf(vla) == align, "CA[n]");
  TEST_ASSERT(QualType_alignOf(QualType_canonical(vla)) == align, "the canonical CA[n]");
  TEST_ASSERT(QualType_alignOf(QualType_withQuals(vla, QUAL_VOLATILE)) == align, "volatile CA[n]");
  QualType unknown = TypeTable_declaredArray(tt, ca, ARRAY_BOUND_UNKNOWN, 0, NULL);
  TEST_ASSERT(QualType_alignOf(unknown) == align, "CA[]");

  // The same type, and compatible, whether it leaves the alignment out or not.
  TEST_ASSERT(QualType_equals(two, declared(f, ca, 2)), "unique");
  TEST_ASSERT(QualType_isSame(two, completed(f, ca, 2)), "CA[2] is CA[2]");
  TEST_ASSERT(QualType_isSame(declared(f, two, 3), completed(f, completed(f, ca, 2), 3)), "nested");
  TEST_ASSERT(!QualType_isSame(two, completed(f, ca, 3)), "CA[2] is not CA[3]");
  TEST_ASSERT(!QualType_isSame(two, completed(f, a, 2)), "CA[2] is not A[2]");
  TEST_ASSERT(
      QualType_isSame(completed(f, a, 2), completed(f, intT, 2)),
      "A[2] and int[2], alignment aside");
  TEST_ASSERT(!QualType_isSame(two, unknown), "CA[2] is not CA[]");
  TEST_ASSERT(!QualType_isSame(vla, completed(f, ca, 2)), "CA[n] is not CA[2]");
  TEST_ASSERT(QualType_compatible(two, completed(f, ca, 2)), "compatible");

  // Composite types: the side with the bound, with its alignment.
  TEST_ASSERT(hasLayout(TypeTable_composite(tt, two, unknown), 8, align), "CA[2] and CA[]");
  TEST_ASSERT(hasLayout(TypeTable_composite(tt, unknown, two), 8, align), "CA[] and CA[2]");
  TEST_ASSERT(
      hasLayout(TypeTable_composite(tt, unknown, completed(f, ca, 2)), 8, 2),
      "CA[] and one with an initializer");

  // Nothing is left out where the typedef gives the alignment the type has anyway.
  QualType same = SemaFixture_typedef(f, "Same", QualType_withQuals(intT, QUAL_CONST), 4);
  TEST_ASSERT(QualType_equals(declared(f, same, 2), completed(f, same, 2)), "one type");
}

/// A qualifier added to an array type under a qualified name takes the alignment of the typedef,
/// not the name.
///
/// \param f The fixture.
/// \param align The alignment expected of the type that loses the 8 of its typedef.
static void testDeclaredQualified(SemaFixture *f, unsigned align) {
  TypeTable *tt = &f->tt;
  QualType cint = QualType_withQuals(TypeTable_builtin(tt, TY_INT), QUAL_CONST);
  QualType t = SemaFixture_typedef(f, "T8", completed(f, cint, 2), 8);
  QualType u = SemaFixture_typedef(f, "U8", t, 0);
  QualType vt = TypeTable_declaredQualified(tt, t, QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(vt, 8, align), "volatile T8");
  TEST_ASSERT(SemaFixture_spelled(vt, "volatile T8"), "the spelling of volatile T8");
  TEST_ASSERT(
      QualType_elementQuals(vt) == (QUAL_CONST | QUAL_VOLATILE), "the qualifiers of volatile T8");
  QualType vu = TypeTable_declaredQualified(tt, u, QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(vu, 8, align), "volatile U8");
  TEST_ASSERT(SemaFixture_spelled(vu, "volatile U8"), "the spelling of volatile U8");
  QualType vv = TypeTable_declaredQualified(tt, TypeTable_typeof(tt, t), QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(vv, 8, align), "volatile typeof(T8)");
  QualType ve =
      TypeTable_declaredQualified(tt, TypeTable_typeofExpr(tt, t, "(x)", NULL), QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(ve, 8, align), "volatile typeof (x)");
  TEST_ASSERT(SemaFixture_spelled(ve, "volatile typeof (x)"), "the spelling of typeof (x)");
  TEST_ASSERT(hasLayout(TypeTable_declaredQualified(tt, t, QUAL_CONST), 8, 8), "const T8");
  TEST_ASSERT(hasLayout(TypeTable_declaredQualified(tt, t, 0), 8, 8), "T8");
  QualType plain = SemaFixture_typedef(f, "P8", completed(f, TypeTable_builtin(tt, TY_INT), 2), 8);
  TEST_ASSERT(hasLayout(TypeTable_declaredQualified(tt, plain, QUAL_CONST), 8, 8), "const P8");
  QualType scalar = SemaFixture_typedef(f, "S8", cint, 8);
  TEST_ASSERT(hasLayout(TypeTable_declaredQualified(tt, scalar, QUAL_VOLATILE), 4, 8), "scalar");
}

/// Arrays of atomic elements keep the alignment an `aligned` typedef gave them, qualified or not.
///
/// \param f The fixture.
static void testAtomicElements(SemaFixture *f) {
  TypeTable *tt = &f->tt;
  QualType atomicInt = TypeTable_atomic(tt, TypeTable_builtin(tt, TY_INT));
  QualType q = SemaFixture_typedef(f, "Q", QualType_withQuals(atomicInt, QUAL_CONST), 2);
  TEST_ASSERT(hasLayout(declared(f, q, 2), 8, 2), "Q[2]");
  TEST_ASSERT(hasLayout(declared(f, QualType_withQuals(q, QUAL_VOLATILE), 2), 8, 2), "volatile Q");
  QualType t =
      SemaFixture_typedef(f, "QT", completed(f, QualType_withQuals(atomicInt, QUAL_CONST), 2), 2);
  TEST_ASSERT(hasLayout(declared(f, t, 2), 16, 2), "QT[2]");
  TEST_ASSERT(hasLayout(TypeTable_declaredQualified(tt, t, QUAL_VOLATILE), 8, 2), "volatile QT");
}

/// An array whose elements GCC refuses, their size being no multiple of the alignment they had when
/// they were first qualified, leaves nothing out.
///
/// \param f The fixture.
/// \param align The alignment expected of an array that leaves out that of its elements.
static void testUnalignableElements(SemaFixture *f, unsigned align) {
  TypeTable *tt = &f->tt;
  QualType three = completed(f, TypeTable_builtin(tt, TY_INT), 3);
  QualType a = SemaFixture_typedef(f, "A3", three, 8);
  QualType ca = SemaFixture_typedef(f, "CA3", TypeTable_declaredQualified(tt, a, QUAL_CONST), 0);
  TEST_ASSERT(hasLayout(declared(f, ca, 2), 24, 8), "CA3[2]");
  TEST_ASSERT(hasLayout(declared(f, ca, 1), 16, 8), "CA3[1]");
  QualType lowered = SemaFixture_typedef(f, "Lowered", ca, 2);
  TEST_ASSERT(hasLayout(declared(f, lowered, 1), 12, 2), "Lowered[1]");

  // The alignment that comes with the qualifier, or after it, is left out.
  QualType with = SemaFixture_typedef(f, "With", QualType_withQuals(three, QUAL_CONST), 8);
  unsigned size = align == 4 ? 12 : 16;
  TEST_ASSERT(hasLayout(declared(f, with, 1), size, align), "With[1]");
  QualType after = SemaFixture_typedef(
      f, "After", SemaFixture_typedef(f, "C3", QualType_withQuals(three, QUAL_CONST), 0), 8);
  TEST_ASSERT(hasLayout(declared(f, after, 1), size, align), "After[1]");
  // So is that of a type to which another qualifier is added.
  QualType added = TypeTable_declaredQualified(tt, ca, QUAL_VOLATILE);
  TEST_ASSERT(hasLayout(declared(f, added, 1), size, align), "volatile CA3[1]");
  // GCC accepts the elements if a typedef names what they are made of.
  QualType i = SemaFixture_typedef(f, "I", TypeTable_builtin(tt, TY_INT), 0);
  QualType b = SemaFixture_typedef(f, "B3", completed(f, i, 3), 8);
  QualType cb = SemaFixture_typedef(f, "CB3", TypeTable_declaredQualified(tt, b, QUAL_CONST), 0);
  TEST_ASSERT(hasLayout(declared(f, cb, 1), size, align), "CB3[1]");
  // It refuses those whose own elements it refuses.
  QualType nested =
      SemaFixture_typedef(f, "Nested", declared(f, QualType_withQuals(b, QUAL_CONST), 1), 4);
  TEST_ASSERT(hasLayout(declared(f, nested, 1), 16, 4), "Nested[1]");
  QualType deep = SemaFixture_typedef(f, "Deep", declared(f, declared(f, ca, 1), 1), 4);
  TEST_ASSERT(hasLayout(declared(f, deep, 1), 16, 4), "Deep[1]");
  TEST_ASSERT(
      hasLayout(declared(f, QualType_withQuals(deep, QUAL_VOLATILE), 1), 16, 4),
      "volatile Deep[1]");
  // It accepts a qualified type that only `__typeof__` names.
  QualType typeofConst = TypeTable_typeof(tt, QualType_withQuals(a, QUAL_CONST));
  TEST_ASSERT(hasLayout(declared(f, typeofConst, 1), size, align), "typeof(const A3)[1]");
  QualType named = SemaFixture_typedef(f, "Named", typeofConst, 0);
  TEST_ASSERT(hasLayout(declared(f, named, 1), 16, 8), "Named[1]");
  // Elements written with `__typeof__` are not written with a typedef.
  QualType ti = TypeTable_typeof(tt, TypeTable_builtin(tt, TY_INT));
  QualType c = SemaFixture_typedef(f, "D3", completed(f, ti, 3), 8);
  QualType cc = SemaFixture_typedef(f, "CD3", TypeTable_declaredQualified(tt, c, QUAL_CONST), 0);
  TEST_ASSERT(hasLayout(declared(f, cc, 1), 16, 8), "CD3[1]");
  // A size that is a multiple.
  QualType four = completed(f, TypeTable_builtin(tt, TY_INT), 4);
  QualType a4 = SemaFixture_typedef(f, "A4", four, 8);
  QualType ca4 = SemaFixture_typedef(f, "CA4", TypeTable_declaredQualified(tt, a4, QUAL_CONST), 0);
  TEST_ASSERT(hasLayout(declared(f, ca4, 1), 16, align), "CA4[1]");
}

/// The size of an array rounded up to its alignment, up to the limit of the size of a type.
///
/// \param f The fixture.
static void testRoundedSize(SemaFixture *f) {
  QualType charT = TypeTable_builtin(&f->tt, TY_CHAR);
  QualType t = SemaFixture_typedef(f, "T15", completed(f, charT, 15), 16);
  TEST_ASSERT(hasLayout(t, 15, 16), "char[15] aligned(16)");
  TEST_ASSERT(hasLayout(declared(f, t, 0), 0, 16), "T15[0]");
  TEST_ASSERT(hasLayout(declared(f, t, 2), 32, 16), "T15[2]");
  TEST_ASSERT(hasLayout(declared(f, declared(f, t, 1), 3), 48, 16), "T15[3][1]");

  // Too large where the size rounded up is.
  QualType one = SemaFixture_typedef(f, "One", completed(f, charT, 1), 16);
  QualType largest = declared(f, one, TYPE_SIZE_LIMIT - 16);
  TEST_ASSERT(!QualType_isTooLarge(largest), "2^61 - 16");
  TEST_ASSERT(QualType_sizeOf(largest) == TYPE_SIZE_LIMIT - 16, "the size of 2^61 - 16");
  TEST_ASSERT(QualType_isTooLarge(declared(f, one, TYPE_SIZE_LIMIT - 15)), "2^61 - 15");
  TEST_ASSERT(QualType_isTooLarge(declared(f, one, TYPE_SIZE_LIMIT - 1)), "2^61 - 1");
  TEST_ASSERT(QualType_isTooLarge(declared(f, declared(f, one, TYPE_SIZE_LIMIT - 1), 0)), "of it");
}

/// Arrays without a constant size in one another, whether each is complete and too large asked as
/// it is made: so many that a walk of the elements for each question does not end.
static void testNestedWithoutSize(void) {
  SemaFixture f;
  SemaFixture_init(&f, kTargetNames[0], "");
  QualType intT = TypeTable_builtin(&f.tt, TY_INT);
  int e = 0;
  QualType big = TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, UINT64_MAX, NULL);
  const struct {
    QualType first;
    bool tooLarge;
  } kRows[] = {
      {TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e), false},
      {TypeTable_array(&f.tt, intT, ARRAY_BOUND_ERROR, 0, &e), false},
      {TypeTable_array(&f.tt, big, ARRAY_BOUND_VARIABLE, 0, &e), true},
  };
  for (size_t k = 0; k < sizeof(kRows) / sizeof(kRows[0]); ++k) {
    QualType t = kRows[k].first;
    bool complete = true, sameSize = true;
    for (unsigned i = 0; i < 200000; ++i) {
      t = TypeTable_array(&f.tt, t, ARRAY_BOUND_CONSTANT, 2, NULL);
      complete = complete && QualType_isComplete(t) && !QualType_hasConstantSize(t);
      sameSize = sameSize && QualType_isTooLarge(t) == kRows[k].tooLarge;
    }
    TEST_ASSERT(complete, "complete, of no constant size");
    TEST_ASSERT(sameSize, "too large if its elements are");
  }

  // An array of what is not complete yet is asked again.
  QualType later = TypeTable_newRecord(&f.tt, false, NULL);
  QualType open = TypeTable_array(&f.tt, later, ARRAY_BOUND_VARIABLE, 0, &e);
  open = TypeTable_array(&f.tt, open, ARRAY_BOUND_CONSTANT, 2, NULL);
  TEST_ASSERT(!QualType_isComplete(open), "not complete");
  TypeTable_completeInvalidRecord(&f.tt, later, NULL, 0);
  TEST_ASSERT(QualType_isComplete(open), "complete with its elements");
  SemaFixture_done(&f);
}

int test_type_size_main(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    bool isLinux = i < 2;
    testLeftOut(&f, isLinux ? 4 : 2);
    testDeclaredQualified(&f, isLinux ? 4 : 8);
    testAtomicElements(&f);
    testUnalignableElements(&f, isLinux ? 4 : 8);
    testRoundedSize(&f);
    SemaFixture_done(&f);
  }
  testNestedWithoutSize();
  return 0;
}
