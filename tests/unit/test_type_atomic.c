/// \file test_type_atomic.c
/// Unit tests for atomic types: their uniqueness and accessors, the kinds of type they are not,
/// compatibility and composites, variably modified ones and the folding of bounds, and printing.
/// Their layout is tested in test_type_atomic_layout.c.

#include "RecordLayout.h"
#include "SemaExpr.h"
#include "Type.h"

#include "SemaFixture.h"
#include "TypeInternal.h"
#include "test_common.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

/// The four targets.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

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
/// \param elem The element type.
/// \param size The size expression, an `Expr` where the bound is folded.
/// \return the variable length array type `elem[size]`.
static QualType arrayVariable(SemaFixture *f, QualType elem, void *size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_VARIABLE, 0, size);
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

/// \param f The fixture.
/// \param tag The tag; NULL for none.
/// \return a new incomplete structure type.
static QualType newStruct(SemaFixture *f, const char *tag) {
  const UniqString *name =
      tag ? StringTable_getString(&f->strings, StringRef_fromCString(tag)) : NULL;
  return TypeTable_newRecord(&f->tt, false, name);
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

#ifndef NDEBUG
  // What an atomic type may not wrap.
  TEST_ASSERT_ABORTS(atomic(&f, a), "an atomic type");
  TEST_ASSERT_ABORTS(atomic(&f, constOf(intT)), "a qualified type");
  TEST_ASSERT_ABORTS(
      atomic(&f, SemaFixture_typedef(&f, "CI", constOf(intT), 0)), "one a typedef qualifies");
  TEST_ASSERT_ABORTS(atomic(&f, arrayOf(&f, intT, 3)), "an array");
  TEST_ASSERT_ABORTS(atomic(&f, noProto(&f, intT)), "a function");
#endif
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

/// \param f The fixture.
/// \param bottom The type at the bottom.
/// \param depth The number of layers.
/// \return the type of \p depth pairs of an atomic type and a pointer above \p bottom.
static QualType atomicPointers(SemaFixture *f, QualType bottom, size_t depth) {
  for (size_t i = 0; i < depth; ++i)
    bottom = atomic(f, ptr(f, bottom));
  return bottom;
}

/// The composite of two deep types that differ only at the bottom takes a time linear in their
/// depth, whether it is one of them or a new type.
static void testDeepComposite(void) {
  enum { DEPTH = 5000 };
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "");
  QualType intT = builtin(&f, TY_INT);
  QualType pu = ptr(&f, arrayUnknown(&f, intT));
  QualType p3 = ptr(&f, arrayOf(&f, intT, 3));
  QualType params[3][2] = {{pu, p3}, {p3, pu}, {p3, p3}};
  // The two types, and their composite.
  QualType types[3];
  for (size_t i = 0; i < 3; ++i) {
    QualType function = TypeTable_function(&f.tt, intT, params[i], 2, false, true);
    types[i] = atomicPointers(&f, function, DEPTH);
  }
  static const size_t kSides[][2] = {{0, 1}, {0, 2}, {2, 0}};
  for (size_t i = 0; i < sizeof(kSides) / sizeof(kSides[0]); ++i) {
    clock_t start = clock();
    QualType c = TypeTable_composite(&f.tt, types[kSides[i][0]], types[kSides[i][1]]);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("  the composite of %d levels: %.3f s\n", 2 * DEPTH, seconds);
    TEST_ASSERT(QualType_equals(c, types[2]), "the composite");
    TEST_ASSERT(seconds < 0.5, "the time is linear in the depth");
  }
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
  QualType vla = arrayVariable(&f, intT, &e);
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
  TEST_ASSERT(QualType_sizeOf(a) == 8 && QualType_alignOf(a) == 8, "of a pointer's layout");
  TEST_ASSERT(!QualType_isVariablyModified(atomic(&f, intT)), "not _Atomic(int)");
  QualType p3 = atomic(&f, ptr(&f, arrayOf(&f, intT, 3)));
  TEST_ASSERT(!QualType_isVariablyModified(p3), "not of a pointer to a constant array");
  SemaFixture_done(&f);
}

/// The bounds above an atomic type are folded, and the atomic type kept, with its qualifiers. A
/// type with a variable bound below an atomic type is not folded, whatever is above it.
static void testFolded(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "3");
  QualType intT = builtin(&f, TY_INT);
  SMRange range = {SemaFixture_at(&f, 1, 1), SemaFixture_at(&f, 1, 2)};
  Expr *three = Expr_create(&f.alloc, EXPR_INT_LITERAL, intT, range, range.start);
  three->u.intLiteral.value = Int128_fromU64(3);
  QualType a = atomic(&f, intT);
  QualType aVla = arrayVariable(&f, a, three);
  QualType ap = atomic(&f, ptr(&f, intT));
  QualType avp = atomic(&f, ptr(&f, arrayVariable(&f, intT, three)));
  const struct {
    /// The type.
    QualType type;
    /// The spelling of the type with constant bounds; NULL if it is not folded.
    const char *folded;
  } rows[] = {
      {aVla, "_Atomic(int)[3]"},
      {ptr(&f, aVla), "_Atomic(int) (*)[3]"},
      {arrayVariable(&f, ap, three), "_Atomic(int *)[3]"},
      {arrayVariable(&f, constOf(a), three), "const _Atomic(int)[3]"},
      {constOf(ptr(&f, arrayOf(&f, aVla, 2))), "_Atomic(int) (*const)[2][3]"},
      {arrayVariable(&f, ptr(&f, ap), three), "_Atomic(int *) *[3]"},
      {avp, NULL},
      {constOf(avp), NULL},
      {SemaFixture_typedef(&f, "A", avp, 16), NULL},
      {ptr(&f, avp), NULL},
      {arrayOf(&f, avp, 2), NULL},
      {atomic(&f, ptr(&f, aVla)), NULL},
      {atomic(&f, ptr(&f, avp)), NULL},
      // A bound that folds above one that does not.
      {arrayVariable(&f, avp, three), NULL},
      {ptr(&f, arrayVariable(&f, ptr(&f, avp), three)), NULL},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    char name[32];
    snprintf(name, sizeof(name), "row %zu", i);
    QualType fixed = {NULL, 0};
    ConstValue bound;
    VMFold fold = Sema_foldVariablyModified(&f.sema, rows[i].type, &fixed, &bound);
    if (!rows[i].folded) {
      ROW_ASSERT(name, fold == VM_FOLD_NOT_CONSTANT, "not folded");
      ROW_ASSERT(name, !fixed.type, "and no type given");
      continue;
    }
    ROW_ASSERT(name, fold == VM_FOLD_FOLDED, "every bound folds");
    ROW_ASSERT(name, SemaFixture_spelled(fixed, rows[i].folded), "its spelling");
    ROW_ASSERT(name, !QualType_isVariablyModified(fixed), "no bound left");
  }
  QualType fixed;
  ConstValue bound;
  TEST_ASSERT(
      Sema_foldVariablyModified(&f.sema, a, &fixed, &bound) == VM_FOLD_NONE, "nothing to fold");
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

/// Check the type that the qualifier `_Atomic` makes.
///
/// \param f The fixture.
/// \param t The type it is applied to.
/// \param quals The qualifiers the atomic type has (QUAL_*).
/// \param expected Its spelling, with the quotes.
static void
expectAtomicQualified(SemaFixture *f, QualType t, unsigned quals, const char *expected) {
  QualType a = TypeTable_atomicQualified(&f->tt, t);
  TEST_ASSERT(QualType_kind(a) == TY_ATOMIC, "an atomic type");
  TEST_ASSERT(a.quals == quals && QualType_quals(a) == quals, "the qualifiers are on it");
  TEST_ASSERT(QualType_quals(AtomicType_value(a)) == 0, "and not on the wrapped type");
  expectQuoted(a, expected);
}

/// `_Atomic` as a qualifier: the qualifiers of the type, a typedef's too, go on the atomic type;
/// the typedef names go with them only where they name the qualifiers.
static void testAtomicQualified(void) {
  for (size_t i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    QualType intT = builtin(&f, TY_INT);
    QualType t = SemaFixture_typedef(&f, "T", intT, 0);
    QualType ct = SemaFixture_typedef(&f, "CT", constOf(intT), 0);
    QualType vct = SemaFixture_typedef(&f, "VCT", QualType_withQuals(ct, QUAL_VOLATILE), 0);
    expectAtomicQualified(&f, intT, 0, "'_Atomic(int)'");
    expectAtomicQualified(&f, constOf(intT), QUAL_CONST, "'const _Atomic(int)'");
    expectAtomicQualified(&f, t, 0, "'_Atomic(T)'");
    expectAtomicQualified(&f, ct, QUAL_CONST, "'const _Atomic(int)'");
    expectAtomicQualified(&f, vct, QUAL_CONST | QUAL_VOLATILE, "'const volatile _Atomic(int)'");
    QualType a = constOf(TypeTable_atomic(&f.tt, t));
    TEST_ASSERT(
        QualType_equals(TypeTable_atomicQualified(&f.tt, a), a), "an atomic type stays as it is");
    SemaFixture_done(&f);
  }
}

/// The type of a parameter written as an array with `_Atomic` in the brackets.
static void testAtomicBrackets(void) {
  SemaFixture f;
  SemaFixture_init(&f, kTargetNames[0], "");
  QualType ints = arrayOf(&f, constOf(builtin(&f, TY_INT)), 3);
  expectQuoted(TypeTable_paramType(&f.tt, ints, 0, true), "'_Atomic(const int *)'");
  expectQuoted(
      TypeTable_paramType(&f.tt, ints, QUAL_CONST | QUAL_RESTRICT, true),
      "'const _Atomic(const int *)'");
  expectQuoted(
      TypeTable_paramType(&f.tt, ints, QUAL_CONST | QUAL_RESTRICT, false),
      "'const int *const restrict'");
  SemaFixture_done(&f);
}

int test_type_atomic_main(void) {
  testAtomicQualified();
  testAtomicBrackets();
  testUnique();
  testAlignedValue();
  testUnqualifiedAndValue();
  testNotArithmetic();
  testCompatible();
  testPromotedParams();
  testComposite();
  testDeepComposite();
  testVariablyModified();
  testFolded();
  testPrint();
  testDeep();
  TEST_PASS();
  return 0;
}
