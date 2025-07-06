/// Test suite for ParseString module.

#include "BufferZ.h"
#include "ParseString.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Helper to parse a string literal for testing.
///
/// \param input The string literal contents (without quotes)
/// \param output The StringBuffer to store result
/// \param isChar True for character constant, false for string
/// \return True if parsing succeeded
static bool parseHelper(const char *input, StringBuffer *output, bool isChar) {
  // Create a copy of the input string that we can own
  size_t len = strlen(input);
  char *buffer = xmalloc(len + 1);
  memcpy(buffer, input, len + 1);

  BufferZ bufferZ;
  BufferZ_init(&bufferZ, buffer, buffer + len, NULL, NULL);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufferZ, NULL);

  SourceMgr sm;
  SourceMgr_init(&sm);
  SourceMgr_addBuffer(&sm, sb, "test.c");

  SMRange range = {buffer, buffer + len};
  bool result = parseCString(&sm, range, isChar, output);

  SourceMgr_done(&sm);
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

  // Test that hex continues beyond 2 digits but truncates to byte
  TEST_ASSERT(parseHelper("\\x123g", &output, false), "Failed to parse long hex sequence");
  TEST_ASSERT(output.length == 2, "Wrong length for \\x123g");
  TEST_ASSERT(output.data[0] == '\x23', "Wrong value for \\x123 (should truncate)");
  TEST_ASSERT(output.data[1] == 'g', "Wrong trailing character");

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
  testUniversalCharNames();
  testErrors();
  testMixedContent();

  TEST_PASS();
}
