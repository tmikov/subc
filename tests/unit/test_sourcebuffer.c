/// \file test_sourcebuffer.c
/// Tests for SourceBuffer module.

#include "test_common.h"

#include "BufferZ.h"
#include "BumpAlloc.h"
#include "CompilerSupport.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "StringTable.h"

#include <stdio.h>
#include <string.h>

/// Test basic initialization and cleanup
static void test_init_done(void) {
  printf("Testing SourceBuffer initialization and cleanup...\n");

  // Create a simple buffer
  const char *data = "line1\nline2\nline3";
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

  // Verify initialization
  TEST_ASSERT(!sb.physicalLinesPopulated, "lines should not be populated initially");
  TEST_ASSERT(sb.physicalLines.size == 0, "physical lines should be empty");
  TEST_ASSERT(sb.logicalLineDescriptors.size == 0, "logical descriptors should be empty");

  SourceBuffer_done(&sb);

  printf("  ✓ Basic initialization and cleanup\n");
}

/// Test initialization with pre-existing line pointers
static void test_init_with_line_pointers(void) {
  printf("Testing SourceBuffer with pre-existing line pointers...\n");

  const char *data = "line1\nline2\nline3";
  size_t len = strlen(data);

  // Create pre-existing line pointers
  SmallVoidVector linePointers;
  void *inlineStorage[4];
  SmallVoidVector_initInline(&linePointers, inlineStorage, COUNT_OF(inlineStorage));
  SmallVoidVector_pushBack(&linePointers, (void *)data); // line 0: "line1"
  SmallVoidVector_pushBack(&linePointers, (void *)(data + 6)); // line 1: "line2"
  SmallVoidVector_pushBack(&linePointers, (void *)(data + 12)); // line 2: "line3"

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, &linePointers);

  // Verify initialization
  TEST_ASSERT(sb.physicalLinesPopulated, "lines should be populated");
  TEST_ASSERT(sb.physicalLines.size == 3, "should have 3 physical lines");

  // Test line access
  const char *line0 = *(const char **)SmallVoidVector_at(&sb.physicalLines, 0);
  const char *line1 = *(const char **)SmallVoidVector_at(&sb.physicalLines, 1);
  const char *line2 = *(const char **)SmallVoidVector_at(&sb.physicalLines, 2);

  TEST_ASSERT(line0 == data, "line 0 should start at buffer beginning");
  TEST_ASSERT(line1 == data + 6, "line 1 should start after first newline");
  TEST_ASSERT(line2 == data + 12, "line 2 should start after second newline");

  SourceBuffer_done(&sb);

  printf("  ✓ Initialization with pre-existing line pointers\n");
}

/// Test physical line discovery
static void test_physical_line_discovery(void) {
  printf("Testing physical line discovery...\n");

  const char *data = "first line\nsecond line\nthird line\n";
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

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

  printf("  ✓ Physical line discovery\n");
}

/// Test logical line mappings
static void test_logical_line_mappings(void) {
  printf("Testing logical line mappings...\n");

  const char *data = "line1\nline2\nline3\nline4\nline5";
  size_t len = strlen(data);

  // Need a BumpAlloc and StringTable for UniqString filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  // Create UniqString filenames
  UniqString *originalFile = StringTable_getString(&st, StringRef_fromCString("original.c"));
  UniqString *headerFile = StringTable_getString(&st, StringRef_fromCString("header.h"));
  UniqString *mainFile = StringTable_getString(&st, StringRef_fromCString("main.c"));

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

  // Add logical line mappings
  SourceBuffer_appendLogicalLineMapping(&sb, data + 0, 100, originalFile);
  SourceBuffer_appendLogicalLineMapping(&sb, data + 2 * 6, 200, headerFile);
  SourceBuffer_appendLogicalLineMapping(&sb, data + 4 * 6, 1, mainFile);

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
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "original.c") == 0, "line 0 should map to original.c");

  // Line 1 - should use first mapping with offset
  SMLoc loc1 = data + 6; // Start of line2
  success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");
  TEST_ASSERT(info.physicalLineNo == 1, "should be physical line 1");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 101, "line 1 should map to logical line 101");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "original.c") == 0, "line 1 should map to original.c");

  // Line 2 - should use second mapping
  SMLoc loc2 = data + 12; // Start of line2
  success = SourceBuffer_getLineInfoForLoc(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for line 2");
  TEST_ASSERT(info.physicalLineNo == 2, "should be physical line 2");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 200, "line 2 should map to logical line 200");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "header.h") == 0, "line 2 should map to header.h");

  // Line 3 - should use second mapping with offset
  SMLoc loc3 = data + 18; // Start of line3
  success = SourceBuffer_getLineInfoForLoc(&sb, loc3, &info);
  TEST_ASSERT(success, "should succeed for line 3");
  TEST_ASSERT(info.physicalLineNo == 3, "should be physical line 3");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 201, "line 3 should map to logical line 201");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "header.h") == 0, "line 3 should map to header.h");

  // Line 4 - should use third mapping
  SMLoc loc4 = data + 24; // Start of line4
  success = SourceBuffer_getLineInfoForLoc(&sb, loc4, &info);
  TEST_ASSERT(success, "should succeed for line 4");
  TEST_ASSERT(info.physicalLineNo == 4, "should be physical line 4");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "line 4 should map to logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "main.c") == 0, "line 4 should map to main.c");

  SourceBuffer_done(&sb);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Logical line mappings\n");
}

/// Test SourceBuffer_moveInit: the physical lines and the logical line mappings move to the
/// destination. It used to pass the logical-line vector's element width and initial capacity in
/// the wrong order (asserting in debug builds, element width 0 in release builds).
static void test_move_init(void) {
  printf("Testing SourceBuffer_moveInit...\n");

  const char *data = "line1\nline2\nline3\nline4\n";
  size_t len = strlen(data);

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *headerFile = StringTable_getString(&st, StringRef_fromCString("header.h"));
  UniqString *mainFile = StringTable_getString(&st, StringRef_fromCString("main.c"));

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);
  SourceBuffer src;
  SourceBuffer_init(&src, &buffer, NULL, NULL);
  SourceBuffer_populatePhysicalLines(&src);
  SourceBuffer_appendLogicalLineMapping(&src, data + 0, 10, headerFile);
  SourceBuffer_appendLogicalLineMapping(&src, data + 2 * 6, 50, mainFile);

  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, &src);

  TEST_ASSERT(dest.buffer.start == data, "dest should own the buffer");
  TEST_ASSERT(dest.physicalLinesPopulated, "dest physical lines should be populated");
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&dest) == 4, "dest should have 4 lines");
  TEST_ASSERT(dest.logicalLineDescriptors.size == 2, "dest should have both mappings");
  TEST_ASSERT(
      dest.logicalLineDescriptors.elementWidth == sizeof(LogicalLineDescriptor),
      "dest element width should be the descriptor size");
  TEST_ASSERT(!src.physicalLinesPopulated, "src physical lines should be reset");
  TEST_ASSERT(src.physicalLines.size == 0, "src physical lines should be empty");
  TEST_ASSERT(src.logicalLineDescriptors.size == 0, "src mappings should be empty");

  SourceBufferLineInfo info;
  TEST_ASSERT(SourceBuffer_getLineInfoForLoc(&dest, data + 6, &info), "line 1 lookup");
  SourceBuffer_getLogicalLineInfo(&dest, &info);
  TEST_ASSERT(info.logicalLineNo == 11, "line 1 should map to logical line 11");
  TEST_ASSERT(info.logicalFileName == headerFile, "line 1 should map to header.h");

  TEST_ASSERT(SourceBuffer_getLineInfoForLoc(&dest, data + 18, &info), "line 3 lookup");
  SourceBuffer_getLogicalLineInfo(&dest, &info);
  TEST_ASSERT(info.logicalLineNo == 51, "line 3 should map to logical line 51");
  TEST_ASSERT(info.logicalFileName == mainFile, "line 3 should map to main.c");

  SourceBuffer_done(&dest);
  SourceBuffer_done(&src);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ moveInit\n");
}

/// Test default logical line behavior (no mappings)
static void test_default_logical_lines(void) {
  printf("Testing default logical line behavior...\n");

  const char *data = "line1\nline2\nline3";
  size_t len = strlen(data);

  // Need a BumpAlloc and StringTable for UniqString filename
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  UniqString *testFile = StringTable_getString(&st, StringRef_fromCString("test.c"));

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, testFile, NULL);

  // Test default logical line behavior
  SourceBufferLineInfo info;

  SMLoc loc0 = data; // Start of first line
  bool success = SourceBuffer_getLineInfoForLoc(&sb, loc0, &info);
  TEST_ASSERT(success, "should succeed for line 0");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "line 0 should default to logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "test.c") == 0, "should use buffer filename");

  SMLoc loc1 = data + 6; // Start of second line
  success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");

  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 2, "line 1 should default to logical line 2");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "test.c") == 0, "should use buffer filename");

  SourceBuffer_done(&sb);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Default logical line behavior\n");
}

/// Test location-based queries
static void test_location_queries(void) {
  printf("Testing location-based queries...\n");

  const char *data = "hello\nworld\ntest";
  size_t len = strlen(data);

  // Need a BumpAlloc and StringTable for UniqString filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  UniqString *testFile = StringTable_getString(&st, StringRef_fromCString("test.c"));
  UniqString *mappedFile = StringTable_getString(&st, StringRef_fromCString("mapped.c"));

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, testFile, NULL);

  // Add a logical line mapping
  SourceBuffer_appendLogicalLineMapping(&sb, data + 6, 42, mappedFile);

  // Test location-based logical line info
  SMLoc loc1 = data + 2; // Inside "hello"
  SMLoc loc2 = data + 8; // Inside "world"

  SourceBufferLineInfo info;

  bool success = SourceBuffer_getLineInfoForLoc(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for loc1");
  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 1, "loc1 should be on logical line 1");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "test.c") == 0, "loc1 should use default filename");

  success = SourceBuffer_getLineInfoForLoc(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for loc2");
  SourceBuffer_getLogicalLineInfo(&sb, &info);
  TEST_ASSERT(info.logicalLineNo == 42, "loc2 should be on logical line 42");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "mapped.c") == 0, "loc2 should use mapped filename");

  SourceBuffer_done(&sb);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Location-based queries\n");
}

/// Test line content extraction
static void test_line_contents(void) {
  printf("Testing line content extraction...\n");

  const char *data = "first line\nsecond line\nthird line";
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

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

  printf("  ✓ Line content extraction\n");
}

/// Test column number calculation
static void test_column_numbers(void) {
  printf("Testing column number calculation...\n");

  const char *data = "hello world\ntest line\nend";
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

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

  printf("  ✓ Column number calculation\n");
}

/// Test error conditions
static void test_error_conditions(void) {
  printf("Testing error conditions...\n");

  // The buffer only covers "test content". The bytes after its terminator belong to the same array,
  // so a pointer into them is a valid out-of-bounds location for the buffer.
  static const char data[] = "test content\0 bytes outside the buffer";
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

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

  printf("  ✓ Error conditions\n");
}

/// Test with buffer ending without newline
static void test_no_final_newline(void) {
  printf("Testing buffer without final newline...\n");

  const char *data = "line1\nline2\nline3"; // No final newline
  size_t len = strlen(data);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + len, NULL, NULL);

  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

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

  printf("  ✓ Buffer without final newline\n");
}

int test_sourcebuffer_main(void) {
  printf("Running SourceBuffer tests...\n");

  test_init_done();
  test_init_with_line_pointers();
  test_physical_line_discovery();
  test_logical_line_mappings();
  test_move_init();
  test_default_logical_lines();
  test_location_queries();
  test_line_contents();
  test_column_numbers();
  test_error_conditions();
  test_no_final_newline();

  printf("All SourceBuffer tests passed!\n");
  return 0;
}
