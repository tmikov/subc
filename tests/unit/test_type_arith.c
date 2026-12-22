/// \file test_type_arith.c
/// Unit tests for the arithmetic of types: the widths and signedness of the integer kinds, the
/// classification of types, the integer promotions of ordinary operands and of bit-fields, and
/// the usual arithmetic conversions with `_Complex`, `__int128` and typedef sugar, on the four
/// targets. The expected results were measured with Clang 18 (`_Generic` and the types its
/// diagnostics print).

#include "Type.h"

#include "test_common.h"

#include <string.h>

/// The four targets.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// A type table over one target, with a string table for the names the tests give.
typedef struct ArithFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs and tags.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
  /// The name of the target, for failure messages.
  const char *targetName;
} ArithFixture;

/// Start a fixture on the target named \p targetName.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
static void ArithFixture_init(ArithFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
  f->targetName = targetName;
}

/// Free a fixture.
///
/// \param f The fixture.
static void ArithFixture_done(ArithFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType B(ArithFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param f The fixture.
/// \param kind A real floating or integer kind.
/// \return the complex type of that element kind.
static QualType C(ArithFixture *f, TypeKind kind) {
  return TypeTable_complex(&f->tt, kind);
}

/// \param f The fixture.
/// \param text The name of the typedef.
/// \param underlying The type it stands for.
/// \return the typedef.
static QualType td(ArithFixture *f, const char *text, QualType underlying) {
  const UniqString *n = StringTable_getString(&f->strings, StringRef_fromCString(text));
  return TypeTable_typedef(&f->tt, n, underlying, 0);
}

/// \param f The fixture.
/// \param negative Whether the enumeration has the constant -1 (else 1).
/// \param big Whether it also has the constant 2^32.
/// \param packed Whether it is packed.
/// \return a complete enumeration: compatible type `unsigned int`, `int`, `unsigned long`,
///   `long`, or for a packed one `unsigned char` or `signed char`.
static QualType makeEnum(ArithFixture *f, bool negative, bool big, bool packed) {
  EnumValue values[2] = {
      {negative ? UINT64_MAX : 1, negative ? UINT64_MAX : 0, false, false},
      {UINT64_C(1) << 32, 0, false, false},
  };
  QualType types[2];
  EnumValue converted[2];
  StringBuffer warning;
  StringBuffer_init(&warning);
  QualType en = TypeTable_newEnum(&f->tt, NULL);
  TypeTable_completeEnum(&f->tt, en, values, big ? 2 : 1, packed, 0, types, converted, &warning);
  StringBuffer_done(&warning);
  return en;
}

/// Check that \p got is exactly \p expected, typedef sugar and qualifiers included.
///
/// \param f The fixture.
/// \param got The type computed.
/// \param expected The type expected.
/// \param what What was computed.
/// \param line The line of the check.
static void
expectType(ArithFixture *f, QualType got, QualType expected, const char *what, int line) {
  if (QualType_equals(got, expected))
    return;
  StringBuffer g, e;
  StringBuffer_init(&g);
  StringBuffer_init(&e);
  QualType_printQuoted(got, &g);
  QualType_printQuoted(expected, &e);
  printf(
      "FAIL: line %d: %s on %s: got %s, expected %s\n", line, what, f->targetName, g.data, e.data);
  exit(1);
}

/// Check a type, sugar included.
#define EXPECT_TYPE(f, got, expected, what) expectType((f), (got), (expected), (what), __LINE__)

/// Check TypeTable_usualArithmetic() of \p a and \p b, in both orders.
#define EXPECT_UAC(f, a, b, expected, what)                                                       \
  do {                                                                                            \
    expectType((f), TypeTable_usualArithmetic(&(f)->tt, (a), (b)), (expected), (what), __LINE__); \
    expectType((f), TypeTable_usualArithmetic(&(f)->tt, (b), (a)), (expected), (what), __LINE__); \
  } while (0)

/// The widths and signedness of the integer kinds.
static void testKinds(ArithFixture *f) {
  const TypeTable *tt = &f->tt;
  TEST_ASSERT(TypeTable_intWidth(tt, TY_BOOL) == 1, "_Bool has 1 value bit");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_CHAR) == 8, "char");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_SCHAR) == 8, "signed char");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_UCHAR) == 8, "unsigned char");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_SHORT) == 16, "short");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_USHORT) == 16, "unsigned short");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_INT) == 32, "int");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_UINT) == 32, "unsigned int");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_LONG) == 64, "long");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_ULONG) == 64, "unsigned long");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_LLONG) == 64, "long long");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_ULLONG) == 64, "unsigned long long");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_INT128) == 128, "__int128");
  TEST_ASSERT(TypeTable_intWidth(tt, TY_UINT128) == 128, "unsigned __int128");

  bool charUnsigned = strcmp(f->targetName, "aarch64-linux-gnu") == 0;
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_CHAR) == charUnsigned, "plain char per target");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_BOOL), "_Bool is unsigned");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_SCHAR), "signed char");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_UCHAR), "unsigned char");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_SHORT), "short");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_USHORT), "unsigned short");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_INT), "int");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_UINT), "unsigned int");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_LONG), "long");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_ULONG), "unsigned long");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_LLONG), "long long");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_ULLONG), "unsigned long long");
  TEST_ASSERT(!TypeTable_isUnsignedKind(tt, TY_INT128), "__int128");
  TEST_ASSERT(TypeTable_isUnsignedKind(tt, TY_UINT128), "unsigned __int128");
}

/// QualType_isIntegerType(), QualType_isRealFloatingType() and QualType_isArithmeticType().
static void testClassify(ArithFixture *f) {
  for (TypeKind k = TY_BOOL; k <= TY_UINT128; ++k) {
    TEST_ASSERT(QualType_isIntegerType(B(f, k)), "an integer kind is an integer type");
    TEST_ASSERT(!QualType_isRealFloatingType(B(f, k)), "an integer kind is not floating");
    TEST_ASSERT(QualType_isArithmeticType(B(f, k)), "an integer kind is arithmetic");
  }
  for (TypeKind k = TY_FLOAT; k <= TY_LDOUBLE; ++k) {
    TEST_ASSERT(!QualType_isIntegerType(B(f, k)), "a floating kind is not an integer type");
    TEST_ASSERT(QualType_isRealFloatingType(B(f, k)), "a floating kind is real floating");
    TEST_ASSERT(QualType_isArithmeticType(B(f, k)), "a floating kind is arithmetic");
    TEST_ASSERT(!QualType_isIntegerType(C(f, k)), "a complex type is not an integer type");
    TEST_ASSERT(!QualType_isRealFloatingType(C(f, k)), "a complex type is not real floating");
    TEST_ASSERT(QualType_isArithmeticType(C(f, k)), "a complex type is arithmetic");
  }
  TEST_ASSERT(QualType_isRealFloatingType(B(f, TY_FLOAT16)), "_Float16 is real floating");
  TEST_ASSERT(!QualType_isIntegerType(B(f, TY_FLOAT16)), "_Float16 is not an integer type");
  TEST_ASSERT(QualType_isArithmeticType(C(f, TY_FLOAT16)), "_Complex _Float16 is arithmetic");
  TEST_ASSERT(!QualType_isRealFloatingType(C(f, TY_FLOAT16)), "_Complex _Float16 is complex");
  QualType blk = TypeTable_blockPointer(
      &f->tt, TypeTable_function(&f->tt, B(f, TY_VOID), NULL, 0, false, true));
  TEST_ASSERT(!QualType_isArithmeticType(blk), "a block pointer is not arithmetic");
  TEST_ASSERT(QualType_isArithmeticType(C(f, TY_INT)), "_Complex int is arithmetic");
  TEST_ASSERT(!QualType_isIntegerType(C(f, TY_INT)), "_Complex int is not an integer type");

  QualType voidT = B(f, TY_VOID);
  TEST_ASSERT(!QualType_isIntegerType(voidT), "void");
  TEST_ASSERT(!QualType_isArithmeticType(voidT), "void");
  QualType ptr = TypeTable_pointer(&f->tt, B(f, TY_INT));
  TEST_ASSERT(!QualType_isIntegerType(ptr), "a pointer is not an integer type");
  TEST_ASSERT(!QualType_isArithmeticType(ptr), "a pointer is not arithmetic");
  QualType rec = TypeTable_newRecord(&f->tt, false, NULL);
  TEST_ASSERT(!QualType_isArithmeticType(rec), "a structure is not arithmetic");

  QualType en = makeEnum(f, false, false, false);
  TEST_ASSERT(QualType_isIntegerType(en), "a complete enumeration is an integer type");
  TEST_ASSERT(QualType_isArithmeticType(en), "a complete enumeration is arithmetic");
  QualType incomplete = TypeTable_newEnum(&f->tt, NULL);
  TEST_ASSERT(!QualType_isIntegerType(incomplete), "an incomplete enumeration is not");
  TEST_ASSERT(!QualType_isArithmeticType(incomplete), "an incomplete enumeration is not");

  QualType ci = QualType_withQuals(td(f, "I", B(f, TY_INT)), QUAL_CONST);
  TEST_ASSERT(QualType_isIntegerType(ci), "const I is an integer type");
  QualType d = td(f, "D", B(f, TY_DOUBLE));
  TEST_ASSERT(QualType_isRealFloatingType(d), "D is real floating");
  QualType al = TypeTable_typedef(
      &f->tt, StringTable_getString(&f->strings, StringRef_fromCString("A8")), B(f, TY_INT), 8);
  TEST_ASSERT(QualType_isIntegerType(al), "an aligned typedef of int is an integer type");
}

/// TypeTable_promote() of every integer kind, of enumerations and of other types.
static void testPromote(ArithFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = B(f, TY_INT);
  for (TypeKind k = TY_BOOL; k <= TY_USHORT; ++k)
    EXPECT_TYPE(f, TypeTable_promote(tt, B(f, k)), intT, "a kind below int becomes int");
  for (TypeKind k = TY_INT; k <= TY_LDOUBLE; ++k)
    EXPECT_TYPE(f, TypeTable_promote(tt, B(f, k)), B(f, k), "int and above are unchanged");
  EXPECT_TYPE(f, TypeTable_promote(tt, C(f, TY_FLOAT)), C(f, TY_FLOAT), "_Complex float");
  EXPECT_TYPE(f, TypeTable_promote(tt, C(f, TY_CHAR)), C(f, TY_CHAR), "_Complex char");
  QualType ptr = TypeTable_pointer(tt, B(f, TY_SHORT));
  EXPECT_TYPE(f, TypeTable_promote(tt, ptr), ptr, "a pointer is unchanged");

  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, makeEnum(f, false, false, false)),
      B(f, TY_UINT),
      "enum {1}: unsigned int");
  EXPECT_TYPE(f, TypeTable_promote(tt, makeEnum(f, true, false, false)), intT, "enum {-1}: int");
  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, makeEnum(f, false, true, false)),
      B(f, TY_ULONG),
      "enum {1, 2^32}: unsigned long");
  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, makeEnum(f, true, true, false)),
      B(f, TY_LONG),
      "enum {-1, 2^32}: long");
  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, makeEnum(f, false, false, true)),
      intT,
      "packed enum {1} (unsigned char): int");
  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, makeEnum(f, true, false, true)),
      intT,
      "packed enum {-1} (signed char): int");

  // Typedef sugar and qualifiers stay when nothing is promoted, and go when the type changes.
  QualType i = td(f, "I", intT);
  EXPECT_TYPE(f, TypeTable_promote(tt, i), i, "I stays I");
  QualType ci = QualType_withQuals(i, QUAL_CONST);
  EXPECT_TYPE(f, TypeTable_promote(tt, ci), ci, "const I stays const I");
  QualType l = td(f, "L", B(f, TY_LONG));
  EXPECT_TYPE(f, TypeTable_promote(tt, l), l, "L stays L");
  QualType s = td(f, "S", B(f, TY_SHORT));
  EXPECT_TYPE(f, TypeTable_promote(tt, s), intT, "S (short) becomes int");
  EXPECT_TYPE(
      f,
      TypeTable_promote(tt, QualType_withQuals(B(f, TY_UCHAR), QUAL_VOLATILE)),
      intT,
      "volatile unsigned char becomes int");
  QualType te = td(f, "TE", makeEnum(f, false, false, false));
  EXPECT_TYPE(f, TypeTable_promote(tt, te), B(f, TY_UINT), "TE (enum {1}) becomes unsigned int");
}

/// A bit-field and the type Clang gives it as an operand.
typedef struct BitFieldRow {
  /// The declared type's kind.
  TypeKind kind;
  /// The width.
  unsigned width;
  /// The kind of the promoted type.
  TypeKind promoted;
} BitFieldRow;

/// The measured bit-field promotions of the integer kinds.
static const BitFieldRow kBitFieldRows[] = {
    {TY_BOOL, 1, TY_INT},          {TY_CHAR, 7, TY_INT},       {TY_SCHAR, 8, TY_INT},
    {TY_UCHAR, 8, TY_INT},         {TY_SHORT, 15, TY_INT},     {TY_SHORT, 16, TY_INT},
    {TY_USHORT, 16, TY_INT},       {TY_USHORT, 15, TY_INT},    {TY_INT, 1, TY_INT},
    {TY_INT, 31, TY_INT},          {TY_INT, 32, TY_INT},       {TY_UINT, 1, TY_INT},
    {TY_UINT, 31, TY_INT},         {TY_UINT, 32, TY_UINT},     {TY_LONG, 1, TY_INT},
    {TY_LONG, 31, TY_INT},         {TY_LONG, 32, TY_INT},      {TY_LONG, 33, TY_LONG},
    {TY_LONG, 64, TY_LONG},        {TY_ULONG, 1, TY_INT},      {TY_ULONG, 31, TY_INT},
    {TY_ULONG, 32, TY_UINT},       {TY_ULONG, 33, TY_ULONG},   {TY_ULONG, 64, TY_ULONG},
    {TY_LLONG, 31, TY_INT},        {TY_LLONG, 32, TY_INT},     {TY_LLONG, 33, TY_LLONG},
    {TY_ULLONG, 31, TY_INT},       {TY_ULLONG, 32, TY_UINT},   {TY_ULLONG, 33, TY_ULLONG},
    {TY_INT128, 1, TY_INT},        {TY_INT128, 32, TY_INT},    {TY_INT128, 33, TY_INT128},
    {TY_INT128, 64, TY_INT128},    {TY_INT128, 65, TY_INT128}, {TY_INT128, 128, TY_INT128},
    {TY_UINT128, 1, TY_INT},       {TY_UINT128, 32, TY_UINT},  {TY_UINT128, 33, TY_UINT128},
    {TY_UINT128, 128, TY_UINT128},
};

/// TypeTable_promoteBitField(), as Clang 18 promotes bit-fields on the four targets.
static void testPromoteBitField(ArithFixture *f) {
  TypeTable *tt = &f->tt;
  for (size_t i = 0; i < sizeof(kBitFieldRows) / sizeof(kBitFieldRows[0]); ++i) {
    const BitFieldRow *row = &kBitFieldRows[i];
    QualType got = TypeTable_promoteBitField(tt, B(f, row->kind), row->width);
    if (!QualType_equals(got, B(f, row->promoted))) {
      printf("  row %zu: kind %d, width %u\n", i, (int)row->kind, row->width);
      EXPECT_TYPE(f, got, B(f, row->promoted), "a bit-field");
    }
  }

  QualType eu = makeEnum(f, false, false, false);
  QualType ei = makeEnum(f, true, false, false);
  QualType eul = makeEnum(f, false, true, false);
  QualType el = makeEnum(f, true, true, false);
  QualType ep = makeEnum(f, false, false, true);
  QualType eps = makeEnum(f, true, false, true);
  QualType intT = B(f, TY_INT);
  QualType uintT = B(f, TY_UINT);
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eu, 1), intT, "enum {1}:1");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eu, 31), intT, "enum {1}:31");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eu, 32), uintT, "enum {1}:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, ei, 1), intT, "enum {-1}:1");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, ei, 32), intT, "enum {-1}:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eul, 1), intT, "enum {1, 2^32}:1");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eul, 32), uintT, "enum {1, 2^32}:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eul, 33), B(f, TY_ULONG), "enum {1, 2^32}:33");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eul, 64), B(f, TY_ULONG), "enum {1, 2^32}:64");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, el, 1), intT, "enum {-1, 2^32}:1");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, el, 32), intT, "enum {-1, 2^32}:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, el, 33), B(f, TY_LONG), "enum {-1, 2^32}:33");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, el, 64), B(f, TY_LONG), "enum {-1, 2^32}:64");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, ep, 1), intT, "packed enum {1}:1");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, ep, 8), intT, "packed enum {1}:8");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, eps, 8), intT, "packed enum {-1}:8");

  // Sugar stays when the type does not change: `I f:5`, `I f:32`, `U f:32` and `L f:40` keep
  // their typedef; `L f:10` becomes int.
  QualType i = td(f, "I", intT);
  QualType u = td(f, "U", uintT);
  QualType l = td(f, "L", B(f, TY_LONG));
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, i, 5), i, "I:5");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, i, 32), i, "I:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, u, 32), u, "U:32");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, u, 31), intT, "U:31");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, l, 40), l, "L:40");
  EXPECT_TYPE(f, TypeTable_promoteBitField(tt, l, 10), intT, "L:10");

#ifndef NDEBUG
  // The width is from 1 to that of the type, an enumeration's compatible type's.
  TEST_ASSERT_ABORTS_WITH(
      TypeTable_promoteBitField(tt, intT, 0), "a width from 1", "int f:0 is not a bit-field");
  TEST_ASSERT_ABORTS_WITH(
      TypeTable_promoteBitField(tt, intT, 33), "a width from 1", "int f:33 is too wide");
  TEST_ASSERT_ABORTS_WITH(
      TypeTable_promoteBitField(tt, B(f, TY_BOOL), 2), "a width from 1", "_Bool f:2 is too wide");
  TEST_ASSERT_ABORTS_WITH(
      TypeTable_promoteBitField(tt, ep, 9), "a width from 1", "packed enum {1}:9 is too wide");
#endif
}

/// TypeTable_usualArithmetic() of pairs of the arithmetic kinds.
static void testUsualArithmetic(ArithFixture *f) {
  // Integers (`1u + 1`, `1u + 1L`, ...: identical on the four targets).
  EXPECT_UAC(f, B(f, TY_INT), B(f, TY_UINT), B(f, TY_UINT), "int, unsigned int");
  EXPECT_UAC(f, B(f, TY_LONG), B(f, TY_UINT), B(f, TY_LONG), "long, unsigned int");
  EXPECT_UAC(f, B(f, TY_LLONG), B(f, TY_UINT), B(f, TY_LLONG), "long long, unsigned int");
  EXPECT_UAC(f, B(f, TY_LONG), B(f, TY_LLONG), B(f, TY_LLONG), "long, long long");
  EXPECT_UAC(f, B(f, TY_ULONG), B(f, TY_LLONG), B(f, TY_ULLONG), "unsigned long, long long");
  EXPECT_UAC(f, B(f, TY_LONG), B(f, TY_ULLONG), B(f, TY_ULLONG), "long, unsigned long long");
  EXPECT_UAC(f, B(f, TY_ULONG), B(f, TY_LONG), B(f, TY_ULONG), "unsigned long, long");
  EXPECT_UAC(f, B(f, TY_INT128), B(f, TY_ULLONG), B(f, TY_INT128), "__int128, ull");
  EXPECT_UAC(f, B(f, TY_INT128), B(f, TY_ULONG), B(f, TY_INT128), "__int128, unsigned long");
  EXPECT_UAC(f, B(f, TY_UINT128), B(f, TY_INT128), B(f, TY_UINT128), "u__int128, __int128");
  EXPECT_UAC(f, B(f, TY_UINT128), B(f, TY_LLONG), B(f, TY_UINT128), "u__int128, long long");
  EXPECT_UAC(f, B(f, TY_CHAR), B(f, TY_CHAR), B(f, TY_INT), "char, char");
  EXPECT_UAC(f, B(f, TY_BOOL), B(f, TY_BOOL), B(f, TY_INT), "_Bool, _Bool");
  EXPECT_UAC(f, B(f, TY_USHORT), B(f, TY_INT), B(f, TY_INT), "unsigned short, int");
  EXPECT_UAC(f, B(f, TY_UCHAR), B(f, TY_UINT), B(f, TY_UINT), "unsigned char, unsigned int");
  EXPECT_UAC(f, makeEnum(f, false, false, false), B(f, TY_INT), B(f, TY_UINT), "enum {1}, int");
  EXPECT_UAC(
      f,
      makeEnum(f, true, true, false),
      B(f, TY_UINT),
      B(f, TY_LONG),
      "enum {-1, 2^32}, unsigned int");

  // Real floating.
  EXPECT_UAC(f, B(f, TY_FLOAT), B(f, TY_LLONG), B(f, TY_FLOAT), "float, long long");
  EXPECT_UAC(f, B(f, TY_DOUBLE), B(f, TY_FLOAT), B(f, TY_DOUBLE), "double, float");
  EXPECT_UAC(f, B(f, TY_LDOUBLE), B(f, TY_DOUBLE), B(f, TY_LDOUBLE), "long double, double");
  EXPECT_UAC(f, B(f, TY_DOUBLE), B(f, TY_UINT128), B(f, TY_DOUBLE), "double, u__int128");

  // _Float16 ranks below float (Clang 18 with `_Generic`, identical on the four targets).
  EXPECT_UAC(f, B(f, TY_FLOAT16), B(f, TY_FLOAT16), B(f, TY_FLOAT16), "_Float16, _Float16");
  EXPECT_UAC(f, B(f, TY_FLOAT16), B(f, TY_INT), B(f, TY_FLOAT16), "_Float16, int");
  EXPECT_UAC(f, B(f, TY_LLONG), B(f, TY_FLOAT16), B(f, TY_FLOAT16), "long long, _Float16");
  EXPECT_UAC(f, B(f, TY_FLOAT16), B(f, TY_CHAR), B(f, TY_FLOAT16), "_Float16, char");
  EXPECT_UAC(f, B(f, TY_FLOAT16), B(f, TY_FLOAT), B(f, TY_FLOAT), "_Float16, float");
  EXPECT_UAC(f, B(f, TY_DOUBLE), B(f, TY_FLOAT16), B(f, TY_DOUBLE), "double, _Float16");
  EXPECT_UAC(f, C(f, TY_FLOAT16), B(f, TY_FLOAT16), C(f, TY_FLOAT16), "_C _Float16, _Float16");
  EXPECT_UAC(f, B(f, TY_FLOAT16), C(f, TY_FLOAT), C(f, TY_FLOAT), "_Float16, float _Complex");
  EXPECT_UAC(f, C(f, TY_FLOAT16), B(f, TY_FLOAT), C(f, TY_FLOAT), "_C _Float16, float");
  EXPECT_UAC(f, C(f, TY_FLOAT16), B(f, TY_INT), C(f, TY_FLOAT16), "_C _Float16, int");
  EXPECT_UAC(f, C(f, TY_INT), B(f, TY_FLOAT16), C(f, TY_FLOAT16), "int _C, _Float16");

  // Complex: the common real type, complex if either is.
  EXPECT_UAC(f, C(f, TY_DOUBLE), B(f, TY_FLOAT), C(f, TY_DOUBLE), "double _Complex, float");
  EXPECT_UAC(f, C(f, TY_FLOAT), B(f, TY_LDOUBLE), C(f, TY_LDOUBLE), "float _Complex, ldouble");
  EXPECT_UAC(f, C(f, TY_DOUBLE), C(f, TY_FLOAT), C(f, TY_DOUBLE), "double _C, float _C");
  EXPECT_UAC(f, C(f, TY_LDOUBLE), C(f, TY_DOUBLE), C(f, TY_LDOUBLE), "ldouble _C, double _C");
  EXPECT_UAC(f, C(f, TY_DOUBLE), B(f, TY_DOUBLE), C(f, TY_DOUBLE), "double _Complex, double");
  EXPECT_UAC(f, C(f, TY_FLOAT), B(f, TY_INT128), C(f, TY_FLOAT), "float _Complex, __int128");
  EXPECT_UAC(f, C(f, TY_DOUBLE), C(f, TY_INT), C(f, TY_DOUBLE), "double _C, int _C");

  // GNU complex integers: the elements are not promoted, a real integer operand is.
  EXPECT_UAC(f, C(f, TY_CHAR), C(f, TY_CHAR), C(f, TY_CHAR), "char _C, char _C");
  EXPECT_UAC(f, C(f, TY_CHAR), B(f, TY_CHAR), C(f, TY_INT), "char _C, char");
  EXPECT_UAC(f, C(f, TY_SHORT), C(f, TY_INT), C(f, TY_INT), "short _C, int _C");
  EXPECT_UAC(f, C(f, TY_UCHAR), C(f, TY_SCHAR), C(f, TY_UCHAR), "uchar _C, schar _C");
  EXPECT_UAC(f, C(f, TY_UINT), B(f, TY_LONG), C(f, TY_LONG), "unsigned _C, long");
  EXPECT_UAC(f, C(f, TY_CHAR), B(f, TY_BOOL), C(f, TY_INT), "char _C, _Bool");
  EXPECT_UAC(f, C(f, TY_INT), B(f, TY_FLOAT), C(f, TY_FLOAT), "int _C, float");
  EXPECT_UAC(f, C(f, TY_LLONG), B(f, TY_FLOAT), C(f, TY_FLOAT), "long long _C, float");
  EXPECT_UAC(f, C(f, TY_ULONG), C(f, TY_LLONG), C(f, TY_ULLONG), "ulong _C, long long _C");
}

/// The typedef sugar of TypeTable_usualArithmetic(): the type of the operand whose type is the
/// result, without its qualifiers; when both are, the sugar they share.
static void testUsualArithmeticSugar(ArithFixture *f) {
  TypeTable *tt = &f->tt;
  QualType intT = B(f, TY_INT);
  QualType i = td(f, "I", intT);
  QualType j = td(f, "J", i);
  QualType k = td(f, "K", intT);
  QualType l = td(f, "L", B(f, TY_LONG));
  QualType u = td(f, "U", B(f, TY_UINT));
  QualType s = td(f, "S", B(f, TY_SHORT));
  QualType ull = td(f, "ULL", B(f, TY_ULLONG));
  QualType ll = td(f, "LL", B(f, TY_LLONG));
  QualType cI = td(f, "CI", QualType_withQuals(intT, QUAL_CONST));
  QualType d = td(f, "D", B(f, TY_DOUBLE));
  QualType fl = td(f, "F", B(f, TY_FLOAT));
  QualType cxd = td(f, "CXD", C(f, TY_DOUBLE));
  QualType cxi = td(f, "CXI", C(f, TY_INT));

  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, i, i), i, "I + I");
  EXPECT_UAC(f, i, j, i, "I + J (J is I)");
  EXPECT_UAC(f, i, k, intT, "I + K");
  EXPECT_UAC(f, i, intT, intT, "I + int");
  EXPECT_UAC(f, i, l, l, "I + L");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, u, u), u, "U + U");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, l, l), l, "L + L");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, s, s), intT, "S + S");
  EXPECT_UAC(f, s, i, intT, "S + I (S becomes int)");
  EXPECT_UAC(f, ull, ll, ull, "ULL + LL");
  EXPECT_UAC(f, B(f, TY_LONG), ull, ull, "long + ULL");
  EXPECT_UAC(f, B(f, TY_INT128), ull, B(f, TY_INT128), "__int128 + ULL");
  QualType constI = QualType_withQuals(i, QUAL_CONST);
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, constI, constI), i, "const I + const I");
  EXPECT_UAC(f, QualType_withQuals(l, QUAL_CONST), intT, l, "const L + int");
  EXPECT_UAC(
      f,
      QualType_withQuals(B(f, TY_DOUBLE), QUAL_VOLATILE),
      intT,
      B(f, TY_DOUBLE),
      "volatile double + int");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cI, cI), intT, "CI + CI (CI is const int)");
  QualType constCI = td(f, "CJ", QualType_withQuals(i, QUAL_CONST));
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, constCI, constCI), i, "CJ + CJ (CJ is const I)");

  EXPECT_UAC(f, d, intT, d, "D + 1");
  EXPECT_UAC(f, d, fl, d, "D + F");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxd, intT), cxd, "CXD + 1");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxd, B(f, TY_FLOAT)), cxd, "CXD + 1.0f");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxd, d), cxd, "CXD + D");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxd, C(f, TY_FLOAT)), cxd, "CXD + float _C");
  EXPECT_TYPE(
      f, TypeTable_usualArithmetic(tt, cxd, B(f, TY_LDOUBLE)), C(f, TY_LDOUBLE), "CXD + 1.0L");
  EXPECT_TYPE(
      f,
      TypeTable_usualArithmetic(tt, C(f, TY_LDOUBLE), cxd),
      C(f, TY_LDOUBLE),
      "long double _C + CXD");
  // A complex type made from a real operand has no sugar (Clang prints `_Complex D`).
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, d, cxd), C(f, TY_DOUBLE), "D + CXD");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxi, d), C(f, TY_DOUBLE), "CXI + D");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxi, cxi), cxi, "CXI + CXI");
  EXPECT_TYPE(f, TypeTable_usualArithmetic(tt, cxi, intT), C(f, TY_INT), "CXI + 1");
}

/// The rows of each kind, on one target.
///
/// \param targetName The target.
static void testTarget(const char *targetName) {
  ArithFixture f;
  ArithFixture_init(&f, targetName);
  testKinds(&f);
  testClassify(&f);
  testPromote(&f);
  testPromoteBitField(&f);
  testUsualArithmetic(&f);
  testUsualArithmeticSugar(&f);
  ArithFixture_done(&f);
}

int test_type_arith_main(void) {
  for (unsigned i = 0; i < 4; ++i)
    testTarget(kTargetNames[i]);
  TEST_PASS();
  return 0;
}
