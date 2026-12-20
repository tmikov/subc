/// \file test_testsourcemgr.c
/// Tests for the TestSourceMgr test helper.

#include "TestSourceMgr.h"

#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Each setSource adds a buffer that is freed by done (checked by LSan in sanitizer builds), and
/// a second done is harmless.
static void testSetSource(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "first", NULL);
  SourceBuffer *first = tsm.testBuffer;
  TestSourceMgr_setSource(&tsm, "second", "other.c");
  TEST_ASSERT(tsm.testBuffer != first && tsm.testBufferId == 1, "the second buffer is current");
  SMRange range = TestSourceMgr_getSourceRange(&tsm);
  TEST_ASSERT(SMRange_size(range) == 6 && memcmp(range.start, "second", 6) == 0, "source range");
  TEST_ASSERT(
      strcmp(first->filename->data, "test.c") == 0 &&
          strcmp(tsm.testBuffer->filename->data, "other.c") == 0,
      "file names");
  TestSourceMgr_done(&tsm);
  TestSourceMgr_done(&tsm);
}

/// Errors include fatal errors; the queries filter by kind, location and message.
static void testQueries(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "int a;\nint b;\n", NULL);
  const char *s = tsm.testBuffer->buffer.start;

  TEST_ASSERT(!TestSourceMgr_hasWarnings(&tsm), "no warnings yet");
  SourceMgr_reportWarning(&tsm.sm, s + 11, WARN_NONE, "warn two");
  TEST_ASSERT(TestSourceMgr_hasWarnings(&tsm), "a warning");
  SourceMgr_reportNote(&tsm.sm, NULL, "note three");
  SourceMgr_reportError(&tsm.sm, s + 14, "error at end");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 1), "one error");
  // The fatal error comes last: nothing is reported after it.
  SourceMgr_reportFatal(&tsm.sm, s + 4, "fatal one");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 2), "a fatal error is an error");
  TEST_ASSERT(TestSourceMgr_hasErrorContaining(&tsm, "one"), "fatal message");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&tsm, 1, 5, "fatal"), "fatal location");
  TEST_ASSERT(TestSourceMgr_getFirstError(&tsm)->kind == DIAG_KIND_ERROR, "first error");
  TEST_ASSERT(TestSourceMgr_hasExactlyNWarnings(&tsm, 1), "one warning");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 4, "four diagnostics");
  TEST_ASSERT(TestSourceMgr_hasWarningAt(&tsm, 2, 5, "two"), "warning location");
  TEST_ASSERT(!TestSourceMgr_hasErrorAt(&tsm, 2, 5, NULL), "a warning is not an error");
  TEST_ASSERT(!TestSourceMgr_hasWarningContaining(&tsm, "one"), "an error is not a warning");
  TEST_ASSERT(TestSourceMgr_hasDiagnosticContaining(&tsm, "three"), "notes are searched");
  // The end of the buffer is just past the end of the last line.
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&tsm, 2, 7, "end"), "location at the end of the buffer");
  CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&tsm, 1);
  TEST_ASSERT(note->line == 0 && note->column == 0, "a note without a location");
  TEST_ASSERT(TestSourceMgr_getDiagnostic(&tsm, 3)->kind == DIAG_KIND_FATAL, "the fatal error");
  TEST_ASSERT(TestSourceMgr_getDiagnostic(&tsm, 4) == NULL, "index out of range");
  TEST_ASSERT(TestSourceMgr_getFirstWarning(&tsm)->line == 2, "first warning");

  TestSourceMgr_clearDiagnostics(&tsm);
  TEST_ASSERT(
      !TestSourceMgr_hasErrors(&tsm) && TestSourceMgr_getDiagnostic(&tsm, 0) == NULL, "cleared");
  TEST_ASSERT(SourceMgr_getErrorCount(&tsm.sm) == 1, "SourceMgr's own counters are kept");

  TestSourceMgr_done(&tsm);
}

/// Line numbers of a buffer with a base location (as PPLex creates for joined continuation
/// lines) are relative to the base.
static void testBaseLocation(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "line1\nab \\\ncd\nline4\n", NULL);
  const char *s = tsm.testBuffer->buffer.start;

  // The joined text of lines 2-3 with the start of each physical line, as PPLex makes it.
  const char *joined = "ab cd\n";
  BufferZ bz;
  BufferZ_init(&bz, joined, joined + strlen(joined), NULL, NULL);
  SmallVoidVector lines;
  SmallVoidVector_init(&lines);
  SmallVoidVector_pushBack(&lines, (void *)joined);
  SmallVoidVector_pushBack(&lines, (void *)(joined + 3));
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bz, NULL, &lines);
  SourceBuffer_setBaseLocation(sb, tsm.testBuffer, s + 6);
  SourceMgr_addBuffer(&tsm.sm, sb);

  SourceMgr_reportError(&tsm.sm, joined + 1, "first part");
  SourceMgr_reportError(&tsm.sm, joined + 4, "second part");
  SourceMgr_reportError(&tsm.sm, s + 18, "after");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&tsm, 2, 2, "first part"), "the first part is line 2");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&tsm, 3, 2, "second part"), "the second part is line 3");
  TEST_ASSERT(TestSourceMgr_hasErrorAt(&tsm, 4, 5, "after"), "the line after is line 4");

  TestSourceMgr_done(&tsm);
}

/// Secondary locations are captured as notes right after their diagnostic, so that tests can
/// check them.
static void testSecondaryLocations(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "#define A 1\n#define A 2\n", NULL);
  const char *s = tsm.testBuffer->buffer.start;

  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_MACRO_REDEFINED,
      .message = "'A' macro redefined",
      .primaryLoc = s + 20,
      .primaryRange = {s + 20, s + 21}};
  DiagnosticInfo_addSecondaryLoc(&info, s + 8, "previous definition is here");
  DiagnosticInfo_addSecondaryLoc(&info, NULL, "somewhere");
  SourceMgr_reportDiagnostic(&tsm.sm, &info);
  SourceMgr_reportError(&tsm.sm, s, "next");

  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 4, "the warning, two notes, the error");
  TEST_ASSERT(TestSourceMgr_hasWarningAt(&tsm, 2, 9, "redefined"), "the warning");
  TEST_ASSERT(TestSourceMgr_hasDiagnosticContaining(&tsm, "previous definition"), "a note");
  const CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&tsm, 1);
  TEST_ASSERT(
      note->kind == DIAG_KIND_NOTE && note->warningId == WARN_NONE && note->line == 1 &&
          note->column == 9 && note->primaryLoc == s + 8 && note->primaryRange.start == NULL &&
          strcmp(note->message, "previous definition is here") == 0,
      "the first secondary location follows the warning");
  note = TestSourceMgr_getDiagnostic(&tsm, 2);
  TEST_ASSERT(
      note->kind == DIAG_KIND_NOTE && note->line == 0 && strcmp(note->message, "somewhere") == 0,
      "the second secondary location, without a location");
  TEST_ASSERT(TestSourceMgr_getDiagnostic(&tsm, 3)->kind == DIAG_KIND_ERROR, "then the error");
  TEST_ASSERT(TestSourceMgr_hasExactlyNWarnings(&tsm, 1), "the notes are not warnings");

  TestSourceMgr_done(&tsm);
}

int test_testsourcemgr_main(void) {
  printf("Running TestSourceMgr tests...\n");

  testSetSource();
  testQueries();
  testBaseLocation();
  testSecondaryLocations();

  TEST_PASS();
  return 0;
}
