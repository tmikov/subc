/// \file test_sourcemgr.c
/// Unit tests for SourceMgr module.

#include "../src/SourceMgr.h"

#include "../src/BufferZ.h"
#include "../src/FileReader.h"
#include "../src/xmalloc.h"
#include "test_common.h"

#include <string.h>

/// Test basic buffer management.
static void test_buffer_management() {
  // Setup BumpAlloc and StringTable for filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  UniqString *file1 = StringTable_getString(&st, StringRef_fromCString("test1.c"));
  UniqString *file2 = StringTable_getString(&st, StringRef_fromCString("test2.c"));

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Create test buffers
  const char *content1 = "Hello, World!\nThis is line 2\n";
  const char *content2 = "Another buffer\nWith more lines\n\n";

  BufferZ bufferZ1, bufferZ2;
  BufferZ_init(&bufferZ1, content1, content1 + strlen(content1), NULL, NULL);
  BufferZ_init(&bufferZ2, content2, content2 + strlen(content2), NULL, NULL);

  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));

  SourceBuffer_init(sb1, &bufferZ1, file1, NULL);
  SourceBuffer_init(sb2, &bufferZ2, file2, NULL);

  // Add buffers
  BufferID id1 = SourceMgr_addBuffer(&sm, sb1);
  BufferID id2 = SourceMgr_addBuffer(&sm, sb2);

  TEST_ASSERT(id1 == 0, "First buffer should have ID 0");
  TEST_ASSERT(id2 == 1, "Second buffer should have ID 1");

  // Test retrieval
  SourceBuffer *retrieved1 = SourceMgr_getBuffer(&sm, id1);
  SourceBuffer *retrieved2 = SourceMgr_getBuffer(&sm, id2);

  TEST_ASSERT(retrieved1 == sb1, "Retrieved buffer should match original");
  TEST_ASSERT(retrieved2 == sb2, "Retrieved buffer should match original");
  TEST_ASSERT(BufferZ_getId(&retrieved1->buffer) == id1, "Buffer ID should be set correctly");
  TEST_ASSERT(BufferZ_getId(&retrieved2->buffer) == id2, "Buffer ID should be set correctly");
  TEST_ASSERT(strcmp(retrieved1->filename->data, "test1.c") == 0, "Display name should match");
  TEST_ASSERT(strcmp(retrieved2->filename->data, "test2.c") == 0, "Display name should match");

  // Test invalid ID - commented out as SourceMgr_getBuffer requires valid ID
  // SourceBuffer *invalid = SourceMgr_getBuffer(&sm, 999);
  // TEST_ASSERT(invalid == NULL, "Invalid ID should return NULL");

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// Test SMLoc to buffer mapping.
static void test_location_mapping() {
  // Setup BumpAlloc and StringTable for filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Create test buffers with known content
  const char *content1 = "Buffer 1 content";
  const char *content2 = "Buffer 2 content";

  BufferZ bufferZ1, bufferZ2;
  BufferZ_init(&bufferZ1, content1, content1 + strlen(content1), NULL, NULL);
  BufferZ_init(&bufferZ2, content2, content2 + strlen(content2), NULL, NULL);

  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));

  SourceBuffer_init(sb1, &bufferZ1, NULL, NULL);
  SourceBuffer_init(sb2, &bufferZ2, NULL, NULL);

  BufferID id1 = SourceMgr_addBuffer(&sm, sb1);
  BufferID id2 = SourceMgr_addBuffer(&sm, sb2);

  // Test location finding
  SMLoc loc1 = content1 + 5; // Points into buffer 1
  SMLoc loc2 = content2 + 10; // Points into buffer 2

  BufferID found1 = SourceMgr_findBufferContainingLoc(&sm, loc1);
  BufferID found2 = SourceMgr_findBufferContainingLoc(&sm, loc2);

  TEST_ASSERT(found1 == id1, "Location should map to buffer 1");
  TEST_ASSERT(found2 == id2, "Location should map to buffer 2");

  // Test location at buffer boundaries
  BufferID foundStart = SourceMgr_findBufferContainingLoc(&sm, content1);
  BufferID foundEnd = SourceMgr_findBufferContainingLoc(&sm, content1 + strlen(content1) - 1);

  TEST_ASSERT(foundStart == id1, "Start location should map to buffer");
  TEST_ASSERT(foundEnd == id1, "End location should map to buffer");

  // Test invalid locations
  BufferID notFound = SourceMgr_findBufferContainingLoc(&sm, NULL);
  TEST_ASSERT(notFound == INVALID_BUFFER_ID, "NULL should return invalid ID");

  const char *outside = "Not in any buffer";
  notFound = SourceMgr_findBufferContainingLoc(&sm, outside);
  TEST_ASSERT(notFound == INVALID_BUFFER_ID, "Outside location should return invalid ID");

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// Test warning control.
static void test_warning_control() {
  SourceMgr sm;
  SourceMgr_init(&sm);

  // Test default state
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_UNUSED_VARIABLE),
      "Warnings should be enabled by default");

  // Test disabling specific warning
  SourceMgr_setWarningState(&sm, WARN_UNUSED_VARIABLE, WARN_STATE_DISABLED);
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_UNUSED_VARIABLE),
      "Disabled warning should not be reported");

  // Test enabling specific warning
  SourceMgr_setWarningState(&sm, WARN_UNUSED_VARIABLE, WARN_STATE_ENABLED);
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_UNUSED_VARIABLE),
      "Enabled warning should be reported");

  // Test warning as error
  SourceMgr_setWarningState(&sm, WARN_IMPLICIT_CONVERSION, WARN_STATE_ERROR);
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_IMPLICIT_CONVERSION),
      "Warning as error should be reported");

  // Test setting all warnings
  SourceMgr_setAllWarningsState(&sm, WARN_STATE_DISABLED);
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_MISSING_PROTOTYPE),
      "All warnings should be disabled");
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_SIGN_COMPARE), "All warnings should be disabled");

  SourceMgr_done(&sm);
}

/// Custom diagnostic handler for testing.
typedef struct TestDiagContext {
  int errorCount;
  int warningCount;
  int noteCount;
  char lastMessage[256]; // Store a copy of the message
  DiagnosticKind lastKind;
  SMLoc lastLoc;
} TestDiagContext;

static void testDiagHandler(const DiagnosticInfo *info, void *context) {
  TestDiagContext *ctx = (TestDiagContext *)context;

  switch (info->kind) {
  case DIAG_KIND_ERROR:
  case DIAG_KIND_FATAL:
    ctx->errorCount++;
    break;
  case DIAG_KIND_WARNING:
    ctx->warningCount++;
    break;
  case DIAG_KIND_NOTE:
    ctx->noteCount++;
    break;
  }

  strncpy(ctx->lastMessage, info->message, sizeof(ctx->lastMessage) - 1);
  ctx->lastMessage[sizeof(ctx->lastMessage) - 1] = '\0'; // Ensure null termination
  ctx->lastKind = info->kind;
  ctx->lastLoc = info->primaryLoc;
}

/// Test diagnostic reporting.
static void test_diagnostic_reporting() {
  // Setup BumpAlloc and StringTable for filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  UniqString *testFile = StringTable_getString(&st, StringRef_fromCString("test.c"));

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Set up custom handler
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);

  // Create a buffer for location testing
  const char *content = "test content\nline 2\nline 3\n";
  BufferZ bufferZ;
  BufferZ_init(&bufferZ, content, content + strlen(content), NULL, NULL);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufferZ, testFile, NULL);
  SourceMgr_addBuffer(&sm, sb);

  // Test error reporting
  SMLoc loc = content + 5;
  SourceMgr_reportError(&sm, loc, "Test error %d", 42);

  TEST_ASSERT(ctx.errorCount == 1, "Error count should be 1");
  TEST_ASSERT(ctx.lastKind == DIAG_KIND_ERROR, "Last diagnostic should be error");
  TEST_ASSERT(strcmp(ctx.lastMessage, "Test error 42") == 0, "Error message should match");
  TEST_ASSERT(ctx.lastLoc == loc, "Error location should match");

  // Test warning reporting
  SourceMgr_reportWarning(&sm, NULL, WARN_UNUSED_VARIABLE, "Unused variable 'x'");

  TEST_ASSERT(ctx.warningCount == 1, "Warning count should be 1");
  TEST_ASSERT(ctx.lastKind == DIAG_KIND_WARNING, "Last diagnostic should be warning");

  // Test note reporting
  SourceMgr_reportNote(&sm, loc, "Additional information");

  TEST_ASSERT(ctx.noteCount == 1, "Note count should be 1");
  TEST_ASSERT(ctx.lastKind == DIAG_KIND_NOTE, "Last diagnostic should be note");

  // Test disabled warning
  SourceMgr_setWarningState(&sm, WARN_SHADOW, WARN_STATE_DISABLED);
  int prevWarningCount = ctx.warningCount;
  SourceMgr_reportWarning(&sm, NULL, WARN_SHADOW, "This should not appear");

  TEST_ASSERT(ctx.warningCount == prevWarningCount, "Disabled warning should not increase count");

  // Test warning as error
  SourceMgr_setWarningState(&sm, WARN_SIGN_COMPARE, WARN_STATE_ERROR);
  int prevErrorCount = ctx.errorCount;
  SourceMgr_reportWarning(&sm, NULL, WARN_SIGN_COMPARE, "This is now an error");

  TEST_ASSERT(ctx.errorCount == prevErrorCount + 1, "Warning as error should increase error count");
  TEST_ASSERT(ctx.lastKind == DIAG_KIND_ERROR, "Warning as error should report as error");

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// Test diagnostic statistics.
static void test_diagnostic_statistics() {
  SourceMgr sm;
  SourceMgr_init(&sm);

  // Use custom handler to prevent terminal output
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);

  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 0, "Initial error count should be 0");
  TEST_ASSERT(SourceMgr_getWarningCount(&sm) == 0, "Initial warning count should be 0");
  TEST_ASSERT(!SourceMgr_hasErrors(&sm), "Should not have errors initially");

  // Report some diagnostics
  SourceMgr_reportError(&sm, NULL, "Error 1");
  SourceMgr_reportError(&sm, NULL, "Error 2");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "Warning 1");
  SourceMgr_reportNote(&sm, NULL, "Note 1");

  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 2, "Error count should be 2");
  TEST_ASSERT(SourceMgr_getWarningCount(&sm) == 1, "Warning count should be 1");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "Should have errors");

  // Test fatal error
  SourceMgr_reportFatal(&sm, NULL, "Fatal error");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "Fatal should set hasErrors");

  SourceMgr_done(&sm);
}

/// Test range-based diagnostics.
static void test_range_diagnostics() {
  // Setup BumpAlloc and StringTable for filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Set up custom handler
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);

  // Create a buffer
  const char *content = "int x = 3.14159;\n";
  BufferZ bufferZ;
  BufferZ_init(&bufferZ, content, content + strlen(content), NULL, NULL);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufferZ, NULL, NULL);
  SourceMgr_addBuffer(&sm, sb);

  // Report error with range
  SMRange range = {content + 8, content + 15}; // "3.14159"
  SourceMgr_reportErrorWithRange(&sm, range, "Invalid integer literal");

  TEST_ASSERT(ctx.errorCount == 1, "Should have one error");
  TEST_ASSERT(ctx.lastLoc == range.start, "Location should be range start");

  // Report warning with range
  SourceMgr_reportWarningWithRange(
      &sm, range, WARN_IMPLICIT_CONVERSION, "Implicit conversion from double to int");

  TEST_ASSERT(ctx.warningCount == 1, "Should have one warning");

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// Test diagnostic options.
static void test_diagnostic_options() {
  SourceMgr sm;
  SourceMgr_init(&sm);

  // Test default options
  TEST_ASSERT(sm.diagnosticOptions.showColors == true, "Colors should be on by default");
  TEST_ASSERT(sm.diagnosticOptions.showCarets == true, "Carets should be on by default");
  TEST_ASSERT(sm.diagnosticOptions.showLineNumbers == true, "Line numbers should be on by default");
  TEST_ASSERT(sm.diagnosticOptions.tabWidth == 8, "Tab width should be 8 by default");

  // Test setting options
  DiagnosticOptions newOpts = {
      .showColors = false,
      .showCarets = false,
      .showLineNumbers = false,
      .showSourceLine = false,
      .tabWidth = 4};

  SourceMgr_setDiagnosticOptions(&sm, &newOpts);

  TEST_ASSERT(sm.diagnosticOptions.showColors == false, "Colors should be off");
  TEST_ASSERT(sm.diagnosticOptions.showCarets == false, "Carets should be off");
  TEST_ASSERT(sm.diagnosticOptions.tabWidth == 4, "Tab width should be 4");

  SourceMgr_done(&sm);
}

/// Test with multiple buffers to ensure sorting works.
static void test_multiple_buffers() {
  // Setup BumpAlloc and StringTable for filenames
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);

  StringTable st;
  StringTable_init(&st, &alloc);

  UniqString *file1 = StringTable_getString(&st, StringRef_fromCString("file1.c"));
  UniqString *file2 = StringTable_getString(&st, StringRef_fromCString("file2.c"));
  UniqString *file3 = StringTable_getString(&st, StringRef_fromCString("file3.c"));

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Create multiple buffers in non-sequential order
  const char *content1 = "First buffer";
  const char *content2 = "Second buffer";
  const char *content3 = "Third buffer";

  BufferZ bufferZ1, bufferZ2, bufferZ3;
  BufferZ_init(&bufferZ1, content1, content1 + strlen(content1), NULL, NULL);
  BufferZ_init(&bufferZ2, content2, content2 + strlen(content2), NULL, NULL);
  BufferZ_init(&bufferZ3, content3, content3 + strlen(content3), NULL, NULL);

  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb3 = xmalloc(sizeof(SourceBuffer));

  SourceBuffer_init(sb1, &bufferZ1, file1, NULL);
  SourceBuffer_init(sb2, &bufferZ2, file2, NULL);
  SourceBuffer_init(sb3, &bufferZ3, file3, NULL);

  // Add in mixed order
  BufferID id2 = SourceMgr_addBuffer(&sm, sb2);
  BufferID id1 = SourceMgr_addBuffer(&sm, sb1);
  BufferID id3 = SourceMgr_addBuffer(&sm, sb3);

  // Test that all locations resolve correctly
  TEST_ASSERT(SourceMgr_findBufferContainingLoc(&sm, content1 + 2) == id1, "Should find buffer 1");
  TEST_ASSERT(SourceMgr_findBufferContainingLoc(&sm, content2 + 2) == id2, "Should find buffer 2");
  TEST_ASSERT(SourceMgr_findBufferContainingLoc(&sm, content3 + 2) == id3, "Should find buffer 3");

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

int test_sourcemgr_main(void) {
  printf("Running SourceMgr tests...\n");

  test_buffer_management();
  test_location_mapping();
  test_warning_control();
  test_diagnostic_reporting();
  test_diagnostic_statistics();
  test_range_diagnostics();
  test_diagnostic_options();
  test_multiple_buffers();

  printf("All SourceMgr tests passed!\n");
  return 0;
}
