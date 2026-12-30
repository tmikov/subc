/// Test suite for ParseString module.

#include "BufferZ.h"
#include "ParseString.h"
#include "StringBuffer.h"
#include "TestSourceMgr.h"
#include "test_common.h"
#include "xmalloc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/// Decode the ordinary or `u8` literal \p range with ParseString_parseLiteral(), in the encoding
/// its own prefix names.
///
/// \param sm the source manager
/// \param range the whole literal
/// \param isChar true for character constant, false for string
/// \param output receives the bytes
/// \return the result of ParseString_parseLiteral()
static bool parseOwn(SourceMgr *sm, SMRange range, bool isChar, StringBuffer *output) {
  return ParseString_parseLiteral(sm, range, isChar, ParseString_getEncoding(range, NULL), output);
}

/// Parse a complete literal token (including quotes) and check the diagnostics.
///
/// \param literal the literal as it appears in the source
/// \param output the StringBuffer to store result
/// \param isChar true for character constant, false for string
/// \param errorSubstring if not NULL, exactly one error containing it must be reported; if NULL,
///     no diagnostics must be reported
/// \return true if parsing succeeded
static bool
parseLiteral(const char *literal, StringBuffer *output, bool isChar, const char *errorSubstring) {
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, literal, "test.c");

  bool result = parseOwn(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, output);

  if (errorSubstring) {
    TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&sm, 1), "Expected exactly one error");
    TEST_ASSERT(
        TestSourceMgr_hasErrorContaining(&sm, errorSubstring), "Missing expected error message");
  } else {
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&sm) == 0, "Unexpected diagnostics");
  }

  TestSourceMgr_done(&sm);
  return result;
}

/// Helper to parse a string literal or character constant for testing.
///
/// \param input the literal contents (without quotes)
/// \param output the StringBuffer to store result
/// \param isChar true for character constant, false for string
/// \return true if parsing succeeded
static bool parseHelper(const char *input, StringBuffer *output, bool isChar) {
  // ParseString_parseLiteral expects quotes, so add them.
  const char quote = isChar ? '\'' : '"';
  StringBuffer buf;
  StringBuffer_init(&buf);
  StringBuffer_pushBack(&buf, quote);
  StringBuffer_append(&buf, input);
  StringBuffer_pushBack(&buf, quote);

  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, buf.data, "test.c");

  bool result = parseOwn(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, output);

  TestSourceMgr_done(&sm);
  StringBuffer_done(&buf);
  return result;
}

/// Test simple escape sequences.
static void testSimpleEscapes(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test all simple escape sequences
  TEST_ASSERT(
      parseHelper("\\a\\b\\f\\n\\r\\t\\v", &output, false), "Failed to parse simple escapes");
  TEST_ASSERT(output.length == 7, "Wrong length for simple escapes");
  TEST_ASSERT(output.data[0] == '\a', "Wrong escape for \\a");
  TEST_ASSERT(output.data[1] == '\b', "Wrong escape for \\b");
  TEST_ASSERT(output.data[2] == '\f', "Wrong escape for \\f");
  TEST_ASSERT(output.data[3] == '\n', "Wrong escape for \\n");
  TEST_ASSERT(output.data[4] == '\r', "Wrong escape for \\r");
  TEST_ASSERT(output.data[5] == '\t', "Wrong escape for \\t");
  TEST_ASSERT(output.data[6] == '\v', "Wrong escape for \\v");

  // Test quote escapes
  TEST_ASSERT(parseHelper("\\'\\\"\\?\\\\", &output, false), "Failed to parse quote escapes");
  TEST_ASSERT(output.length == 4, "Wrong length for quote escapes");
  TEST_ASSERT(output.data[0] == '\'', "Wrong escape for \\'");
  TEST_ASSERT(output.data[1] == '"', "Wrong escape for \\\"");
  TEST_ASSERT(output.data[2] == '?', "Wrong escape for \\?");
  TEST_ASSERT(output.data[3] == '\\', "Wrong escape for \\\\");

  StringBuffer_done(&output);
}

/// Test octal escape sequences.
static void testOctalEscapes(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test single digit octal
  TEST_ASSERT(parseHelper("\\0\\1\\7", &output, false), "Failed to parse single digit octal");
  TEST_ASSERT(output.length == 3, "Wrong length for single digit octal");
  TEST_ASSERT(output.data[0] == '\0', "Wrong value for \\0");
  TEST_ASSERT(output.data[1] == '\1', "Wrong value for \\1");
  TEST_ASSERT(output.data[2] == '\7', "Wrong value for \\7");

  // Test two digit octal
  TEST_ASSERT(parseHelper("\\12\\77", &output, false), "Failed to parse two digit octal");
  TEST_ASSERT(output.length == 2, "Wrong length for two digit octal");
  TEST_ASSERT(output.data[0] == '\12', "Wrong value for \\12");
  TEST_ASSERT(output.data[1] == '\77', "Wrong value for \\77");

  // Test three digit octal
  TEST_ASSERT(parseHelper("\\123\\377", &output, false), "Failed to parse three digit octal");
  TEST_ASSERT(output.length == 2, "Wrong length for three digit octal");
  TEST_ASSERT(output.data[0] == '\123', "Wrong value for \\123");
  TEST_ASSERT((unsigned char)output.data[1] == 255, "Wrong value for \\377");

  // Test that octal stops at 3 digits
  TEST_ASSERT(parseHelper("\\0223", &output, false), "Failed to parse octal with trailing digit");
  TEST_ASSERT(output.length == 2, "Wrong length for \\0223");
  TEST_ASSERT(output.data[0] == '\022', "Wrong value for \\022");
  TEST_ASSERT(output.data[1] == '3', "Wrong trailing character");

  StringBuffer_done(&output);
}

/// Test hexadecimal escape sequences.
static void testHexEscapes(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test single hex digit
  TEST_ASSERT(parseHelper("\\x0\\x9\\xa\\xF", &output, false), "Failed to parse single hex digit");
  TEST_ASSERT(output.length == 4, "Wrong length for single hex digit");
  TEST_ASSERT(output.data[0] == '\x0', "Wrong value for \\x0");
  TEST_ASSERT(output.data[1] == '\x9', "Wrong value for \\x9");
  TEST_ASSERT(output.data[2] == '\xa', "Wrong value for \\xa");
  TEST_ASSERT(output.data[3] == '\xF', "Wrong value for \\xF");

  // Test two hex digits
  TEST_ASSERT(parseHelper("\\x12\\xFF", &output, false), "Failed to parse two hex digits");
  TEST_ASSERT(output.length == 2, "Wrong length for two hex digits");
  TEST_ASSERT(output.data[0] == '\x12', "Wrong value for \\x12");
  TEST_ASSERT((unsigned char)output.data[1] == 255, "Wrong value for \\xFF");

  // Hex escapes consume all following hex digits; leading zeros don't count towards the range.
  TEST_ASSERT(parseHelper("\\x00000041g", &output, false), "Failed to parse long hex sequence");
  TEST_ASSERT(output.length == 2, "Wrong length for \\x00000041g");
  TEST_ASSERT(output.data[0] == 'A', "Wrong value for \\x00000041");
  TEST_ASSERT(output.data[1] == 'g', "Wrong trailing character");

  StringBuffer_done(&output);
}

/// Test that hex escapes whose value doesn't fit in a byte are diagnosed (C99 6.4.4.4p9).
static void testHexEscapeRange(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  TEST_ASSERT(
      !parseLiteral("\"\\x100\"", &output, false, "hex escape sequence out of range in string"),
      "\\x100 should be out of range");
  TEST_ASSERT(output.length == 1, "Wrong length for \\x100");
  TEST_ASSERT((unsigned char)output.data[0] == 0xFF, "Out-of-range \\x100 should clamp to 0xFF");

  // Many digits: must not wrap around to an in-range value.
  TEST_ASSERT(
      !parseLiteral(
          "\"a\\x10000000041g\"", &output, false, "hex escape sequence out of range in string"),
      "\\x10000000041 should be out of range");
  TEST_ASSERT(output.length == 3, "Wrong length after out-of-range hex escape");
  TEST_ASSERT(output.data[2] == 'g', "Parsing should continue after the escape");

  TEST_ASSERT(
      !parseLiteral("'\\x1FF'", &output, true, "hex escape sequence out of range in character"),
      "\\x1FF should be out of range in a character constant");

  // The error range covers the whole escape sequence.
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, "\"ab\\x123g\"", "test.c");
  const char *start = sm.testBuffer->buffer.start;
  TEST_ASSERT(
      !parseOwn(&sm.sm, TestSourceMgr_getSourceRange(&sm), false, &output),
      "\\x123 should be out of range");
  CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&sm);
  TEST_ASSERT(diag != NULL, "Missing diagnostic");
  TEST_ASSERT(diag->primaryRange.start == start + 3, "Error range should start at the backslash");
  TEST_ASSERT(diag->primaryRange.end == start + 8, "Error range should end after the digits");
  TestSourceMgr_done(&sm);

  // Maximum in-range values.
  TEST_ASSERT(parseLiteral("\"\\xff\\x0FF\"", &output, false, NULL), "\\xff should be valid");
  TEST_ASSERT(output.length == 2, "Wrong length for \\xff\\x0FF");
  TEST_ASSERT((unsigned char)output.data[0] == 0xFF, "Wrong value for \\xff");
  TEST_ASSERT((unsigned char)output.data[1] == 0xFF, "Wrong value for \\x0FF");

  StringBuffer_done(&output);
}

/// Test universal character names.
static void testUniversalCharNames(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test \u with valid characters
  TEST_ASSERT(parseHelper("\\u0024", &output, false), "Failed to parse \\u0024");
  TEST_ASSERT(output.length == 1, "Wrong length for \\u0024");
  TEST_ASSERT(output.data[0] == '$', "Wrong value for \\u0024");

  // $, @ and ` are the only characters below 0xA0 that may be named; 0xA0 is the first other one.
  TEST_ASSERT(parseLiteral("\"\\u0040\\u0060\"", &output, false, NULL), "Failed to parse @ and `");
  TEST_ASSERT(output.length == 2, "Wrong length for \\u0040\\u0060");
  TEST_ASSERT(output.data[0] == '@' && output.data[1] == '`', "Wrong value for \\u0040\\u0060");
  TEST_ASSERT(parseLiteral("\"\\u00A0\"", &output, false, NULL), "Failed to parse \\u00A0");
  TEST_ASSERT(output.length == 2, "Wrong length for \\u00A0");
  TEST_ASSERT((unsigned char)output.data[0] == 0xC2, "Wrong UTF-8 byte 1 for \\u00A0");
  TEST_ASSERT((unsigned char)output.data[1] == 0xA0, "Wrong UTF-8 byte 2 for \\u00A0");

  // Test \u with 2-byte UTF-8
  TEST_ASSERT(parseHelper("\\u00A9", &output, false), "Failed to parse \\u00A9");
  TEST_ASSERT(output.length == 2, "Wrong length for \\u00A9");
  TEST_ASSERT((unsigned char)output.data[0] == 0xC2, "Wrong UTF-8 byte 1 for \\u00A9");
  TEST_ASSERT((unsigned char)output.data[1] == 0xA9, "Wrong UTF-8 byte 2 for \\u00A9");

  // Test \u with 3-byte UTF-8
  TEST_ASSERT(parseHelper("\\u2665", &output, false), "Failed to parse \\u2665");
  TEST_ASSERT(output.length == 3, "Wrong length for \\u2665");
  TEST_ASSERT((unsigned char)output.data[0] == 0xE2, "Wrong UTF-8 byte 1 for \\u2665");
  TEST_ASSERT((unsigned char)output.data[1] == 0x99, "Wrong UTF-8 byte 2 for \\u2665");
  TEST_ASSERT((unsigned char)output.data[2] == 0xA5, "Wrong UTF-8 byte 3 for \\u2665");

  // Test \U with 4-byte UTF-8
  TEST_ASSERT(parseHelper("\\U0001F600", &output, false), "Failed to parse \\U0001F600");
  TEST_ASSERT(output.length == 4, "Wrong length for \\U0001F600");
  TEST_ASSERT((unsigned char)output.data[0] == 0xF0, "Wrong UTF-8 byte 1 for \\U0001F600");
  TEST_ASSERT((unsigned char)output.data[1] == 0x9F, "Wrong UTF-8 byte 2 for \\U0001F600");
  TEST_ASSERT((unsigned char)output.data[2] == 0x98, "Wrong UTF-8 byte 3 for \\U0001F600");
  TEST_ASSERT((unsigned char)output.data[3] == 0x80, "Wrong UTF-8 byte 4 for \\U0001F600");

  // The largest code point.
  TEST_ASSERT(parseLiteral("\"\\U0010FFFF\"", &output, false, NULL), "Failed to parse \\U0010FFFF");
  TEST_ASSERT(output.length == 4, "Wrong length for \\U0010FFFF");
  TEST_ASSERT((unsigned char)output.data[0] == 0xF4, "Wrong UTF-8 byte 1 for \\U0010FFFF");
  TEST_ASSERT((unsigned char)output.data[3] == 0xBF, "Wrong UTF-8 byte 4 for \\U0010FFFF");

  StringBuffer_done(&output);
}

/// Parse \p literal, which must fail with exactly one error containing \p message, and check that
/// the error is at \p startOff with the range [\p startOff, \p endOff), both relative to the
/// start of the literal. An \p endOff of -1 means that the error has no range.
///
/// \param literal the literal as it appears in the source
/// \param isChar true for character constant, false for string
/// \param message a substring of the expected error message
/// \param startOff the expected offset of the start of the error range
/// \param endOff the expected offset of the end of the error range, or -1 for no range
static void
expectErrorRange(const char *literal, bool isChar, const char *message, int startOff, int endOff) {
  StringBuffer output;
  StringBuffer_init(&output);
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, literal, "test.c");
  const char *start = sm.testBuffer->buffer.start;

  TEST_ASSERT(
      !parseOwn(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, &output), "Parsing should fail");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&sm, 1), "Expected exactly one error");
  CapturedDiagnostic *diag = TestSourceMgr_getFirstError(&sm);
  TEST_ASSERT(diag != NULL, "Missing diagnostic");
  TEST_ASSERT(TestSourceMgr_hasErrorContaining(&sm, message), "Missing expected error message");
  TEST_ASSERT(diag->primaryLoc == start + startOff, "Wrong error location");
  if (endOff < 0) {
    TEST_ASSERT(diag->primaryRange.start == NULL, "The error should have no range");
  } else {
    TEST_ASSERT(diag->primaryRange.start == start + startOff, "Wrong error range start");
    TEST_ASSERT(diag->primaryRange.end == start + endOff, "Wrong error range end");
  }

  TestSourceMgr_done(&sm);
  StringBuffer_done(&output);
}

/// Test error cases: messages, and the location of every kind of escape error (at the backslash,
/// with a range over the escape).
static void testErrors(void) {
  // Invalid hex escapes
  expectErrorRange("\"ab\\x\"", false, "\\x used with no following hex digits in string", 3, 5);
  expectErrorRange("\"ab\\xg\"", false, "\\x used with no following hex digits in string", 3, 5);
  expectErrorRange("\"ab\\x100\"", false, "hex escape sequence out of range in string", 3, 8);

  // Octal out of range, in a string literal too
  expectErrorRange("\"ab\\777\"", false, "octal escape sequence out of range in string", 3, 7);
  expectErrorRange("'\\400'", true, "octal escape sequence out of range in character", 1, 5);

  // Incomplete universal character names
  expectErrorRange("\"ab\\u12\"", false, "incomplete universal character name in string", 3, 7);
  expectErrorRange("\"ab\\u12g\"", false, "incomplete universal character name in string", 3, 7);
  expectErrorRange("\"\\U1234567\"", false, "incomplete universal character name in string", 1, 10);

  // Invalid universal character values
  expectErrorRange(
      "\"ab\\u0001\"", false, "universal character name specifies invalid character", 3, 9);
  expectErrorRange(
      "\"ab\\u009F\"", false, "universal character name specifies invalid character", 3, 9);
  expectErrorRange(
      "\"ab\\uD800\"", false, "universal character name specifies invalid Unicode character", 3, 9);
  expectErrorRange(
      "\"ab\\uDFFF\"", false, "universal character name specifies invalid Unicode character", 3, 9);
  expectErrorRange(
      "\"\\U00110000\"",
      false,
      "universal character name specifies invalid Unicode character",
      1,
      11);

  // Unknown escapes
  expectErrorRange("\"ab\\q\"", false, "unknown escape sequence '\\q' in string", 3, 5);
  expectErrorRange("\"\\k\"", false, "unknown escape sequence '\\k' in string", 1, 3);

  StringBuffer output;
  StringBuffer_init(&output);

  // An invalid universal character name produces no bytes.
  TEST_ASSERT(
      !parseLiteral("\"\\U00110000Z\"", &output, false, "invalid Unicode character"),
      "\\U00110000 should fail");
  TEST_ASSERT(output.length == 1 && output.data[0] == 'Z', "Invalid UCN should produce no bytes");

  // Only the first error is reported, and decoding continues after each error.
  TEST_ASSERT(
      !parseLiteral("\"\\q\\x100\\400Z\"", &output, false, "unknown escape sequence '\\q'"),
      "Several errors should fail");
  TEST_ASSERT(output.length == 3, "Wrong length after several errors");
  TEST_ASSERT((unsigned char)output.data[0] == 0xFF, "\\x100 should clamp to 0xFF");
  TEST_ASSERT((unsigned char)output.data[1] == 0xFF, "\\400 should clamp to 0xFF");
  TEST_ASSERT(output.data[2] == 'Z', "Decoding should continue after the errors");

  StringBuffer_done(&output);
}

/// Test that a literal without an unescaped closing quote is reported as unterminated, at the
/// end of the range, even when its last character is an escaped quote or a backslash.
static void testUnterminated(void) {
  expectErrorRange("\"abc", false, "unterminated string literal", 4, -1);
  expectErrorRange("\"abc\\\"", false, "unterminated string literal", 6, -1);
  expectErrorRange("\"test\\", false, "unterminated string literal", 6, -1);
  expectErrorRange("\"", false, "unterminated string literal", 1, -1);
  expectErrorRange("'a", true, "unterminated character constant", 2, -1);
  expectErrorRange("'\\'", true, "unterminated character constant", 3, -1);
  // A lone quote is unterminated, not empty.
  expectErrorRange("'", true, "unterminated character constant", 1, -1);
  expectErrorRange("''", true, "empty character constant", 0, 2);

  // An earlier escape error is reported instead.
  StringBuffer output;
  StringBuffer_init(&output);
  TEST_ASSERT(
      !parseLiteral("\"\\qabc", &output, false, "unknown escape sequence '\\q'"),
      "Unterminated literal with an escape error should fail");
  StringBuffer_done(&output);
}

/// Test character constants (isChar = true).
static void testCharConstants(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  TEST_ASSERT(parseLiteral("'a'", &output, true, NULL), "Failed to parse 'a'");
  TEST_ASSERT(output.length == 1 && output.data[0] == 'a', "Wrong value for 'a'");

  TEST_ASSERT(parseLiteral("'\\n'", &output, true, NULL), "Failed to parse '\\n'");
  TEST_ASSERT(output.length == 1 && output.data[0] == '\n', "Wrong value for '\\n'");

  // A double quote needs no escape in a character constant; an escaped single quote works.
  TEST_ASSERT(parseLiteral("'\"'", &output, true, NULL), "Failed to parse '\"'");
  TEST_ASSERT(output.length == 1 && output.data[0] == '"', "Wrong value for '\"'");
  TEST_ASSERT(parseLiteral("'\\''", &output, true, NULL), "Failed to parse '\\''");
  TEST_ASSERT(output.length == 1 && output.data[0] == '\'', "Wrong value for '\\''");

  TEST_ASSERT(parseLiteral("'\\x41'", &output, true, NULL), "Failed to parse '\\x41'");
  TEST_ASSERT(output.length == 1 && output.data[0] == 'A', "Wrong value for '\\x41'");
  TEST_ASSERT(parseLiteral("'\\377'", &output, true, NULL), "Failed to parse '\\377'");
  TEST_ASSERT(
      output.length == 1 && (unsigned char)output.data[0] == 0xFF, "Wrong value for '\\377'");

  // Multi-character constants are decoded without a diagnostic.
  TEST_ASSERT(parseLiteral("'ab'", &output, true, NULL), "Failed to parse 'ab'");
  TEST_ASSERT(output.length == 2, "Wrong length for 'ab'");

  // Errors mention character constants.
  TEST_ASSERT(
      !parseLiteral("''", &output, true, "empty character constant"),
      "Empty character constant should fail");
  TEST_ASSERT(
      !parseLiteral("'\\q'", &output, true, "unknown escape sequence '\\q' in character"),
      "Unknown escape should fail");

  StringBuffer_done(&output);
}

/// Test that bytes >= 0x80 are copied verbatim and are not mistaken for hex digits.
static void testHighBytes(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  TEST_ASSERT(parseLiteral("\"\xC3\xA9\"", &output, false, NULL), "Failed to parse UTF-8 bytes");
  TEST_ASSERT(output.length == 2, "Wrong length for UTF-8 bytes");
  TEST_ASSERT((unsigned char)output.data[0] == 0xC3, "Wrong first UTF-8 byte");
  TEST_ASSERT((unsigned char)output.data[1] == 0xA9, "Wrong second UTF-8 byte");

  // A high byte right after \x is not a hex digit.
  TEST_ASSERT(
      !parseLiteral("\"\\x\xE9\"", &output, false, "\\x used with no following hex digits"),
      "\\x followed by a high byte should fail");
  // A high byte terminates the hex digits.
  TEST_ASSERT(parseLiteral("\"\\x41\xE9\"", &output, false, NULL), "Failed to parse \\x41\\xE9");
  TEST_ASSERT(output.length == 2, "Wrong length for \\x41 followed by a high byte");
  TEST_ASSERT(output.data[0] == 'A', "Wrong value for \\x41");
  TEST_ASSERT((unsigned char)output.data[1] == 0xE9, "High byte should be copied verbatim");

  StringBuffer_done(&output);
}

/// Check that \p sm has exactly one diagnostic: an error containing \p message at line 1,
/// column \p column.
///
/// \param sm the source manager the literal was decoded with
/// \param message a substring of the expected error message
/// \param column the expected 1-based column of the error, in the literal as written
static void expectOneErrorAt(TestSourceMgr *sm, const char *message, size_t column) {
  if (TestSourceMgr_getDiagnosticCount(sm) != 1 ||
      !TestSourceMgr_hasErrorAt(sm, 1, column, message)) {
    printf("  expected: error 1:%zu %s\n", column, message);
    TestSourceMgr_dumpDiagnostics(sm);
    TEST_FAIL("Expected exactly one error, at its column");
  }
}

/// Decode \p literal with ParseString_parseLiteral(), which must fail with exactly one error
/// containing \p message, at column \p column.
///
/// \param literal the literal as it appears in the source
/// \param isChar true for character constant, false for string
/// \param message a substring of the expected error message
/// \param column the expected 1-based column of the error
static void
expectBytesErrorAt(const char *literal, bool isChar, const char *message, size_t column) {
  StringBuffer output;
  StringBuffer_init(&output);
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, literal, "test.c");

  TEST_ASSERT(
      !parseOwn(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, &output), "Parsing should fail");
  expectOneErrorAt(&sm, message, column);

  TestSourceMgr_done(&sm);
  StringBuffer_done(&output);
}

/// Decode \p literal with ParseString_parseWideLiteral() in \p encoding and check the result.
///
/// \param literal the literal as it appears in the source, prefix included
/// \param isChar true for character constant, false for string
/// \param encoding the encoding to decode into: LITERAL_ENCODING_WIDE, LITERAL_ENCODING_UTF16 or
///     LITERAL_ENCODING_UTF32
/// \param unitSize the size of a code unit in bytes (2 or 4)
/// \param expected if not NULL, the \p count code units the decoding must give
/// \param count the number of elements of \p expected
/// \param message if NULL, no diagnostic must be reported; otherwise exactly one error
///     containing it must be reported, at column \p column
/// \param column the expected 1-based column of the error
static void checkWideAs(
    const char *literal,
    bool isChar,
    LiteralEncoding encoding,
    unsigned unitSize,
    const uint32_t *expected,
    size_t count,
    const char *message,
    size_t column) {
  StringBuffer units;
  StringBuffer_init(&units);
  // Stale contents must be cleared.
  StringBuffer_append(&units, "junk");
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, literal, "test.c");

  bool ok = ParseString_parseWideLiteral(
      &sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, encoding, unitSize, NULL, &units);
  if (message) {
    TEST_ASSERT(!ok, "Decoding should fail");
    expectOneErrorAt(&sm, message, column);
  } else {
    TEST_ASSERT(ok, "Decoding should succeed");
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&sm) == 0, "Unexpected diagnostics");
  }
  if (expected) {
    TEST_ASSERT(units.length == count * sizeof(uint32_t), "Wrong number of code units");
    for (size_t i = 0; i < count; ++i) {
      uint32_t unit;
      memcpy(&unit, units.data + i * sizeof(uint32_t), sizeof(unit));
      TEST_ASSERT(unit == expected[i], "Wrong code unit");
    }
  }

  TestSourceMgr_done(&sm);
  StringBuffer_done(&units);
}

/// Decode \p literal with ParseString_parseWideLiteral() in the encoding its own prefix names and
/// check the result: checkWideAs() without its \c encoding parameter.
static void checkWide(
    const char *literal,
    bool isChar,
    unsigned unitSize,
    const uint32_t *expected,
    size_t count,
    const char *message,
    size_t column) {
  SMRange range = {literal, literal + strlen(literal)};
  checkWideAs(
      literal,
      isChar,
      ParseString_getEncoding(range, NULL),
      unitSize,
      expected,
      count,
      message,
      column);
}

/// Decode the string literal \p literal with ParseString_parseLiteral() in \p encoding and check
/// the result.
///
/// \param literal the literal as it appears in the source, prefix included
/// \param encoding the encoding to decode into: LITERAL_ENCODING_ORDINARY or LITERAL_ENCODING_UTF8
/// \param expected the \p length bytes the decoding must give
/// \param length the number of bytes of \p expected
/// \param message if NULL, no diagnostic must be reported; otherwise exactly one error
///     containing it must be reported, at column \p column
/// \param column the expected 1-based column of the error
static void checkBytesAs(
    const char *literal,
    LiteralEncoding encoding,
    const char *expected,
    size_t length,
    const char *message,
    size_t column) {
  StringBuffer output;
  StringBuffer_init(&output);
  StringBuffer_append(&output, "junk");
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, literal, "test.c");

  bool ok =
      ParseString_parseLiteral(&sm.sm, TestSourceMgr_getSourceRange(&sm), false, encoding, &output);
  if (message) {
    TEST_ASSERT(!ok, "Decoding should fail");
    expectOneErrorAt(&sm, message, column);
  } else {
    TEST_ASSERT(ok, "Decoding should succeed");
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&sm) == 0, "Unexpected diagnostics");
  }
  TEST_ASSERT(output.length == length, "Wrong number of bytes");
  TEST_ASSERT(memcmp(output.data, expected, length) == 0, "Wrong bytes");

  TestSourceMgr_done(&sm);
  StringBuffer_done(&output);
}

/// Decode \p literal with ParseString_parseWideLiteral(), which must succeed without a
/// diagnostic and give the \p count code units of \p expected.
///
/// \param literal the literal as it appears in the source, prefix included
/// \param isChar true for character constant, false for string
/// \param unitSize the size of a code unit in bytes (2 or 4)
/// \param expected the expected code units
/// \param count the number of elements of \p expected
static void expectWideUnits(
    const char *literal,
    bool isChar,
    unsigned unitSize,
    const uint32_t *expected,
    size_t count) {
  checkWide(literal, isChar, unitSize, expected, count, NULL, 0);
}

/// Decode \p literal with ParseString_parseWideLiteral(), which must fail with exactly one error
/// containing \p message, at column \p column.
///
/// \param literal the literal as it appears in the source, prefix included
/// \param isChar true for character constant, false for string
/// \param unitSize the size of a code unit in bytes (2 or 4)
/// \param message a substring of the expected error message
/// \param column the expected 1-based column of the error
static void expectWideErrorAt(
    const char *literal,
    bool isChar,
    unsigned unitSize,
    const char *message,
    size_t column) {
  checkWide(literal, isChar, unitSize, NULL, 0, message, column);
}

/// Check ParseString_getEncoding() on \p literal, and that ParseString_getPrefix() gives its
/// prefix back.
///
/// \param literal a whole literal token
/// \param encoding the encoding its prefix names
/// \param prefixLength the number of characters before its opening quote
static void expectEncoding(const char *literal, LiteralEncoding encoding, size_t prefixLength) {
  size_t length = 99;
  SMRange range = {literal, literal + strlen(literal)};
  TEST_ASSERT(ParseString_getEncoding(range, &length) == encoding, "Wrong encoding");
  TEST_ASSERT(length == prefixLength, "Wrong prefix length");
  TEST_ASSERT(ParseString_getEncoding(range, NULL) == encoding, "Wrong encoding without a length");
  const char *prefix = ParseString_getPrefix(encoding);
  TEST_ASSERT(strlen(prefix) == prefixLength, "Wrong length of the prefix");
  TEST_ASSERT(memcmp(prefix, literal, prefixLength) == 0, "Wrong prefix");
}

/// Test that the prefix of a literal names its encoding.
static void testGetEncoding(void) {
  expectEncoding("\"x\"", LITERAL_ENCODING_ORDINARY, 0);
  expectEncoding("u8\"x\"", LITERAL_ENCODING_UTF8, 2);
  expectEncoding("L\"x\"", LITERAL_ENCODING_WIDE, 1);
  expectEncoding("u\"x\"", LITERAL_ENCODING_UTF16, 1);
  expectEncoding("U\"x\"", LITERAL_ENCODING_UTF32, 1);
  expectEncoding("'x'", LITERAL_ENCODING_ORDINARY, 0);
  expectEncoding("L'x'", LITERAL_ENCODING_WIDE, 1);
  expectEncoding("u'x'", LITERAL_ENCODING_UTF16, 1);
  expectEncoding("U'x'", LITERAL_ENCODING_UTF32, 1);
}

/// Test the code units of wide and UTF string literals: UTF-16 with surrogate pairs, UTF-32, and
/// wchar_t of either size, from raw UTF-8 and from universal character names alike.
static void testWideStrings(void) {
  expectWideUnits("u\"ab\"", false, 2, (const uint32_t[]){0x61, 0x62}, 2);
  expectWideUnits("U\"ab\"", false, 4, (const uint32_t[]){0x61, 0x62}, 2);
  expectWideUnits("L\"ab\"", false, 4, (const uint32_t[]){0x61, 0x62}, 2);
  expectWideUnits("L\"ab\"", false, 2, (const uint32_t[]){0x61, 0x62}, 2);

  expectWideUnits("u\"\xc3\xa9\"", false, 2, (const uint32_t[]){0xe9}, 1);
  expectWideUnits("u\"\\u00e9\"", false, 2, (const uint32_t[]){0xe9}, 1);

  expectWideUnits("u\"\xf0\x9f\x98\x80\"", false, 2, (const uint32_t[]){0xd83d, 0xde00}, 2);
  expectWideUnits("u\"\\U0001F600\"", false, 2, (const uint32_t[]){0xd83d, 0xde00}, 2);
  expectWideUnits("U\"\xf0\x9f\x98\x80\"", false, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("U\"\\U0001F600\"", false, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("L\"\xf0\x9f\x98\x80\"", false, 2, (const uint32_t[]){0xd83d, 0xde00}, 2);
  expectWideUnits("L\"\\U0001F600\"", false, 2, (const uint32_t[]){0xd83d, 0xde00}, 2);
  expectWideUnits("L\"\xf0\x9f\x98\x80\"", false, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("L\"\\U0001F600\"", false, 4, (const uint32_t[]){0x1f600}, 1);

  expectWideUnits("u\"A\"", false, 2, (const uint32_t[]){0x41}, 1);
  expectWideUnits("u\"a\\nb\\0\"", false, 2, (const uint32_t[]){0x61, 0xa, 0x62, 0}, 4);
  expectWideErrorAt(
      "u\"\\u0041\"", false, 2, "universal character name specifies invalid character", 3);
}

/// Test that an octal or hexadecimal escape gives one code unit, not a code point, within the
/// range of the unit.
static void testWideEscapes(void) {
  expectWideUnits("u\"\\xD800\"", false, 2, (const uint32_t[]){0xd800}, 1);
  expectWideUnits("u\"\\xffff\"", false, 2, (const uint32_t[]){0xffff}, 1);
  expectWideErrorAt(
      "u\"\\x10000\"", false, 2, "hex escape sequence out of range in string literal", 3);
  expectWideUnits("U\"\\xffffffff\"", false, 4, (const uint32_t[]){0xffffffff}, 1);
  expectWideErrorAt(
      "L\"\\x100000000\"", false, 4, "hex escape sequence out of range in string literal", 3);
  expectWideUnits("u\"\\777\"", false, 2, (const uint32_t[]){0x1ff}, 1);

  // Only the first error is reported; an out-of-range escape is clamped to the largest unit and
  // decoding goes on.
  checkWide(
      "u\"\\x10000\\qZ\"",
      false,
      2,
      (const uint32_t[]){0xffff, 0x5a},
      2,
      "hex escape sequence out of range in string literal",
      3);
}

/// Test that raw source bytes that are not valid UTF-8 are an error, at the byte in a string
/// literal and at the start of the token in a character constant.
static void testWideInvalidEncoding(void) {
  expectWideErrorAt("u\"\xff\"", false, 2, "illegal character encoding in string literal", 3);
  // A surrogate encoded in UTF-8, an overlong form and a truncated sequence are invalid too.
  expectWideErrorAt(
      "u\"a\xed\xa0\x80\"", false, 2, "illegal character encoding in string literal", 4);
  expectWideErrorAt("u\"\xc0\x80\"", false, 2, "illegal character encoding in string literal", 3);
  expectWideErrorAt("U\"ab\xc3\"", false, 4, "illegal character encoding in string literal", 5);
  expectWideErrorAt("L'\xff'", true, 4, "illegal character encoding in character literal", 1);
}

/// Test wide and UTF character constants: one code unit, and the errors for more than one
/// character or a character that needs two units.
static void testWideCharConstants(void) {
  expectWideUnits("u'a'", true, 2, (const uint32_t[]){0x61}, 1);
  expectWideUnits("U'a'", true, 4, (const uint32_t[]){0x61}, 1);
  expectWideUnits("L'a'", true, 4, (const uint32_t[]){0x61}, 1);
  expectWideUnits("L'a'", true, 2, (const uint32_t[]){0x61}, 1);
  expectWideErrorAt(
      "u'ab'", true, 2, "Unicode character literals may not contain multiple characters", 1);
  expectWideErrorAt(
      "U'ab'", true, 4, "Unicode character literals may not contain multiple characters", 1);
  expectWideErrorAt(
      "L'ab'", true, 4, "wide character literals may not contain multiple characters", 1);

  expectWideErrorAt(
      "u'\xf0\x9f\x98\x80'",
      true,
      2,
      "character too large for enclosing character literal type",
      1);
  expectWideErrorAt(
      "u'\\U0001F600'", true, 2, "character too large for enclosing character literal type", 1);
  // A character too large for the unit is reported first, before the error of a later escape
  // and the multiple characters, whichever comes first; but an invalid byte in the same run of
  // source characters (up to the next escape) is reported instead, as Clang does.
  static const char *const tooLarge[] = {
      ("u'\xf0\x9f\x98\x80"
       "a'"),
      "u'\\U0001F600a'",
      "u'\\U0001F600\\x10000'",
      "u'a\xf0\x9f\x98\x80'",
      "u'\xf0\x9f\x98\x80\\x10000'",
      "u'\xf0\x9f\x98\x80\\x41'",
      "L'\\U0001F600'",
      "L'\xf0\x9f\x98\x80'",
  };
  for (size_t i = 0; i != sizeof(tooLarge) / sizeof(tooLarge[0]); ++i) {
    expectWideErrorAt(
        tooLarge[i], true, 2, "character too large for enclosing character literal type", 1);
  }
  expectWideErrorAt(
      "u'\xf0\x9f\x98\x80\xff'", true, 2, "illegal character encoding in character literal", 1);
  expectWideUnits("U'\xf0\x9f\x98\x80'", true, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("U'\\U0001F600'", true, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("L'\xf0\x9f\x98\x80'", true, 4, (const uint32_t[]){0x1f600}, 1);
  expectWideUnits("L'\\U0001F600'", true, 4, (const uint32_t[]){0x1f600}, 1);

  expectWideErrorAt("u''", true, 2, "empty character constant", 1);
  expectWideErrorAt("u\"abc", false, 2, "unterminated string literal", 6);
}

/// Test u8 string literals: the bytes of an ordinary literal, with raw source bytes that must be
/// valid UTF-8.
static void testUtf8Bytes(void) {
  StringBuffer output;
  StringBuffer_init(&output);
  TEST_ASSERT(parseLiteral("u8\"\xc3\xa9\\xff\"", &output, false, NULL), "Failed to parse u8");
  TEST_ASSERT(output.length == 3, "Wrong length for u8 literal");
  TEST_ASSERT((unsigned char)output.data[0] == 0xc3, "Wrong u8 byte 1");
  TEST_ASSERT((unsigned char)output.data[1] == 0xa9, "Wrong u8 byte 2");
  TEST_ASSERT((unsigned char)output.data[2] == 0xff, "Wrong u8 byte 3");
  StringBuffer_done(&output);

  expectBytesErrorAt("u8\"\xff\"", false, "illegal character encoding in string literal", 4);
}

/// Test that a piece is decoded in the encoding the caller asks for, which for an unprefixed
/// piece may be that of the prefixed pieces it is concatenated with: its escapes are decoded in
/// the range of that encoding's unit, and its source characters are converted to that encoding,
/// not widened byte by byte.
static void testRequestedEncoding(void) {
  /// A piece decoded into a wide encoding: the units and the error it must give.
  typedef struct {
    /// The piece.
    const char *literal;
    /// The encoding to decode into.
    LiteralEncoding encoding;
    /// The size of its unit.
    unsigned unitSize;
    /// The units of the decoding, best-effort after an error.
    uint32_t units[2];
    /// The number of units.
    size_t count;
    /// NULL, or the error the decoding must report at \c column.
    const char *message;
    /// The column of the error.
    size_t column;
  } Row;
  static const char *const badEncoding = "illegal character encoding in string literal";
  const Row rows[] = {
      // "\xff\x1234" L"b": \x1234 is out of range for the piece alone, not for wchar_t.
      {"\"\\xff\\x1234\"", LITERAL_ENCODING_WIDE, 2, {0xff, 0x1234}, 2, NULL, 0},
      {"\"\\xff\\x1234\"", LITERAL_ENCODING_WIDE, 4, {0xff, 0x1234}, 2, NULL, 0},
      {"L\"b\"", LITERAL_ENCODING_WIDE, 2, {0x62}, 1, NULL, 0},
      // "é" u"x": the source character becomes one UTF-16 unit.
      {"\"\xc3\xa9\"", LITERAL_ENCODING_UTF16, 2, {0xe9}, 1, NULL, 0},
      {"u\"x\"", LITERAL_ENCODING_UTF16, 2, {0x78}, 1, NULL, 0},
      // "\xc3\xa9" L"": the escapes give one unit each.
      {"\"\\xc3\\xa9\"", LITERAL_ENCODING_WIDE, 2, {0xc3, 0xa9}, 2, NULL, 0},
      {"L\"\"", LITERAL_ENCODING_WIDE, 2, {0}, 0, NULL, 0},
      // "😀" u"": a surrogate pair.
      {"\"\xf0\x9f\x98\x80\"", LITERAL_ENCODING_UTF16, 2, {0xd83d, 0xde00}, 2, NULL, 0},
      {"\"\xf0\x9f\x98\x80\"", LITERAL_ENCODING_UTF32, 4, {0x1f600}, 1, NULL, 0},
      // "\xff" L"x" (a raw byte): the source must be valid UTF-8, as in an `L` piece.
      {"\"\xff\"", LITERAL_ENCODING_WIDE, 4, {0}, 0, badEncoding, 2},
      // A prefixed piece in its own encoding.
      {"L\"x\"", LITERAL_ENCODING_WIDE, 4, {0x78}, 1, NULL, 0},
  };
  for (size_t i = 0; i != sizeof(rows) / sizeof(rows[0]); ++i) {
    const Row *r = &rows[i];
    checkWideAs(
        r->literal, false, r->encoding, r->unitSize, r->units, r->count, r->message, r->column);
  }
  expectBytesErrorAt("\"\\x1234\"", false, "hex escape sequence out of range in string", 2);

  // "\xff" u8"x": as in a `u8` piece. Alone, an unprefixed piece copies the byte silently.
  checkBytesAs("\"\xff\"", LITERAL_ENCODING_UTF8, "\xff", 1, badEncoding, 2);
  checkBytesAs("\"\xff\"", LITERAL_ENCODING_ORDINARY, "\xff", 1, NULL, 0);
  // An unprefixed piece as UTF-8, and a u8 piece in its own encoding.
  checkBytesAs("\"\xc3\xa9\"", LITERAL_ENCODING_UTF8, "\xc3\xa9", 2, NULL, 0);
  checkBytesAs("u8\"x\"", LITERAL_ENCODING_UTF8, "x", 1, NULL, 0);
}

/// Test that a prefixed piece cannot be decoded in another encoding than its prefix names.
static void testPrefixMismatchAborts(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      checkWideAs("u\"x\"", false, LITERAL_ENCODING_WIDE, 2, NULL, 0, NULL, 0),
      "a prefixed literal is decoded only in the encoding of its prefix",
      "a u piece decoded as wide should be rejected");
  TEST_ASSERT_ABORTS_WITH(
      checkBytesAs("u8\"x\"", LITERAL_ENCODING_ORDINARY, "x", 1, NULL, 0),
      "a prefixed literal is decoded only in the encoding of its prefix",
      "a u8 piece decoded as ordinary should be rejected");
#endif
}

/// Test the size of a code unit of each encoding, without a target and for a target whose
/// wchar_t has 2 bytes.
static void testUnitSize(void) {
  const LiteralEncoding encodings[] = {
      LITERAL_ENCODING_ORDINARY,
      LITERAL_ENCODING_UTF8,
      LITERAL_ENCODING_WIDE,
      LITERAL_ENCODING_UTF16,
      LITERAL_ENCODING_UTF32,
  };
  const unsigned defaultSizes[] = {1, 1, 4, 2, 4};
  const unsigned shortWcharSizes[] = {1, 1, 2, 2, 4};

  const Target *x86Linux = Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  TEST_ASSERT(x86Linux != NULL, "x86_64-linux-gnu should be known");
  Target shortWchar = *x86Linux;
  shortWchar.wcharType = TARGET_INT_USHORT;

  for (size_t i = 0; i != sizeof(encodings) / sizeof(encodings[0]); ++i) {
    TEST_ASSERT(
        ParseString_getUnitSize(encodings[i], NULL) == defaultSizes[i],
        "Wrong unit size without a target");
    TEST_ASSERT(
        ParseString_getUnitSize(encodings[i], x86Linux) == defaultSizes[i],
        "Wrong unit size for x86_64-linux-gnu");
    TEST_ASSERT(
        ParseString_getUnitSize(encodings[i], &shortWchar) == shortWcharSizes[i],
        "Wrong unit size with a 2-byte wchar_t");
  }
}

/// Decode all of the unterminated literal \p source but its last byte, which completes a UTF-8
/// sequence that the range cuts short: the sequence must be reported at its first byte, at
/// column \p column, without reading past the range.
///
/// \param source an unterminated `u` or `u8` string literal ending in a UTF-8 sequence
/// \param column the expected 1-based column of the error
static void expectTruncatedAtEnd(const char *source, size_t column) {
  StringBuffer output;
  StringBuffer_init(&output);
  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, source, "test.c");
  SMRange range = TestSourceMgr_getSourceRange(&sm);
  --range.end;

  LiteralEncoding encoding = ParseString_getEncoding(range, NULL);
  bool ok = encoding == LITERAL_ENCODING_UTF8
      ? ParseString_parseLiteral(&sm.sm, range, false, encoding, &output)
      : ParseString_parseWideLiteral(&sm.sm, range, false, encoding, 2, NULL, &output);
  TEST_ASSERT(!ok, "Decoding should fail");
  expectOneErrorAt(&sm, "illegal character encoding in string literal", column);

  TestSourceMgr_done(&sm);
  StringBuffer_done(&output);
}

/// Test that the source characters of `u` and `u8` literals must be valid UTF-8 in its shortest
/// form: an overlong form of either length (with a value just under the smallest of the length,
/// and with 0), a value beyond U+10FFFF and a sequence cut short by the end of an unterminated
/// literal are each reported at their first byte. After the error, an invalid byte produces no
/// unit in a wide literal and is copied in a `u8` literal.
static void testInvalidUtf8(void) {
  const char *const literals[] = {
      "\"\xe0\x80\x80\"",
      "\"\xe0\x9f\xbf\"",
      "\"\xf0\x80\x80\x80\"",
      "\"\xf0\x8f\xbf\xbf\"",
      "\"\xf4\x90\x80\x80\"",
  };
  StringBuffer buf;
  StringBuffer_init(&buf);
  for (size_t i = 0; i != sizeof(literals) / sizeof(literals[0]); ++i) {
    StringBuffer_clear(&buf);
    StringBuffer_append(&buf, "u");
    StringBuffer_append(&buf, literals[i]);
    checkWide(buf.data, false, 2, NULL, 0, "illegal character encoding in string literal", 3);
    StringBuffer_clear(&buf);
    StringBuffer_append(&buf, "u8");
    StringBuffer_append(&buf, literals[i]);
    // The bytes of the sequence, without the quotes.
    const char *contents = literals[i] + 1;
    checkBytesAs(
        buf.data,
        LITERAL_ENCODING_UTF8,
        contents,
        strlen(contents) - 1,
        "illegal character encoding in string literal",
        4);
  }
  StringBuffer_done(&buf);

  checkWide(
      "u\"ab\xe2\x82",
      false,
      2,
      (const uint32_t[]){0x61, 0x62},
      2,
      "illegal character encoding in string literal",
      5);
  checkBytesAs(
      "u8\"ab\xe2\x82",
      LITERAL_ENCODING_UTF8,
      "ab\xe2\x82",
      4,
      "illegal character encoding in string literal",
      6);

  // The range ends in the middle of a sequence whose last byte follows it in the buffer.
  expectTruncatedAtEnd("u\"ab\xe2\x82\xac", 5);
  expectTruncatedAtEnd("u8\"ab\xe2\x82\xac", 6);

  checkWide(
      "u\"a\xff"
      "b\"",
      false,
      2,
      (const uint32_t[]){0x61, 0x62},
      2,
      "illegal character encoding in string literal",
      4);
  checkBytesAs(
      "u8\"a\xff"
      "b\"",
      LITERAL_ENCODING_UTF8,
      "a\xff"
      "b",
      3,
      "illegal character encoding in string literal",
      5);
}

/// Test regular characters and mixed content.
static void testMixedContent(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test plain text
  TEST_ASSERT(parseHelper("Hello, World!", &output, false), "Failed to parse plain text");
  TEST_ASSERT(strcmp(output.data, "Hello, World!") == 0, "Wrong plain text");

  // Test mixed escapes and plain text
  TEST_ASSERT(parseHelper("Line 1\\nLine 2\\tTab\\x21", &output, false), "Failed to parse mixed");
  TEST_ASSERT(strcmp(output.data, "Line 1\nLine 2\tTab!") == 0, "Wrong mixed content");

  // Test example from C99 spec
  TEST_ASSERT(parseHelper("\\x12", &output, false), "Failed to parse \\x12");
  TEST_ASSERT(output.length == 1, "Wrong length for \\x12");
  TEST_ASSERT(output.data[0] == '\x12', "Wrong value for \\x12");

  StringBuffer_done(&output);
}

int test_parsestring_main(void) {
  testSimpleEscapes();
  testOctalEscapes();
  testHexEscapes();
  testHexEscapeRange();
  testCharConstants();
  testHighBytes();
  testUniversalCharNames();
  testErrors();
  testUnterminated();
  testMixedContent();
  testGetEncoding();
  testWideStrings();
  testWideEscapes();
  testWideInvalidEncoding();
  testWideCharConstants();
  testUtf8Bytes();
  testRequestedEncoding();
  testPrefixMismatchAborts();
  testUnitSize();
  testInvalidUtf8();

  TEST_PASS();
  return 0;
}
