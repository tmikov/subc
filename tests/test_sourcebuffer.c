/// \file test_sourcebuffer.c
/// Tests for SourceBuffer module.

#include "test_common.h"

#include "BufferZ.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "VoidVector.h"
#include "xmalloc.h"

#include <stdio.h>
#include <string.h>

/// Test basic initialization and cleanup
static void test_init_done(void) {
  printf("Testing SourceBuffer initialization and cleanup...\n");

  // Create a simple buffer
  const char *content = "line1\nline2\nline3";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Verify initialization
  TEST_ASSERT(!sb.physicalLinesPopulated, "lines should not be populated initially");
  TEST_ASSERT(sb.physicalLines.size == 0, "physical lines should be empty");
  TEST_ASSERT(sb.logicalLineDescriptors.size == 0, "logical descriptors should be empty");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Basic initialization and cleanup\n");
}

/// Test initialization with pre-existing line pointers
static void test_init_with_line_pointers(void) {
  printf("Testing SourceBuffer with pre-existing line pointers...\n");

  const char *content = "line1\nline2\nline3";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  // Create pre-existing line pointers
  VoidVector *linePointers = xmalloc(sizeof(VoidVector));
  VoidVector_init(linePointers);
  VoidVector_pushBack(linePointers, (void *)data); // line 0: "line1"
  VoidVector_pushBack(linePointers, (void *)(data + 6)); // line 1: "line2"
  VoidVector_pushBack(linePointers, (void *)(data + 12)); // line 2: "line3"

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, linePointers, 0);

  // Verify initialization
  TEST_ASSERT(sb.physicalLinesPopulated, "lines should be populated");
  TEST_ASSERT(sb.physicalLines.size == 3, "should have 3 physical lines");

  // Test line access
  const char *line0 = *(const char **)VoidVector_at(&sb.physicalLines, 0);
  const char *line1 = *(const char **)VoidVector_at(&sb.physicalLines, 1);
  const char *line2 = *(const char **)VoidVector_at(&sb.physicalLines, 2);

  TEST_ASSERT(line0 == data, "line 0 should start at buffer beginning");
  TEST_ASSERT(line1 == data + 6, "line 1 should start after first newline");
  TEST_ASSERT(line2 == data + 12, "line 2 should start after second newline");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Initialization with pre-existing line pointers\n");
}

/// Test physical line discovery
static void test_physical_line_discovery(void) {
  printf("Testing physical line discovery...\n");

  const char *content = "first line\nsecond line\nthird line\n";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test physical line number lookup
  SMLoc loc1 = data + 5; // Inside "first line"
  SMLoc loc2 = data + 15; // Inside "second line"
  SMLoc loc3 = data + 27; // Inside "third line"

  size_t line1 = SourceBuffer_getPhysicalLineNumber(&sb, loc1);
  size_t line2 = SourceBuffer_getPhysicalLineNumber(&sb, loc2);
  size_t line3 = SourceBuffer_getPhysicalLineNumber(&sb, loc3);

  TEST_ASSERT(line1 == 0, "first location should be on line 0");
  TEST_ASSERT(line2 == 1, "second location should be on line 1");
  TEST_ASSERT(line3 == 2, "third location should be on line 2");

  // Verify that lines are now populated
  TEST_ASSERT(sb.physicalLinesPopulated, "lines should be populated after access");
  TEST_ASSERT(sb.physicalLines.size == 3, "should have 3 physical lines");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Physical line discovery\n");
}

/// Test logical line mappings
static void test_logical_line_mappings(void) {
  printf("Testing logical line mappings...\n");

  const char *content = "line1\nline2\nline3\nline4\nline5";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Add logical line mappings
  SourceBuffer_addLogicalLineMapping(&sb, 0, 100, "original.c");
  SourceBuffer_addLogicalLineMapping(&sb, 2, 200, "header.h");
  SourceBuffer_addLogicalLineMapping(&sb, 4, 1, "main.c");

  // Test logical line info
  SourceBufferLineInfo info;

  // Line 0 - should use first mapping
  // First get the location at the start of the buffer
  SMLoc loc0 = data;
  bool success = SourceBuffer_getLineInfoForLoc(&sb, loc0, &info);
  TEST_ASSERT(success, "should succeed for line 0");
  TEST_ASSERT(info.physicalLineNo == 0, "should be physical line 0");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 100, "line 0 should map to logical line 100");
  TEST_ASSERT(strcmp(info.logicalFileName, "original.c") == 0, "line 0 should map to original.c");

  // Line 1 - should use first mapping with offset
  SMLoc loc1 = data + 6; // Start of line1
  success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");
  TEST_ASSERT(info.physicalLineNo == 1, "should be physical line 1");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 101, "line 1 should map to logical line 101");
  TEST_ASSERT(strcmp(info.logicalFileName, "original.c") == 0, "line 1 should map to original.c");

  // Line 2 - should use second mapping
  SMLoc loc2 = data + 12; // Start of line2
  success = SourceBuffer_getLineInfoForLoc(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for line 2");
  TEST_ASSERT(info.physicalLineNo == 2, "should be physical line 2");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 200, "line 2 should map to logical line 200");
  TEST_ASSERT(strcmp(info.logicalFileName, "header.h") == 0, "line 2 should map to header.h");

  // Line 3 - should use second mapping with offset
  SMLoc loc3 = data + 18; // Start of line3
  success = SourceBuffer_getLineInfoForLoc(&sb, loc3, &info);
  TEST_ASSERT(success, "should succeed for line 3");
  TEST_ASSERT(info.physicalLineNo == 3, "should be physical line 3");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 201, "line 3 should map to logical line 201");
  TEST_ASSERT(strcmp(info.logicalFileName, "header.h") == 0, "line 3 should map to header.h");

  // Line 4 - should use third mapping
  SMLoc loc4 = data + 24; // Start of line4
  success = SourceBuffer_getLineInfoForLoc(&sb, loc4, &info);
  TEST_ASSERT(success, "should succeed for line 4");
  TEST_ASSERT(info.physicalLineNo == 4, "should be physical line 4");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "line 4 should map to logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName, "main.c") == 0, "line 4 should map to main.c");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Logical line mappings\n");
}

/// Test default logical line behavior (no mappings)
static void test_default_logical_lines(void) {
  printf("Testing default logical line behavior...\n");

  const char *content = "line1\nline2\nline3";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "source.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test default logical line behavior
  SourceBufferLineInfo info;

  SMLoc loc0 = data; // Start of first line
  bool success = SourceBuffer_getLineInfoForLoc(&sb, loc0, &info);
  TEST_ASSERT(success, "should succeed for line 0");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "line 0 should default to logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName, "source.c") == 0, "should use buffer filename");

  SMLoc loc1 = data + 6; // Start of second line
  success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 2, "line 1 should default to logical line 2");
  TEST_ASSERT(strcmp(info.logicalFileName, "source.c") == 0, "should use buffer filename");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Default logical line behavior\n");
}

/// Test location-based queries
static void test_location_queries(void) {
  printf("Testing location-based queries...\n");

  const char *content = "hello\nworld\ntest";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Add a logical line mapping
  SourceBuffer_addLogicalLineMapping(&sb, 1, 42, "mapped.c");

  // Test location-based logical line info
  SMLoc loc1 = data + 2; // Inside "hello"
  SMLoc loc2 = data + 8; // Inside "world"

  SourceBufferLineInfo info;

  bool success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for loc1");
  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "loc1 should be on logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName, "test.c") == 0, "loc1 should use default filename");

  success = SourceBuffer_getLineInfoForLoc(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for loc2");
  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 42, "loc2 should be on logical line 42");
  TEST_ASSERT(strcmp(info.logicalFileName, "mapped.c") == 0, "loc2 should use mapped filename");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Location-based queries\n");
}

/// Test line content extraction
static void test_line_contents(void) {
  printf("Testing line content extraction...\n");

  const char *content = "first line\nsecond line\nthird line";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test physical line contents
  StringRef line0 = SourceBuffer_getPhysicalLineContents(&sb, 0);
  StringRef line1 = SourceBuffer_getPhysicalLineContents(&sb, 1);
  StringRef line2 = SourceBuffer_getPhysicalLineContents(&sb, 2);

  TEST_ASSERT(
      StringRef_equals(line0, StringRef_fromCString("first line")),
      "line 0 content should be 'first line'");
  TEST_ASSERT(
      StringRef_equals(line1, StringRef_fromCString("second line")),
      "line 1 content should be 'second line'");
  TEST_ASSERT(
      StringRef_equals(line2, StringRef_fromCString("third line")),
      "line 2 content should be 'third line'");

  // Test location-based line contents
  SMLoc loc = data + 15; // Inside "second line"
  SourceBufferLineInfo info;
  SourceBuffer_getLineInfoForLoc(&sb, loc, &info);
  TEST_ASSERT(
      StringRef_equals(info.lineContents, StringRef_fromCString("second line")),
      "location-based line content should be 'second line'");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Line content extraction\n");
}

/// Test column number calculation
static void test_column_numbers(void) {
  printf("Testing column number calculation...\n");

  const char *content = "hello world\ntest line\nend";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test column numbers
  SourceBufferLineInfo info;

  SourceBuffer_getLineInfoForLoc(&sb, data + 0, &info); // 'h' in "hello"
  size_t col0 = (data + 0) - info.lineContents.data;

  SourceBuffer_getLineInfoForLoc(&sb, data + 5, &info); // ' ' in "hello world"
  size_t col5 = (data + 5) - info.lineContents.data;

  SourceBuffer_getLineInfoForLoc(&sb, data + 6, &info); // 'w' in "world"
  size_t col6 = (data + 6) - info.lineContents.data;

  SourceBuffer_getLineInfoForLoc(&sb, data + 12, &info); // 't' in "test"
  size_t col12 = (data + 12) - info.lineContents.data;

  SourceBuffer_getLineInfoForLoc(&sb, data + 15, &info); // ' ' in "test line"
  size_t col15 = (data + 15) - info.lineContents.data;

  TEST_ASSERT(col0 == 0, "first character should be at column 0");
  TEST_ASSERT(col5 == 5, "space should be at column 5");
  TEST_ASSERT(col6 == 6, "'w' should be at column 6");
  TEST_ASSERT(col12 == 0, "first character of second line should be at column 0");
  TEST_ASSERT(col15 == 3, "space in second line should be at column 3");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Column number calculation\n");
}

/// Test error conditions
static void test_error_conditions(void) {
  printf("Testing error conditions...\n");

  const char *content = "test content";
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test invalid locations
  size_t invalidLine = SourceBuffer_getPhysicalLineNumber(&sb, NULL);
  TEST_ASSERT(invalidLine == SIZE_MAX, "NULL location should return SIZE_MAX");

  size_t outOfBounds = SourceBuffer_getPhysicalLineNumber(&sb, data + len + 10);
  TEST_ASSERT(outOfBounds == SIZE_MAX, "out-of-bounds location should return SIZE_MAX");

  // Test invalid physical line numbers
  // This test is no longer valid since we don't have a direct API to test physical line numbers
  // The new API works with locations, not line numbers directly

  // Test invalid line contents
  StringRef invalidContents = SourceBuffer_getPhysicalLineContents(&sb, 999);
  TEST_ASSERT(StringRef_isEmpty(invalidContents), "invalid line should return empty StringRef");

  // Test invalid column number
  SourceBufferLineInfo invalidInfo;
  bool invalidSuccess = SourceBuffer_getLineInfoForLoc(&sb, NULL, &invalidInfo);
  TEST_ASSERT(!invalidSuccess, "NULL location should return false");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Error conditions\n");
}

/// Test with buffer ending without newline
static void test_no_final_newline(void) {
  printf("Testing buffer without final newline...\n");

  const char *content = "line1\nline2\nline3"; // No final newline
  size_t len = strlen(content);
  char *data = xmalloc(len + 1);
  memcpy(data, content, len + 1);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  BufferZ_setName(&buffer, "test.c");

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, 0);

  // Test that last line is handled correctly
  StringRef line2 = SourceBuffer_getPhysicalLineContents(&sb, 2);
  TEST_ASSERT(
      StringRef_equals(line2, StringRef_fromCString("line3")),
      "last line without newline should be 'line3'");

  // Test location in last line
  SMLoc lastLoc = data + len - 1; // Last character
  size_t physicalLine = SourceBuffer_getPhysicalLineNumber(&sb, lastLoc);
  TEST_ASSERT(physicalLine == 2, "last character should be on line 2");

  SourceBufferLineInfo lastInfo;
  SourceBuffer_getLineInfoForLoc(&sb, lastLoc, &lastInfo);
  size_t column = lastLoc - lastInfo.lineContents.data;
  TEST_ASSERT(column == 4, "last character should be at column 4");

  SourceBuffer_done(&sb);
  free(data);

  printf("  ✓ Buffer without final newline\n");
}

int main(void) {
  printf("Running SourceBuffer tests...\n");

  test_init_done();
  test_init_with_line_pointers();
  test_physical_line_discovery();
  test_logical_line_mappings();
  test_default_logical_lines();
  test_location_queries();
  test_line_contents();
  test_column_numbers();
  test_error_conditions();
  test_no_final_newline();

  printf("All SourceBuffer tests passed!\n");
  return 0;
}