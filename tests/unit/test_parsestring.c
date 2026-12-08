/// Test suite for ParseString module.

#include "BufferZ.h"
#include "ParseString.h"
#include "StringBuffer.h"
#include "TestSourceMgr.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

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

  bool result = parseCString(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, output);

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
  // parseCString expects quotes, so add them.
  const char quote = isChar ? '\'' : '"';
  StringBuffer buf;
  StringBuffer_init(&buf);
  StringBuffer_pushBack(&buf, quote);
  StringBuffer_append(&buf, input);
  StringBuffer_pushBack(&buf, quote);

  TestSourceMgr sm;
  TestSourceMgr_init(&sm);
  TestSourceMgr_setSource(&sm, buf.data, "test.c");

  bool result = parseCString(&sm.sm, TestSourceMgr_getSourceRange(&sm), isChar, output);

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
      !parseCString(&sm.sm, TestSourceMgr_getSourceRange(&sm), false, &output),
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

  StringBuffer_done(&output);
}

/// Test error cases.
static void testErrors(void) {
  StringBuffer output;
  StringBuffer_init(&output);

  // Test invalid hex escape
  TEST_ASSERT(!parseHelper("\\x", &output, false), "Should fail on \\x with no digits");
  TEST_ASSERT(!parseHelper("\\xg", &output, false), "Should fail on \\x with non-hex");

  // Test incomplete universal character names
  TEST_ASSERT(!parseHelper("\\u12", &output, false), "Should fail on incomplete \\u");
  TEST_ASSERT(!parseHelper("\\U1234567", &output, false), "Should fail on incomplete \\U");

  // Test invalid universal character values
  TEST_ASSERT(!parseHelper("\\u0001", &output, false), "Should fail on \\u0001 (< 0xA0)");
  TEST_ASSERT(!parseHelper("\\uD800", &output, false), "Should fail on surrogate \\uD800");

  // Test unknown escape
  TEST_ASSERT(!parseHelper("\\k", &output, false), "Should fail on unknown escape \\k");

  // Test incomplete escape at end
  TEST_ASSERT(!parseHelper("test\\", &output, false), "Should fail on incomplete escape");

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
      !parseLiteral("'a", &output, true, "unterminated char constant"),
      "Unterminated character constant should fail");
  TEST_ASSERT(
      !parseLiteral("'\\400'", &output, true, "octal escape sequence out of range in character"),
      "'\\400' should be out of range");
  TEST_ASSERT(
      !parseLiteral("'\\q'", &output, true, "unknown escape sequence '\\q' in character"),
      "Unknown escape should fail");
  TEST_ASSERT(
      !parseLiteral("L'a'", &output, true, "wide character constants are not supported"),
      "Wide character constant should fail");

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
  testMixedContent();

  TEST_PASS();
  return 0;
}
