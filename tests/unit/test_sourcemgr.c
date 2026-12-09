/// \file test_sourcemgr.c
/// Unit tests for SourceMgr module.

#include "../src/SourceMgr.h"

#include "../src/BufferZ.h"
#include "../src/xmalloc.h"
#include "test_common.h"

#include <limits.h>
#include <string.h>

/// Test basic buffer management.
static void test_buffer_management(void) {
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

  SourceMgr_done(&sm);

  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// Test SMLoc to buffer mapping.
static void test_location_mapping(void) {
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
}

/// Test warning control.
static void test_warning_control(void) {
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
static void test_diagnostic_reporting(void) {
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
static void test_diagnostic_statistics(void) {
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

  SourceMgr_done(&sm);

  // A fatal error alone sets hasErrors but is not in the error count.
  SourceMgr_init(&sm);
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  SourceMgr_reportFatal(&sm, NULL, "Fatal error");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "Fatal should set hasErrors");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 0, "Fatal is not counted as an error");

  SourceMgr_done(&sm);
}

/// Test range-based diagnostics.
static void test_range_diagnostics(void) {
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
}

/// Test diagnostic options.
static void test_diagnostic_options(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);

  // Test default options
  const DiagnosticOptions *opts = SourceMgr_getDiagnosticOptions(&sm);
  TEST_ASSERT(opts->showColors == true, "Colors should be on by default");
  TEST_ASSERT(opts->showCarets == true, "Carets should be on by default");
  TEST_ASSERT(opts->showLineNumbers == true, "Line numbers should be on by default");
  TEST_ASSERT(opts->showSourceLine == true, "Source lines should be on by default");
  TEST_ASSERT(opts->tabWidth == 8, "Tab width should be 8 by default");
  TEST_ASSERT(opts->maxDiagnostics == 0, "No diagnostic limit by default");

  // Test setting options
  DiagnosticOptions newOpts = {
      .showColors = false,
      .showCarets = false,
      .showLineNumbers = false,
      .showSourceLine = false,
      .tabWidth = 4};

  SourceMgr_setDiagnosticOptions(&sm, &newOpts);

  TEST_ASSERT(opts == SourceMgr_getDiagnosticOptions(&sm), "the options are stored in place");
  TEST_ASSERT(opts->showColors == false, "Colors should be off");
  TEST_ASSERT(opts->showCarets == false, "Carets should be off");
  TEST_ASSERT(opts->tabWidth == 4, "Tab width should be 4");

  SourceMgr_done(&sm);
}

/// Ad-hoc (WARN_NONE) warnings follow setAllWarningsState like the others.
static void test_warn_none_state(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);

  SourceMgr_setAllWarningsState(&sm, WARN_STATE_DISABLED);
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "disabled");
  TEST_ASSERT(ctx.warningCount == 0 && ctx.errorCount == 0, "-w should disable WARN_NONE");
  TEST_ASSERT(SourceMgr_getWarningCount(&sm) == 0, "a disabled warning should not be counted");

  SourceMgr_setAllWarningsState(&sm, WARN_STATE_ERROR);
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "promoted");
  TEST_ASSERT(ctx.errorCount == 1 && ctx.lastKind == DIAG_KIND_ERROR, "-Werror should promote");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 1, "a promoted warning should count as an error");
  TEST_ASSERT(SourceMgr_getWarningCount(&sm) == 0, "a promoted warning is not a warning");

  SourceMgr_done(&sm);
}

/// An unknown warning ID is rejected.
static void test_unknown_warning_id(void) {
#ifndef NDEBUG
  SourceMgr sm;
  SourceMgr_init(&sm);
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  TEST_ASSERT_ABORTS(
      SourceMgr_reportWarning(&sm, NULL, WARN_COUNT, "unknown"),
      "reporting an unknown warning ID should assert");
  TEST_ASSERT_ABORTS(
      SourceMgr_shouldReportWarning(&sm, WARN_COUNT),
      "querying an unknown warning ID should assert");
  SourceMgr_done(&sm);
#endif
}

/// Notes are reported after their diagnostic, and dropped with it.
static void test_notes(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);

  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "the note"};
  DiagnosticInfo info = {.kind = DIAG_KIND_WARNING, .warningId = WARN_SHADOW, .message = "w"};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(&sm, &info);
  TEST_ASSERT(ctx.warningCount == 1 && ctx.noteCount == 1, "the note should follow");
  TEST_ASSERT(strcmp(ctx.lastMessage, "the note") == 0, "the note should come last");

  SourceMgr_setWarningState(&sm, WARN_SHADOW, WARN_STATE_DISABLED);
  SourceMgr_reportDiagnostic(&sm, &info);
  TEST_ASSERT(ctx.warningCount == 1 && ctx.noteCount == 1, "the note should be dropped too");

  SourceMgr_done(&sm);
}

/// The diagnostic limit drops everything after a "diagnostic limit reached" note.
static void test_diagnostic_limit(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  TestDiagContext ctx = {0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&sm);
  opts.maxDiagnostics = 2;
  SourceMgr_setDiagnosticOptions(&sm, &opts);

  SourceMgr_reportError(&sm, NULL, "e1");
  SourceMgr_reportNote(&sm, NULL, "n1");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w1");
  TEST_ASSERT(!SourceMgr_isDiagnosticLimitReached(&sm), "the limit is not reached yet");
  SourceMgr_reportError(&sm, NULL, "e2");
  TEST_ASSERT(SourceMgr_isDiagnosticLimitReached(&sm), "the limit should be reached");
  TEST_ASSERT(strcmp(ctx.lastMessage, "diagnostic limit reached") == 0, "the limit note");
  SourceMgr_reportNote(&sm, NULL, "n2");
  TEST_ASSERT(
      ctx.errorCount == 1 && ctx.warningCount == 1 && ctx.noteCount == 2,
      "everything after the limit should be dropped");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 2, "the dropped error is still counted");

  SourceMgr_done(&sm);
  // A second done is harmless.
  SourceMgr_done(&sm);

  // Warnings reach the limit: the errors and fatal errors dropped after it still count.
  SourceMgr_init(&sm);
  ctx = (TestDiagContext){0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  SourceMgr_setDiagnosticOptions(&sm, &opts);
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w1");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w2");
  TEST_ASSERT(!SourceMgr_hasErrors(&sm), "only warnings so far");
  SourceMgr_reportError(&sm, NULL, "e1");
  TEST_ASSERT(SourceMgr_isDiagnosticLimitReached(&sm), "the error reaches the limit");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "the dropped error should count");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w3");
  SourceMgr_reportFatal(&sm, NULL, "f1");
  TEST_ASSERT(
      ctx.warningCount == 2 && ctx.errorCount == 0 && ctx.noteCount == 1,
      "only the limit note should be delivered after the limit");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 1, "one error counted");
  TEST_ASSERT(SourceMgr_getWarningCount(&sm) == 3, "three warnings counted");
  SourceMgr_done(&sm);

  // A fatal error alone after the limit also counts.
  SourceMgr_init(&sm);
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  SourceMgr_setDiagnosticOptions(&sm, &opts);
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w1");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w2");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w3");
  TEST_ASSERT(SourceMgr_isDiagnosticLimitReached(&sm), "the third warning reaches the limit");
  SourceMgr_reportFatal(&sm, NULL, "f1");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "the dropped fatal error should count");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 0, "a fatal error is not an error");
  SourceMgr_done(&sm);

  // An ordinary error reported after warnings reached the limit also counts.
  SourceMgr_init(&sm);
  ctx = (TestDiagContext){0};
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  SourceMgr_setDiagnosticOptions(&sm, &opts);
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w1");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w2");
  SourceMgr_reportWarning(&sm, NULL, WARN_NONE, "w3");
  TEST_ASSERT(SourceMgr_isDiagnosticLimitReached(&sm), "the third warning reaches the limit");
  SourceMgr_reportError(&sm, NULL, "e1");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "an error after the limit should count");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == 1, "one error counted");
  TEST_ASSERT(ctx.errorCount == 0, "the error after the limit should not be delivered");
  SourceMgr_done(&sm);

  // The counters stop at UINT_MAX instead of wrapping to 0. Reaching it by reporting would take
  // too long, so start just below it.
  SourceMgr_init(&sm);
  SourceMgr_setDiagnosticHandler(&sm, testDiagHandler, &ctx);
  SourceMgr_setDiagnosticOptions(&sm, &opts);
  sm.errorCount_ = UINT_MAX - 1;
  SourceMgr_reportError(&sm, NULL, "e1");
  SourceMgr_reportError(&sm, NULL, "e2");
  TEST_ASSERT(SourceMgr_getErrorCount(&sm) == UINT_MAX, "the error count should saturate");
  TEST_ASSERT(SourceMgr_hasErrors(&sm), "a saturated error count still means errors");
  SourceMgr_done(&sm);
}

/// SourceMgr_getLineInfo() finds the buffer of a location; it fails (zeroing the info) for NULL
/// and for a location outside every buffer.
static void test_get_line_info(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *file1 = StringTable_getString(&st, StringRef_fromCString("a.c"));
  UniqString *file2 = StringTable_getString(&st, StringRef_fromCString("b.c"));

  SourceMgr sm;
  SourceMgr_init(&sm);
  const char *content1 = "one\ntwo\n";
  const char *content2 = "x\ny\nz\n";
  BufferZ bz1, bz2;
  BufferZ_init(&bz1, content1, content1 + strlen(content1), NULL, NULL);
  BufferZ_init(&bz2, content2, content2 + strlen(content2), NULL, NULL);
  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb1, &bz1, file1, NULL);
  SourceBuffer_init(sb2, &bz2, file2, NULL);
  SourceMgr_addBuffer(&sm, sb1);
  SourceMgr_addBuffer(&sm, sb2);

  SourceBufferLineInfo info;
  TEST_ASSERT(SourceMgr_getLineInfo(&sm, content1 + 5, &info), "in the first buffer");
  TEST_ASSERT(info.logicalFileName == file1 && info.logicalLineNo == 2, "a.c line 2");
  TEST_ASSERT(info.lineContents.data == content1 + 4, "the line of the location");
  TEST_ASSERT(SourceMgr_getLineInfo(&sm, content2 + 4, &info), "in the second buffer");
  TEST_ASSERT(info.logicalFileName == file2 && info.logicalLineNo == 3, "b.c line 3");

  TEST_ASSERT(!SourceMgr_getLineInfo(&sm, NULL, &info), "NULL is in no buffer");
  TEST_ASSERT(info.loc == NULL && info.logicalFileName == NULL, "the info should be zeroed");
  TEST_ASSERT(SourceMgr_getLineInfo(&sm, content1, &info), "fill the info again");
  TEST_ASSERT(!SourceMgr_getLineInfo(&sm, "elsewhere", &info), "outside every buffer");
  TEST_ASSERT(info.loc == NULL && info.logicalFileName == NULL, "the info should be zeroed");

  SourceMgr_done(&sm);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);
}

/// A second buffer starting at the address of an added one is rejected.
static void test_same_start_buffer(void) {
#ifndef NDEBUG
  SourceMgr sm;
  SourceMgr_init(&sm);
  const char *content = "text";
  BufferZ bz1, bz2;
  BufferZ_init(&bz1, content, content + strlen(content), NULL, NULL);
  BufferZ_init(&bz2, content, content + strlen(content), NULL, NULL);
  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb1, &bz1, NULL, NULL);
  SourceBuffer_init(sb2, &bz2, NULL, NULL);
  SourceMgr_addBuffer(&sm, sb1);
  TEST_ASSERT_ABORTS_WITH(
      SourceMgr_addBuffer(&sm, sb2),
      "a buffer with the same start address was already added",
      "a buffer with the same start should be rejected");
  SourceBuffer_done(sb2);
  free(sb2);
  SourceMgr_done(&sm);
#endif
}

/// Test with multiple buffers to ensure sorting works.
static void test_multiple_buffers(void) {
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
  test_warn_none_state();
  test_unknown_warning_id();
  test_notes();
  test_diagnostic_limit();
  test_get_line_info();
  test_same_start_buffer();

  printf("All SourceMgr tests passed!\n");
  return 0;
}
