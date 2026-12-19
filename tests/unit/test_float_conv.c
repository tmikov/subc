/// \file test_float_conv.c
/// Unit tests for the conversions of floating constants, with the values Clang 18 gives (the
/// rows' bits were taken from Clang's static initializers): between formats with their halfway
/// cases and NaN payloads, from integers with the halfway cases of 128-bit values, and to
/// integers with Clang's saturation; and the integer-constant-expression test of a cast of a
/// floating literal.

#include "ConstValue.h"

#include "FloatFixture.h"
#include "test_common.h"

#include <string.h>

/// A conversion and what Clang 18 gives for it.
typedef struct ConvRow {
  /// The target.
  const char *target;
  /// The conversion, for failure messages.
  const char *expr;
  /// The kind of the operand's type.
  TypeKind from;
  /// The operand: an integer in decimal, or `f:` and a floating value's encoding.
  const char *value;
  /// The kind of the destination type.
  TypeKind to;
  /// The result, as \c value.
  const char *result;
  /// The problem.
  ConstProblem problem;
  /// Whether the conversion is undefined behaviour.
  bool undefined;
} ConvRow;

// clang-format off
static const ConvRow kConvRows[] = {
    {"x86_64-linux-gnu", "(float)(int)(16777217)", TY_INT, "16777217", TY_FLOAT, "f:4b800000",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(int)(16777219)", TY_INT, "16777219", TY_FLOAT, "f:4b800002",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(unsigned __int128)(((unsigned __int128)1 << 64) + 2049)",
     TY_UINT128, "18446744073709553665", TY_DOUBLE, "f:43f0000000000001", CONST_PROBLEM_NONE,
     false},
    {"x86_64-linux-gnu", "(double)(unsigned __int128)(((unsigned __int128)1 << 64) + 2048)",
     TY_UINT128, "18446744073709553664", TY_DOUBLE, "f:43f0000000000000", CONST_PROBLEM_NONE,
     false},
    {"x86_64-linux-gnu", "(double)(__int128)(((__int128)1 << 100) + ((__int128)1 << 47))",
     TY_INT128, "1267650600228229542234191560704", TY_DOUBLE, "f:4630000000000000",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(__int128)(((__int128)1 << 100) + ((__int128)1 << 47) + 1)",
     TY_INT128, "1267650600228229542234191560705", TY_DOUBLE, "f:4630000000000001",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(__int128)(((__int128)1 << 100) + ((__int128)3 << 47))",
     TY_INT128, "1267650600228229823709168271360", TY_DOUBLE, "f:4630000000000002",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(__int128)(-((__int128)1 << 100) - ((__int128)1 << 76))",
     TY_INT128, "-1267650675786093127411026624512", TY_FLOAT, "f:f1800000", CONST_PROBLEM_NONE,
     false},
    {"x86_64-linux-gnu", "(float)(unsigned __int128)(~(unsigned __int128)0)", TY_UINT128,
     "340282366920938463463374607431768211455", TY_FLOAT, "f:7f800000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(long double)(unsigned __int128)(~(unsigned __int128)0)", TY_UINT128,
     "340282366920938463463374607431768211455", TY_LDOUBLE, "f:407f8000000000000000",
     CONST_PROBLEM_NONE, false},
    {"aarch64-linux-gnu", "(long double)(unsigned __int128)(~(unsigned __int128)0)", TY_UINT128,
     "340282366920938463463374607431768211455", TY_LDOUBLE, "f:407f0000000000000000000000000000",
     CONST_PROBLEM_NONE, false},
    {"aarch64-linux-gnu",
     "(long double)(__int128)(-(((__int128)1 << 120) + ((__int128)1 << 7) + 1))", TY_INT128,
     "-1329227995784915872903807060280344705", TY_LDOUBLE, "f:c0770000000000000000000000000001",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(__int128)((__int128)1 << 127)", TY_INT128,
     "-170141183460469231731687303715884105728", TY_FLOAT, "f:ff000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu",
     "(long double)(((unsigned __int128)0x8000000000000001 << 64) + 0x8000000000000000)",
     TY_UINT128, "170141183460469231759357419826448433152", TY_LDOUBLE, "f:407e8000000000000002",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu",
     "(long double)(((unsigned __int128)0x8000000000000001 << 64) + 0x7fffffffffffffff)",
     TY_UINT128, "170141183460469231759357419826448433151", TY_LDOUBLE, "f:407e8000000000000001",
     CONST_PROBLEM_NONE, false},
    {"aarch64-linux-gnu",
     "(long double)(unsigned __int128)(((unsigned __int128)0x8000000000000001 << 64) + 0xc000)",
     TY_UINT128, "170141183460469231750134047789593706496", TY_LDOUBLE,
     "f:407e0000000000000002000000000002", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(long double)(unsigned long)(~0UL)", TY_ULONG, "18446744073709551615",
     TY_LDOUBLE, "f:403effffffffffffffff", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(__DBL_MIN__)", TY_DOUBLE, "f:0010000000000000", TY_FLOAT,
     "f:00000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(0x1.000001p0)", TY_DOUBLE, "f:3ff0000010000000", TY_FLOAT,
     "f:3f800000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(0x1.0000010000001p0)", TY_DOUBLE, "f:3ff0000010000001",
     TY_FLOAT, "f:3f800001", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(-1e300)", TY_DOUBLE, "f:fe37e43c8800759c", TY_FLOAT,
     "f:ff800000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(0x1p-149)", TY_DOUBLE, "f:36a0000000000000", TY_FLOAT,
     "f:00000001", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(0x1p-150)", TY_DOUBLE, "f:3690000000000000", TY_FLOAT,
     "f:00000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(long double)(__LDBL_MAX__)", TY_LDOUBLE,
     "f:7ffeffffffffffffffff", TY_DOUBLE, "f:7ff0000000000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(long double)(0x1.00000000000008p0L)", TY_LDOUBLE,
     "f:3fff8000000000000400", TY_DOUBLE, "f:3ff0000000000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(long double)(__LDBL_DENORM_MIN__)", TY_LDOUBLE,
     "f:00000000000000000001", TY_FLOAT, "f:00000000", CONST_PROBLEM_NONE, false},
    {"aarch64-linux-gnu", "(double)(long double)(0x1.00000000000008p0L)", TY_LDOUBLE,
     "f:3fff0000000000000800000000000000", TY_DOUBLE, "f:3ff0000000000000", CONST_PROBLEM_NONE,
     false},
    {"aarch64-linux-gnu", "(double)(long double)(0x1.000000000000080000000001p0L)", TY_LDOUBLE,
     "f:3fff0000000000000800000000010000", TY_DOUBLE, "f:3ff0000000000001", CONST_PROBLEM_NONE,
     false},
    {"x86_64-linux-gnu", "(long double)(float)(-__FLT_DENORM_MIN__)", TY_FLOAT, "f:80000001",
     TY_LDOUBLE, "f:bf6a8000000000000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(__builtin_nan(\"0x123456789\"))", TY_DOUBLE,
     "f:7ff8000123456789", TY_FLOAT, "f:7fc00009", CONST_PROBLEM_NONE, false},
    {"arm64-apple-macos", "(double)(long double)(__builtin_nansl(\"0x5\"))", TY_LDOUBLE,
     "f:7ff0000000000005", TY_DOUBLE, "f:7ff0000000000005", CONST_PROBLEM_NONE, false},
    {"arm64-apple-macos", "(long double)(double)(-__builtin_nan(\"0x6\"))", TY_DOUBLE,
     "f:fff8000000000006", TY_LDOUBLE, "f:fff8000000000006", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(float)(double)(-__builtin_nans(\"0x3\"))", TY_DOUBLE,
     "f:fff0000000000003", TY_FLOAT, "f:ffc00000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(float)(__builtin_nanf(\"0x2abcd\"))", TY_FLOAT, "f:7fc2abcd",
     TY_DOUBLE, "f:7ff85579a0000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(long double)(float)(-__builtin_nansf(\"0x1\"))", TY_FLOAT, "f:ff800001",
     TY_LDOUBLE, "f:ffffc000010000000000", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(double)(long double)(__builtin_nanl(\"0x3fffffffffffffff\"))",
     TY_LDOUBLE, "f:7fffffffffffffffffff", TY_DOUBLE, "f:7fffffffffffffff", CONST_PROBLEM_NONE,
     false},
    {"aarch64-linux-gnu",
     "(float)(long double)(-__builtin_nanl(\"0x7654321fedcba9876543210fedcb\"))", TY_LDOUBLE,
     "f:fffff654321fedcba9876543210fedcb", TY_FLOAT, "f:fffb2a19", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(int)(double)(1e10)", TY_DOUBLE, "f:4202a05f20000000", TY_INT,
     "2147483647", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(int)(double)(-1e10)", TY_DOUBLE, "f:c202a05f20000000", TY_INT,
     "-2147483648", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(unsigned)(double)(-1.0)", TY_DOUBLE, "f:bff0000000000000", TY_UINT, "0",
     CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(unsigned)(double)(-0.5)", TY_DOUBLE, "f:bfe0000000000000", TY_UINT, "0",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(int)(double)(__builtin_nan(\"\"))", TY_DOUBLE, "f:7ff8000000000000",
     TY_INT, "0", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(int)(double)(-__builtin_inf())", TY_DOUBLE, "f:fff0000000000000", TY_INT,
     "-2147483648", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(__int128)(double)(1e40)", TY_DOUBLE, "f:483d6329f1c35ca5", TY_INT128,
     "170141183460469231731687303715884105727", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(__int128)(double)(-1e40)", TY_DOUBLE, "f:c83d6329f1c35ca5", TY_INT128,
     "-170141183460469231731687303715884105728", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(unsigned __int128)(double)(1e38)", TY_DOUBLE, "f:47d2ced32a16a1b1",
     TY_UINT128, "99999999999999997748809823456034029568", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(unsigned __int128)(double)(0x1p128)", TY_DOUBLE, "f:47f0000000000000",
     TY_UINT128, "340282366920938463463374607431768211455", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(__int128)(double)(-0x1p127)", TY_DOUBLE, "f:c7e0000000000000", TY_INT128,
     "-170141183460469231731687303715884105728", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(_Bool)(double)(0.5)", TY_DOUBLE, "f:3fe0000000000000", TY_BOOL, "1",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(_Bool)(double)(__builtin_nan(\"\"))", TY_DOUBLE, "f:7ff8000000000000",
     TY_BOOL, "1", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(_Bool)(double)(-0.0)", TY_DOUBLE, "f:8000000000000000", TY_BOOL, "0",
     CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(int)(double)(-2147483648.5)", TY_DOUBLE, "f:c1e0000000100000", TY_INT,
     "-2147483648", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(int)(double)(-2147483649.0)", TY_DOUBLE, "f:c1e0000000200000", TY_INT,
     "-2147483648", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(int)(double)(2147483647.9)", TY_DOUBLE, "f:41dffffffff9999a", TY_INT,
     "2147483647", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(unsigned char)(double)(300.0)", TY_DOUBLE, "f:4072c00000000000",
     TY_UCHAR, "255", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(signed char)(double)(-129.0)", TY_DOUBLE, "f:c060200000000000", TY_SCHAR,
     "-128", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(long)(double)(-0x1p63)", TY_DOUBLE, "f:c3e0000000000000", TY_LONG,
     "-9223372036854775808", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(unsigned long)(double)(0x1p64)", TY_DOUBLE, "f:43f0000000000000",
     TY_ULONG, "18446744073709551615", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(long long)(long double)(-0x1.fffffffffffffffep62L)", TY_LDOUBLE,
     "f:c03dffffffffffffffff", TY_LLONG, "-9223372036854775807", CONST_PROBLEM_NONE, false},
    {"x86_64-linux-gnu", "(long long)(long double)(__LDBL_MAX__)", TY_LDOUBLE,
     "f:7ffeffffffffffffffff", TY_LLONG, "9223372036854775807", CONST_PROBLEM_FLOAT_RANGE, true},
    {"x86_64-linux-gnu", "(int)(float)(__FLT_DENORM_MIN__)", TY_FLOAT, "f:00000001", TY_INT, "0",
     CONST_PROBLEM_NONE, false},
    {"aarch64-linux-gnu", "(__int128)(long double)(-0x1.ffffffffffffffffffffffffffffp125L)",
     TY_LDOUBLE, "f:c07cffffffffffffffffffffffffffff", TY_INT128,
     "-85070591730234615865843651857942044672", CONST_PROBLEM_NONE, false},
};
// clang-format on

/// \param f The fixture.
/// \param kind A kind.
/// \return whether this host folds the type of that kind on the fixture's target.
static bool canFoldKind(FloatFixture *f, TypeKind kind) {
  QualType t = TypeTable_builtin(&f->tt, kind);
  return !QualType_isRealFloatingType(t) || ConstFloat_canFold(ConstValue_floatFormat(&f->tt, t));
}

/// Each conversion row on its target, where this host folds the types; elsewhere the
/// conversion gives an unknown value naming the type whose format the host lacks.
static void testConversions(void) {
  unsigned run = 0, unknown = 0;
  for (size_t i = 0; i < COUNT_OF(kConvRows); ++i) {
    const ConvRow *r = &kConvRows[i];
    FloatFixture f;
    FloatFixture_init(&f, r->target);
    ConstValue v = FloatFixture_value(&f, r->from, r->value), out;
    ConstDetail d;
    ConstProblem p = ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, r->to), &out, &d);
    if (!canFoldKind(&f, r->from) || !canFoldKind(&f, r->to)) {
      FloatFixture_expectUnknown(
          p, &d, &out, r->to, canFoldKind(&f, r->from) ? r->to : r->from, r->expr);
      ++unknown;
      FloatFixture_done(&f);
      continue;
    }
    ++run;
    bool isFloat = strncmp(r->result, "f:", 2) == 0;
    Int128 got = isFloat ? FloatFixture_bitsOf(&out) : ConstValue_int(&out);
    Int128 expected = isFloat ? FloatFixture_hex(r->result + 2) : FloatFixture_dec(r->result);
    bool ok = p == r->problem && d.problem == p && d.hasValue && d.undefined == r->undefined &&
        QualType_kind(out.type) == r->to && Int128_ucmp(got, expected) == 0;
    if (!ok) {
      char text[40];
      FloatFixture_writeHex(got, text);
      printf("  %s: %s: got %s problem %d\n", r->target, r->expr, text, (int)p);
    }
    TEST_ASSERT(ok, "the conversion gives Clang's value and problem");
    if (p == CONST_PROBLEM_FLOAT_RANGE) {
      TEST_ASSERT(
          Int128_ucmp(ConstFloat_toBits(&d.floatValue), FloatFixture_bitsOf(&v)) == 0,
          "the detail keeps the floating value");
    }
    FloatFixture_done(&f);
  }
  printf("  %u conversion rows run, %u not foldable on this host\n", run, unknown);
}

/// The integer-constant-expression test of a cast of a floating literal: the literal truncated
/// toward zero in the range of the type, `_Bool` an unsigned type of one bit.
static void testLiteralFitsInteger(void) {
  static const struct {
    const char *target;
    const char *value;
    TypeKind to;
    bool fits;
  } kRows[] = {
      {"x86_64-linux-gnu", "3fe0000000000000", TY_BOOL, true}, // 0.5
      {"x86_64-linux-gnu", "3ff8000000000000", TY_BOOL, true}, // 1.5
      {"x86_64-linux-gnu", "4000000000000000", TY_BOOL, false}, // 2.0
      {"x86_64-linux-gnu", "bfe0000000000000", TY_BOOL, true}, // -0.5
      {"x86_64-linux-gnu", "4202a05f20000000", TY_INT, false}, // 1e10
      {"x86_64-linux-gnu", "c1e0000000100000", TY_INT, true}, // -2147483648.5
      {"x86_64-linux-gnu", "c1e0000000200000", TY_INT, false}, // -2147483649.0
      {"x86_64-linux-gnu", "bfe0000000000000", TY_UINT, true}, // -0.5
      {"x86_64-linux-gnu", "bff0000000000000", TY_UINT, false}, // -1.0
      {"x86_64-linux-gnu", "7ff8000000000000", TY_INT, false}, // NaN
      {"x86_64-linux-gnu", "7ff0000000000000", TY_LLONG, false}, // inf
      {"x86_64-linux-gnu", "405fe00000000000", TY_CHAR, true}, // 127.5
      {"x86_64-linux-gnu", "4060000000000000", TY_CHAR, false}, // 128.0
      {"aarch64-linux-gnu", "406ff00000000000", TY_CHAR, true}, // 255.5
      {"aarch64-linux-gnu", "4070000000000000", TY_CHAR, false}, // 256.0
      {"aarch64-linux-gnu", "bfeccccccccccccd", TY_CHAR, true}, // -0.9
      {"aarch64-linux-gnu", "bff0000000000000", TY_CHAR, false}, // -1.0
  };
  for (size_t i = 0; i < COUNT_OF(kRows); ++i) {
    FloatFixture f;
    FloatFixture_init(&f, kRows[i].target);
    ConstValue v = FloatFixture_float(&f, TY_DOUBLE, kRows[i].value);
    bool fits =
        ConstValue_floatLiteralFitsInteger(&f.tt, &v, TypeTable_builtin(&f.tt, kRows[i].to));
    if (fits != kRows[i].fits)
      printf("  row %zu: %s\n", i, kRows[i].value);
    TEST_ASSERT(fits == kRows[i].fits, "the literal fits or not");
    FloatFixture_done(&f);
  }
}

int test_float_conv_main(void) {
  testConversions();
  testLiteralFitsInteger();
  TEST_PASS();
  return 0;
}
