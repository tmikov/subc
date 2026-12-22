/// \file test_parsehostint.c
/// Unit tests for ParseHostInt module.

#include "ParseHostInt.h"

#include "TestSourceMgr.h"
#include "test_common.h"

#include <stdio.h>
#include <string.h>

/// Helper macro to test integer parsing with expected success using int values.
#define TEST_PARSE_INT_SUCCESS_I(source, expected_value, expected_u, expected_lc)                  \
  do {                                                                                             \
    TestSourceMgr tsm;                                                                             \
    TestSourceMgr_init(&tsm);                                                                      \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                               \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                                            \
    ParsedInt pi;                                                                                  \
    bool result = ParseHostInt_parse(&tsm.sm, range, &pi);                                         \
    TEST_ASSERT(result, "ParseHostInt_parse should succeed");                                      \
    TEST_ASSERT(!TestSourceMgr_hasErrors(&tsm), "Should have no errors");                          \
    TEST_ASSERT(hostmax_eq(pi.value, hostmax_from_int(expected_value)), "Integer value mismatch"); \
    TEST_ASSERT(pi.u == expected_u, "Unsigned suffix mismatch");                                   \
    TEST_ASSERT(pi.lc == expected_lc, "Long suffix count mismatch");                               \
    TestSourceMgr_done(&tsm);                                                                      \
  } while (0)

/// Helper macro to test integer parsing with expected success using unsigned values.
#define TEST_PARSE_INT_SUCCESS_U(source, expected_value, expected_u, expected_lc)               \
  do {                                                                                          \
    TestSourceMgr tsm;                                                                          \
    TestSourceMgr_init(&tsm);                                                                   \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                            \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                                         \
    ParsedInt pi;                                                                               \
    bool result = ParseHostInt_parse(&tsm.sm, range, &pi);                                      \
    TEST_ASSERT(result, "ParseHostInt_parse should succeed");                                   \
    TEST_ASSERT(!TestSourceMgr_hasErrors(&tsm), "Should have no errors");                       \
    TEST_ASSERT(                                                                                \
        hostmax_eq(pi.value, hostmax_from_unsigned(expected_value)), "Integer value mismatch"); \
    TEST_ASSERT(pi.u == expected_u, "Unsigned suffix mismatch");                                \
    TEST_ASSERT(pi.lc == expected_lc, "Long suffix count mismatch");                            \
    TestSourceMgr_done(&tsm);                                                                   \
  } while (0)

/// Helper macro to test integer parsing with expected success using hostmax_t values.
#define TEST_PARSE_INT_SUCCESS_H(source, expected_value, expected_u, expected_lc) \
  do {                                                                            \
    TestSourceMgr tsm;                                                            \
    TestSourceMgr_init(&tsm);                                                     \
    TestSourceMgr_setSource(&tsm, source, "test.c");                              \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);                           \
    ParsedInt pi;                                                                 \
    bool result = ParseHostInt_parse(&tsm.sm, range, &pi);                        \
    TEST_ASSERT(result, "ParseHostInt_parse should succeed");                     \
    TEST_ASSERT(!TestSourceMgr_hasErrors(&tsm), "Should have no errors");         \
    TEST_ASSERT(hostmax_eq(pi.value, expected_value), "Integer value mismatch");  \
    TEST_ASSERT(pi.u == expected_u, "Unsigned suffix mismatch");                  \
    TEST_ASSERT(pi.lc == expected_lc, "Long suffix count mismatch");              \
    TestSourceMgr_done(&tsm);                                                     \
  } while (0)

/// Helper macro to test integer parsing with expected failure.
#define TEST_PARSE_INT_FAIL(source, error_substring)                  \
  do {                                                                \
    TestSourceMgr tsm;                                                \
    TestSourceMgr_init(&tsm);                                         \
    TestSourceMgr_setSource(&tsm, source, "test.c");                  \
    SMRange range = TestSourceMgr_getSourceRange(&tsm);               \
    ParsedInt pi;                                                     \
    bool result = ParseHostInt_parse(&tsm.sm, range, &pi);            \
    TEST_ASSERT(!result, "ParseHostInt_parse should fail");           \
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

/// Helper macro to test that parsing succeeds and records the expected radix.
#define TEST_PARSE_INT_RADIX(source, expected_radix)                                    \
  do {                                                                                  \
    TestSourceMgr tsm;                                                                  \
    TestSourceMgr_init(&tsm);                                                           \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                    \
    ParsedInt pi;                                                                       \
    bool result = ParseHostInt_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi); \
    TEST_ASSERT(result, "ParseHostInt_parse should succeed");                           \
    TEST_ASSERT(pi.radix == (expected_radix), "Radix mismatch for " source);            \
    TestSourceMgr_done(&tsm);                                                           \
  } while (0)

/// Helper macro to test that a failed parse leaves the result zeroed.
#define TEST_PARSE_INT_FAIL_ZEROED(source, error_substring)                                \
  do {                                                                                     \
    TestSourceMgr tsm;                                                                     \
    TestSourceMgr_init(&tsm);                                                              \
    TestSourceMgr_setSource(&tsm, source, "test.c");                                       \
    ParsedInt pi;                                                                          \
    memset(&pi, 0xAA, sizeof(pi));                                                         \
    bool result = ParseHostInt_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi);    \
    TEST_ASSERT(!result, "ParseHostInt_parse should fail");                                \
    TEST_ASSERT(                                                                           \
        TestSourceMgr_hasErrorContaining(&tsm, error_substring),                           \
        "Should have error containing: " error_substring);                                 \
    TEST_ASSERT(hostmax_eq(pi.value, hostmax_from_unsigned(0)), "value should be zeroed"); \
    TEST_ASSERT(pi.radix == 0, "radix should be zeroed");                                  \
    TEST_ASSERT(!pi.u, "u should be zeroed");                                              \
    TEST_ASSERT(pi.lc == 0, "lc should be zeroed");                                        \
    TestSourceMgr_done(&tsm);                                                              \
  } while (0)

/// Test basic decimal integer literals without suffixes.
static void test_basic_decimals(void) {
  // Simple decimal integers
  TEST_PARSE_INT_SUCCESS_I("0", 0, false, 0);
  TEST_PARSE_INT_SUCCESS_I("1", 1, false, 0);
  TEST_PARSE_INT_SUCCESS_I("42", 42, false, 0);
  TEST_PARSE_INT_SUCCESS_I("12345", 12345, false, 0);
  TEST_PARSE_INT_SUCCESS_I("1234567890", 1234567890, false, 0);

  // Leading zeros (should be parsed as octal)
  TEST_PARSE_INT_SUCCESS_I("00", 00, false, 0);
  TEST_PARSE_INT_SUCCESS_I("007", 007, false, 0);
}

/// Test hexadecimal integer literals.
static void test_hexadecimal(void) {
  // Basic hex integers
  TEST_PARSE_INT_SUCCESS_I("0x0", 0x0, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0x1", 0x1, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0xA", 0xA, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0xa", 0xa, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0xF", 0xF, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0xf", 0xf, false, 0);

  // Capital X prefix
  TEST_PARSE_INT_SUCCESS_I("0X0", 0x0, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0XFF", 0xFF, false, 0);

  // Multi-digit hex
  TEST_PARSE_INT_SUCCESS_I("0x10", 0x10, false, 0);
  TEST_PARSE_INT_SUCCESS_U("0xDEADBEEF", 0xDEADBEEF, false, 0);
  TEST_PARSE_INT_SUCCESS_U("0xdeadbeef", 0xdeadbeef, false, 0);

  // Large hex values
  hostmax_t large_hex = {0x123456789ABCDEF};
  TEST_PARSE_INT_SUCCESS_H("0x123456789ABCDEF", large_hex, false, 0);
}

/// Test octal integer literals.
static void test_octal(void) {
  // Basic octal integers
  TEST_PARSE_INT_SUCCESS_I("00", 00, false, 0);
  TEST_PARSE_INT_SUCCESS_I("01", 01, false, 0);
  TEST_PARSE_INT_SUCCESS_I("07", 07, false, 0);
  TEST_PARSE_INT_SUCCESS_I("010", 010, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0777", 0777, false, 0);
  TEST_PARSE_INT_SUCCESS_I("01234567", 01234567, false, 0);
}

/// Test binary integer literals (a GNU extension, C23 6.4.4.1), accepted as Clang accepts them.
static void test_binary(void) {
  TEST_PARSE_INT_SUCCESS_I("0b0", 0, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0b1", 1, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0b101", 5, false, 0);
  TEST_PARSE_INT_SUCCESS_I("0B11u", 3, true, 0);
  TEST_PARSE_INT_SUCCESS_I("0b111ULL", 7, true, 2);
  TEST_PARSE_INT_SUCCESS_I("0b0010l", 2, false, 1);
  hostmax_t top = {UINT64_C(0x8000000000000000)};
  TEST_PARSE_INT_SUCCESS_H(
      "0b1000000000000000000000000000000000000000000000000000000000000000", top, false, 0);
  TEST_PARSE_INT_FAIL("0b", "invalid binary constant");
  TEST_PARSE_INT_FAIL("0B", "invalid binary constant");
  TEST_PARSE_INT_FAIL("0bu", "invalid binary constant");
  TEST_PARSE_INT_FAIL("0b12", "invalid binary constant");
  TEST_PARSE_INT_FAIL("0b2", "invalid binary constant");
  TEST_PARSE_INT_FAIL("0b1e1", "invalid binary constant");
  TEST_PARSE_INT_FAIL(
      "0b10000000000000000000000000000000000000000000000000000000000000000",
      "integer literal is too large to be represented in any integer type");
}

/// Test unsigned suffix (u/U).
static void test_unsigned_suffix(void) {
  // Decimal with u/U
  TEST_PARSE_INT_SUCCESS_I("0u", 0, true, 0);
  TEST_PARSE_INT_SUCCESS_I("0U", 0, true, 0);
  TEST_PARSE_INT_SUCCESS_I("42u", 42, true, 0);
  TEST_PARSE_INT_SUCCESS_I("42U", 42, true, 0);

  // Hex with u/U
  TEST_PARSE_INT_SUCCESS_I("0xFFu", 0xFF, true, 0);
  TEST_PARSE_INT_SUCCESS_I("0xFFU", 0xFF, true, 0);

  // Octal with u/U
  TEST_PARSE_INT_SUCCESS_I("0777u", 0777, true, 0);
  TEST_PARSE_INT_SUCCESS_I("0777U", 0777, true, 0);
}

/// Test long suffix (l/L).
static void test_long_suffix(void) {
  // Single l/L
  TEST_PARSE_INT_SUCCESS_I("0l", 0, false, 1);
  TEST_PARSE_INT_SUCCESS_I("0L", 0, false, 1);
  TEST_PARSE_INT_SUCCESS_I("42l", 42, false, 1);
  TEST_PARSE_INT_SUCCESS_I("42L", 42, false, 1);

  // Double ll/LL
  TEST_PARSE_INT_SUCCESS_I("0ll", 0, false, 2);
  TEST_PARSE_INT_SUCCESS_I("0LL", 0, false, 2);
  TEST_PARSE_INT_SUCCESS_I("42ll", 42, false, 2);
  TEST_PARSE_INT_SUCCESS_I("42LL", 42, false, 2);
}

/// Test combined suffixes (ul, lu, ull, llu).
static void test_combined_suffixes(void) {
  // ul/UL combinations
  TEST_PARSE_INT_SUCCESS_I("42ul", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42uL", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42Ul", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42UL", 42, true, 1);

  // lu/LU combinations
  TEST_PARSE_INT_SUCCESS_I("42lu", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42lU", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42Lu", 42, true, 1);
  TEST_PARSE_INT_SUCCESS_I("42LU", 42, true, 1);

  // ull/ULL combinations
  TEST_PARSE_INT_SUCCESS_I("42ull", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42uLL", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42Ull", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42ULL", 42, true, 2);

  // llu/LLU combinations
  TEST_PARSE_INT_SUCCESS_I("42llu", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42llU", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42LLu", 42, true, 2);
  TEST_PARSE_INT_SUCCESS_I("42LLU", 42, true, 2);
}

/// Test invalid integer literals.
static void test_invalid_literals(void) {
  // Empty string
  TEST_PARSE_INT_FAIL("", "invalid integer constant");

  // Invalid characters
  TEST_PARSE_INT_FAIL("123abc", "invalid integer constant");
  TEST_PARSE_INT_FAIL("0xGHI", "invalid hex constant");
  TEST_PARSE_INT_FAIL("089", "invalid octal constant"); // Invalid octal

  // Invalid hex format
  TEST_PARSE_INT_FAIL("0x", "invalid hex constant");
  TEST_PARSE_INT_FAIL("0X", "invalid hex constant");

  // Invalid suffixes
  TEST_PARSE_INT_FAIL("42lll", "invalid integer constant"); // Too many l's
  TEST_PARSE_INT_FAIL("42uu", "invalid integer constant"); // Duplicate u
  TEST_PARSE_INT_FAIL("42ulul", "invalid integer constant"); // Duplicate suffix
  TEST_PARSE_INT_FAIL("42d", "invalid integer constant"); // Invalid suffix
}

/// Test edge cases and special values.
static void test_edge_cases(void) {
  // Maximum values (assuming 64-bit hostmax_t)
  hostmax_t max_signed = {0x7FFFFFFFFFFFFFFFLL};
  TEST_PARSE_INT_SUCCESS_H("9223372036854775807", max_signed, false, 0);
  TEST_PARSE_INT_SUCCESS_H("0x7FFFFFFFFFFFFFFF", max_signed, false, 0);

  hostmax_t max_unsigned = {0xFFFFFFFFFFFFFFFFULL};
  TEST_PARSE_INT_SUCCESS_H("18446744073709551615u", max_unsigned, true, 0);
  TEST_PARSE_INT_SUCCESS_H("0xFFFFFFFFFFFFFFFFu", max_unsigned, true, 0);
  // The maximum is accepted without a u suffix too: typing is the caller's job.
  TEST_PARSE_INT_SUCCESS_H("18446744073709551615", max_unsigned, false, 0);
  TEST_PARSE_INT_SUCCESS_H("0xFFFFFFFFFFFFFFFF", max_unsigned, false, 0);
  TEST_PARSE_INT_SUCCESS_H("0xFFFFFFFFFFFFFFFFll", max_unsigned, false, 2);

  // Large octal
  hostmax_t large_octal = {01777777777777777777777ULL};
  TEST_PARSE_INT_SUCCESS_H("01777777777777777777777", large_octal, false, 0);
}

/// Test overflow cases - values too large for any integer type.
static void test_overflow(void) {
  // Decimal overflow - add one digit to max uint64
  TEST_PARSE_INT_FAIL(
      "18446744073709551616", "integer literal is too large to be represented in any integer type");
  TEST_PARSE_INT_FAIL(
      "99999999999999999999999999999",
      "integer literal is too large to be represented in any integer type");

  // Hex overflow - exceeds 64 bits
  TEST_PARSE_INT_FAIL(
      "0x10000000000000000", "integer literal is too large to be represented in any integer type");
  TEST_PARSE_INT_FAIL(
      "0xFFFFFFFFFFFFFFFF0", "integer literal is too large to be represented in any integer type");

  // Octal overflow
  TEST_PARSE_INT_FAIL(
      "02000000000000000000000",
      "integer literal is too large to be represented in any integer type");

  // Overflow with suffixes
  TEST_PARSE_INT_FAIL(
      "18446744073709551616u",
      "integer literal is too large to be represented in any integer type");
  TEST_PARSE_INT_FAIL(
      "18446744073709551616ull",
      "integer literal is too large to be represented in any integer type");
}

/// Test that the radix is recorded, so that C99 6.4.4.1 typing can tell decimal from octal/hex.
static void test_radix(void) {
  TEST_PARSE_INT_RADIX("1", 10);
  TEST_PARSE_INT_RADIX("4294967295", 10);
  TEST_PARSE_INT_RADIX("10LL", 10);
  TEST_PARSE_INT_RADIX("0", 8);
  TEST_PARSE_INT_RADIX("0u", 8);
  TEST_PARSE_INT_RADIX("00", 8);
  TEST_PARSE_INT_RADIX("017ul", 8);
  TEST_PARSE_INT_RADIX("0xFFFFFFFF", 16);
  TEST_PARSE_INT_RADIX("0X0", 16);
  TEST_PARSE_INT_RADIX("0xffLLU", 16);
  TEST_PARSE_INT_RADIX("0b1", 2);
  TEST_PARSE_INT_RADIX("0B10u", 2);
}

/// Test that a failed parse leaves the result zeroed, as documented.
static void test_zeroed_on_error(void) {
  // Suffixes are parsed before the digits are found to be invalid.
  TEST_PARSE_INT_FAIL_ZEROED("42xul", "invalid integer constant");
  TEST_PARSE_INT_FAIL_ZEROED("0x1gLL", "invalid hex constant");
  TEST_PARSE_INT_FAIL_ZEROED("09u", "invalid octal constant");
  TEST_PARSE_INT_FAIL_ZEROED("18446744073709551616ul", "too large");
  // Nothing but a suffix: this used to be reported as a floating-point constant.
  TEST_PARSE_INT_FAIL_ZEROED("ul", "invalid integer constant");
  TEST_PARSE_INT_FAIL_ZEROED("LL", "invalid integer constant");
}

/// Test parsing with partial ranges.
static void test_partial_ranges(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);

  // Set source with multiple tokens
  TestSourceMgr_setSource(&tsm, "  42ul  ", "test.c");

  // Parse just the integer literal (skip whitespace)
  const char *start = tsm.testBuffer->buffer.start + 2; // Skip 2 spaces
  const char *end = start + 4; // "42ul"
  SMRange range = {start, end};

  ParsedInt pi;
  bool result = ParseHostInt_parse(&tsm.sm, range, &pi);
  TEST_ASSERT(result, "ParseHostInt_parse should succeed on trimmed range");
  TEST_ASSERT(hostmax_eq(pi.value, hostmax_from_int(42)), "Integer value should be 42");
  TEST_ASSERT(pi.u == true, "Should have unsigned suffix");
  TEST_ASSERT(pi.lc == 1, "Should have one long suffix");

  TestSourceMgr_done(&tsm);
}

/// Parse \p source, which must fail with exactly one error containing \p message, and check
/// that the error is at \p startOff with the range [\p startOff, \p endOff), both relative to
/// the start of \p source. An \p endOff of -1 means that the error has no range.
///
/// \param source the literal
/// \param message a substring of the expected error message
/// \param startOff the expected offset of the error location
/// \param endOff the expected offset of the end of the error range, or -1 for no range
static void expectErrorRange(const char *source, const char *message, int startOff, int endOff) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  const char *start = tsm.testBuffer->buffer.start;

  ParsedInt pi;
  TEST_ASSERT(
      !ParseHostInt_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi),
      "ParseHostInt_parse should fail");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 1), "Expected exactly one error");
  TEST_ASSERT(TestSourceMgr_hasErrorContaining(&tsm, message), "Missing expected error message");
  CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);
  TEST_ASSERT(diag->primaryLoc == start + startOff, "Wrong error location");
  if (endOff < 0) {
    TEST_ASSERT(diag->primaryRange.start == NULL, "The error should have no range");
  } else {
    TEST_ASSERT(diag->primaryRange.start == start + startOff, "Wrong error range start");
    TEST_ASSERT(diag->primaryRange.end == start + endOff, "Wrong error range end");
  }

  TestSourceMgr_done(&tsm);
}

/// Test error locations and ranges: an invalid character is included in the range, unless it is
/// a control character; an overflow highlights up to the first digit that doesn't fit.
static void test_error_locations(void) {
  expectErrorRange("123xyz456", "invalid integer constant", 0, 4);
  expectErrorRange("0x1g", "invalid hex constant", 0, 4);
  expectErrorRange("089", "invalid octal constant", 0, 2);
  expectErrorRange("0x1\x19", "invalid hex constant", 0, 3);
  expectErrorRange("0x", "invalid hex constant", 0, 2);
  expectErrorRange("0xu", "invalid hex constant", 0, 2);
  expectErrorRange("0b", "invalid binary constant", 0, 2);
  expectErrorRange("0bu", "invalid binary constant", 0, 2);
  expectErrorRange("0b12", "invalid binary constant", 0, 4);
  expectErrorRange("ul", "invalid integer constant", 0, 2);
  expectErrorRange("abc", "invalid integer constant", 0, -1);
  expectErrorRange("18446744073709551616", "integer literal is too large", 0, 20);
  expectErrorRange("184467440737095516150", "integer literal is too large", 0, 21);
  expectErrorRange("0x123456789abcdef01", "integer literal is too large", 0, 19);
  expectErrorRange("02000000000000000000000", "integer literal is too large", 0, 23);
}

/// Test that control bytes are not taken for hex digits: OR-ing 0x20 into 0x10-0x19 used to map
/// them onto '0'-'9'.
static void test_control_bytes(void) {
  TEST_PARSE_INT_FAIL("0x\x15", "invalid hex constant");
  TEST_PARSE_INT_FAIL("0x1\x19", "invalid hex constant");
  TEST_PARSE_INT_FAIL("0x\x10\x11", "invalid hex constant");
  TEST_PARSE_INT_FAIL("1\x15", "invalid integer constant");
  TEST_PARSE_INT_FAIL("0\x15", "invalid octal constant");
}

/// Test that ll must be written in one case, also next to u.
static void test_mixed_case_suffixes(void) {
  TEST_PARSE_INT_FAIL("42lL", "invalid integer constant");
  TEST_PARSE_INT_FAIL("42Ll", "invalid integer constant");
  TEST_PARSE_INT_FAIL("42uLl", "invalid integer constant");
  TEST_PARSE_INT_FAIL("42lLu", "invalid integer constant");
  TEST_PARSE_INT_FAIL("0x1Llu", "invalid hex constant");
}

/// Check ParseHostInt_parseAllowTooLarge() on \p source.
///
/// \param source the literal
/// \param ok whether it must succeed
/// \param tooLarge whether the too-large flag must be set (when it succeeds)
/// \param message the expected error message when it fails, NULL when it succeeds
/// \param endOff the expected offset of the end of the error range (when it fails)
static void
expectAllowTooLarge(const char *source, bool ok, bool tooLarge, const char *message, int endOff) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, source, "test.c");
  const char *start = tsm.testBuffer->buffer.start;

  ParsedInt pi;
  bool flag = !tooLarge;
  bool result =
      ParseHostInt_parseAllowTooLarge(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi, &flag);
  if (result != ok) {
    printf("  source: %s\n", source);
    TestSourceMgr_dumpDiagnostics(&tsm);
    TEST_FAIL("unexpected result of ParseHostInt_parseAllowTooLarge()");
  }
  if (ok) {
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 0, "Should report nothing");
    TEST_ASSERT(flag == tooLarge, "Wrong too-large flag");
    TEST_ASSERT(pi.radix == 10, "The radix is set");
  } else {
    TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 1), "Expected exactly one error");
    CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&tsm);
    TEST_ASSERT(strcmp(diag->message, message) == 0, "Wrong error message");
    TEST_ASSERT(diag->primaryLoc == start, "Wrong error location");
    TEST_ASSERT(diag->primaryRange.start == start, "Wrong error range start");
    TEST_ASSERT(diag->primaryRange.end == start + endOff, "Wrong error range end");
  }
  TestSourceMgr_done(&tsm);
}

/// ParseHostInt_parseAllowTooLarge(): a value above 2^64-1 sets the flag instead of being an
/// error, and keeps its low 64 bits; a malformed constant is reported as by ParseHostInt_parse(),
/// also when it is malformed after the digit where the value overflows.
static void test_allow_too_large(void) {
  expectAllowTooLarge("18446744073709551616", true, true, NULL, 0);
  expectAllowTooLarge("1844674407370955161500000", true, true, NULL, 0);
  expectAllowTooLarge("18446744073709551616u", true, true, NULL, 0);
  expectAllowTooLarge("18446744073709551615", true, false, NULL, 0);
  expectAllowTooLarge("12", true, false, NULL, 0);
  expectAllowTooLarge("12abc", false, false, "invalid integer constant", 3);
  expectAllowTooLarge("18446744073709551616abc", false, false, "invalid integer constant", 21);
  expectAllowTooLarge("1844674407370955161600abc", false, false, "invalid integer constant", 23);

  // The value of one too large is its low 64 bits, as Clang takes it after its error.
  static const struct {
    const char *src;
    uint64_t low;
  } lows[] = {
      {"0x10000000000000001", 1},
      {"0xFFFFFFFFFFFFFFFF0", UINT64_C(0xFFFFFFFFFFFFFFF0)},
      {"18446744073709551626", 10},
      {"0b100000000000000000000000000000000000000000000000000000000000000011", 3},
  };
  for (size_t i = 0; i < sizeof(lows) / sizeof(lows[0]); ++i) {
    TestSourceMgr low;
    TestSourceMgr_init(&low);
    TestSourceMgr_setSource(&low, lows[i].src, "test.c");
    ParsedInt v;
    bool big = false;
    TEST_ASSERT(
        ParseHostInt_parseAllowTooLarge(&low.sm, TestSourceMgr_getSourceRange(&low), &v, &big) &&
            big && hostmax_to_uintmax_t(v.value) == lows[i].low,
        "the low 64 bits");
    TestSourceMgr_done(&low);
  }

  TEST_PARSE_INT_FAIL("08", "invalid octal constant");
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "08", "test.c");
  ParsedInt pi;
  bool flag = true;
  TEST_ASSERT(
      !ParseHostInt_parseAllowTooLarge(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi, &flag),
      "08 is malformed");
  TEST_ASSERT(TestSourceMgr_hasErrorContaining(&tsm, "invalid octal constant"), "octal error");
  TestSourceMgr_done(&tsm);

  // ParseHostInt_parse() reports the first error, the overflow, as before.
  expectErrorRange("18446744073709551616abc", "integer literal is too large", 0, 20);
}

/// A binary prefix followed by a binary digit is an extension, reported under -pedantic at the
/// constant; a prefix without one is not.
static void test_binary_extension(void) {
  static const struct {
    const char *src;
    bool warns;
  } rows[] = {
      {"0b1", true},
      {"0B0u", true},
      {"0b12", true},
      {"0b", false},
      {"0b2", false},
      {"0x1b", false},
      {"11", false},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    TestSourceMgr tsm;
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, rows[i].src, "test.c");
    SourceMgr_setPedantic(&tsm.sm, true, false);
    ParsedInt pi;
    ParseHostInt_parse(&tsm.sm, TestSourceMgr_getSourceRange(&tsm), &pi);
    TEST_ASSERT(
        TestSourceMgr_hasWarningAt(&tsm, 1, 1, "binary integer literals are a GNU extension") ==
            rows[i].warns,
        "the extension warning");
    TestSourceMgr_done(&tsm);
  }
}

int test_parsehostint_main(void) {
  printf("Testing ParseHostInt...\n");

  test_basic_decimals();
  test_hexadecimal();
  test_octal();
  test_binary();
  test_unsigned_suffix();
  test_long_suffix();
  test_combined_suffixes();
  test_invalid_literals();
  test_edge_cases();
  test_overflow();
  test_radix();
  test_zeroed_on_error();
  test_partial_ranges();
  test_error_locations();
  test_control_bytes();
  test_mixed_case_suffixes();
  test_allow_too_large();
  test_binary_extension();

  printf("All ParseHostInt tests passed!\n");
  return 0;
}
