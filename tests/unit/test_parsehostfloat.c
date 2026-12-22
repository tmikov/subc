/// \file test_parsehostfloat.c
/// Unit tests for ParseHostFloat module.

#include "ParseHostFloat.h"

#include "ConstValue.h"
#include "FloatFixture.h"
#include "TestSourceMgr.h"
#include "test_common.h"
#include "xmalloc.h"

#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// This file changes the floating-point environment, which C11 7.6.1 allows only with FENV_ACCESS
// on. GCC does not implement the pragma; it gets -frounding-math instead (see CMakeLists.txt).
#if !defined(__GNUC__) || defined(__clang__)
#pragma STDC FENV_ACCESS ON
#endif

/// The names of the floating types, indexed by ParsedFloatKind.
static const char *const kTypeNames[] =
    {[PARSED_FLOAT] = "float", [PARSED_DOUBLE] = "double", [PARSED_LDOUBLE] = "long double"};

/// The limits of the formats in Clang's literal-range warnings, indexed by TargetFloatFormat:
/// the largest finite value, then the smallest subnormal one.
static const char *const kLimits[][2] = {
    [TARGET_FLOAT_IEEE_SINGLE] = {"3.40282347E+38", "1.40129846E-45"},
    [TARGET_FLOAT_IEEE_DOUBLE] = {"1.7976931348623157E+308", "4.9406564584124654E-324"},
    [TARGET_FLOAT_X87_EXTENDED] = {"1.18973149535723176502E+4932", "3.64519953188247460253E-4951"},
    [TARGET_FLOAT_IEEE_QUAD] =
        {"1.18973149535723176508575932662800702E+4932",
         "6.47517511943802511092443895822764655E-4966"},
    [TARGET_FLOAT_IEEE_HALF] = {"65504", "5.9605E-8"},
};

/// \param kind A host type.
/// \return its format on this host, which must be one of the four.
static TargetFloatFormat hostFormatOf(ParsedFloatKind kind) {
  if (kind == PARSED_FLOAT)
    return TARGET_FLOAT_IEEE_SINGLE;
  if (kind == PARSED_DOUBLE || LDBL_MANT_DIG == 53)
    return TARGET_FLOAT_IEEE_DOUBLE;
  TEST_ASSERT(LDBL_MANT_DIG == 64 || LDBL_MANT_DIG == 113, "long double has a known format");
  return LDBL_MANT_DIG == 64 ? TARGET_FLOAT_X87_EXTENDED : TARGET_FLOAT_IEEE_QUAD;
}

/// Parse a literal into the host's format of the type its suffix gives, as the token stream
/// does: its form checked first, then its value parsed, reporting errors and warnings once.
///
/// \param sm The source manager.
/// \param range The literal.
/// \param kind Receives the type of its suffix (PARSED_DOUBLE on error).
/// \param out Receives the value; +0 of binary64 on error.
/// \return whether the parse succeeded.
static bool parseBySuffix(SourceMgr *sm, SMRange range, ParsedFloatKind *kind, ConstFloat *out) {
  if (!ParseHostFloat_validate(sm, range, kind))
    return ParseHostFloat_parseAs(sm, range, TARGET_FLOAT_IEEE_DOUBLE, NULL, false, out);
  return ParseHostFloat_parseAs(sm, range, hostFormatOf(*kind), kTypeNames[*kind], true, out);
}

/// \param f A zero, a finite value or an infinity, of the host's format of a host type.
/// \return its value in the host's `long double`, which holds it exactly.
static long double hostValue(const ConstFloat *f) {
  long double v = 0;
  switch (f->cls) {
  case CONST_FLOAT_ZERO:
    break;
  case CONST_FLOAT_INF:
    v = (long double)INFINITY;
    break;
  case CONST_FLOAT_FINITE:
    // Each half fits the precision, and so does their sum.
    v = ldexpl(
        ldexpl((long double)f->significand.hi, 64) + (long double)f->significand.lo, f->exponent);
    break;
  default:
    TEST_ASSERT(false, "a zero, a finite value or an infinity");
  }
  return f->negative ? -v : v;
}

/// Helper macro to test floating-point parsing with expected success: the literal is parsed into
/// the host's format of the type of its suffix, and its value must be exactly \p expected_value
/// converted to that type, which the host compiler rounds correctly just like the C library.
#define TEST_PARSE_FLOAT_SUCCESS(source, expected_kind, expected_value)                   \
  do {                                                                                    \
    TestSourceMgr tsm;                                                                    \
    TestSourceMgr_init(&tsm);                                                             \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                      \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                                   \
    ParsedFloatKind kind;                                                                 \
    ConstFloat cf;                                                                        \
    bool result = parseBySuffix(&tsm.sm, range, &kind, &cf);                              \
    TEST_ASSERT(result, "the parse should succeed");                                      \
    TEST_ASSERT(!TestSourceMgr_hasErrors(&tsm), "Should have no errors");                 \
    TEST_ASSERT(!TestSourceMgr_hasWarnings(&tsm), "Should have no warnings");             \
    TEST_ASSERT(kind == expected_kind, "Wrong float kind");                               \
    TEST_ASSERT(cf.format == hostFormatOf(kind), "the value has the format of its type"); \
    long double expected = (long double)(expected_value);                                 \
    if (kind == PARSED_FLOAT)                                                             \
      expected = (float)(expected_value);                                                 \
    else if (kind == PARSED_DOUBLE)                                                       \
      expected = (double)(expected_value);                                                \
    TEST_ASSERT(hostValue(&cf) == expected, "Value mismatch");                            \
    TestSourceMgr_done(&tsm);                                                             \
  } while (0)

/// Helper macro to test floating-point parsing with expected failure.
#define TEST_PARSE_FLOAT_FAIL(source, error_substring)                                         \
  do {                                                                                         \
    TestSourceMgr tsm;                                                                         \
    TestSourceMgr_init(&tsm);                                                                  \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                           \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                                        \
    ConstFloat cf;                                                                             \
    bool result =                                                                              \
        ParseHostFloat_parseAs(&tsm.sm, range, TARGET_FLOAT_IEEE_DOUBLE, "double", true, &cf); \
    TEST_ASSERT(!result, "ParseHostFloat_parseAs should fail");                                \
    TEST_ASSERT(TestSourceMgr_hasErrors(&tsm), "Should have errors");                          \
    if (!TestSourceMgr_hasErrorContaining(&tsm, error_substring)) {                            \
      CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);                            \
      if (diag) {                                                                              \
        printf("  Actual error: \"%s\"\n", diag->message);                                     \
        printf("  Expected substring: \"%s\"\n", error_substring);                             \
      }                                                                                        \
    }                                                                                          \
    TEST_ASSERT(                                                                               \
        TestSourceMgr_hasErrorContaining(&tsm, error_substring),                               \
        "Should have error containing: " error_substring);                                     \
    TestSourceMgr_done(&tsm);                                                                  \
  } while (0)

/// Check that \p source, a literal whose value is out of the range of \p format, parses
/// successfully with one WARN_LITERAL_RANGE warning, Clang's text naming \p typeName and the
/// limit of \p format, that covers the whole literal: its value is the positive infinity of the
/// format if it is too large, otherwise +0.
///
/// \param source The literal.
/// \param bySuffix Whether to parse it with parseBySuffix(), into the host's format of the type
///   of its suffix, which must be \p kind of format \p format; else with
///   ParseHostFloat_parseAs() into \p format.
/// \param kind The type of the suffix, if \p bySuffix.
/// \param format The format.
/// \param typeName The name of the type in the message.
/// \param tooLarge Whether the value is too large (otherwise too small).
static void checkRange(
    const char *source,
    bool bySuffix,
    ParsedFloatKind kind,
    TargetFloatFormat format,
    const char *typeName,
    bool tooLarge) {
  char message[200];
  snprintf(
      message,
      sizeof(message),
      "magnitude of floating-point constant too %s for type '%s'; %s is %s",
      tooLarge ? "large" : "small",
      typeName,
      tooLarge ? "maximum" : "minimum",
      kLimits[format][tooLarge ? 0 : 1]);
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  SMRange range = TestSourceMgr_getSourceRange(&tsm);
  ConstFloat cf;
  ParsedFloatKind parsedKind = kind;
  bool result = bySuffix ? parseBySuffix(&tsm.sm, range, &parsedKind, &cf)
                         : ParseHostFloat_parseAs(&tsm.sm, range, format, typeName, true, &cf);
  if (!result || TestSourceMgr_getDiagnosticCount(&tsm) != 1) {
    printf("  Literal: \"%s\"\n", source);
    TestSourceMgr_dumpDiagnostics(&tsm);
  }
  TEST_ASSERT(result, "the parse should succeed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 1, "Should report one diagnostic");
  CapturedDiagnostic *diag = TestSourceMgr_getDiagnostic(&tsm, 0);
  TEST_ASSERT(diag->kind == DIAG_KIND_WARNING, "The diagnostic should be a warning");
  TEST_ASSERT(diag->warningId == WARN_LITERAL_RANGE, "The warning should be WARN_LITERAL_RANGE");
  if (strcmp(diag->message, message) != 0)
    printf("  Message: \"%s\"\n  Expected: \"%s\"\n", diag->message, message);
  TEST_ASSERT(strcmp(diag->message, message) == 0, "Wrong warning message");
  TEST_ASSERT(
      diag->primaryRange.start == range.start && diag->primaryRange.end == range.end,
      "The warning should cover the literal");
  TEST_ASSERT(parsedKind == kind, "Wrong float kind");
  TEST_ASSERT(cf.format == format, "the value has the format asked");
  if (tooLarge)
    TEST_ASSERT(
        cf.cls == CONST_FLOAT_INF && !cf.negative, "The value should be the infinity of the type");
  else
    TEST_ASSERT(cf.cls == CONST_FLOAT_ZERO && !cf.negative, "The value should be zero");
  TestSourceMgr_done(&tsm);
}

/// Check that \p source is too large for type \p typeName.
///
/// \param source The literal.
/// \param kind The expected kind.
/// \param typeName The name of the type in the message.
static void checkTooLarge(const char *source, ParsedFloatKind kind, const char *typeName) {
  checkRange(source, true, kind, hostFormatOf(kind), typeName, true);
}

/// Check that \p source is too small for type \p typeName: not zero, but rounded to zero.
///
/// \param source The literal.
/// \param kind The expected kind.
/// \param typeName The name of the type in the message.
static void checkTooSmall(const char *source, ParsedFloatKind kind, const char *typeName) {
  checkRange(source, true, kind, hostFormatOf(kind), typeName, false);
}

/// Test basic decimal floating-point literals without suffixes.
static void test_basic_doubles(void) {
  // Decimal point variations
  TEST_PARSE_FLOAT_SUCCESS("0.0", PARSED_DOUBLE, 0.0);
  TEST_PARSE_FLOAT_SUCCESS("1.0", PARSED_DOUBLE, 1.0);
  TEST_PARSE_FLOAT_SUCCESS("3.14159", PARSED_DOUBLE, 3.14159);
  TEST_PARSE_FLOAT_SUCCESS(".5", PARSED_DOUBLE, 0.5);
  TEST_PARSE_FLOAT_SUCCESS("0.", PARSED_DOUBLE, 0.0);
  TEST_PARSE_FLOAT_SUCCESS("100.", PARSED_DOUBLE, 100.0);

  // Negative tests are handled by the lexer/parser, not here
  // The parse functions expect just the numeric literal
}

/// Test floating-point literals with exponents.
static void test_exponents(void) {
  // Basic exponents
  TEST_PARSE_FLOAT_SUCCESS("1e0", PARSED_DOUBLE, 1.0);
  TEST_PARSE_FLOAT_SUCCESS("1E0", PARSED_DOUBLE, 1.0);
  TEST_PARSE_FLOAT_SUCCESS("1e1", PARSED_DOUBLE, 10.0);
  TEST_PARSE_FLOAT_SUCCESS("1e-1", PARSED_DOUBLE, 0.1);
  TEST_PARSE_FLOAT_SUCCESS("1e+1", PARSED_DOUBLE, 10.0);

  // Larger exponents
  TEST_PARSE_FLOAT_SUCCESS("1e10", PARSED_DOUBLE, 1e10);
  TEST_PARSE_FLOAT_SUCCESS("2.5e3", PARSED_DOUBLE, 2500.0);
  TEST_PARSE_FLOAT_SUCCESS("1.23e-4", PARSED_DOUBLE, 0.000123);

  // Decimal with exponent
  TEST_PARSE_FLOAT_SUCCESS("3.14e2", PARSED_DOUBLE, 314.0);
  TEST_PARSE_FLOAT_SUCCESS(".5e3", PARSED_DOUBLE, 500.0);
  TEST_PARSE_FLOAT_SUCCESS("10.e-2", PARSED_DOUBLE, 0.1);
}

/// Test float suffix (f/F).
static void test_float_suffix(void) {
  // Simple floats
  TEST_PARSE_FLOAT_SUCCESS("0.f", PARSED_FLOAT, 0.0f);
  TEST_PARSE_FLOAT_SUCCESS("1.f", PARSED_FLOAT, 1.0f);
  TEST_PARSE_FLOAT_SUCCESS("1.F", PARSED_FLOAT, 1.0f);
  TEST_PARSE_FLOAT_SUCCESS("3.14f", PARSED_FLOAT, 3.14f);
  TEST_PARSE_FLOAT_SUCCESS("3.14F", PARSED_FLOAT, 3.14f);

  // With exponents
  TEST_PARSE_FLOAT_SUCCESS("1e2f", PARSED_FLOAT, 100.0f);
  TEST_PARSE_FLOAT_SUCCESS("2.5e-1F", PARSED_FLOAT, 0.25f);
  TEST_PARSE_FLOAT_SUCCESS(".5e3f", PARSED_FLOAT, 500.0f);
}

/// Test long double suffix (l/L).
static void test_long_double_suffix(void) {
  // Simple long doubles
  TEST_PARSE_FLOAT_SUCCESS("0.l", PARSED_LDOUBLE, 0.0L);
  TEST_PARSE_FLOAT_SUCCESS("1.l", PARSED_LDOUBLE, 1.0L);
  TEST_PARSE_FLOAT_SUCCESS("1.L", PARSED_LDOUBLE, 1.0L);
  TEST_PARSE_FLOAT_SUCCESS("3.14l", PARSED_LDOUBLE, 3.14L);
  TEST_PARSE_FLOAT_SUCCESS("3.14L", PARSED_LDOUBLE, 3.14L);

  // With exponents
  TEST_PARSE_FLOAT_SUCCESS("1e2l", PARSED_LDOUBLE, 100.0L);
  TEST_PARSE_FLOAT_SUCCESS("2.5e-1L", PARSED_LDOUBLE, 0.25L);
  TEST_PARSE_FLOAT_SUCCESS(".5e3L", PARSED_LDOUBLE, 500.0L);
}

/// Test edge cases and special values.
static void test_edge_cases(void) {
  // Very small numbers; 1e-38f and 1e-310 are subnormal.
  TEST_PARSE_FLOAT_SUCCESS("1e-300", PARSED_DOUBLE, 1e-300);
  TEST_PARSE_FLOAT_SUCCESS("1e-38f", PARSED_FLOAT, 1e-38f);
  TEST_PARSE_FLOAT_SUCCESS("1e-310", PARSED_DOUBLE, 1e-310);

  // Large numbers (but not overflow)
  TEST_PARSE_FLOAT_SUCCESS("1e20", PARSED_DOUBLE, 1e20);
  TEST_PARSE_FLOAT_SUCCESS("1e30f", PARSED_FLOAT, 1e30f);

  // Maximum decimal digits
  TEST_PARSE_FLOAT_SUCCESS("1234567890.1234567890", PARSED_DOUBLE, 1234567890.123456789);
}

/// Test invalid floating-point literals.
static void test_invalid_literals(void) {
  // Empty string
  TEST_PARSE_FLOAT_FAIL("", "invalid floating-point constant");

  // Invalid characters
  TEST_PARSE_FLOAT_FAIL("1.2.3", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1e", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1e+", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1e-", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("abc", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1.0x", "invalid floating-point constant");

  // Invalid suffixes (anything other than f/F/l/L is treated as double
  // but parsing should fail if there are extra characters)
  TEST_PARSE_FLOAT_FAIL("1.0d", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1.0ff", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1.0FL", "invalid floating-point constant");

  // A decimal floating constant needs a decimal point or an exponent (C99 6.4.4.2).
  TEST_PARSE_FLOAT_FAIL("1", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("42", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1f", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1L", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL(".", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL(".e1", "invalid floating-point constant");
  // 'p' is only the exponent of hex floats.
  TEST_PARSE_FLOAT_FAIL("1.0p5", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("1e5p1", "invalid floating-point constant");

  // Forms that strtod accepts but that are not C floating constants.
  TEST_PARSE_FLOAT_FAIL("inf", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("nan", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("infinity", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("+1.0", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("-1.0", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL(" 1.0", "invalid floating-point constant");
}

/// Test hexadecimal floating-point literals.
static void test_hex_floats(void) {
  TEST_PARSE_FLOAT_SUCCESS("0x1p0", PARSED_DOUBLE, 1.0);
  TEST_PARSE_FLOAT_SUCCESS("0x1.8p1", PARSED_DOUBLE, 3.0);
  TEST_PARSE_FLOAT_SUCCESS("0x1p-1", PARSED_DOUBLE, 0.5);
  TEST_PARSE_FLOAT_SUCCESS("0X.8P+1", PARSED_DOUBLE, 1.0);
  TEST_PARSE_FLOAT_SUCCESS("0xA.p0", PARSED_DOUBLE, 10.0);
  TEST_PARSE_FLOAT_SUCCESS("0xefp0", PARSED_DOUBLE, 239.0);
  TEST_PARSE_FLOAT_SUCCESS("0x1p0f", PARSED_FLOAT, 1.0f);
  TEST_PARSE_FLOAT_SUCCESS("0x1.8p1L", PARSED_LDOUBLE, 3.0L);
}

/// A hexadecimal literal rounded exactly into a format, the value Clang gives it.
typedef struct HexRow {
  /// The format.
  TargetFloatFormat format;
  /// The literal.
  const char *literal;
  /// The encoding of its value, in hexadecimal.
  const char *bits;
  /// The warning: 'N' none, 'L' too large, 'S' too small.
  char warning;
} HexRow;

// clang-format off
/// The rows, measured with Clang 18 (`-emit-llvm`). The first one of each format lies just above
/// half the smallest subnormal value, which glibc's `strtof`, `strtod` and x87 `strtold` round
/// to zero.
static const HexRow kHexRows[] = {
#define S TARGET_FLOAT_IEEE_SINGLE
#define D TARGET_FLOAT_IEEE_DOUBLE
#define X TARGET_FLOAT_X87_EXTENDED
#define Q TARGET_FLOAT_IEEE_QUAD
    // above half the smallest subnormal
    {S, "0x1.000001p-150f", "00000001", 'N'},
    // half of it: a tie, to even, zero
    {S, "0x1p-150f", "00000000", 'S'},
    // 1.5 times it: a tie, to even, 2
    {S, "0x1.8p-149f", "00000002", 'N'},
    // half of it and a digit beyond 128 bits
    {S, "0x1.0000000000000000000000000000000000000001p-150f", "00000001", 'N'},
    // 1 + 2^-24: a tie, to even, 1
    {S, "0x1.000001p0f", "3f800000", 'N'},
    // and a digit beyond 128 bits
    {S, "0x1.0000010000000000000000000000000000000001p0f", "3f800001", 'N'},
    // 1 + 3 * 2^-24: a tie, to even, up
    {S, "0x1.000003p0f", "3f800002", 'N'},
    // the largest finite value
    {S, "0x1.fffffep127f", "7f7fffff", 'N'},
    // below the first overflowing one
    {S, "0x1.fffffeffffffffffffffffffffffffffffffffffp127f", "7f7fffff", 'N'},
    // the first overflowing one: a tie, up
    {S, "0x1.ffffffp127f", "7f800000", 'L'},
    // above half the smallest subnormal
    {D, "0x1.00000000000008p-1075", "0000000000000001", 'N'},
    // half of it: a tie, to even, zero
    {D, "0x1p-1075", "0000000000000000", 'S'},
    // 1.5 times it: a tie, to even, 2
    {D, "0x1.8p-1074", "0000000000000002", 'N'},
    // half of it and a digit beyond 128 bits
    {D, "0x1.0000000000000000000000000000000000000001p-1075", "0000000000000001", 'N'},
    // 1 + 2^-53: a tie, to even, 1
    {D, "0x1.00000000000008p0", "3ff0000000000000", 'N'},
    // and a digit beyond 128 bits
    {D, "0x1.0000000000000800000000000000000000000001p0", "3ff0000000000001", 'N'},
    // the largest finite value
    {D, "0x1.fffffffffffffp1023", "7fefffffffffffff", 'N'},
    // below the first overflowing one
    {D, "0x1.fffffffffffff7ffffffffffffffffffffffffffffffp1023", "7fefffffffffffff", 'N'},
    // the first overflowing one: a tie, up
    {D, "0x1.fffffffffffff8p1023", "7ff0000000000000", 'L'},
    // leading zeros after the point
    {D, "0x0.0000000000000000000000000000000000000001p160", "3ff0000000000000", 'N'},
    // zeros beyond 128 bits before the point
    {D, "0x10000000000000000000000000000000000000000p-160", "3ff0000000000000", 'N'},
    // an exponent beyond any range
    {D, "0x1p99999999999999999999", "7ff0000000000000", 'L'},
    // a negative one
    {D, "0x1p-99999999999999999999", "0000000000000000", 'S'},
    // above half the smallest subnormal
    {X, "0x1.0000000000000001p-16446L", "00000000000000000001", 'N'},
    // half of it: a tie, to even, zero
    {X, "0x1p-16446L", "00000000000000000000", 'S'},
    // 1 + 2^-64: a tie, to even, 1
    {X, "0x1.0000000000000001p0L", "3fff8000000000000000", 'N'},
    // and a digit beyond 128 bits
    {X, "0x1.0000000000000001000000000000000000000001p0L", "3fff8000000000000001", 'N'},
    // the largest finite value
    {X, "0x1.fffffffffffffffep16383L", "7ffeffffffffffffffff", 'N'},
    // the first overflowing one: a tie, up
    {X, "0x1.ffffffffffffffffp16383L", "7fff8000000000000000", 'L'},
    // above half the smallest subnormal
    {Q, "0x1.0000000000000000000000000001p-16495L", "00000000000000000000000000000001", 'N'},
    // half of it: a tie, to even, zero
    {Q, "0x1p-16495L", "00000000000000000000000000000000", 'S'},
    // 1 + 2^-113: a tie, to even, 1
    {Q, "0x1.00000000000000000000000000008p0L", "3fff0000000000000000000000000000", 'N'},
    // and a digit beyond 128 bits
    {Q, "0x1.0000000000000000000000000000800000000001p0L", "3fff0000000000000000000000000001", 'N'},
    // the largest finite value
    {Q, "0x1.ffffffffffffffffffffffffffffp16383L", "7ffeffffffffffffffffffffffffffff", 'N'},
    // the first overflowing one: a tie, up
    {Q, "0x1.ffffffffffffffffffffffffffff8p16383L", "7fff0000000000000000000000000000", 'L'},
    // rounded up
    {Q, "0x1.123456789abcdef0123456789abcdp0L", "3fff123456789abcdef0123456789abd", 'N'},
#undef S
#undef D
#undef X
#undef Q
};
// clang-format on

/// Hexadecimal literals are rounded exactly, once, into every format, whether this host has it
/// or not, ties to even, with the range warnings of the format.
static void test_hex_exact(void) {
  static const char *const names[] = {
      [TARGET_FLOAT_IEEE_SINGLE] = "float",
      [TARGET_FLOAT_IEEE_DOUBLE] = "double",
      [TARGET_FLOAT_X87_EXTENDED] = "long double",
      [TARGET_FLOAT_IEEE_QUAD] = "long double",
  };
  for (unsigned i = 0; i != COUNT_OF(kHexRows); ++i) {
    const HexRow *r = &kHexRows[i];
    TestSourceMgr tsm;
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, r->literal, "test.c");
    ConstFloat cf;
    bool result = ParseHostFloat_parseAs(
        &tsm.sm, TestSourceMgr_getSourceRange(&tsm), r->format, names[r->format], true, &cf);
    char message[200] = "";
    if (r->warning != 'N')
      snprintf(
          message,
          sizeof(message),
          "magnitude of floating-point constant too %s for type '%s'; %s is %s",
          r->warning == 'L' ? "large" : "small",
          names[r->format],
          r->warning == 'L' ? "maximum" : "minimum",
          kLimits[r->format][r->warning == 'L' ? 0 : 1]);
    CapturedDiagnostic *d = TestSourceMgr_getFirstWarning(&tsm);
    bool diagsOk = r->warning == 'N' ? TestSourceMgr_getDiagnosticCount(&tsm) == 0
                                     : TestSourceMgr_getDiagnosticCount(&tsm) == 1 && d &&
            d->warningId == WARN_LITERAL_RANGE && strcmp(d->message, message) == 0;
    bool known = cf.cls != CONST_FLOAT_UNKNOWN && cf.cls != CONST_FLOAT_NAN;
    bool bitsOk = known && Int128_ucmp(ConstFloat_toBits(&cf), FloatFixture_hex(r->bits)) == 0;
    if (!result || !diagsOk || !bitsOk) {
      char buf[40] = "?";
      if (known)
        FloatFixture_writeHex(ConstFloat_toBits(&cf), buf);
      printf("  Literal: \"%s\": %s, expected %s\n", r->literal, buf, r->bits);
      TestSourceMgr_dumpDiagnostics(&tsm);
    }
    TEST_ASSERT(result, "the parse should succeed");
    TEST_ASSERT(diagsOk, "the warning expected");
    TEST_ASSERT(bitsOk, "the value Clang gives");
    TestSourceMgr_done(&tsm);
  }
}

/// ConstFloat_round() at the extreme exponents: +infinity and +0 in every format, without an
/// overflow of the exponent.
static void test_round_extreme_exponents(void) {
  Int128 sigs[] = {Int128_fromU64(1), Int128_fromU64(2), Int128_not(Int128_fromU64(0))};
  for (int format = TARGET_FLOAT_IEEE_SINGLE; format <= TARGET_FLOAT_IEEE_QUAD; ++format) {
    for (unsigned i = 0; i != COUNT_OF(sigs); ++i) {
      ConstFloat f;
      ConstFloat_round((TargetFloatFormat)format, sigs[i], false, INT64_MAX, &f);
      TEST_ASSERT(f.cls == CONST_FLOAT_INF && !f.negative, "2^INT64_MAX is +infinity");
      ConstFloat_round((TargetFloatFormat)format, sigs[i], false, INT64_MAX - 200, &f);
      TEST_ASSERT(f.cls == CONST_FLOAT_INF && !f.negative, "near it too");
      ConstFloat_round((TargetFloatFormat)format, sigs[i], false, INT64_MIN, &f);
      TEST_ASSERT(f.cls == CONST_FLOAT_ZERO && !f.negative, "2^INT64_MIN is +0");
      ConstFloat_round((TargetFloatFormat)format, sigs[i], false, INT64_MIN + 200, &f);
      TEST_ASSERT(f.cls == CONST_FLOAT_ZERO && !f.negative, "near it too");
    }
  }
}

/// Test that hexadecimal floating constants require a binary exponent (C99 6.4.4.2).
static void test_hex_floats_need_exponent(void) {
  // The f/e are hex digits, not a suffix or an exponent (PPLex classifies 0xef as an integer).
  TEST_PARSE_FLOAT_FAIL("0xef", "hexadecimal floating constant requires an exponent");
  TEST_PARSE_FLOAT_FAIL("0x1f", "hexadecimal floating constant requires an exponent");
  TEST_PARSE_FLOAT_FAIL("0x1e5", "hexadecimal floating constant requires an exponent");
  TEST_PARSE_FLOAT_FAIL("0x1", "hexadecimal floating constant requires an exponent");
  TEST_PARSE_FLOAT_FAIL("0x1.8", "hexadecimal floating constant requires an exponent");
  TEST_PARSE_FLOAT_FAIL("0x1.8L", "hexadecimal floating constant requires an exponent");

  TEST_PARSE_FLOAT_FAIL("0x", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("0x.p1", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("0x1g", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("0x1p", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("0x1p+", "invalid floating-point constant");
  TEST_PARSE_FLOAT_FAIL("0x1pa", "invalid floating-point constant");
}

/// Test that values too large for their type are a warning (C11 6.4.4p2) and become the
/// infinity of the type, and that values rounded to zero are a warning too.
static void test_overflow(void) {
  checkTooLarge("1e999", PARSED_DOUBLE, "double");
  checkTooLarge("1e10000", PARSED_DOUBLE, "double");
  checkTooLarge("1e39f", PARSED_FLOAT, "float");
  checkTooLarge("1e10000f", PARSED_FLOAT, "float");
  checkTooLarge("1e99999L", PARSED_LDOUBLE, "long double");
  checkTooLarge("0x1p1024", PARSED_DOUBLE, "double");
  checkTooLarge("0x1p128f", PARSED_FLOAT, "float");
  checkTooLarge("0x1p99999L", PARSED_LDOUBLE, "long double");

  // The largest finite values are fine.
  TEST_PARSE_FLOAT_SUCCESS("1.7976931348623157e308", PARSED_DOUBLE, 1.7976931348623157e308);
  TEST_PARSE_FLOAT_SUCCESS("0x1.fffffffffffffp1023", PARSED_DOUBLE, 0x1.fffffffffffffp1023);
  TEST_PARSE_FLOAT_SUCCESS("3.4028234e38f", PARSED_FLOAT, 3.4028234e38f);
  TEST_PARSE_FLOAT_SUCCESS("0x1.fffffep127f", PARSED_FLOAT, 0x1.fffffep127f);

  // A value rounded to zero is a warning.
  checkTooSmall("1e-400", PARSED_DOUBLE, "double");
  checkTooSmall("1e-50f", PARSED_FLOAT, "float");
  checkTooSmall("1e-99999L", PARSED_LDOUBLE, "long double");
  checkTooSmall("0x1p-1080", PARSED_DOUBLE, "double");
  checkTooSmall("0x1p-1075", PARSED_DOUBLE, "double");

  // A subnormal value, also one rounded up to the smallest subnormal, is silent; so is zero.
  TEST_PARSE_FLOAT_SUCCESS("1e-310", PARSED_DOUBLE, 1e-310);
  TEST_PARSE_FLOAT_SUCCESS("3e-324", PARSED_DOUBLE, 0x1p-1074);
  TEST_PARSE_FLOAT_SUCCESS("4.9406564584124654e-324", PARSED_DOUBLE, 0x1p-1074);
  TEST_PARSE_FLOAT_SUCCESS("1e-40f", PARSED_FLOAT, 1e-40f);
  TEST_PARSE_FLOAT_SUCCESS("0e-99999", PARSED_DOUBLE, 0.0);
  TEST_PARSE_FLOAT_SUCCESS("0x0p-99999f", PARSED_FLOAT, 0.0f);
  TEST_PARSE_FLOAT_SUCCESS("0.000e99999L", PARSED_LDOUBLE, 0.0L);
}

/// Check ParseHostFloat_validate() on \p source.
///
/// \param source The literal.
/// \param valid Whether it is well formed.
/// \param kind The expected kind (PARSED_DOUBLE if it is not well formed).
static void checkValidate(const char *source, bool valid, ParsedFloatKind kind) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  ParsedFloatKind actual = PARSED_LDOUBLE;
  bool result = ParseHostFloat_validate(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &actual);
  if (result != valid || actual != kind)
    printf("  Literal: \"%s\"\n", source);
  TEST_ASSERT(result == valid, "ParseHostFloat_validate should tell whether it is well formed");
  TEST_ASSERT(actual == kind, "Wrong float kind");
  TEST_ASSERT(
      TestSourceMgr_getDiagnosticCount(&tsm) == (valid ? 0u : 1u),
      "Only a malformed literal is diagnosed");
  TEST_ASSERT(valid || TestSourceMgr_hasErrors(&tsm), "A malformed literal is an error");
  TestSourceMgr_done(&tsm);
}

/// Test ParseHostFloat_validate(): it checks the form and the suffix, not the range.
static void test_validate(void) {
  checkValidate("1.5", true, PARSED_DOUBLE);
  checkValidate("1.5f", true, PARSED_FLOAT);
  checkValidate("0x1p3L", true, PARSED_LDOUBLE);
  checkValidate("1e99999", true, PARSED_DOUBLE);
  checkValidate("1e99999L", true, PARSED_LDOUBLE);
  checkValidate("1e-99999l", true, PARSED_LDOUBLE);
  checkValidate("1.18973149535723176508575932662800702e+4932L", true, PARSED_LDOUBLE);
  checkValidate("1.0xL", false, PARSED_DOUBLE);
  checkValidate("1L", false, PARSED_DOUBLE);
  checkValidate("0x1.8L", false, PARSED_DOUBLE);
  checkValidate("1e+L", false, PARSED_DOUBLE);
}

/// Test that a failed parse leaves the documented result: +0 of the format asked.
static void test_result_on_error(void) {
  static const char *const inputs[] = {"1.0x", "0xef", "1e", "0x1.8L"};
  for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
    for (int format = TARGET_FLOAT_IEEE_SINGLE; format <= TARGET_FLOAT_IEEE_QUAD; ++format) {
      TestSourceMgr tsm;
      TestSourceMgr_init(&tsm);
      TestSourceMgr_setSource(&tsm, inputs[i], "test.c");
      ConstFloat cf;
      memset(&cf, 0xAA, sizeof(cf));
      TEST_ASSERT(
          !ParseHostFloat_parseAs(
              &tsm.sm,
              TestSourceMgr_getSourceRange(&tsm),
              (TargetFloatFormat)format,
              "double",
              true,
              &cf),
          "ParseHostFloat_parseAs should fail");
      TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 1), "the error is reported");
      TEST_ASSERT(
          cf.format == (TargetFloatFormat)format && cf.cls == CONST_FLOAT_ZERO && !cf.negative,
          "Result should be +0 on error");
      TestSourceMgr_done(&tsm);
    }
  }
}

/// Test parsing with partial ranges.
static void test_partial_ranges(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);

  // Set source with multiple tokens
  TestSourceMgr_setSource(&tsm, "  3.14f  ", "test.c");

  // Parse just the float literal (skip whitespace)
  const char *start = tsm.testBuffer->buffer.start + 2; // Skip 2 spaces
  const char *end = start + 5; // "3.14f"
  SMRange range = {start, end};

  ParsedFloatKind kind;
  ConstFloat cf;
  bool result = parseBySuffix(&tsm.sm, range, &kind, &cf);
  TEST_ASSERT(result, "the parse should succeed on trimmed range");
  TEST_ASSERT(kind == PARSED_FLOAT, "Should parse as float");
  TEST_ASSERT(hostValue(&cf) == 3.14f, "Float value should be 3.14");

  TestSourceMgr_done(&tsm);
}

/// Parse the literal at the start of \p source, whose length is \p len, and check that the error
/// range spans [start + rangeStart, start + rangeEnd) of the source buffer.
///
/// \param source the source text; the literal is followed by other text
/// \param len the length of the literal
/// \param rangeEnd the expected end offset of the error range
static void checkErrorRange(const char *source, size_t len, size_t rangeEnd) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  const char *start = tsm.testBuffer->buffer.start;
  ConstFloat cf;
  TEST_ASSERT(
      !ParseHostFloat_parseAs(
          &tsm.sm, (SMRange){start, start + len}, TARGET_FLOAT_IEEE_DOUBLE, "double", true, &cf),
      "Should fail");
  CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);
  TEST_ASSERT(diag != NULL, "Should have an error");
  TEST_ASSERT(diag->primaryRange.start == start, "Error range should start at the literal");
  if (diag->primaryRange.end != start + rangeEnd) {
    printf("  Source: \"%s\", expected end offset %zu\n", source, rangeEnd);
  }
  TEST_ASSERT(diag->primaryRange.end == start + rangeEnd, "Wrong error range end");
  TestSourceMgr_done(&tsm);
}

/// Test that error ranges point into the source, ending at the offending character.
static void test_error_ranges(void) {
  // Up to and including the invalid character.
  checkErrorRange("1.5x + 1;", 4, 4);
  checkErrorRange("1.2.3;", 5, 4);
  checkErrorRange("0x1g;", 4, 4);
  // Missing exponent digits at the end of the literal: the range stops at the literal's end.
  checkErrorRange("1e;", 2, 2);
  checkErrorRange("1e+ 2;", 3, 3);
  // Whole-literal errors.
  checkErrorRange("0xef;", 4, 4);
  // A literal longer than the internal stack buffer.
  checkErrorRange("1.00000000000000000000000000000000000000000000x;", 47, 47);
}

/// Test error location reporting.
static void test_error_locations(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);

  // Missing exponent digits
  TestSourceMgr_setSource(&tsm, "123.456e+xyz", "test.c");

  SMRange range = TestSourceMgr_getSourceRange(&tsm);
  ConstFloat cf;
  bool result =
      ParseHostFloat_parseAs(&tsm.sm, range, TARGET_FLOAT_IEEE_DOUBLE, "double", true, &cf);

  TEST_ASSERT(!result, "ParseHostFloat_parseAs should fail");
  TEST_ASSERT(TestSourceMgr_hasErrors(&tsm), "Should have errors");

  // The error range starts at the literal and ends after the first invalid character, the 'x'.
  CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);
  TEST_ASSERT(diag != NULL, "Should have captured error diagnostic");
  TEST_ASSERT(diag->line == 1, "Error should be on line 1");
  TEST_ASSERT(diag->column == 1, "Error should be at column 1");
  TEST_ASSERT(diag->primaryRange.end == range.start + 10, "Error range should end after the 'x'");

  TestSourceMgr_done(&tsm);
}

/// Test that overflow and underflow to zero are detected, and the largest finite values and
/// the subnormal ones are silent, whatever the caller's rounding mode.
static void test_overflow_any_rounding(void) {
  static const int modes[] = {FE_DOWNWARD, FE_TOWARDZERO, FE_UPWARD};
  for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
    TEST_ASSERT(fesetround(modes[i]) == 0, "fesetround should succeed");
    checkTooLarge("1e999", PARSED_DOUBLE, "double");
    checkTooLarge("1e39f", PARSED_FLOAT, "float");
    checkTooLarge("1e99999L", PARSED_LDOUBLE, "long double");
    checkTooLarge("0x1p1024", PARSED_DOUBLE, "double");
    checkTooSmall("1e-400", PARSED_DOUBLE, "double");
    checkTooSmall("1e-50f", PARSED_FLOAT, "float");

    // Neither the largest finite values nor the subnormal ones are diagnosed.
    static const char *const valid[] = {
        "1.7976931348623157e308", "3.4028234e38f", "0x1.fffffffffffffp1023", "1e-310", "1e-40f"};
    for (unsigned j = 0; j < sizeof(valid) / sizeof(valid[0]); ++j) {
      TestSourceMgr tsm;
      TestSourceMgr_init(&tsm);
      TestSourceMgr_setSource(&tsm, valid[j], "test.c");
      ParsedFloatKind kind;
      ConstFloat cf;
      TEST_ASSERT(
          parseBySuffix(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &kind, &cf),
          "the parse should succeed");
      TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 0, "Should report nothing");
      TestSourceMgr_done(&tsm);
    }
  }
  TEST_ASSERT(fesetround(FE_TONEAREST) == 0, "fesetround should succeed");
}

/// Test that the value is rounded to nearest whatever the caller's rounding mode, and that the
/// caller's rounding mode and exception flags are preserved.
static void test_rounding_mode(void) {
  static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_TOWARDZERO, FE_UPWARD};
  for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
    TEST_ASSERT(fesetround(modes[i]) == 0, "fesetround should succeed");
    TEST_ASSERT(feclearexcept(FE_ALL_EXCEPT) == 0, "feclearexcept should succeed");
    TEST_ASSERT(feraiseexcept(FE_DIVBYZERO) == 0, "feraiseexcept should succeed");

    // 0.1 is inexact, so a directed rounding mode would change the result.
    TEST_PARSE_FLOAT_SUCCESS("0.1", PARSED_DOUBLE, 0.1);
    TEST_PARSE_FLOAT_SUCCESS("0.1f", PARSED_FLOAT, 0.1f);
    TEST_PARSE_FLOAT_SUCCESS("0.1L", PARSED_LDOUBLE, 0.1L);
    TEST_PARSE_FLOAT_SUCCESS("1.7976931348623157e308", PARSED_DOUBLE, 1.7976931348623157e308);
    checkTooLarge("1e999", PARSED_DOUBLE, "double");
    checkTooSmall("1e-400", PARSED_DOUBLE, "double");

    TEST_ASSERT(fegetround() == modes[i], "Parsing should preserve the rounding mode");
    TEST_ASSERT(
        fetestexcept(FE_ALL_EXCEPT) == FE_DIVBYZERO, "Parsing should preserve the exception flags");
  }
  TEST_ASSERT(fesetround(FE_TONEAREST) == 0, "fesetround should succeed");
  TEST_ASSERT(feclearexcept(FE_ALL_EXCEPT) == 0, "feclearexcept should succeed");
}

/// Parse the literals of test_locale.
static void parseInLocale(void) {
  TEST_PARSE_FLOAT_SUCCESS("3.5", PARSED_DOUBLE, 3.5);
  TEST_PARSE_FLOAT_SUCCESS(".5f", PARSED_FLOAT, .5f);
  TEST_PARSE_FLOAT_SUCCESS("2.25e1L", PARSED_LDOUBLE, 2.25e1L);
  TEST_PARSE_FLOAT_SUCCESS("0x1.8p1", PARSED_DOUBLE, 0x1.8p1);
  TEST_PARSE_FLOAT_FAIL("3,14", "invalid floating-point constant");
}

/// Test that only '.' is a decimal point, even when the process locale or the calling thread's
/// locale has another one (if such a locale is installed): any code in the process may change
/// them.
static void test_locale(void) {
  parseInLocale();

  static const char *const commaLocales[] = {"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "fr_FR"};
  const char *commaLocale = NULL;
  for (unsigned i = 0; !commaLocale && i < sizeof(commaLocales) / sizeof(commaLocales[0]); ++i) {
    locale_t loc = newlocale(LC_NUMERIC_MASK, commaLocales[i], (locale_t)0);
    if (!loc)
      continue;
    locale_t old = uselocale(loc);
    if (strcmp(localeconv()->decimal_point, ",") == 0)
      commaLocale = commaLocales[i];
    uselocale(old);
    freelocale(loc);
  }
  if (!commaLocale) {
    printf("No locale with a ',' decimal point is installed; skipping the locale tests\n");
    return;
  }

  // The process locale.
  char *saved = xstrdup(setlocale(LC_NUMERIC, NULL));
  TEST_ASSERT(setlocale(LC_NUMERIC, commaLocale) != NULL, "setlocale should succeed");
  parseInLocale();
  TEST_ASSERT(
      strcmp(localeconv()->decimal_point, ",") == 0, "Parsing should not change the locale");
  TEST_ASSERT(setlocale(LC_NUMERIC, saved) != NULL, "setlocale should restore the locale");
  free(saved);

  // The calling thread's locale.
  locale_t loc = newlocale(LC_NUMERIC_MASK, commaLocale, (locale_t)0);
  TEST_ASSERT(loc != (locale_t)0, "newlocale should succeed");
  locale_t old = uselocale(loc);
  parseInLocale();
  TEST_ASSERT(uselocale(old) == loc, "Parsing should not change the thread's locale");
  freelocale(loc);
}

/// The literal just above the binary64 halfway point 1 + 2^-53: a double parse rounds it up to
/// 1 + 2^-52, while x87's format holds the halfway point itself, which a parse as an x87 long
/// double rounds it to, and the halfway point then rounds to even, down to 1.
#define ABOVE_HALFWAY "1.00000000000000011102230246251565404236316680908203125000001"

/// Parse \p source into \p format with ParseHostFloat_parseAs(), reporting, and check that it
/// succeeds with nothing reported.
///
/// \param source The literal.
/// \param format The format.
/// \param typeName The name of its type.
/// \return the value.
static ConstFloat
parseAsSilently(const char *source, TargetFloatFormat format, const char *typeName) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  ConstFloat cf;
  bool result = ParseHostFloat_parseAs(
      &tsm.sm, TestSourceMgr_getSourceRange(&tsm), format, typeName, true, &cf);
  if (!result || TestSourceMgr_getDiagnosticCount(&tsm) != 0) {
    printf("  Literal: \"%s\"\n", source);
    TestSourceMgr_dumpDiagnostics(&tsm);
  }
  TEST_ASSERT(result, "ParseHostFloat_parseAs should succeed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 0, "Should report nothing");
  TEST_ASSERT(cf.format == format, "the value has the format asked");
  TestSourceMgr_done(&tsm);
  return cf;
}

/// \param cf A value.
/// \return its encoding, as 64 bits.
static uint64_t bitsOf(const ConstFloat *cf) {
  return ConstFloat_toBits(cf).lo;
}

/// A hexadecimal literal of thousands of digits whose exponent makes up for them has its exact
/// value, without a warning; Clang 18 clamps the adjusted exponent and gives infinity or zero.
static void test_hex_many_digits(void) {
  static const struct {
    const char *head;
    const char *tail;
    uint64_t bits;
  } rows[] = {
      {"0x.", "1p40000", UINT64_C(0x3fb0000000000000)}, // 2^-40004 * 2^40000 = 0.0625
      {"0x1", "p-40000", UINT64_C(0x3ff0000000000000)}, // 2^40000 * 2^-40000 = 1
  };
  for (unsigned i = 0; i != COUNT_OF(rows); ++i) {
    size_t len = strlen(rows[i].head) + 10000 + strlen(rows[i].tail);
    char *source = xmalloc(len + 1);
    strcpy(source, rows[i].head);
    memset(source + strlen(rows[i].head), '0', 10000);
    strcpy(source + strlen(rows[i].head) + 10000, rows[i].tail);
    ConstFloat cf = parseAsSilently(source, TARGET_FLOAT_IEEE_DOUBLE, "double");
    TEST_ASSERT(bitsOf(&cf) == rows[i].bits, "the exact value");
    free(source);
  }
}

/// \param source A literal.
/// \return whether it is hexadecimal.
static bool isHexLiteralSource(const char *source) {
  return source[0] == '0' && (source[1] | 0x20) == 'x';
}

/// The limits in the warnings are the ones ConstFloat_format() prints with its default digits
/// for the largest finite value and the smallest subnormal one of each format.
static void test_range_limits(void) {
  static const char *const largest[] = {
      [TARGET_FLOAT_IEEE_SINGLE] = "7f7fffff",
      [TARGET_FLOAT_IEEE_DOUBLE] = "7fefffffffffffff",
      [TARGET_FLOAT_X87_EXTENDED] = "7ffeffffffffffffffff",
      [TARGET_FLOAT_IEEE_QUAD] = "7ffeffffffffffffffffffffffffffff",
  };
  for (int format = TARGET_FLOAT_IEEE_SINGLE; format <= TARGET_FLOAT_IEEE_QUAD; ++format) {
    for (int i = 0; i != 2; ++i) {
      ConstFloat limit = FloatFixture_decode((TargetFloatFormat)format, i ? "1" : largest[format]);
      StringBuffer sb;
      StringBuffer_init(&sb);
      ConstFloat_format(&limit, 0, &sb);
      const char *text = ParseHostFloat_rangeLimit((TargetFloatFormat)format, i == 0);
      if (strcmp(text, sb.data) != 0 || strcmp(text, kLimits[format][i]) != 0)
        printf("  format %d: \"%s\", formatted \"%s\"\n", format, text, sb.data);
      TEST_ASSERT(strcmp(text, sb.data) == 0, "the limit is the formatted value");
      TEST_ASSERT(strcmp(text, kLimits[format][i]) == 0, "the limit is Clang's");
      StringBuffer_done(&sb);
    }
  }
  for (int i = 0; i != 2; ++i) {
    ConstFloat limit = FloatFixture_decode(TARGET_FLOAT_IEEE_HALF, i ? "1" : "7bff");
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstFloat_format(&limit, 0, &sb);
    const char *text = ParseHostFloat_rangeLimit(TARGET_FLOAT_IEEE_HALF, i == 0);
    TEST_ASSERT(strcmp(text, sb.data) == 0, "the binary16 limit is the formatted value");
    TEST_ASSERT(strcmp(text, kLimits[TARGET_FLOAT_IEEE_HALF][i]) == 0, "it is Clang's");
    StringBuffer_done(&sb);
  }
}

/// A literal is parsed into the format asked, whatever its suffix, naming the type given: a
/// `long double` literal of a target whose long double is binary64 is parsed once, into
/// binary64, with the limits of binary64.
static void test_parse_as(void) {
  checkRange("1e999L", false, PARSED_LDOUBLE, TARGET_FLOAT_IEEE_DOUBLE, "long double", true);
  checkRange("1e-400L", false, PARSED_LDOUBLE, TARGET_FLOAT_IEEE_DOUBLE, "long double", false);
  checkRange("1e39", false, PARSED_DOUBLE, TARGET_FLOAT_IEEE_SINGLE, "double", true);
  ConstFloat cf = parseAsSilently("1e-310L", TARGET_FLOAT_IEEE_DOUBLE, "long double");
  TEST_ASSERT(bitsOf(&cf) == 0x12688b70e62bu, "a subnormal long double of binary64");
  cf = parseAsSilently("0x1.8p1f", hostFormatOf(PARSED_LDOUBLE), "float");
  TEST_ASSERT(hostValue(&cf) == 3.0L, "a float literal as long double");

  // One rounding, to binary64, whatever the host's long double.
  cf = parseAsSilently(ABOVE_HALFWAY "L", TARGET_FLOAT_IEEE_DOUBLE, "long double");
  TEST_ASSERT(bitsOf(&cf) == 0x3ff0000000000001u, "rounded up, once");
  if (LDBL_MANT_DIG == 64) {
    // Through x87's format the value would round twice, the other way.
    cf = parseAsSilently(ABOVE_HALFWAY "L", TARGET_FLOAT_X87_EXTENDED, "long double");
    double twice = (double)hostValue(&cf);
    TEST_ASSERT(twice == 1.0, "rounded twice, the halfway point rounds to even");
  }

  // Without reports nothing is said, not even of a malformed literal.
  static const char *const sources[] = {"1e999", "1e-400L", "0x1p-99999", "1e+"};
  for (unsigned i = 0; i != COUNT_OF(sources); ++i) {
    TestSourceMgr tsm;
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, sources[i], "test.c");
    bool result = ParseHostFloat_parseAs(
        &tsm.sm,
        TestSourceMgr_getSourceRange(&tsm),
        TARGET_FLOAT_IEEE_DOUBLE,
        "double",
        false,
        &cf);
    TEST_ASSERT(result == (i != 3), "only the malformed literal fails");
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 0, "nothing is reported");
    TestSourceMgr_done(&tsm);
  }
}

/// The C library's `ERANGE` does not reach the caller's `errno`.
static void test_errno_kept(void) {
  errno = 4242;
  checkTooLarge("1e999", PARSED_DOUBLE, "double");
  TEST_ASSERT(errno == 4242, "errno is kept by a parse that overflows");
  checkTooSmall("1e-400", PARSED_DOUBLE, "double");
  TEST_ASSERT(errno == 4242, "errno is kept by a parse that underflows to zero");
  parseAsSilently("1e-310", TARGET_FLOAT_IEEE_DOUBLE, "double");
  TEST_ASSERT(errno == 4242, "errno is kept by a parse with a subnormal result");
  errno = 0;
}

/// In a caller's environment that flushes subnormals to zero, a subnormal literal is silent and
/// keeps its value, and the environment is the caller's afterwards.
static void test_flushing_environment(void) {
  fenv_t original;
  bool flushing = FloatFixture_enterFlushing(&original);
  fenv_t before;
  fegetenv(&before);
  ConstFloat d = parseAsSilently("1e-310", TARGET_FLOAT_IEEE_DOUBLE, "double");
  ConstFloat f = parseAsSilently("1e-40f", TARGET_FLOAT_IEEE_SINGLE, "float");
  ConstFloat tmin = parseAsSilently("4.9406564584124654e-324", TARGET_FLOAT_IEEE_DOUBLE, "double");
  ConstFloat hex = parseAsSilently("0x1.00000000000008p-1075", TARGET_FLOAT_IEEE_DOUBLE, "double");
  fenv_t after;
  fegetenv(&after);
  fesetenv(&original);
  if (!flushing)
    printf("  This host's environment cannot be set to flush subnormals\n");
  TEST_ASSERT(bitsOf(&d) == 0x12688b70e62bu, "1e-310 keeps its subnormal value");
  TEST_ASSERT(bitsOf(&f) == 0x116c2u, "1e-40f keeps its subnormal value");
  TEST_ASSERT(bitsOf(&tmin) == 1, "the smallest subnormal keeps its value");
  TEST_ASSERT(bitsOf(&hex) == 1, "a hexadecimal subnormal keeps its value");
  TEST_ASSERT(FloatFixture_sameEnv(&before, &after), "the environment is restored");
}

/// `_Float16` literals (the suffix f16 or F16): the form; their values rounded once to binary16,
/// a decimal one through binary32 with the midpoints decided exactly from the digits, as Clang
/// 18 gives them (`_Float16 a = LITERAL;` with -emit-llvm); the range warnings with the limits
/// of binary16.
static void test_float16(void) {
  checkValidate("1.0f16", true, PARSED_FLOAT16);
  checkValidate("1.0F16", true, PARSED_FLOAT16);
  checkValidate("1e5f16", true, PARSED_FLOAT16);
  checkValidate("0x1p-3f16", true, PARSED_FLOAT16);
  checkValidate("1.0f1", false, PARSED_DOUBLE);
  checkValidate("1.0f160", false, PARSED_DOUBLE);
  checkValidate("1.0f16f", false, PARSED_DOUBLE);
  checkValidate("1.0F16L", false, PARSED_DOUBLE);
  checkValidate("1f16", false, PARSED_DOUBLE);
  checkValidate("0x1.8f16", false, PARSED_DOUBLE);

  static const struct {
    const char *source;
    uint64_t bits;
  } rows[] = {
      // Around the midpoint 1 + 2^-11, which binary32 holds: on it a tie, to even.
      {"1.00048828125000001f16", 0x3c01},
      {"1.00048828125f16", 0x3c00},
      {"1.00048828124999999f16", 0x3c00},
      {"1.000488281250000000000000000000000001F16", 0x3c01},
      {"100.048828125e-2f16", 0x3c00},
      {"0.0100048828125000001e2f16", 0x3c01},
      {"0001.00048828125000001f16", 0x3c01},
      {"1.00146484375f16", 0x3c02},
      {"1.0014648437499999f16", 0x3c01},
      {"2049.0f16", 0x6800},
      {"2049.00000000001f16", 0x6801},
      // The largest finite value and the overflow threshold 65520, a midpoint.
      {"65504.0f16", 0x7bff},
      {"65519.999f16", 0x7bff},
      {"65519.99999999999999999f16", 0x7bff},
      // The subnormals: 2^-25, a midpoint to zero, and just above it.
      {"2.98023223876953126e-8f16", 0x0001},
      {"5.9604644775390625e-8f16", 0x0001},
      {"8.940696716308594e-8f16", 0x0002},
      {"6.103515625e-5f16", 0x0400},
      {"0.1f16", 0x2e66},
      {"0.0f16", 0x0000},
      {"0x1.8p-25f16", 0x0001},
      {"0x1.002p0f16", 0x3c00},
      {"0x1.0020000001p0f16", 0x3c01},
  };
  for (unsigned i = 0; i != COUNT_OF(rows); ++i) {
    ConstFloat cf = parseAsSilently(rows[i].source, TARGET_FLOAT_IEEE_HALF, "_Float16");
    if (!ConstFloat_canFold(TARGET_FLOAT_IEEE_HALF) && !isHexLiteralSource(rows[i].source)) {
      TEST_ASSERT(cf.cls == CONST_FLOAT_UNKNOWN, "unknown without binary32");
      continue;
    }
    if (bitsOf(&cf) != rows[i].bits)
      printf("  %s: %04llx\n", rows[i].source, (unsigned long long)bitsOf(&cf));
    TEST_ASSERT(bitsOf(&cf) == rows[i].bits, "Clang's value");
  }
  // 1200000 zeros after the point, made up for by a seven-digit exponent: the value just above
  // the midpoint 1 + 2^-11, which the digits decide.
  if (ConstFloat_canFold(TARGET_FLOAT_IEEE_HALF)) {
    static const char tail[] = "100048828125000001e1200001f16";
    size_t zeros = 1200000;
    char *source = xmalloc(2 + zeros + sizeof(tail));
    memcpy(source, "0.", 2);
    memset(source + 2, '0', zeros);
    memcpy(source + 2 + zeros, tail, sizeof(tail));
    ConstFloat cf = parseAsSilently(source, TARGET_FLOAT_IEEE_HALF, "_Float16");
    TEST_ASSERT(bitsOf(&cf) == 0x3c01, "a large exponent is read exactly");
    free(source);
  }
  checkRange("65520.0f16", false, PARSED_FLOAT16, TARGET_FLOAT_IEEE_HALF, "_Float16", true);
  checkRange("1e5f16", false, PARSED_FLOAT16, TARGET_FLOAT_IEEE_HALF, "_Float16", true);
  checkRange(
      "2.98023223876953125e-8f16",
      false,
      PARSED_FLOAT16,
      TARGET_FLOAT_IEEE_HALF,
      "_Float16",
      false);
  checkRange("1e-10f16", false, PARSED_FLOAT16, TARGET_FLOAT_IEEE_HALF, "_Float16", false);
  checkRange("0x1p-25f16", false, PARSED_FLOAT16, TARGET_FLOAT_IEEE_HALF, "_Float16", false);
}

int test_parsehostfloat_main(void) {
  printf("Testing ParseHostFloat...\n");

  test_basic_doubles();
  test_exponents();
  test_float_suffix();
  test_long_double_suffix();
  test_edge_cases();
  test_invalid_literals();
  test_hex_floats();
  test_hex_exact();
  test_round_extreme_exponents();
  test_hex_many_digits();
  test_hex_floats_need_exponent();
  test_overflow();
  test_validate();
  test_result_on_error();
  test_error_ranges();
  test_partial_ranges();
  test_error_locations();
  test_overflow_any_rounding();
  test_rounding_mode();
  test_locale();
  test_range_limits();
  test_parse_as();
  test_float16();
  test_errno_kept();
  test_flushing_environment();

  printf("All ParseHostFloat tests passed!\n");
  return 0;
}
