/// \file test_type_compat.c
/// Unit tests for compatible types and composite types: arrays of each bound, pointers,
/// prototyped and unprototyped functions with the default argument promotions, qualifiers,
/// the distinct integer types, typedefs, aligned typedefs and records, on the four targets; the
/// sugar that is the same type as what it stands for: `__typeof__` and the qualifiers written on
/// parameters; enumerations with a fixed underlying type; `_Float16`; block pointers, with what
/// the assignment conversion makes of them; and the composites of functions, part by part;
/// and the types arguments are converted to for variably modified parameters.

#include "RecordLayout.h"

#include "SemaFixture.h"

#include "test_common.h"

#include <string.h>
#include <time.h>

/// The four targets.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// A type table over one target, with a string table for the names the tests give.
typedef struct CompatFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs and tags.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
} CompatFixture;

/// Start a fixture on the target named \p targetName.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
static void CompatFixture_init(CompatFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
}

/// Free a fixture.
///
/// \param f The fixture.
static void CompatFixture_done(CompatFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The fixture.
/// \param text A NUL-terminated name.
/// \return \p text interned in the fixture's string table.
static const UniqString *name(CompatFixture *f, const char *text) {
  return StringTable_getString(&f->strings, StringRef_fromCString(text));
}

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType builtin(CompatFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param f The fixture.
/// \return the type void.
static QualType voidT(CompatFixture *f) {
  return TypeTable_builtin(&f->tt, TY_VOID);
}

/// \param f The fixture.
/// \param elem The element type.
/// \param size The number of elements.
/// \return the array type `elem[size]`.
static QualType arrayOf(CompatFixture *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The fixture.
/// \param elem The element type.
/// \return the array type `elem[]`.
static QualType arrayUnknown(CompatFixture *f, QualType elem) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_UNKNOWN, 0, NULL);
}

/// \param f The fixture.
/// \param pointee The pointee.
/// \return the pointer type `pointee *`.
static QualType ptr(CompatFixture *f, QualType pointee) {
  return TypeTable_pointer(&f->tt, pointee);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param params The parameter types.
/// \param count The number of parameters.
/// \param variadic Whether the parameters end in `...`.
/// \return the prototyped function type.
static QualType
proto(CompatFixture *f, QualType ret, const QualType *params, size_t count, bool variadic) {
  return TypeTable_function(&f->tt, ret, params, count, variadic, true);
}

/// \param f The fixture.
/// \param ret The return type.
/// \return the unprototyped function type `ret ()`.
static QualType noProto(CompatFixture *f, QualType ret) {
  return TypeTable_function(&f->tt, ret, NULL, 0, false, false);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param param The type of the one parameter.
/// \return the function type `ret (param)`.
static QualType proto1(CompatFixture *f, QualType ret, QualType param) {
  return proto(f, ret, &param, 1, false);
}

/// Spell \p t for a failure message.
///
/// \param t The type.
/// \param sb Receives the spelling (initialized).
/// \return the spelling.
static const char *spell(QualType t, StringBuffer *sb) {
  QualType_print(t, sb);
  return sb->data;
}

/// Check that QualType_compatible() says \p expected for \p a and \p b, in both directions.
///
/// \param a A type.
/// \param b A type.
/// \param expected Whether they are compatible.
static void expectCompatible(QualType a, QualType b, bool expected) {
  if (QualType_compatible(a, b) != expected || QualType_compatible(b, a) != expected) {
    StringBuffer sa, sbb;
    StringBuffer_init(&sa);
    StringBuffer_init(&sbb);
    printf(
        "  '%s' and '%s': expected %s\n",
        spell(a, &sa),
        spell(b, &sbb),
        expected ? "compatible" : "incompatible");
    StringBuffer_done(&sa);
    StringBuffer_done(&sbb);
    TEST_FAIL("QualType_compatible");
  }
}

/// Check that the composite type of \p a and \p b (the one preferred) is \p expected, the
/// same QualType, and that \p a and \p b are compatible in both directions.
///
/// \param tt The table.
/// \param a A type: of an object, the earlier declaration's.
/// \param b The type preferred: of an object, the later declaration's.
/// \param expected The composite type.
static void expectComposite(TypeTable *tt, QualType a, QualType b, QualType expected) {
  expectCompatible(a, b, true);
  QualType c = TypeTable_composite(tt, a, b);
  if (!QualType_equals(c, expected)) {
    StringBuffer sc, se;
    StringBuffer_init(&sc);
    StringBuffer_init(&se);
    printf(
        "  composite '%s', expected '%s' (alignments %u and %u)\n",
        spell(c, &sc),
        spell(expected, &se),
        QualType_alignedAttr(c),
        QualType_alignedAttr(expected));
    StringBuffer_done(&sc);
    StringBuffer_done(&se);
    TEST_FAIL("TypeTable_composite");
  }
}

/// Arrays: an unknown bound is compatible with any bound, two known bounds must be equal, and
/// the composite has the known bound.
///
/// \param f The fixture.
static void testArrays(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType i3 = arrayOf(f, intT, 3);
  QualType iu = arrayUnknown(f, intT);
  expectComposite(&f->tt, iu, i3, i3);
  expectComposite(&f->tt, i3, iu, i3);
  expectCompatible(arrayOf(f, intT, 2), i3, false);
  expectComposite(&f->tt, ptr(f, iu), ptr(f, arrayOf(f, intT, 5)), ptr(f, arrayOf(f, intT, 5)));
  expectComposite(&f->tt, ptr(f, arrayOf(f, intT, 5)), ptr(f, iu), ptr(f, arrayOf(f, intT, 5)));
  expectComposite(&f->tt, iu, iu, iu);

  // The element types must be compatible, qualifiers included.
  expectCompatible(arrayUnknown(f, builtin(f, TY_UINT)), i3, false);
  expectCompatible(QualType_withQuals(iu, QUAL_CONST), i3, false);
  expectComposite(
      &f->tt,
      QualType_withQuals(iu, QUAL_CONST),
      QualType_withQuals(i3, QUAL_CONST),
      QualType_withQuals(i3, QUAL_CONST));
  // Of arrays: the composite of the elements.
  expectComposite(
      &f->tt, arrayOf(f, iu, 2), arrayUnknown(f, arrayOf(f, intT, 3)), arrayOf(f, i3, 2));

  // Once the qualifiers are dropped, those of the innermost elements too.
  QualType c23 = QualType_withQuals(arrayOf(f, i3, 2), QUAL_CONST);
  QualType vu3 = QualType_withQuals(arrayUnknown(f, i3), QUAL_VOLATILE);
  expectCompatible(c23, vu3, false);
  TEST_ASSERT(QualType_compatibleUnqualified(c23, vu3), "const int[2][3] and volatile int[][3]");
  TEST_ASSERT(QualType_compatibleUnqualified(vu3, c23), "the other order");
  TEST_ASSERT(!QualType_compatibleUnqualified(c23, arrayOf(f, i3, 3)), "another bound");
  TEST_ASSERT(
      !QualType_compatibleUnqualified(c23, arrayOf(f, arrayOf(f, intT, 4), 2)),
      "another bound of the elements");
  TEST_ASSERT(!QualType_compatibleUnqualified(c23, i3), "arrays of other dimensions");
  TEST_ASSERT(
      !QualType_compatibleUnqualified(
          QualType_withQuals(i3, QUAL_CONST), arrayOf(f, builtin(f, TY_UINT), 3)),
      "elements of other types");
  TEST_ASSERT(
      !QualType_compatibleUnqualified(ptr(f, QualType_withQuals(intT, QUAL_CONST)), ptr(f, intT)),
      "the qualifiers of what a pointer points to stay");
}

/// Variable length arrays: compatible with any array of a compatible element; the composite
/// prefers a constant bound, then a variable one or `[*]` (the one preferred of two, as Clang 18
/// keeps it).
///
/// \param f The fixture.
static void testVla(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  int e1 = 0, e2 = 0;
  QualType v1 = TypeTable_array(&f->tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1);
  QualType v2 = TypeTable_array(&f->tt, intT, ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType star = TypeTable_array(&f->tt, intT, ARRAY_BOUND_STAR, 0, NULL);
  QualType i3 = arrayOf(f, intT, 3);
  QualType iu = arrayUnknown(f, intT);
  expectComposite(&f->tt, v1, i3, i3);
  expectComposite(&f->tt, i3, v1, i3);
  expectCompatible(ptr(f, v1), ptr(f, star), true);
  expectComposite(&f->tt, ptr(f, v1), ptr(f, star), ptr(f, star));
  expectComposite(&f->tt, ptr(f, star), ptr(f, v1), ptr(f, v1));
  expectComposite(&f->tt, arrayOf(f, v1, 2), arrayOf(f, star, 2), arrayOf(f, star, 2));
  expectComposite(&f->tt, v1, v2, v2);
  expectComposite(&f->tt, v2, v1, v1);
  expectComposite(&f->tt, v1, iu, v1);
  expectComposite(&f->tt, iu, star, star);
  expectComposite(&f->tt, star, iu, star);
  expectComposite(&f->tt, star, i3, i3);
  expectCompatible(
      TypeTable_array(&f->tt, builtin(f, TY_LONG), ARRAY_BOUND_VARIABLE, 0, &e1), v1, false);

  // Two VLAs whose elements differ in alignment: the one preferred, whole.
  QualType t1 = TypeTable_typedef(&f->tt, name(f, "T1"), intT, 1);
  QualType vt = TypeTable_array(&f->tt, t1, ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType c = TypeTable_composite(&f->tt, v1, vt);
  TEST_ASSERT(ArrayType_bound(c) == ARRAY_BOUND_VARIABLE, "two VLAs: a VLA");
  TEST_ASSERT(QualType_equals(c, vt), "two VLAs: the one preferred");
  QualType c2 = TypeTable_composite(&f->tt, vt, v1);
  TEST_ASSERT(QualType_equals(c2, v1), "two VLAs: the one preferred, the other order");
  // When the composite element is neither side's, the preferred VLA of that element.
  QualType vpu = TypeTable_array(&f->tt, ptr(f, iu), ARRAY_BOUND_VARIABLE, 0, &e1);
  QualType vp3 = TypeTable_array(&f->tt, ptr(f, i3), ARRAY_BOUND_UNKNOWN, 0, NULL);
  QualType vpt = TypeTable_array(&f->tt, ptr(f, arrayUnknown(f, t1)), ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType c3 = TypeTable_composite(&f->tt, vp3, vpu);
  TEST_ASSERT(QualType_equals(c3, TypeTable_composite(&f->tt, vpu, vp3)), "either order");
  TEST_ASSERT(
      ArrayType_bound(c3) == ARRAY_BOUND_VARIABLE && ArrayType_sizeExpr(c3) == &e1,
      "the VLA's expression");
  TEST_ASSERT(
      QualType_equals(ArrayType_element(c3), ptr(f, i3)), "the composite element, int (*)[3]");
  QualType c4 = TypeTable_composite(&f->tt, vp3, vpt);
  TEST_ASSERT(ArrayType_sizeExpr(c4) == &e2, "the VLA's expression, aligned element");
  TEST_ASSERT(
      QualType_equals(ArrayType_element(c4), ptr(f, i3)), "an element built anew has no alignment");
}

/// Arrays of a constant bound over an array of variable length: the constant bound is one as any
/// other (C11 6.2.7p3, 6.7.6.2p6), where Clang takes the whole for an array of variable length.
///
/// \param f The fixture.
static void testConstantOverVla(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = builtin(f, TY_INT);
  int e1 = 0, e2 = 0;
  QualType vn = TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1);
  QualType i2 = arrayOf(f, intT, 2);
  QualType n2 = TypeTable_array(tt, i2, ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType nn = TypeTable_array(tt, vn, ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType composite = arrayOf(f, i2, 3);
  expectComposite(tt, arrayOf(f, vn, 3), n2, composite);
  expectComposite(tt, n2, arrayOf(f, vn, 3), composite);
  expectComposite(tt, arrayUnknown(f, i2), arrayOf(f, vn, 3), composite);
  expectComposite(tt, nn, arrayOf(f, vn, 3), arrayOf(f, vn, 3));
  expectComposite(tt, arrayOf(f, vn, 3), nn, arrayOf(f, vn, 3));
  expectComposite(tt, ptr(f, n2), ptr(f, arrayOf(f, vn, 3)), ptr(f, composite));
  // A bound that is not computed is as one of variable length.
  QualType open = TypeTable_array(tt, intT, ARRAY_BOUND_NOT_COMPUTED, 0, &e1);
  expectComposite(tt, open, arrayOf(f, intT, 3), arrayOf(f, intT, 3));
  expectComposite(tt, arrayOf(f, intT, 3), open, arrayOf(f, intT, 3));
  expectComposite(tt, open, vn, vn);
  expectComposite(tt, vn, open, open);
  expectComposite(tt, arrayUnknown(f, intT), open, open);
  expectCompatible(arrayOf(f, vn, 2), arrayOf(f, vn, 3), false);
  expectCompatible(ptr(f, arrayOf(f, vn, 2)), ptr(f, arrayOf(f, i2, 3)), false);
}

/// The number of times testPassedParam() asks for the type of one parameter.
#define PASSED_TIMES 40000

/// The type an argument is converted to: `[*]` for each bound that is not constant, and only for
/// those, under the qualifiers; made once.
///
/// \param f The fixture.
static void testPassedParam(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = builtin(f, TY_INT);
  int e = 0;
  QualType vn = TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType star = TypeTable_array(tt, intT, ARRAY_BOUND_STAR, 0, NULL);
  QualType i3 = arrayOf(f, intT, 3);
  QualType n3 = TypeTable_array(tt, i3, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType named = TypeTable_typedef(tt, name(f, "Row"), vn, 0);
  struct {
    QualType type, passed;
  } rows[] = {
      {intT, intT},
      {ptr(f, i3), ptr(f, i3)},
      {ptr(f, vn), ptr(f, star)},
      {ptr(f, star), ptr(f, star)},
      {ptr(f, TypeTable_array(tt, intT, ARRAY_BOUND_NOT_COMPUTED, 0, &e)), ptr(f, star)},
      {ptr(f, named), ptr(f, star)},
      {ptr(f, arrayOf(f, vn, 2)), ptr(f, arrayOf(f, star, 2))},
      {ptr(f, n3), ptr(f, TypeTable_array(tt, i3, ARRAY_BOUND_STAR, 0, NULL))},
      {ptr(f, ptr(f, vn)), ptr(f, ptr(f, star))},
      {ptr(f, QualType_withQuals(ptr(f, vn), QUAL_CONST)),
       ptr(f, QualType_withQuals(ptr(f, star), QUAL_CONST))},
      {TypeTable_atomic(tt, ptr(f, vn)), TypeTable_atomic(tt, ptr(f, star))},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    // Twice: made, then found.
    for (int k = 0; k < 2; ++k) {
      QualType t = TypeTable_passedParam(tt, rows[i].type);
      TEST_ASSERT(QualType_equals(t, rows[i].passed), "the type an argument is converted to");
      t = TypeTable_passedParam(tt, QualType_withQuals(rows[i].type, QUAL_VOLATILE));
      TEST_ASSERT(
          QualType_equals(t, QualType_withQuals(rows[i].passed, QUAL_VOLATILE)), "its qualifiers");
    }
  }

  QualType deep = vn;
  for (int i = 0; i < 3000; ++i)
    deep = ptr(f, deep);
  clock_t start = clock();
  for (int i = 0; i < PASSED_TIMES; ++i)
    TypeTable_passedParam(tt, deep);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  printf("  %d times 3000 pointers: %.3f s\n", PASSED_TIMES, seconds);
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(1), "the type is made once");
}

/// Arrays whose bound has an error: compatible with one another and with no other bound; the
/// composite is the one preferred.
///
/// \param f The fixture.
static void testBoundError(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = builtin(f, TY_INT);
  int e1 = 0, e2 = 0;
  QualType b1 = TypeTable_array(tt, intT, ARRAY_BOUND_ERROR, 0, &e1);
  QualType b2 = TypeTable_array(tt, intT, ARRAY_BOUND_ERROR, 0, &e2);
  expectComposite(tt, b1, b2, b2);
  expectComposite(tt, b2, b1, b1);
  expectComposite(tt, ptr(f, b1), ptr(f, b2), ptr(f, b2));
  TEST_ASSERT(QualType_compatibleUnqualified(b1, QualType_withQuals(b2, QUAL_CONST)), "bare");
  uint64_t full1, full2, reduced1, reduced2;
  TEST_ASSERT(!QualType_compatibilityHashes(ptr(f, b1), &full1, &reduced1), "one hash");
  TEST_ASSERT(!QualType_compatibilityHashes(ptr(f, b2), &full2, &reduced2), "one hash");
  TEST_ASSERT(full1 == full2 && reduced1 == reduced2, "compatible types have the same hashes");
  expectCompatible(TypeTable_array(tt, builtin(f, TY_LONG), ARRAY_BOUND_ERROR, 0, &e1), b1, false);
  static const ArrayBound others[] = {
      ARRAY_BOUND_CONSTANT, ARRAY_BOUND_UNKNOWN, ARRAY_BOUND_STAR, ARRAY_BOUND_VARIABLE};
  for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
    QualType a = TypeTable_array(tt, intT, others[i], 0, &e1);
    expectCompatible(a, b1, false);
    expectCompatible(ptr(f, a), ptr(f, b1), false);
    TEST_ASSERT(!QualType_compatibleUnqualified(a, b1), "another bound, without qualifiers");
    TEST_ASSERT(!QualType_compatibleUnqualified(b1, a), "the other order");
  }
}

/// Functions: prototyped against prototyped, prototyped against unprototyped (with the default
/// argument promotions), unprototyped against unprototyped.
///
/// \param f The fixture.
static void testFunctions(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType charT = builtin(f, TY_CHAR);
  QualType voidT = builtin(f, TY_VOID);
  QualType fInt = proto1(f, intT, intT);
  expectComposite(&f->tt, noProto(f, intT), fInt, fInt);
  expectComposite(&f->tt, fInt, noProto(f, intT), fInt);
  expectCompatible(noProto(f, intT), proto1(f, intT, charT), false);
  expectCompatible(noProto(f, intT), proto1(f, intT, builtin(f, TY_FLOAT)), false);
  QualType intVar = proto(f, intT, &intT, 1, true);
  expectCompatible(noProto(f, intT), intVar, false);
  QualType fConstInt = proto1(f, intT, QualType_withQuals(intT, QUAL_CONST));
  expectComposite(&f->tt, fInt, fConstInt, fConstInt);
  expectComposite(&f->tt, fConstInt, fInt, fInt);
  expectComposite(
      &f->tt,
      proto1(f, intT, arrayUnknown(f, intT)),
      proto1(f, intT, ptr(f, intT)),
      proto1(f, intT, ptr(f, intT)));
  QualType fP4 = proto1(f, intT, ptr(f, arrayOf(f, intT, 4)));
  expectComposite(&f->tt, proto1(f, intT, ptr(f, arrayUnknown(f, intT))), fP4, fP4);
  expectComposite(&f->tt, fP4, proto1(f, intT, ptr(f, arrayUnknown(f, intT))), fP4);
  QualType fVoid = proto(f, voidT, NULL, 0, false);
  expectComposite(&f->tt, ptr(f, fVoid), ptr(f, noProto(f, voidT)), ptr(f, fVoid));
  expectComposite(&f->tt, ptr(f, noProto(f, voidT)), ptr(f, fVoid), ptr(f, fVoid));

  // Each type changed by the default argument promotions; those that are not.
  static const TypeKind promoted[] = {
      TY_BOOL, TY_CHAR, TY_SCHAR, TY_UCHAR, TY_SHORT, TY_USHORT, TY_FLOAT};
  for (size_t i = 0; i < sizeof(promoted) / sizeof(promoted[0]); ++i)
    expectCompatible(noProto(f, intT), proto1(f, intT, builtin(f, promoted[i])), false);
  static const TypeKind unchanged[] = {TY_INT, TY_UINT, TY_LONG, TY_ULLONG, TY_DOUBLE, TY_LDOUBLE};
  for (size_t i = 0; i < sizeof(unchanged) / sizeof(unchanged[0]); ++i)
    expectCompatible(noProto(f, intT), proto1(f, intT, builtin(f, unchanged[i])), true);
  expectCompatible(noProto(f, intT), proto1(f, intT, TypeTable_complex(&f->tt, TY_FLOAT)), true);
  expectCompatible(noProto(f, intT), proto1(f, intT, ptr(f, charT)), true);

  // Two prototypes: the same number of parameters, both variadic or neither, each parameter
  // compatible.
  QualType two[2] = {intT, intT};
  expectCompatible(fInt, proto(f, intT, two, 2, false), false);
  expectCompatible(fInt, intVar, false);
  expectCompatible(fVoid, proto1(f, voidT, intT), false);
  expectCompatible(fInt, proto1(f, intT, builtin(f, TY_LONG)), false);
  expectComposite(&f->tt, intVar, intVar, intVar);
  // More parameters than the composite builds in its local array.
  QualType manyU[10], many4[10];
  for (size_t i = 0; i < 10; ++i) {
    manyU[i] = ptr(f, arrayUnknown(f, intT));
    many4[i] = i == 9 ? ptr(f, arrayOf(f, intT, 4)) : manyU[i];
  }
  expectComposite(
      &f->tt,
      proto(f, intT, manyU, 10, true),
      proto(f, intT, many4, 10, true),
      proto(f, intT, many4, 10, true));
  expectComposite(
      &f->tt,
      proto(f, intT, many4, 10, true),
      proto(f, intT, manyU, 10, true),
      proto(f, intT, many4, 10, true));
  expectCompatible(proto(f, intT, manyU, 10, true), proto(f, intT, manyU, 10, false), false);

  // The return types must be compatible, qualifiers included.
  expectCompatible(noProto(f, intT), noProto(f, builtin(f, TY_LONG)), false);
  expectCompatible(
      proto(f, QualType_withQuals(intT, QUAL_CONST), NULL, 0, false),
      proto(f, intT, NULL, 0, false),
      false);
  expectComposite(&f->tt, noProto(f, intT), noProto(f, intT), noProto(f, intT));
  QualType retU = noProto(f, ptr(f, arrayUnknown(f, intT)));
  QualType ret3 = noProto(f, ptr(f, arrayOf(f, intT, 3)));
  expectComposite(&f->tt, retU, ret3, ret3);
  expectComposite(&f->tt, ret3, retU, ret3);
  // A prototype and no prototype: the prototype, with the composite return type.
  QualType protoRetU = proto1(f, ptr(f, arrayUnknown(f, intT)), intT);
  expectComposite(&f->tt, protoRetU, ret3, proto1(f, ptr(f, arrayOf(f, intT, 3)), intT));
  expectComposite(&f->tt, ret3, protoRetU, proto1(f, ptr(f, arrayOf(f, intT, 3)), intT));

  // When neither side is the composite, a new function type keeps `...`, and a new pointer
  // type the qualifiers.
  QualType pu = ptr(f, arrayUnknown(f, intT));
  QualType p3 = ptr(f, arrayOf(f, intT, 3));
  const QualType u3[2] = {pu, p3}, threeU[2] = {p3, pu}, threeThree[2] = {p3, p3};
  expectComposite(
      &f->tt,
      proto(f, voidT, u3, 2, true),
      proto(f, voidT, threeU, 2, true),
      proto(f, voidT, threeThree, 2, true));
  expectComposite(
      &f->tt,
      QualType_withQuals(ptr(f, proto(f, voidT, u3, 2, false)), QUAL_CONST),
      QualType_withQuals(ptr(f, proto(f, voidT, threeU, 2, false)), QUAL_CONST),
      QualType_withQuals(ptr(f, proto(f, voidT, threeThree, 2, false)), QUAL_CONST));
}

/// Qualifiers, the distinct integer types, typedefs, pointers and records.
///
/// \param f The fixture.
static void testScalars(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);
  expectCompatible(constInt, intT, false);
  expectCompatible(QualType_withQuals(intT, QUAL_VOLATILE), constInt, false);
  expectComposite(&f->tt, constInt, constInt, constInt);
  expectCompatible(builtin(f, TY_CHAR), builtin(f, TY_SCHAR), false);
  expectCompatible(builtin(f, TY_CHAR), builtin(f, TY_UCHAR), false);
  expectCompatible(builtin(f, TY_SCHAR), builtin(f, TY_UCHAR), false);
  expectCompatible(builtin(f, TY_LONG), builtin(f, TY_LLONG), false);
  expectCompatible(builtin(f, TY_INT), builtin(f, TY_UINT), false);
  expectCompatible(builtin(f, TY_DOUBLE), builtin(f, TY_LDOUBLE), false);
  expectCompatible(TypeTable_complex(&f->tt, TY_FLOAT), builtin(f, TY_FLOAT), false);
  expectComposite(
      &f->tt,
      TypeTable_complex(&f->tt, TY_DOUBLE),
      TypeTable_complex(&f->tt, TY_DOUBLE),
      TypeTable_complex(&f->tt, TY_DOUBLE));

  // size_t is the type it stands for; the composite has the name if the side it takes has it.
  QualType ulong = builtin(f, TY_ULONG);
  QualType sizeT = TypeTable_typedef(&f->tt, name(f, "size_t"), ulong, 0);
  expectComposite(&f->tt, sizeT, ulong, ulong);
  expectComposite(&f->tt, ulong, sizeT, sizeT);
  expectComposite(&f->tt, sizeT, sizeT, sizeT);
  expectComposite(&f->tt, ptr(f, sizeT), ptr(f, ulong), ptr(f, ulong));
  expectComposite(&f->tt, arrayOf(f, sizeT, 3), arrayUnknown(f, ulong), arrayOf(f, sizeT, 3));
  // So have the parts of a type made anew.
  QualType bothA[2] = {ptr(f, arrayOf(f, sizeT, 3)), ptr(f, arrayUnknown(f, ulong))};
  QualType bothB[2] = {ptr(f, arrayUnknown(f, ulong)), ptr(f, arrayOf(f, sizeT, 4))};
  QualType both[2] = {bothA[0], bothB[1]};
  expectComposite(
      &f->tt,
      proto(f, sizeT, bothA, 2, false),
      proto(f, ulong, bothB, 2, false),
      proto(f, ulong, both, 2, false));
  QualType cu = TypeTable_typedef(&f->tt, name(f, "CU"), QualType_withQuals(ulong, QUAL_CONST), 0);
  expectComposite(&f->tt, QualType_withQuals(sizeT, QUAL_CONST), cu, cu);

  // Pointers: compatible pointees with the same qualifiers.
  expectCompatible(ptr(f, intT), ptr(f, constInt), false);
  expectCompatible(ptr(f, intT), ptr(f, builtin(f, TY_UINT)), false);
  expectCompatible(QualType_withQuals(ptr(f, intT), QUAL_CONST), ptr(f, intT), false);
  expectComposite(
      &f->tt,
      QualType_withQuals(ptr(f, sizeT), QUAL_RESTRICT),
      QualType_withQuals(ptr(f, ulong), QUAL_RESTRICT),
      QualType_withQuals(ptr(f, ulong), QUAL_RESTRICT));
  expectCompatible(ptr(f, builtin(f, TY_VOID)), ptr(f, intT), false);

  // Records and enumerations: each only with itself.
  QualType s1 = TypeTable_newRecord(&f->tt, false, name(f, "S"));
  QualType s2 = TypeTable_newRecord(&f->tt, false, name(f, "S"));
  QualType u1 = TypeTable_newRecord(&f->tt, true, name(f, "S"));
  QualType e1 = TypeTable_newEnum(&f->tt, name(f, "E"));
  expectComposite(&f->tt, s1, s1, s1);
  expectComposite(&f->tt, ptr(f, s1), ptr(f, s1), ptr(f, s1));
  expectCompatible(s1, s2, false);
  expectCompatible(s1, u1, false);
  expectCompatible(e1, TypeTable_newEnum(&f->tt, name(f, "E")), false);
  expectComposite(&f->tt, e1, e1, e1);
  expectComposite(&f->tt, TypeTable_typedef(&f->tt, name(f, "TS"), s1, 0), s1, s1);
}

/// `_Float16` is a type of its own, compatible with no other floating type; the default argument
/// promotions leave it alone, so a prototype with a `_Float16` parameter is compatible with a
/// function without one (Clang 18: `void m(); void m(_Float16);` is valid).
///
/// \param f The fixture.
static void testFloat16(CompatFixture *f) {
  QualType half = builtin(f, TY_FLOAT16);
  expectComposite(&f->tt, half, half, half);
  expectCompatible(half, builtin(f, TY_FLOAT), false);
  expectCompatible(half, builtin(f, TY_SHORT), false);
  expectCompatible(TypeTable_complex(&f->tt, TY_FLOAT16), half, false);
  expectCompatible(proto1(f, voidT(f), half), noProto(f, voidT(f)), true);
  expectCompatible(proto1(f, voidT(f), builtin(f, TY_FLOAT)), noProto(f, voidT(f)), false);
}

/// Block pointers: compatible when their function types are (parameter qualifiers ignored, a
/// prototype and a function without one), never with a pointer; the composite is to the
/// composite function type; and the assignment conversion of the measured table (Clang 18,
/// `initializing` each pair on arm64-apple-macos).
///
/// \param f The fixture.
static void testBlockPointers(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);
  QualType voidOfInt = proto1(f, voidT(f), intT);
  QualType b = TypeTable_blockPointer(&f->tt, voidOfInt);
  QualType bc = TypeTable_blockPointer(&f->tt, proto1(f, voidT(f), constInt));
  QualType bp = TypeTable_blockPointer(&f->tt, noProto(f, voidT(f)));
  QualType bi = TypeTable_blockPointer(&f->tt, proto1(f, intT, intT));
  QualType fp = ptr(f, voidOfInt);
  expectComposite(&f->tt, b, bc, bc);
  expectComposite(&f->tt, bp, b, b);
  expectComposite(&f->tt, b, bp, b);
  expectCompatible(b, bi, false);
  expectCompatible(b, fp, false);
  expectCompatible(b, ptr(f, voidT(f)), false);
  expectCompatible(QualType_withQuals(b, QUAL_CONST), b, false);
  QualType bT = TypeTable_typedef(&f->tt, name(f, "B"), b, 0);
  expectComposite(&f->tt, bT, b, b);

  QualType vp = ptr(f, voidT(f));
  QualType cvp = ptr(f, QualType_withQuals(voidT(f), QUAL_CONST | QUAL_VOLATILE));
  struct {
    QualType to, from;
    bool null;
    BlockAssignment expected;
  } rows[] = {
      {intT, intT, false, BLOCK_ASSIGN_NONE},
      {vp, ptr(f, intT), false, BLOCK_ASSIGN_NONE},
      {bT, b, false, BLOCK_ASSIGN_COMPATIBLE},
      {bT, bc, false, BLOCK_ASSIGN_COMPATIBLE},
      {bT, bp, false, BLOCK_ASSIGN_COMPATIBLE},
      {bT, bi, false, BLOCK_ASSIGN_INCOMPATIBLE_BLOCK},
      {bT, vp, false, BLOCK_ASSIGN_COMPATIBLE},
      {bT, cvp, false, BLOCK_ASSIGN_COMPATIBLE},
      {cvp, bT, false, BLOCK_ASSIGN_COMPATIBLE},
      {vp, b, false, BLOCK_ASSIGN_COMPATIBLE},
      {bT, intT, true, BLOCK_ASSIGN_COMPATIBLE},
      {bT, builtin(f, TY_LONG), true, BLOCK_ASSIGN_COMPATIBLE},
      {bT, intT, false, BLOCK_ASSIGN_INT_TO_BLOCK},
      {bT, builtin(f, TY_LONG), false, BLOCK_ASSIGN_INT_TO_BLOCK},
      {bT, fp, false, BLOCK_ASSIGN_INCOMPATIBLE},
      {bT, ptr(f, intT), false, BLOCK_ASSIGN_INCOMPATIBLE},
      {bT, builtin(f, TY_DOUBLE), false, BLOCK_ASSIGN_INCOMPATIBLE},
      {fp, b, false, BLOCK_ASSIGN_INCOMPATIBLE},
      {ptr(f, intT), b, false, BLOCK_ASSIGN_INCOMPATIBLE},
      {builtin(f, TY_BOOL), b, false, BLOCK_ASSIGN_INCOMPATIBLE},
      {intT, b, false, BLOCK_ASSIGN_INCOMPATIBLE},
      {builtin(f, TY_FLOAT), b, false, BLOCK_ASSIGN_INCOMPATIBLE},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    if (QualType_blockAssignment(rows[i].to, rows[i].from, rows[i].null) != rows[i].expected) {
      printf("  row %zu\n", i);
      TEST_FAIL("QualType_blockAssignment");
    }
  }
}

/// An aligned typedef is compatible with its underlying type. Of two types the same apart from
/// alignment, the composite is the one preferred; otherwise, at each level, the side whose part
/// already is the composite, the preferred first, with its alignment (Clang 18, measured with
/// `_Alignof(__typeof__(x))` after two declarations of an object `x`, the later preferred).
///
/// \param f The fixture.
static void testAligned(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType t1 = TypeTable_typedef(&f->tt, name(f, "T1"), intT, 1);
  QualType t2 = TypeTable_typedef(&f->tt, name(f, "T2"), intT, 2);
  expectComposite(&f->tt, intT, t1, t1);
  TEST_ASSERT(QualType_alignOf(TypeTable_composite(&f->tt, intT, t1)) == 1, "int, T1: 1");
  expectComposite(&f->tt, t1, intT, intT);
  TEST_ASSERT(QualType_alignOf(TypeTable_composite(&f->tt, t1, intT)) == 4, "T1, int: 4");
  expectComposite(&f->tt, t1, t2, t2);
  TEST_ASSERT(QualType_alignOf(TypeTable_composite(&f->tt, t1, t2)) == 2, "T1, T2: 2");
  expectCompatible(t1, builtin(f, TY_UINT), false);
  expectCompatible(QualType_withQuals(t1, QUAL_CONST), intT, false);
  expectComposite(
      &f->tt,
      QualType_withQuals(intT, QUAL_CONST),
      QualType_withQuals(t1, QUAL_CONST),
      QualType_withQuals(t1, QUAL_CONST));

  // Inside pointers and arrays, too.
  expectComposite(&f->tt, ptr(f, intT), ptr(f, t1), ptr(f, t1));
  expectComposite(&f->tt, ptr(f, t1), ptr(f, intT), ptr(f, intT));
  expectComposite(
      &f->tt, ptr(f, arrayUnknown(f, intT)), ptr(f, arrayOf(f, t1, 3)), ptr(f, arrayOf(f, t1, 3)));
  expectComposite(
      &f->tt,
      ptr(f, arrayUnknown(f, t1)),
      ptr(f, arrayOf(f, intT, 3)),
      ptr(f, arrayOf(f, intT, 3)));
  expectComposite(&f->tt, proto1(f, intT, t1), proto1(f, t2, intT), proto1(f, t2, intT));

  // The side that already is the composite keeps its alignment, even the earlier one:
  // `extern int x3[3]; extern T1 x3[];` is 4, `extern T1 x4[3]; extern int x4[];` is 1;
  // `extern int (*p1)[3]; extern T1 (*p1)[];` 4; `extern T1 (*p2)[3]; extern int (*p2)[];` 1.
  expectComposite(&f->tt, arrayOf(f, intT, 3), arrayUnknown(f, t1), arrayOf(f, intT, 3));
  expectComposite(&f->tt, arrayOf(f, t1, 3), arrayUnknown(f, intT), arrayOf(f, t1, 3));
  expectComposite(
      &f->tt,
      ptr(f, arrayOf(f, intT, 3)),
      ptr(f, arrayUnknown(f, t1)),
      ptr(f, arrayOf(f, intT, 3)));
  expectComposite(
      &f->tt, ptr(f, arrayOf(f, t1, 3)), ptr(f, arrayUnknown(f, intT)), ptr(f, arrayOf(f, t1, 3)));
  // `extern int x5[]; extern T1 x5[3];` is 1; `extern T1 *q1; extern int *q1;` 4.
  expectComposite(&f->tt, arrayUnknown(f, intT), arrayOf(f, t1, 3), arrayOf(f, t1, 3));

  // Functions: the preferred side if all its parts are the composite's, else the other side
  // if all of its are, else a new type of the composite parts. Clang prefers, of two
  // declarations of a function, the earlier one's type: `void f3(int (*)[], T1 *);
  // void f3(T1 (*)[3], int *);` names `void (T1 (*)[3], int *)`; `T1 *g3(int (*)[]);
  // int *g3(int (*)[3]);` names `int *(int (*)[3])`; `void f1(T1 *); void f1(int *);` names
  // `void (T1 *)`. Of an object, the later one's: `extern void (*v3)(int (*)[], T1 *);
  // extern void (*v3)(int (*)[3], int *);` names `void (*)(int (*)[3], int *)`, and
  // `extern T1 *(*v4)(void); extern int *(*v4)();` makes `*v4()` aligned to 1.
  QualType pu = ptr(f, arrayUnknown(f, intT));
  QualType pt3 = ptr(f, arrayOf(f, t1, 3));
  QualType f3Old[2] = {pu, ptr(f, t1)};
  QualType f3New[2] = {pt3, ptr(f, intT)};
  expectComposite(
      &f->tt,
      proto(f, voidT(f), f3New, 2, false),
      proto(f, voidT(f), f3Old, 2, false),
      proto(f, voidT(f), f3New, 2, false));
  expectComposite(
      &f->tt,
      proto1(f, ptr(f, intT), ptr(f, arrayOf(f, intT, 3))),
      proto1(f, ptr(f, t1), pu),
      proto1(f, ptr(f, intT), ptr(f, arrayOf(f, intT, 3))));
  expectComposite(
      &f->tt,
      proto1(f, voidT(f), ptr(f, intT)),
      proto1(f, voidT(f), ptr(f, t1)),
      proto1(f, voidT(f), ptr(f, t1)));
  QualType v3Old[2] = {pu, ptr(f, t1)};
  QualType v3New[2] = {ptr(f, arrayOf(f, intT, 3)), ptr(f, intT)};
  expectComposite(
      &f->tt,
      ptr(f, proto(f, voidT(f), v3Old, 2, false)),
      ptr(f, proto(f, voidT(f), v3New, 2, false)),
      ptr(f, proto(f, voidT(f), v3New, 2, false)));
  expectComposite(
      &f->tt,
      ptr(f, proto(f, ptr(f, t1), NULL, 0, false)),
      ptr(f, noProto(f, ptr(f, intT))),
      ptr(f, proto(f, ptr(f, t1), NULL, 0, false)));
  // Neither side all composite: a new type of the composite parts, the parameters' alignment
  // that of the side each came from.
  QualType mixB[2] = {ptr(f, arrayOf(f, intT, 3)), ptr(f, arrayUnknown(f, intT))};
  QualType mixA2[2] = {pu, ptr(f, arrayOf(f, t1, 3))};
  QualType mixC[2] = {ptr(f, arrayOf(f, intT, 3)), ptr(f, arrayOf(f, t1, 3))};
  expectComposite(
      &f->tt,
      proto(f, voidT(f), mixA2, 2, false),
      proto(f, voidT(f), mixB, 2, false),
      proto(f, voidT(f), mixC, 2, false));

  // An aligned array typedef.
  QualType a4 = TypeTable_typedef(&f->tt, name(f, "A4"), arrayOf(f, intT, 4), 32);
  expectComposite(&f->tt, arrayUnknown(f, intT), a4, a4);
  // `extern A4 y; extern int y[];` is 32: A4 already is the composite. `extern A4 y3;
  // extern int y3[4];` is 4: the same apart from alignment, the later.
  expectComposite(&f->tt, a4, arrayUnknown(f, intT), a4);
  expectComposite(&f->tt, a4, arrayOf(f, intT, 4), arrayOf(f, intT, 4));
  expectComposite(
      &f->tt,
      QualType_withQuals(arrayUnknown(f, intT), QUAL_CONST),
      QualType_withQuals(a4, QUAL_CONST),
      QualType_withQuals(a4, QUAL_CONST));
  expectCompatible(arrayOf(f, intT, 3), a4, false);

  // An aligned pointer typedef: `typedef int (*PA)[3] __attribute__((aligned(16)));`
  // `extern PA z1; extern int (*z1)[];` is 16 (PA already is the composite), so is
  // `extern int (*z2)[]; extern PA z2;`; `extern PA z3; extern int (*z3)[3];` is 8.
  QualType pa = TypeTable_typedef(&f->tt, name(f, "PA"), ptr(f, arrayOf(f, intT, 3)), 16);
  expectComposite(&f->tt, pa, ptr(f, arrayUnknown(f, intT)), pa);
  expectComposite(&f->tt, ptr(f, arrayUnknown(f, intT)), pa, pa);
  expectComposite(&f->tt, pa, ptr(f, arrayOf(f, intT, 3)), ptr(f, arrayOf(f, intT, 3)));
  TEST_ASSERT(
      QualType_alignOf(TypeTable_composite(&f->tt, pa, ptr(f, arrayUnknown(f, intT)))) == 16,
      "PA, int (*)[]: 16");
}

/// \param t A type.
/// \param expected How QualType_printQuoted() spells it.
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

/// `__typeof__` of a type name is sugar, spelled as Clang spells it (`typeof(int *)`, its
/// qualifiers outside or inside), unique per type named, and the same type as the type named;
/// so is a function type whose parameters keep the qualifiers written on them.
///
/// \param f The fixture.
static void testSugar(CompatFixture *f) {
  QualType intT = builtin(f, TY_INT);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);
  QualType intPtr = ptr(f, intT);
  QualType toIntPtr = TypeTable_typeof(&f->tt, intPtr);
  TEST_ASSERT(QualType_typeKind(toIntPtr) == TY_TYPEOF, "a typeof type");
  TEST_ASSERT(QualType_kind(toIntPtr) == TY_POINTER, "whose canonical type is int *");
  TEST_ASSERT(QualType_equals(toIntPtr, TypeTable_typeof(&f->tt, intPtr)), "unique");
  TEST_ASSERT(QualType_isSame(toIntPtr, intPtr), "the same type as int *");
  expectCompatible(toIntPtr, intPtr, true);
  expectComposite(&f->tt, toIntPtr, intPtr, intPtr);
  expectQuoted(toIntPtr, "'typeof(int *)' (aka 'int *')");
  expectQuoted(TypeTable_typeof(&f->tt, constInt), "'typeof(const int)' (aka 'const int')");
  expectQuoted(
      QualType_withQuals(TypeTable_typeof(&f->tt, intT), QUAL_CONST),
      "'const typeof(int)' (aka 'const int')");
  expectQuoted(ptr(f, TypeTable_typeof(&f->tt, intT)), "'typeof(int) *' (aka 'int *')");
  expectQuoted(
      TypeTable_typeof(&f->tt, TypeTable_typeof(&f->tt, builtin(f, TY_CHAR))),
      "'typeof(typeof(char))' (aka 'char')");
  expectQuoted(TypeTable_typeof(&f->tt, arrayOf(f, intT, 3)), "'typeof(int[3])' (aka 'int[3]')");
  QualType sizeT = TypeTable_typedef(&f->tt, name(f, "size_t"), builtin(f, TY_ULONG), 0);
  expectQuoted(TypeTable_typeof(&f->tt, sizeT), "'typeof(size_t)' (aka 'unsigned long')");
  QualType fn = proto1(f, voidT(f), TypeTable_typeof(&f->tt, intT));
  expectQuoted(ptr(f, fn), "'void (*)(typeof(int))' (aka 'void (*)(int)')");
  expectCompatible(fn, proto1(f, voidT(f), intT), true);
  // Qualifiers go as Clang removes them: through a typeof whose type carries them.
  TEST_ASSERT(
      QualType_equals(QualType_unqualified(TypeTable_typeof(&f->tt, constInt)), intT),
      "typeof(const int) unqualified is int");
  QualType toInt = TypeTable_typeof(&f->tt, intT);
  TEST_ASSERT(
      QualType_equals(QualType_unqualified(QualType_withQuals(toInt, QUAL_CONST)), toInt),
      "const typeof(int) unqualified is typeof(int)");

  // `void (int *const)` and `void (const int)` keep the qualifiers as sugar only.
  QualType constPtr = QualType_withQuals(intPtr, QUAL_CONST);
  QualType withConst = proto1(f, voidT(f), constPtr);
  expectQuoted(withConst, "'void (int *const)'");
  TEST_ASSERT(QualType_isSame(withConst, proto1(f, voidT(f), intPtr)), "void (int *)");
  expectCompatible(proto1(f, voidT(f), constInt), proto1(f, voidT(f), intT), true);
  expectCompatible(proto1(f, voidT(f), constInt), noProto(f, voidT(f)), true);
  expectComposite(
      &f->tt, proto1(f, voidT(f), constInt), proto1(f, voidT(f), intT), proto1(f, voidT(f), intT));
}

/// Enumerations with a fixed underlying type: complete at once, with the size and alignment of
/// their underlying type (a typedef's sugar kept, its qualifiers dropped), compatible with it
/// and with no other integer type, distinct from each other; `_Bool` and a complete enumeration
/// as underlying types. And the completion of an enumeration that `mode` gives a type: the
/// constants that fit `int` are `int`, the others of that type, converted to it.
///
/// \param f The fixture.
static void testFixedEnum(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType ushortT = TypeTable_builtin(tt, TY_USHORT);
  QualType e = TypeTable_newFixedEnum(tt, name(f, "E"), ushortT);
  TEST_ASSERT(QualType_isComplete(e), "complete at once");
  TEST_ASSERT(QualType_sizeOf(e) == 2 && QualType_alignOf(e) == 2, "the size of unsigned short");
  TEST_ASSERT(EnumType_isFixed(e), "fixed");
  TEST_ASSERT(QualType_isSame(EnumType_fixedType(e), ushortT), "its underlying type");
  TEST_ASSERT(QualType_isSame(EnumType_compatibleType(e), ushortT), "compatible type");
  expectCompatible(e, ushortT, true);
  expectCompatible(e, TypeTable_builtin(tt, TY_SHORT), false);
  expectCompatible(e, TypeTable_builtin(tt, TY_UINT), false);
  QualType e2 = TypeTable_newFixedEnum(tt, name(f, "E"), ushortT);
  expectCompatible(e, e2, false);
  expectQuoted(e, "'enum E'");

  QualType u64 = TypeTable_typedef(tt, name(f, "uint64_t"), TypeTable_builtin(tt, TY_ULONG), 0);
  QualType f64 = TypeTable_newFixedEnum(tt, name(f, "F"), QualType_withQuals(u64, QUAL_CONST));
  TEST_ASSERT(QualType_sizeOf(f64) == 8 && QualType_alignOf(f64) == 8, "8/8");
  expectQuoted(EnumType_fixedType(f64), "'uint64_t' (aka 'unsigned long')");
  TEST_ASSERT(QualType_quals(EnumType_fixedType(f64)) == 0, "unqualified");
  TEST_ASSERT(
      QualType_isSame(EnumType_compatibleType(f64), TypeTable_builtin(tt, TY_ULONG)),
      "compatible with unsigned long");

  QualType b = TypeTable_newFixedEnum(tt, NULL, TypeTable_builtin(tt, TY_BOOL));
  TEST_ASSERT(QualType_sizeOf(b) == 1, "a _Bool enumeration");
  QualType g = TypeTable_newFixedEnum(tt, name(f, "G"), e);
  TEST_ASSERT(QualType_isSame(EnumType_compatibleType(g), ushortT), "over a fixed enumeration");

  // `aligned` on a fixed enumeration: Clang's largest on macOS, ignored on Linux as GCC does.
  QualType al = TypeTable_newFixedEnum(tt, name(f, "AL"), TypeTable_builtin(tt, TY_INT));
  TypeTable_alignFixedEnum(tt, al, 8);
  TypeTable_alignFixedEnum(tt, al, 2);
  bool macos = TypeTable_target(tt)->os != TARGET_SYS_LINUX;
  TEST_ASSERT(QualType_alignOf(al) == (macos ? 8u : 4u), "the largest aligned, on macOS");
  TEST_ASSERT(QualType_sizeOf(al) == 4, "the size does not change");
  QualType low = TypeTable_newFixedEnum(tt, name(f, "LO"), TypeTable_builtin(tt, TY_INT));
  TypeTable_alignFixedEnum(tt, low, 1);
  TEST_ASSERT(QualType_alignOf(low) == (macos ? 1u : 4u), "lowering, on macOS");

  QualType plain = TypeTable_newEnum(tt, name(f, "P"));
  TEST_ASSERT(!EnumType_isFixed(plain), "an incomplete enumeration is not fixed");

  // `mode(QI)`: signed char; 200 does not fit it and wraps, -1 fits int.
  QualType m = TypeTable_newEnum(tt, name(f, "M"));
  EnumValue values[3] = {
      {200, 0, false, false},
      {~UINT64_C(0), ~UINT64_C(0), false, false},
      {0x80000000, 0, true, false}};
  QualType types[3];
  EnumValue converted[3];
  TypeTable_completeEnumWithType(
      tt, m, TypeTable_builtin(tt, TY_SCHAR), values, 3, 0, types, converted);
  TEST_ASSERT(QualType_sizeOf(m) == 1 && QualType_alignOf(m) == 1, "1/1");
  TEST_ASSERT(QualType_kind(types[0]) == TY_INT && converted[0].lo == 200, "200 fits int");
  TEST_ASSERT(
      QualType_kind(types[1]) == TY_INT && converted[1].lo == ~UINT64_C(0) &&
          converted[1].hi == ~UINT64_C(0),
      "-1 fits int");
  TEST_ASSERT(QualType_kind(types[2]) == TY_SCHAR, "0x80000000 takes the mode's type");
  TEST_ASSERT(
      converted[2].lo == 0 && converted[2].hi == 0 && !converted[2].isUnsigned, "wraps to 0");
  QualType m2 = TypeTable_newEnum(tt, name(f, "M2"));
  EnumValue big = {0x1ff, 0, true, false};
  TypeTable_completeEnumWithType(
      tt, m2, TypeTable_builtin(tt, TY_SHORT), &big, 1, 16, types, converted);
  TEST_ASSERT(QualType_sizeOf(m2) == 2, "2 bytes");
  // Clang (the macOS targets) takes `aligned`; GCC ignores it.
  bool clang = TypeTable_target(tt)->os != TARGET_SYS_LINUX;
  TEST_ASSERT(QualType_alignOf(m2) == (clang ? 16u : 2u), "aligned as the target's compiler");
  TEST_ASSERT(QualType_kind(types[0]) == TY_INT && converted[0].lo == 0x1ff, "fits int");
}

/// An invalid record is complete, of size 1 and alignment 1, its members recorded; an anonymous
/// tag is spelled with the place TagType_setWhere() gave it.
///
/// \param f The fixture.
static void testInvalidRecordAndWhere(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType r = TypeTable_newRecord(tt, false, name(f, "R"));
  RecordMember m[2];
  memset(m, 0, sizeof(m));
  m[0].name = name(f, "a");
  m[0].type = TypeTable_builtin(tt, TY_DOUBLE);
  m[0].bitWidth = -1;
  m[1] = m[0];
  TypeTable_completeInvalidRecord(tt, r, m, 2);
  TEST_ASSERT(QualType_isComplete(r) && RecordType_isInvalid(r), "complete and invalid");
  TEST_ASSERT(QualType_sizeOf(r) == 1 && QualType_alignOf(r) == 1, "1/1");
  TEST_ASSERT(RecordType_memberCount(r) == 2, "the members are recorded");
  QualType arr = TypeTable_array(tt, r, ARRAY_BOUND_CONSTANT, 3, NULL);
  TEST_ASSERT(QualType_sizeOf(arr) == 3, "an array of it");

  QualType anon = TypeTable_newRecord(tt, true, NULL);
  expectQuoted(anon, "'union (unnamed union)'");
  TagType_setWhere(anon, "t.c:1:8");
  expectQuoted(anon, "'union (unnamed union at t.c:1:8)'");
  expectQuoted(TypeTable_pointer(tt, anon), "'union (unnamed union at t.c:1:8) *'");
}

/// Check a composite type against its two sides: the one preferred, whole, if the composite is the
/// same type as that, alignment aside; else the other side, if it is the same as that.
///
/// \param f The fixture.
/// \param a A type.
/// \param b The type preferred.
/// \return the composite type.
static QualType compositeOfSides(CompatFixture *f, QualType a, QualType b) {
  QualType c = TypeTable_composite(&f->tt, a, b);
  if (QualType_isSame(c, b))
    expectComposite(&f->tt, a, b, b);
  else if (QualType_isSame(c, a))
    expectComposite(&f->tt, a, b, a);
  return c;
}

/// Function types of two parts, the return type and a parameter or two parameters, for each two
/// pairs of compatible parts: each part of the composite is the composite of the parts, and the
/// composite is one of the sides, whole, just when it is the same type as that.
///
/// \param f The fixture.
static void testCompositeOfParts(CompatFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = builtin(f, TY_INT);
  QualType t8 = TypeTable_typedef(tt, name(f, "T8"), intT, 8);
  int e1 = 0, e2 = 0;
  QualType pu = ptr(f, arrayUnknown(f, intT));
  QualType p3 = ptr(f, arrayOf(f, intT, 3));
  QualType u3[2] = {pu, p3}, threeU[2] = {p3, pu}, both[2] = {p3, p3};
  QualType fu3 = ptr(f, proto(f, intT, u3, 2, false));
  QualType f3u = ptr(f, proto(f, intT, threeU, 2, false));
  QualType f33 = ptr(f, proto(f, intT, both, 2, false));
  expectComposite(tt, fu3, f3u, f33);
  expectComposite(
      tt, ptr(f, arrayOf(f, fu3, 2)), ptr(f, arrayOf(f, f3u, 2)), ptr(f, arrayOf(f, f33, 2)));
  RecordMember m = {.type = p3, .bitWidth = -1};
  RecordAttrs attrs = {0};
  QualType transparent = TypeTable_newRecord(tt, true, name(f, "U"));
  TypeTable_completeRecord(tt, transparent, &m, 1, &attrs);
  RecordType_setTransparentUnion(transparent);
  const QualType parts[] = {
      // Arrays of each bound, some with elements that differ in alignment alone.
      pu,
      p3,
      ptr(f, arrayOf(f, t8, 3)),
      ptr(f, TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1)),
      ptr(f, TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e2)),
      ptr(f, TypeTable_array(tt, t8, ARRAY_BOUND_VARIABLE, 0, &e2)),
      transparent,
      // An enumeration and its integer type.
      builtin(f, TY_UINT),
      TypeTable_newFixedEnum(tt, NULL, builtin(f, TY_UINT)),
      // Functions with a prototype and without one.
      ptr(f, noProto(f, ptr(f, intT))),
      ptr(f, noProto(f, ptr(f, t8))),
      ptr(f, proto1(f, ptr(f, intT), intT)),
      ptr(f, noProto(f, p3)),
      ptr(f, noProto(f, pu)),
      ptr(f, proto1(f, pu, intT)),
      // Types whose composite is neither, under each kind of type.
      fu3,
      f3u,
      TypeTable_typedef(tt, name(f, "F33"), f33, 0),
      ptr(f, arrayOf(f, fu3, 2)),
      ptr(f, arrayUnknown(f, f3u)),
      ptr(f, arrayOf(f, f3u, 2)),
      TypeTable_atomic(tt, fu3),
      TypeTable_atomic(tt, f3u),
      TypeTable_blockPointer(tt, proto(f, intT, u3, 2, false)),
      TypeTable_blockPointer(tt, proto(f, intT, threeU, 2, false)),
  };
  enum { COUNT = sizeof(parts) / sizeof(parts[0]) };
  // The pairs of parts compatible as parameters, and the composite of each.
  QualType pairs[COUNT * COUNT][2], composites[COUNT * COUNT];
  size_t count = 0;
  for (size_t i = 0; i < COUNT * COUNT; ++i) {
    QualType a = parts[i / COUNT], b = parts[i % COUNT];
    QualType fa = proto1(f, intT, a), fb = proto1(f, intT, b);
    if (!QualType_compatible(fa, fb))
      continue;
    QualType c = FunctionType_param(compositeOfSides(f, fa, fb), 0);
    if (QualType_compatible(a, b))
      TEST_ASSERT(QualType_isSame(c, compositeOfSides(f, a, b)), "of the parts");
    else
      TEST_ASSERT(QualType_isSame(c, p3), "the member of the union");
    pairs[count][0] = a;
    pairs[count][1] = b;
    composites[count++] = c;
  }
  TEST_ASSERT(count > 2 * COUNT, "many pairs");
  for (size_t i = 0; i < count * count; ++i) {
    size_t p = i / count, q = i % count;
    QualType c = compositeOfSides(
        f,
        proto(f, intT, (QualType[]){pairs[p][0], pairs[q][0]}, 2, false),
        proto(f, intT, (QualType[]){pairs[p][1], pairs[q][1]}, 2, false));
    TEST_ASSERT(QualType_isSame(FunctionType_param(c, 0), composites[p]), "one");
    TEST_ASSERT(QualType_isSame(FunctionType_param(c, 1), composites[q]), "two");
    if (!QualType_compatible(pairs[p][0], pairs[p][1]))
      continue;
    c = compositeOfSides(
        f, proto1(f, pairs[p][0], pairs[q][0]), proto1(f, pairs[p][1], pairs[q][1]));
    TEST_ASSERT(QualType_isSame(FunctionType_return(c), composites[p]), "return");
    TEST_ASSERT(QualType_isSame(FunctionType_param(c, 0), composites[q]), "param");
  }
}

/// The rows of each kind, on one target.
///
/// \param targetName The target.
static void testTarget(const char *targetName) {
  CompatFixture f;
  CompatFixture_init(&f, targetName);
  testArrays(&f);
  testVla(&f);
  testConstantOverVla(&f);
  testPassedParam(&f);
  testBoundError(&f);
  testFunctions(&f);
  testScalars(&f);
  testAligned(&f);
  testSugar(&f);
  testFixedEnum(&f);
  testInvalidRecordAndWhere(&f);
  testFloat16(&f);
  testBlockPointers(&f);
  testCompositeOfParts(&f);
  CompatFixture_done(&f);
}

/// The common type of two that are the same: what their spellings have in common, at every depth,
/// and so the alignment of an `aligned` typedef only if both are named with it.
static void testCommonType(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  TypeTable *tt = &f.tt;
  QualType intT = TypeTable_builtin(tt, TY_INT);
  QualType t = SemaFixture_typedef(&f, "T", intT, 0), u = SemaFixture_typedef(&f, "U", t, 0);
  QualType v = SemaFixture_typedef(&f, "V", intT, 0);
  QualType cint = QualType_withQuals(intT, QUAL_CONST), ct = QualType_withQuals(t, QUAL_CONST);
  QualType ctName = SemaFixture_typedef(&f, "CT", ct, 0);
#define COMMON(a, b, expected, msg)                                       \
  do {                                                                    \
    QualType c1 = TypeTable_commonType(tt, a, b);                         \
    QualType c2 = TypeTable_commonType(tt, b, a);                         \
    TEST_ASSERT(QualType_equals(c1, expected), msg);                      \
    TEST_ASSERT(QualType_equals(c2, expected), msg ", in reverse order"); \
  } while (0)
  COMMON(u, u, u, "one type");
  COMMON(u, t, t, "a name of a name");
  COMMON(t, v, intT, "two names");
  COMMON(ctName, ct, ct, "the qualifiers in a name");
  COMMON(ctName, cint, cint, "the qualifiers in a name for a type without one");
  QualType ctOfName = SemaFixture_typedef(&f, "CT2", ctName, 0);
  COMMON(ctOfName, QualType_withQuals(ctName, QUAL_CONST), ctName, "qualifiers a name has already");
  // Under pointers, arrays, atomic types and functions.
  QualType pt = TypeTable_pointer(tt, t), pint = TypeTable_pointer(tt, intT);
  QualType ptName = SemaFixture_typedef(&f, "PT", pt, 0);
  COMMON(ptName, pt, pt, "a name of a pointer");
  COMMON(ptName, pint, pint, "a pointer without names");
  COMMON(TypeTable_pointer(tt, u), ptName, pt, "a name of what is pointed to");
  COMMON(TypeTable_atomic(tt, u), TypeTable_atomic(tt, t), TypeTable_atomic(tt, t), "atomic types");
  QualType at = TypeTable_array(tt, t, ARRAY_BOUND_CONSTANT, 2, NULL);
  QualType atName = SemaFixture_typedef(&f, "AT", at, 0);
  QualType aint = TypeTable_array(tt, intT, ARRAY_BOUND_CONSTANT, 2, NULL);
  COMMON(atName, at, at, "a name of an array");
  COMMON(
      QualType_withQuals(atName, QUAL_CONST),
      QualType_withQuals(aint, QUAL_CONST),
      QualType_withQuals(aint, QUAL_CONST),
      "a qualified array");
  QualType params1[] = {u, ct, intT}, params2[] = {t, t, u}, params3[] = {t, t, intT};
  COMMON(
      TypeTable_function(tt, u, params1, 3, true, true),
      TypeTable_function(tt, v, params2, 3, true, true),
      TypeTable_function(tt, intT, params3, 3, true, true),
      "functions, without the qualifiers of parameters");
  COMMON(
      TypeTable_blockPointer(tt, TypeTable_function(tt, u, NULL, 0, false, false)),
      TypeTable_blockPointer(tt, TypeTable_function(tt, t, NULL, 0, false, false)),
      TypeTable_blockPointer(tt, TypeTable_function(tt, t, NULL, 0, false, false)),
      "block pointers");
  // Alignments.
  QualType a2 = SemaFixture_typedef(&f, "A2", intT, 2);
  QualType b2 = SemaFixture_typedef(&f, "B2", intT, 2);
  QualType a2Name = SemaFixture_typedef(&f, "A2Name", a2, 0);
  COMMON(a2Name, a2, a2, "one alignment, of one name");
  COMMON(a2, b2, intT, "one alignment, of two names");
  COMMON(a2, intT, intT, "one without");
  COMMON(QualType_withQuals(a2, QUAL_CONST), cint, cint, "one without, qualified");
  QualType arrA = TypeTable_array(tt, a2, ARRAY_BOUND_CONSTANT, 2, NULL);
  COMMON(arrA, aint, aint, "the elements");
  COMMON(SemaFixture_typedef(&f, "T8", aint, 8), aint, aint, "the array");
#undef COMMON
  SemaFixture_done(&f);
}

/// The common type of two types nested too deeply, or with too many parts, for their parts to be
/// looked at one by one is still the same type, found in no more time and stack than others.
static void testCommonTypeLimits(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  TypeTable *tt = &f.tt;
  QualType intT = TypeTable_builtin(tt, TY_INT);
  QualType t = SemaFixture_typedef(&f, "T", intT, 0);
  QualType a = intT, b = t;
  for (int i = 0; i < 200000; ++i) {
    a = TypeTable_pointer(tt, a);
    b = TypeTable_pointer(tt, b);
  }
  TEST_ASSERT(QualType_isSame(TypeTable_commonType(tt, a, b), a), "nested pointers");
  // Twice as many parts at each level.
  a = intT;
  b = t;
  for (int i = 0; i < 60; ++i) {
    QualType pa[] = {a, a}, pb[] = {b, b};
    a = TypeTable_pointer(tt, TypeTable_function(tt, intT, pa, 2, false, true));
    b = TypeTable_pointer(tt, TypeTable_function(tt, t, pb, 2, false, true));
  }
  TEST_ASSERT(QualType_isSame(TypeTable_commonType(tt, a, b), a), "functions of functions");
  // Names of names.
  a = intT;
  b = intT;
  for (int i = 0; i < 200000; ++i) {
    a = SemaFixture_typedef(&f, "A", a, 0);
    b = SemaFixture_typedef(&f, "B", b, 0);
  }
  TEST_ASSERT(QualType_equals(TypeTable_commonType(tt, a, b), intT), "names");
  SemaFixture_done(&f);
}

int test_type_compat_main(void) {
  for (unsigned i = 0; i < 4; ++i)
    testTarget(kTargetNames[i]);
  testCommonType();
  testCommonTypeLimits();
  return 0;
}
