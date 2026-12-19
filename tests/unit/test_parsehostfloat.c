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
#include <stdio.h>
#include <string.h>

// This file changes the floating-point environment, which C11 7.6.1 allows only with FENV_ACCESS
// on. GCC does not implement the pragma; it gets -frounding-math instead (see CMakeLists.txt).
#if !defined(__GNUC__) || defined(__clang__)
#pragma STDC FENV_ACCESS ON
#endif

/// Helper macro to test floating-point parsing with expected success. The value must be exactly
/// \p expected_value, which the host compiler rounds correctly just like the C library.
#define TEST_PARSE_FLOAT_SUCCESS(source, expected_kind, expected_value)                \
  do {                                                                                 \
    TestSourceMgr tsm;                                                                 \
    TestSourceMgr_init(&tsm);                                                          \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                   \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                                \
    ParsedFloat pf;                                                                    \
    bool result = ParseHostFloat_parse(&tsm.sm, range, &pf);                           \
    TEST_ASSERT(result, "ParseHostFloat_parse should succeed");                        \
    TEST_ASSERT(!TestSourceMgr_hasErrors(&tsm), "Should have no errors");              \
    TEST_ASSERT(!TestSourceMgr_hasWarnings(&tsm), "Should have no warnings");          \
    TEST_ASSERT(pf.kind == expected_kind, "Wrong float kind");                         \
    switch (pf.kind) {                                                                 \
    case PARSED_FLOAT:                                                                 \
      TEST_ASSERT(                                                                     \
          host_float_to_float(pf.u.floatValue) == (float)(expected_value),             \
          "Float value mismatch");                                                     \
      break;                                                                           \
    case PARSED_DOUBLE:                                                                \
      TEST_ASSERT(                                                                     \
          host_double_to_double(pf.u.doubleValue) == (double)(expected_value),         \
          "Double value mismatch");                                                    \
      break;                                                                           \
    case PARSED_LDOUBLE:                                                               \
      TEST_ASSERT(                                                                     \
          host_ldouble_to_ldouble(pf.u.ldoubleValue) == (long double)(expected_value), \
          "Long double value mismatch");                                               \
      break;                                                                           \
    }                                                                                  \
    TestSourceMgr_done(&tsm);                                                          \
  } while (0)

/// Helper macro to test floating-point parsing with expected failure.
#define TEST_PARSE_FLOAT_FAIL(source, error_substring)                \
  do {                                                                \
    TestSourceMgr tsm;                                                \
    TestSourceMgr_init(&tsm);                                         \
    TestSourceMgr_setSource(&tsm, source, "test.c");                  \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);               \
    ParsedFloat pf;                                                   \
    bool result = ParseHostFloat_parse(&tsm.sm, range, &pf);          \
    TEST_ASSERT(!result, "ParseHostFloat_parse should fail");         \
    TEST_ASSERT(TestSourceMgr_hasErrors(&tsm), "Should have errors"); \
    if (!TestSourceMgr_hasErrorContaining(&tsm, error_substring)) {   \
      CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);   \
      if (diag) {                                                     \
        printf("  Actual error: \"%s\"\n", diag->message);            \
        printf("  Expected substring: \"%s\"\n", error_substring);    \
      }                                                               \
    }                                                                 \
    TEST_ASSERT(                                                      \
        TestSourceMgr_hasErrorContaining(&tsm, error_substring),      \
        "Should have error containing: " error_substring);            \
    TestSourceMgr_done(&tsm);                                         \
  } while (0)

/// \param pf A parsed value.
/// \return the value of \p pf, converted to long double.
static long double parsedValue(const ParsedFloat *pf) {
  switch (pf->kind) {
  case PARSED_FLOAT:
    return host_float_to_float(pf->u.floatValue);
  case PARSED_DOUBLE:
    return host_double_to_double(pf->u.doubleValue);
  case PARSED_LDOUBLE:
    return host_ldouble_to_ldouble(pf->u.ldoubleValue);
  }
  return 0;
}

/// The limits of the formats in Clang's literal-range warnings, indexed by TargetFloatFormat:
/// the largest finite value, then the smallest subnormal one.
static const char *const kLimits[][2] = {
    [TARGET_FLOAT_IEEE_SINGLE] = {"3.40282347E+38", "1.40129846E-45"},
    [TARGET_FLOAT_IEEE_DOUBLE] = {"1.7976931348623157E+308", "4.9406564584124654E-324"},
    [TARGET_FLOAT_X87_EXTENDED] = {"1.18973149535723176502E+4932", "3.64519953188247460253E-4951"},
    [TARGET_FLOAT_IEEE_QUAD] =
        {"1.18973149535723176508575932662800702E+4932",
         "6.47517511943802511092443895822764655E-4966"},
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

/// Check that \p source, a literal whose value is out of the range of the host type \p kind,
/// parses successfully with one WARN_LITERAL_RANGE warning, Clang's text naming \p typeName and
/// the limit of the format of \p kind, that covers the whole literal: its value is the infinity
/// of the type if it is too large, otherwise zero.
///
/// \param source The literal.
/// \param bySuffix Whether to parse it with ParseHostFloat_parse(), into the type of its suffix,
///   which must be \p kind; else with ParseHostFloat_parseAs() into \p kind.
/// \param kind The host type.
/// \param typeName The name of the type in the message.
/// \param tooLarge Whether the value is too large (otherwise too small).
static void checkRange(
    const char *source,
    bool bySuffix,
    ParsedFloatKind kind,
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
      kLimits[hostFormatOf(kind)][tooLarge ? 0 : 1]);
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  SMRange range = TestSourceMgr_getSourceRange(&tsm);
  ParsedFloat pf;
  bool result = bySuffix ? ParseHostFloat_parse(&tsm.sm, range, &pf)
                         : ParseHostFloat_parseAs(&tsm.sm, range, kind, typeName, true, &pf);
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
  TEST_ASSERT(pf.kind == kind, "Wrong float kind");
  long double value = parsedValue(&pf);
  if (tooLarge)
    TEST_ASSERT(value > 0 && value == value * 2, "The value should be the infinity of the type");
  else
    TEST_ASSERT(value == 0, "The value should be zero");
  TestSourceMgr_done(&tsm);
}

/// Check that \p source is too large for type \p typeName.
///
/// \param source The literal.
/// \param kind The expected kind.
/// \param typeName The name of the type in the message.
static void checkTooLarge(const char *source, ParsedFloatKind kind, const char *typeName) {
  checkRange(source, true, kind, typeName, true);
}

/// Check that \p source is too small for type \p typeName: not zero, but rounded to zero.
///
/// \param source The literal.
/// \param kind The expected kind.
/// \param typeName The name of the type in the message.
static void checkTooSmall(const char *source, ParsedFloatKind kind, const char *typeName) {
  checkRange(source, true, kind, typeName, false);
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

/// Test that a failed parse leaves the documented result: the double 0.0.
static void test_result_on_error(void) {
  static const char *const inputs[] = {"1.0x", "0xef", "1e", "0x1.8L"};
  for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
    TestSourceMgr tsm;
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, inputs[i], "test.c");
    ParsedFloat pf;
    memset(&pf, 0xAA, sizeof(pf));
    TEST_ASSERT(
        !ParseHostFloat_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pf),
        "ParseHostFloat_parse should fail");
    TEST_ASSERT(pf.kind == PARSED_DOUBLE, "Result kind should be double on error");
    TEST_ASSERT(host_double_to_double(pf.u.doubleValue) == 0.0, "Result should be 0.0 on error");
    TestSourceMgr_done(&tsm);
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

  ParsedFloat pf;
  bool result = ParseHostFloat_parse(&tsm.sm, range, &pf);
  TEST_ASSERT(result, "ParseHostFloat_parse should succeed on trimmed range");
  TEST_ASSERT(pf.kind == PARSED_FLOAT, "Should parse as float");
  TEST_ASSERT(host_float_to_float(pf.u.floatValue) == 3.14f, "Float value should be 3.14");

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
  ParsedFloat pf;
  TEST_ASSERT(!ParseHostFloat_parse(&tsm.sm, (SMRange){start, start + len}, &pf), "Should fail");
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
  ParsedFloat pf;
  bool result = ParseHostFloat_parse(&tsm.sm, range, &pf);

  TEST_ASSERT(!result, "ParseHostFloat_parse should fail");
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
      ParsedFloat pf;
      TEST_ASSERT(
          ParseHostFloat_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pf),
          "ParseHostFloat_parse should succeed");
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

/// \param pf A parsed double.
/// \return its encoding.
static uint64_t doubleBits(const ParsedFloat *pf) {
  double d = host_double_to_double(pf->u.doubleValue);
  uint64_t bits;
  memcpy(&bits, &d, sizeof(bits));
  return bits;
}

/// Parse \p source into \p kind with ParseHostFloat_parseAs(), reporting, and check that it
/// succeeds with nothing reported.
///
/// \param source The literal.
/// \param kind The host type.
/// \param typeName The name of its type.
/// \return the value.
static ParsedFloat parseAsSilently(const char *source, ParsedFloatKind kind, const char *typeName) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  ParsedFloat pf;
  bool result = ParseHostFloat_parseAs(
      &tsm.sm, TestSourceMgr_getSourceRange(&tsm), kind, typeName, true, &pf);
  if (!result || TestSourceMgr_getDiagnosticCount(&tsm) != 0) {
    printf("  Literal: \"%s\"\n", source);
    TestSourceMgr_dumpDiagnostics(&tsm);
  }
  TEST_ASSERT(result, "ParseHostFloat_parseAs should succeed");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 0, "Should report nothing");
  TEST_ASSERT(pf.kind == kind, "the value has the host type asked");
  TestSourceMgr_done(&tsm);
  return pf;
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
}

/// A literal is parsed into the host type asked, whatever its suffix, naming the type given:
/// a `long double` literal of a target whose long double is binary64 is parsed once, as a
/// `double`, with the limits of binary64.
static void test_parse_as(void) {
  checkRange("1e999L", false, PARSED_DOUBLE, "long double", true);
  checkRange("1e-400L", false, PARSED_DOUBLE, "long double", false);
  checkRange("1e39", false, PARSED_FLOAT, "double", true);
  ParsedFloat pf = parseAsSilently("1e-310L", PARSED_DOUBLE, "long double");
  TEST_ASSERT(doubleBits(&pf) == 0x12688b70e62bu, "a subnormal long double of binary64");
  pf = parseAsSilently("0x1.8p1f", PARSED_LDOUBLE, "float");
  TEST_ASSERT(host_ldouble_to_ldouble(pf.u.ldoubleValue) == 3.0L, "a float literal as long double");

  // One rounding, to binary64, whatever the host's long double.
  pf = parseAsSilently(ABOVE_HALFWAY "L", PARSED_DOUBLE, "long double");
  TEST_ASSERT(doubleBits(&pf) == 0x3ff0000000000001u, "rounded up, once");
  if (LDBL_MANT_DIG == 64) {
    // Through x87's format the value would round twice, the other way.
    pf = parseAsSilently(ABOVE_HALFWAY "L", PARSED_LDOUBLE, "long double");
    double twice = (double)host_ldouble_to_ldouble(pf.u.ldoubleValue);
    TEST_ASSERT(twice == 1.0, "rounded twice, the halfway point rounds to even");
  }

  // Without reports nothing is said, not even of a malformed literal.
  static const char *const sources[] = {"1e999", "1e-400L", "1e+"};
  for (unsigned i = 0; i != COUNT_OF(sources); ++i) {
    TestSourceMgr tsm;
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, sources[i], "test.c");
    bool result = ParseHostFloat_parseAs(
        &tsm.sm, TestSourceMgr_getSourceRange(&tsm), PARSED_DOUBLE, "double", false, &pf);
    TEST_ASSERT(result == (i != 2), "only the malformed literal fails");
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
  parseAsSilently("1e-310", PARSED_DOUBLE, "double");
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
  ParsedFloat d = parseAsSilently("1e-310", PARSED_DOUBLE, "double");
  ParsedFloat f = parseAsSilently("1e-40f", PARSED_FLOAT, "float");
  ParsedFloat tmin = parseAsSilently("4.9406564584124654e-324", PARSED_DOUBLE, "double");
  fenv_t after;
  fegetenv(&after);
  fesetenv(&original);
  if (!flushing)
    printf("  This host's environment cannot be set to flush subnormals\n");
  float fv = host_float_to_float(f.u.floatValue);
  uint32_t fbits;
  memcpy(&fbits, &fv, sizeof(fbits));
  TEST_ASSERT(doubleBits(&d) == 0x12688b70e62bu, "1e-310 keeps its subnormal value");
  TEST_ASSERT(fbits == 0x116c2u, "1e-40f keeps its subnormal value");
  TEST_ASSERT(doubleBits(&tmin) == 1, "the smallest subnormal keeps its value");
  TEST_ASSERT(FloatFixture_sameEnv(&before, &after), "the environment is restored");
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
  test_errno_kept();
  test_flushing_environment();

  printf("All ParseHostFloat tests passed!\n");
  return 0;
}
