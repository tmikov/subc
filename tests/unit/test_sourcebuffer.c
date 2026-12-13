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

  // Verify initialization: the physical lines are found immediately.
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "should have 3 physical lines");
  TEST_ASSERT(sb.logicalLineDescriptors_.size == 0, "logical descriptors should be empty");
  TEST_ASSERT(SourceBuffer_getBaseLocation(&sb) == NULL, "there should be no base location");

  SourceBuffer_done(&sb);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 0, "done should empty the physical lines");
  SourceBuffer_done(&sb); // A second done() is harmless.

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
  TEST_ASSERT(linePointers.size == 0, "the line pointers should have been moved");
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "should have 3 physical lines");

  // Test line access
  const char *line0 = SourceBuffer_getPhysicalLineStart(&sb, 0);
  const char *line1 = SourceBuffer_getPhysicalLineStart(&sb, 1);
  const char *line2 = SourceBuffer_getPhysicalLineStart(&sb, 2);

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

  // A final newline does not start another line, and the NUL terminator is on the last line.
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "should have 3 physical lines");
  TEST_ASSERT(
      SourceBuffer_getPhysicalLineNumber(&sb, data + len) == 2, "end of buffer is on line 2");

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
  bool success = SourceBuffer_getLineInfo(&sb, loc0, &info);
  TEST_ASSERT(success, "should succeed for line 0");
  TEST_ASSERT(info.physicalLineNo == 0, "should be physical line 0");

  TEST_ASSERT(info.logicalLineNo == 100, "line 0 should map to logical line 100");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "original.c") == 0, "line 0 should map to original.c");

  // Line 1 - should use first mapping with offset
  SMLoc loc1 = data + 6; // Start of line2
  success = SourceBuffer_getLineInfo(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");
  TEST_ASSERT(info.physicalLineNo == 1, "should be physical line 1");

  TEST_ASSERT(info.logicalLineNo == 101, "line 1 should map to logical line 101");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "original.c") == 0, "line 1 should map to original.c");

  // Line 2 - should use second mapping
  SMLoc loc2 = data + 12; // Start of line2
  success = SourceBuffer_getLineInfo(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for line 2");
  TEST_ASSERT(info.physicalLineNo == 2, "should be physical line 2");

  TEST_ASSERT(info.logicalLineNo == 200, "line 2 should map to logical line 200");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "header.h") == 0, "line 2 should map to header.h");

  // Line 3 - should use second mapping with offset
  SMLoc loc3 = data + 18; // Start of line3
  success = SourceBuffer_getLineInfo(&sb, loc3, &info);
  TEST_ASSERT(success, "should succeed for line 3");
  TEST_ASSERT(info.physicalLineNo == 3, "should be physical line 3");

  TEST_ASSERT(info.logicalLineNo == 201, "line 3 should map to logical line 201");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "header.h") == 0, "line 3 should map to header.h");

  // Line 4 - should use third mapping
  SMLoc loc4 = data + 24; // Start of line4
  success = SourceBuffer_getLineInfo(&sb, loc4, &info);
  TEST_ASSERT(success, "should succeed for line 4");
  TEST_ASSERT(info.physicalLineNo == 4, "should be physical line 4");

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
  SourceBuffer_appendLogicalLineMapping(&src, data + 0, 10, headerFile);
  SourceBuffer_appendLogicalLineMapping(&src, data + 2 * 6, 50, mainFile);

  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, &src);

  TEST_ASSERT(dest.buffer.start == data, "dest should own the buffer");
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&dest) == 4, "dest should have 4 lines");
  TEST_ASSERT(dest.logicalLineDescriptors_.size == 2, "dest should have both mappings");
  TEST_ASSERT(
      dest.logicalLineDescriptors_.elementWidth == sizeof(LogicalLineDescriptor),
      "dest element width should be the descriptor size");
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&src) == 0, "src physical lines should be empty");
  TEST_ASSERT(src.logicalLineDescriptors_.size == 0, "src mappings should be empty");

  SourceBufferLineInfo info;
  TEST_ASSERT(SourceBuffer_getLineInfo(&dest, data + 6, &info), "line 1 lookup");
  TEST_ASSERT(info.logicalLineNo == 11, "line 1 should map to logical line 11");
  TEST_ASSERT(info.logicalFileName == headerFile, "line 1 should map to header.h");

  TEST_ASSERT(SourceBuffer_getLineInfo(&dest, data + 18, &info), "line 3 lookup");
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
  bool success = SourceBuffer_getLineInfo(&sb, loc0, &info);
  TEST_ASSERT(success, "should succeed for line 0");

  TEST_ASSERT(info.logicalLineNo == 1, "line 0 should default to logical line 1");
  TEST_ASSERT(strcmp(info.logicalFileName->data, "test.c") == 0, "should use buffer filename");

  SMLoc loc1 = data + 6; // Start of second line
  success = SourceBuffer_getLineInfo(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for line 1");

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

  bool success = SourceBuffer_getLineInfo(&sb, loc1, &info);
  TEST_ASSERT(success, "should succeed for loc1");
  TEST_ASSERT(info.logicalLineNo == 1, "loc1 should be on logical line 1");
  TEST_ASSERT(
      strcmp(info.logicalFileName->data, "test.c") == 0, "loc1 should use default filename");

  success = SourceBuffer_getLineInfo(&sb, loc2, &info);
  TEST_ASSERT(success, "should succeed for loc2");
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
  SourceBuffer_getLineInfo(&sb, loc, &info);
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

  SourceBuffer_getLineInfo(&sb, data + 0, &info); // 'h' in "hello"
  size_t col0 = (data + 0) - info.lineContents.data;

  SourceBuffer_getLineInfo(&sb, data + 5, &info); // ' ' in "hello world"
  size_t col5 = (data + 5) - info.lineContents.data;

  SourceBuffer_getLineInfo(&sb, data + 6, &info); // 'w' in "world"
  size_t col6 = (data + 6) - info.lineContents.data;

  SourceBuffer_getLineInfo(&sb, data + 12, &info); // 't' in "test"
  size_t col12 = (data + 12) - info.lineContents.data;

  SourceBuffer_getLineInfo(&sb, data + 15, &info); // ' ' in "test line"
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
  bool invalidSuccess = SourceBuffer_getLineInfo(&sb, NULL, &invalidInfo);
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
  SourceBuffer_getLineInfo(&sb, lastLoc, &lastInfo);
  size_t column = lastLoc - lastInfo.lineContents.data;
  TEST_ASSERT(column == 4, "last character should be at column 4");

  SourceBuffer_done(&sb);

  printf("  ✓ Buffer without final newline\n");
}

/// Test SMRange_toHere: bytes >= 0x80 (UTF-8) are included in the range, control characters
/// and the NUL terminator are not. It used to test a plain (signed) char, treating UTF-8 bytes as
/// control characters.
static void test_range_to_here(void) {
  printf("Testing SMRange_toHere...\n");

  static const char data[] = "a\xC3\xA9\n";

  SMRange r = SMRange_toHere(data, data);
  TEST_ASSERT(r.start == data && r.end == data + 1, "a printable character should be included");

  r = SMRange_toHere(data, data + 1);
  TEST_ASSERT(r.end == data + 2, "a UTF-8 lead byte should be included");
  r = SMRange_toHere(data, data + 2);
  TEST_ASSERT(r.end == data + 3, "a UTF-8 continuation byte should be included");

  r = SMRange_toHere(data, data + 3);
  TEST_ASSERT(r.end == data + 3, "a newline should not be included");
  r = SMRange_toHere(data, data + 4);
  TEST_ASSERT(r.end == data + 4, "the NUL terminator should not be included");
  TEST_ASSERT(SMRange_size(r) == 4, "range size");

  printf("  ✓ SMRange_toHere\n");
}

/// Test a mapping that starts in the middle of a line: the part of the line before it keeps the
/// previous mapping, the rest of the line gets the new logical line number.
static void test_mid_line_mapping(void) {
  printf("Testing mid-line logical line mappings...\n");

  const char *data = "abc def\nline2\n";
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *testFile = StringTable_getString(&st, StringRef_fromCString("test.c"));
  UniqString *mappedFile = StringTable_getString(&st, StringRef_fromCString("mapped.c"));

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + strlen(data), NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, testFile, NULL);
  SourceBuffer_appendLogicalLineMapping(&sb, data + 4, 50, mappedFile);

  SourceBufferLineInfo info;
  TEST_ASSERT(SourceBuffer_getLineInfo(&sb, data + 3, &info), "lookup before the mapping");
  TEST_ASSERT(info.logicalLineNo == 1 && info.logicalFileName == testFile, "before the mapping");
  TEST_ASSERT(info.physicalLineNo == 0 && info.physicalFileName == testFile, "physical line 0");

  TEST_ASSERT(SourceBuffer_getLineInfo(&sb, data + 4, &info), "lookup at the mapping");
  TEST_ASSERT(info.logicalLineNo == 50 && info.logicalFileName == mappedFile, "at the mapping");
  TEST_ASSERT(info.physicalFileName == testFile, "the physical file is not mapped");
  TEST_ASSERT(info.lineContents.data == data && info.lineContents.length == 7, "line contents");

  TEST_ASSERT(SourceBuffer_getLineInfo(&sb, data + 9, &info), "lookup on the next line");
  TEST_ASSERT(info.logicalLineNo == 51, "the next line should follow the mapping");
  TEST_ASSERT(info.physicalLineNo == 1, "physical line 1");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Mid-line mappings\n");
}

/// Test line info for a buffer with a base location, built the way PPLex builds the buffer of
/// lines joined by line continuations: one line pointer per original line, and the base location
/// at the start of the first joined line. The line numbers must be relative to the base. They used
/// to be relative to the start of the continuation buffer (the two-step line-info API ignored the
/// base location).
static void test_base_location(void) {
  printf("Testing buffers with a base location...\n");

  // Base buffer: "#line 10" is emulated by a mapping at the start of physical line 1.
  const char *data = "first\nx = 1 + \\\n  2 + \\\n  3;\nlast\n";
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *baseFile = StringTable_getString(&st, StringRef_fromCString("base.c"));
  UniqString *mappedFile = StringTable_getString(&st, StringRef_fromCString("mapped.c"));
  UniqString *innerFile = StringTable_getString(&st, StringRef_fromCString("inner.c"));

  BufferZ baseBufZ;
  BufferZ_init(&baseBufZ, data, data + strlen(data), NULL, NULL);
  SourceBuffer base;
  SourceBuffer_init(&base, &baseBufZ, baseFile, NULL);
  SourceBuffer_appendLogicalLineMapping(&base, data + 6, 10, mappedFile);

  // The joined lines 1-3 of the base buffer.
  static const char joined[] = "x = 1 +   2 +   3;\n";
  SmallVoidVector lines;
  void *linesStorage[4];
  SmallVoidVector_initInline(&lines, linesStorage, COUNT_OF(linesStorage));
  SmallVoidVector_pushBack(&lines, (void *)joined);
  SmallVoidVector_pushBack(&lines, (void *)(joined + 8));
  SmallVoidVector_pushBack(&lines, (void *)(joined + 14));

  BufferZ joinedBufZ;
  BufferZ_init(&joinedBufZ, joined, joined + strlen(joined), NULL, NULL);
  SourceBuffer cont;
  SourceBuffer_init(&cont, &joinedBufZ, NULL, &lines);
  SourceBuffer_setBaseLocation(&cont, &base, data + 6);
  TEST_ASSERT(SourceBuffer_getBaseLocation(&cont) == data + 6, "base location");
  TEST_ASSERT(SourceBuffer_getBaseBuffer(&cont) == &base, "base buffer");

  SourceBufferLineInfo info;
  // '1' on the first joined line.
  TEST_ASSERT(SourceBuffer_getLineInfo(&cont, joined + 4, &info), "lookup on joined line 0");
  TEST_ASSERT(info.physicalLineNo == 1, "joined line 0 is physical line 1 of the base");
  TEST_ASSERT(info.physicalFileName == baseFile, "physical file of the base");
  TEST_ASSERT(info.logicalLineNo == 10, "joined line 0 is logical line 10");
  TEST_ASSERT(info.logicalFileName == mappedFile, "logical file of the base");
  TEST_ASSERT(info.lineContents.data == joined, "line contents come from the joined buffer");

  // '3' on the third joined line.
  TEST_ASSERT(SourceBuffer_getLineInfo(&cont, joined + 16, &info), "lookup on joined line 2");
  TEST_ASSERT(info.physicalLineNo == 3, "joined line 2 is physical line 3 of the base");
  TEST_ASSERT(info.logicalLineNo == 12, "joined line 2 is logical line 12");
  TEST_ASSERT(info.loc - info.lineContents.data == 2, "column within the joined line");

  // A mapping in the continuation buffer itself overrides the base.
  SourceBuffer_appendLogicalLineMapping(&cont, joined + 8, 100, innerFile);
  TEST_ASSERT(SourceBuffer_getLineInfo(&cont, joined + 16, &info), "lookup after inner mapping");
  TEST_ASSERT(info.logicalLineNo == 101, "the inner mapping applies");
  TEST_ASSERT(info.logicalFileName == innerFile, "the inner mapping's file");
  TEST_ASSERT(info.physicalLineNo == 3, "the physical line is still relative to the base");
  TEST_ASSERT(info.physicalFileName == baseFile, "the physical file is still the base's");
  TEST_ASSERT(SourceBuffer_getLineInfo(&cont, joined + 4, &info), "lookup before inner mapping");
  TEST_ASSERT(info.logicalLineNo == 10, "before the inner mapping the base applies");

  SourceBuffer_done(&cont);
  SourceBuffer_done(&base);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Base location\n");
}

/// Test the physical line search on a buffer large enough for the binary search, and the
/// incremental search of SourceBuffer_getPhysicalLineNumberAfter().
static void test_line_search(void) {
  printf("Testing physical line search...\n");

  // 40 lines "00\n" .. "39\n", each 3 bytes long.
  char data[40 * 3 + 1];
  for (int i = 0; i < 40; ++i)
    snprintf(data + i * 3, 4, "%02d\n", i);

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 40 * 3, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 40, "should have 40 lines");

  size_t prevIndex = 0;
  SMLoc prevLoc = NULL;
  for (size_t off = 0; off <= 40 * 3; ++off) {
    size_t expected = off < 40 * 3 ? off / 3 : 39;
    TEST_ASSERT(
        SourceBuffer_getPhysicalLineNumber(&sb, data + off) == expected, "binary search result");
    size_t after = SourceBuffer_getPhysicalLineNumberAfter(&sb, data + off, prevIndex, prevLoc);
    TEST_ASSERT(after == expected, "incremental search result");
    if (off % 7 == 0) {
      prevIndex = after;
      prevLoc = data + off;
    }
  }
  TEST_ASSERT(
      SourceBuffer_getPhysicalLineStart(&sb, 39) == data + 39 * 3, "start of the last line");

  SourceBuffer_done(&sb);

  // An empty buffer has a single empty line.
  static const char empty[] = "";
  BufferZ_init(&buffer, empty, empty, NULL, NULL);
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 1, "an empty buffer has one line");
  TEST_ASSERT(SourceBuffer_getPhysicalLineNumber(&sb, empty) == 0, "loc at end is on line 0");
  TEST_ASSERT(StringRef_isEmpty(SourceBuffer_getPhysicalLineContents(&sb, 0)), "the line is empty");
  SourceBuffer_done(&sb);

  printf("  ✓ Physical line search\n");
}

/// Check that line \p index of \p sb has the contents \p expected.
///
/// \param sb the buffer
/// \param index the physical line
/// \param expected the expected contents (a C string)
static void checkLineContents(const SourceBuffer *sb, size_t index, const char *expected) {
  StringRef contents = SourceBuffer_getPhysicalLineContents(sb, index);
  if (contents.length != strlen(expected) || memcmp(contents.data, expected, contents.length)) {
    printf(
        "  line %zu: expected [%s], got [%.*s]\n",
        index,
        expected,
        (int)contents.length,
        contents.data);
  }
  TEST_ASSERT(
      contents.length == strlen(expected) && memcmp(contents.data, expected, contents.length) == 0,
      "Wrong line contents");
}

/// Test that line contents exclude exactly one newline: a '\n' and a single '\r' before it.
static void test_line_contents_cr(void) {
  printf("Testing CR in line contents...\n");

  /// A buffer and the expected contents of its lines.
  static const struct {
    /// The buffer contents.
    const char *data;
    /// The number of lines in the buffer.
    size_t lineCount;
    /// The expected contents of each line.
    const char *lines[3];
  } cases[] = {
      {"a\r\nb", 2, {"a", "b"}},
      // Only the CR of CR LF belongs to the newline.
      {"a\r\r\nb", 2, {"a\r", "b"}},
      // A backslash before CR CR LF is not at the end of the line.
      {"a\\\r\r\nb\r", 2, {"a\\\r", "b\r"}},
      // A CR without a LF is not a newline.
      {"a\r", 1, {"a\r"}},
      {"a\rb\n", 1, {"a\rb"}},
      {"a\n\r\n\n", 3, {"a", "", ""}},
  };
  for (size_t i = 0; i < COUNT_OF(cases); ++i) {
    BufferZ buffer;
    BufferZ_init(&buffer, cases[i].data, cases[i].data + strlen(cases[i].data), NULL, NULL);
    SourceBuffer sb;
    SourceBuffer_init(&sb, &buffer, NULL, NULL);
    TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == cases[i].lineCount, "Wrong line count");
    for (size_t line = 0; line < cases[i].lineCount; ++line)
      checkLineContents(&sb, line, cases[i].lines[line]);
    SourceBuffer_done(&sb);
  }

  printf("  ✓ CR in line contents\n");
}

/// Test supplied line pointers with equal starts (empty lines, as PPLex creates for a spliced
/// line that is only a backslash): a location at a shared start is on the last such line, with
/// both the linear and the binary search.
static void test_equal_line_pointers(void) {
  printf("Testing equal line pointers...\n");

  static const char data[] = "abcdefghijklmnopqrstuvwxyz\n";
  // Line starts: 0, 1, 1, 1, 2, ... For lineCount > LINEAR_SEARCH_MAX_LINES (16), the binary
  // search is used.
  static const size_t lineCounts[] = {6, 24};
  for (size_t c = 0; c < COUNT_OF(lineCounts); ++c) {
    size_t lineCount = lineCounts[c];
    SmallVoidVector linePointers;
    SmallVoidVector_init(&linePointers);
    SmallVoidVector_pushBack(&linePointers, (void *)data);
    for (size_t i = 0; i < 3; ++i)
      SmallVoidVector_pushBack(&linePointers, (void *)(data + 1));
    for (size_t i = 4; i < lineCount; ++i)
      SmallVoidVector_pushBack(&linePointers, (void *)(data + i - 2));

    BufferZ buffer;
    BufferZ_init(&buffer, data, data + sizeof(data) - 1, NULL, NULL);
    SourceBuffer sb;
    SourceBuffer_init(&sb, &buffer, NULL, &linePointers);
    SmallVoidVector_done(&linePointers);

    TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == lineCount, "Wrong line count");
    TEST_ASSERT(SourceBuffer_getPhysicalLineNumber(&sb, data) == 0, "'a' is on line 0");
    TEST_ASSERT(
        SourceBuffer_getPhysicalLineNumber(&sb, data + 1) == 3,
        "A shared start belongs to the last line");
    TEST_ASSERT(SourceBuffer_getPhysicalLineNumber(&sb, data + 2) == 4, "'c' is on line 4");
    TEST_ASSERT(
        SourceBuffer_getPhysicalLineNumberAfter(&sb, data + 1, 0, data) == 3,
        "A shared start belongs to the last line (nearby search)");
    checkLineContents(&sb, 0, "a");
    checkLineContents(&sb, 1, "");
    checkLineContents(&sb, 2, "");
    checkLineContents(&sb, 3, "b");
    SourceBuffer_done(&sb);
  }

  printf("  ✓ Equal line pointers\n");
}

/// Test that a location in another object is not valid in the buffer.
static void test_foreign_location(void) {
  printf("Testing a location in another object...\n");

  static const char data[] = "abc";
  static const char other[] = "xyz";
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 3, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  const SourceBuffer *csb = &sb;
  TEST_ASSERT(!SourceBuffer_isValidLocation(csb, other), "A foreign location is invalid");
  TEST_ASSERT(
      SourceBuffer_getPhysicalLineNumber(csb, other + 1) == SIZE_MAX,
      "A foreign location has no line");
  SourceBufferLineInfo info;
  TEST_ASSERT(!SourceBuffer_getLineInfo(csb, other, &info), "A foreign location has no info");
  SourceBuffer_done(&sb);

  printf("  ✓ Location in another object\n");
}

/// Test the bound on the logical line number of a mapping.
static void test_logical_line_limit(void) {
  printf("Testing the logical line limit...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *file = StringTable_getString(&st, StringRef_fromCString("f.c"));

  static const char data[] = "a\nb\n";
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 4, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);

#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendLogicalLineMapping(&sb, data, SOURCEBUFFER_MAX_LOGICAL_LINE + 1, file),
      "logical line is too large",
      "A logical line above the limit should be rejected");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendLogicalLineMapping(&sb, data, SIZE_MAX, file),
      "logical line is too large",
      "SIZE_MAX should be rejected");
#endif

  // The limit itself is fine, and the following lines count on from it.
  SourceBuffer_appendLogicalLineMapping(&sb, data, SOURCEBUFFER_MAX_LOGICAL_LINE, file);
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceBuffer_getLineInfo(&sb, data + 2, &info), "Line 1 lookup");
  TEST_ASSERT(
      info.logicalLineNo == SOURCEBUFFER_MAX_LOGICAL_LINE + 1, "Line 1 should follow the limit");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Logical line limit\n");
}

/// Test a buffer whose text is written after initialization, one line at a time.
static void test_append_physical_line(void) {
  printf("Testing a buffer written after initialization...\n");

  char data[11];
  memset(data, ' ', 10);
  data[10] = '\0';
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 10, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 1, "One line of spaces");

  memcpy(data, "ab\n", 3);
  SourceBuffer_appendPhysicalLine(&sb, data + 3);
  memcpy(data + 3, "c\r\n", 3);
  SourceBuffer_appendPhysicalLine(&sb, data + 6);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "Three lines");
  StringRef line = SourceBuffer_getPhysicalLineContents(&sb, 0);
  TEST_ASSERT(line.data == data && line.length == 2, "Line 0 is 'ab'");
  line = SourceBuffer_getPhysicalLineContents(&sb, 1);
  TEST_ASSERT(line.data == data + 3 && line.length == 1, "Line 1 is 'c' without CR LF");
  line = SourceBuffer_getPhysicalLineContents(&sb, 2);
  TEST_ASSERT(line.data == data + 6 && line.length == 4, "Line 2 is the unwritten part");
  TEST_ASSERT(SourceBuffer_getPhysicalLineNumber(&sb, data + 4) == 1, "data + 4 is on line 1");
  SourceBufferLineInfo info;
  TEST_ASSERT(SourceBuffer_getLineInfo(&sb, data + 7, &info), "Line 2 lookup");
  TEST_ASSERT(info.physicalLineNo == 2 && info.logicalLineNo == 3, "data + 7 is on line 2");

#ifndef NDEBUG
  memcpy(data + 6, "d\n", 2);
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendPhysicalLine(&sb, data + 6),
      "the new line must start after the last line",
      "A line cannot start at the start of the last line");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendPhysicalLine(&sb, data + 7),
      "the last line must end with the only new-line",
      "A line must start after a new-line");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendPhysicalLine(&sb, data + 10),
      "before the end of the buffer",
      "A line cannot start at the end of the buffer");
  memcpy(data + 8, "\n", 1);
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_appendPhysicalLine(&sb, data + 9),
      "the last line must end with the only new-line",
      "A line cannot contain a new-line");
#endif

  SourceBuffer_done(&sb);

  printf("  ✓ Buffer written after initialization\n");
}

/// Build the expansion data used by the expansion tests on \p sb, a view of
/// "ab cd\nx z\n    ".
static void buildExpansions(
    SourceBuffer *sb,
    const char *text,
    const char *src,
    UniqString *nameM,
    UniqString *nameN) {
  SourceBuffer_enableExpansions(sb);
  SourceBuffer_addExpansion(sb, nameM, src + 9);
  SourceBuffer_addOriginEntry(sb, text + 0, 2, src + 0, false); // "ab", then unmapped " "
  SourceBuffer_addOriginEntry(sb, text + 3, 2, src + 5, true); // "cd"
  SourceBuffer_addExpansion(sb, nameN, src + 8);
  SourceBuffer_addOriginEntry(sb, text + 6, 3, src + 2, false); // white space inside the length
}

/// Check one result of SourceBuffer_getExpansionInfo(), including the bounds \p line of the
/// expansion line.
static void checkExpansion(
    const SourceBuffer *sb,
    SMLoc loc,
    UniqString *name,
    SMLoc invocation,
    SMLoc origin,
    bool isArgument,
    SMRange line,
    const char *message) {
  SourceExpansionInfo info;
  TEST_ASSERT(SourceBuffer_getExpansionInfo(sb, loc, &info), message);
  TEST_ASSERT(info.line.start == line.start && info.line.end == line.end, message);
  TEST_ASSERT(info.macroName == name, message);
  TEST_ASSERT(info.invocationLoc == invocation, message);
  TEST_ASSERT(info.originLoc == origin, message);
  TEST_ASSERT(info.isArgument == isArgument, message);
}

/// Test recording expansions and mapping locations in them back to their origins.
static void test_expansion_data(void) {
  printf("Testing expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "Three lines, the last unused");

  SourceExpansionInfo info;
  TEST_ASSERT(!SourceBuffer_hasExpansions(&sb), "No expansion data at first");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text, &info), "No data, no info");
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&sb) == 0, "No data, no entries");

  char emptyText[] = "e\n";
  BufferZ emptyBuffer;
  BufferZ_init(&emptyBuffer, emptyText, emptyText + sizeof(emptyText) - 1, NULL, NULL);
  SourceBuffer empty;
  SourceBuffer_init(&empty, &emptyBuffer, NULL, NULL);
  SourceBuffer_enableExpansions(&empty);
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&empty) == 0, "Expansion data without entries");
  SourceBuffer_done(&empty);

  buildExpansions(&sb, text, src, nameM, nameN);
  TEST_ASSERT(SourceBuffer_hasExpansions(&sb), "Expansion data after enabling");
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&sb) == 3, "Three entries");

  const char *inv0 = src + 9;
  const char *inv1 = src + 8;
  SMRange line0 = {text, text + 5}; // "ab cd"
  SMRange line1 = {text + 6, text + 9}; // "x z"
  checkExpansion(&sb, text + 0, nameM, inv0, src + 0, false, line0, "text + 0");
  checkExpansion(&sb, text + 1, nameM, inv0, src + 1, false, line0, "text + 1");
  checkExpansion(&sb, text + 2, nameM, inv0, src + 2, false, line0, "text + 2: end of ab");
  checkExpansion(&sb, text + 3, nameM, inv0, src + 5, true, line0, "text + 3");
  checkExpansion(&sb, text + 4, nameM, inv0, src + 6, true, line0, "text + 4");
  checkExpansion(&sb, text + 5, nameM, inv0, src + 7, true, line0, "text + 5: the new-line");
  checkExpansion(&sb, text + 6, nameN, inv1, src + 2, false, line1, "text + 6");
  checkExpansion(&sb, text + 7, nameN, inv1, src + 3, false, line1, "text + 7: white space");
  checkExpansion(&sb, text + 8, nameN, inv1, src + 4, false, line1, "text + 8");
  checkExpansion(&sb, text + 9, nameN, inv1, src + 5, false, line1, "text + 9: the new-line");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + 10, &info), "Unused line");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + sizeof(text) - 1, &info), "End of buffer");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, NULL, &info), "NULL location");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, src + 1, &info), "Foreign location");

#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addOriginEntry(&sb, text + 6, 1, src, false),
      "must start after the previous entry",
      "An entry cannot start at or before the previous one");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addOriginEntry(&sb, text + 3, 1, src, false),
      "must be in the line of the last expansion",
      "An entry must be in the line of the last expansion");
  SourceBuffer_addExpansion(&sb, nameM, inv0); // Line 2: the last one.
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addExpansion(&sb, nameM, inv0),
      "every line already has an expansion",
      "Every line already has an expansion");
#endif

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Expansion data\n");
}

/// Test that expansion data moves with the buffer.
static void test_expansion_data_move(void) {
  printf("Testing moving expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  buildExpansions(&sb, text, src, nameM, nameN);

  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, &sb);
  SMRange line0 = {text, text + 5};
  TEST_ASSERT(SourceBuffer_hasExpansions(&dest), "The destination has the data");
  TEST_ASSERT(!SourceBuffer_hasExpansions(&sb), "The source has none");
  checkExpansion(&dest, text + 3, nameM, src + 9, src + 5, true, line0, "Mapping after the move");

  SourceBuffer_done(&sb);
  SourceBuffer_done(&sb);
  SourceBuffer_done(&dest);
  SourceBuffer_done(&dest);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Moving expansion data\n");
}

/// Test that a buffer keeps its data after SourceBuffer_shrinkToFit(), and can still grow.
static void test_expansion_shrink(void) {
  printf("Testing shrinking expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  buildExpansions(&sb, text, src, nameM, nameN);

  SourceBuffer_shrinkToFit(&sb);
  TEST_ASSERT(
      sb.physicalLines_.capacity == sb.physicalLines_.size ||
          sb.physicalLines_.data == sb.physicalLinesInlineStorage_,
      "No spare line pointers on the heap");
  SMRange line0 = {text, text + 5};
  SMRange line1 = {text + 6, text + 9};
  checkExpansion(&sb, text + 3, nameM, src + 9, src + 5, true, line0, "Line 0 after shrinking");
  checkExpansion(&sb, text + 7, nameN, src + 8, src + 3, false, line1, "Line 1 after shrinking");

  // The last line can still be added.
  SourceBuffer_addExpansion(&sb, nameM, src + 1);
  SourceBuffer_addOriginEntry(&sb, text + 10, 2, src + 7, false);
  SMRange line2 = {text + 10, text + 14};
  checkExpansion(&sb, text + 11, nameM, src + 1, src + 8, false, line2, "A line added after");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Shrinking expansion data\n");
}

/// Test the limit on the offset into an entry, and a line that has no origin entry.
static void test_expansion_limits(void) {
  printf("Testing expansion limits...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));

  char text[] = "abcd\nef\n  ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  SourceBuffer_enableExpansions(&sb);
  SourceBuffer_addExpansion(&sb, nameM, src);
  SourceBuffer_addOriginEntry(&sb, text, 1, src + 4, false);
  SourceBuffer_addExpansion(&sb, nameM, src); // No entries on this line.

  SMRange line0 = {text, text + 4}; // "abcd"

  // The offset into the entry stops at its length: "bcd" and the new-line all map to the end.
  checkExpansion(&sb, text + 1, nameM, src, src + 5, false, line0, "text + 1");
  checkExpansion(&sb, text + 3, nameM, src, src + 5, false, line0, "text + 3");
  checkExpansion(&sb, text + 4, nameM, src, src + 5, false, line0, "text + 4");

  // The entry of line 0 does not apply to line 1.
  SourceExpansionInfo info;
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + 5, &info), "Line without entries");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Expansion limits\n");
}

/// Test the bounds of an expansion line that is the last physical line of its buffer, with and
/// without a new-line at the end of the buffer.
static void test_expansion_last_line(void) {
  printf("Testing the bounds of the last expansion line...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  const char src[] = "0123456789";

  char full[] = "ab\ncd\n";
  char partial[] = "ab\ncd";
  char *texts[] = {full, partial};
  size_t sizes[] = {sizeof(full) - 1, sizeof(partial) - 1};
  for (unsigned i = 0; i < 2; ++i) {
    char *text = texts[i];
    BufferZ buffer;
    BufferZ_init(&buffer, text, text + sizes[i], NULL, NULL);
    SourceBuffer sb;
    SourceBuffer_init(&sb, &buffer, NULL, NULL);
    TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 2, "Two lines");
    SourceBuffer_enableExpansions(&sb);
    SourceBuffer_addExpansion(&sb, nameM, src);
    SourceBuffer_addOriginEntry(&sb, text, 2, src, false);
    SourceBuffer_addExpansion(&sb, nameM, src);
    SourceBuffer_addOriginEntry(&sb, text + 3, 2, src + 3, false);

    SMRange line0 = {text, text + 2};
    SMRange line1 = {text + 3, text + 5}; // Without the new-line, if there is one.
    checkExpansion(&sb, text + 1, nameM, src, src + 1, false, line0, "First line");
    checkExpansion(&sb, text + 4, nameM, src, src + 4, false, line1, "Last line");
    SourceBuffer_done(&sb);
  }

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Bounds of the last expansion line\n");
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
  test_range_to_here();
  test_mid_line_mapping();
  test_base_location();
  test_line_search();
  test_line_contents_cr();
  test_equal_line_pointers();
  test_foreign_location();
  test_expansion_data();
  test_expansion_data_move();
  test_expansion_shrink();
  test_expansion_limits();
  test_expansion_last_line();
  test_logical_line_limit();
  test_append_physical_line();

  printf("All SourceBuffer tests passed!\n");
  return 0;
}
