/// \file test_error_limit.c
/// Unit tests for the error limit (SourceMgr_setErrorLimit()) and the silence after a fatal
/// error: the fatal error that replaces the error after the limit and the silence after any fatal
/// error, in the SourceMgr; and, as in Clang, the work that goes on after the limit, silenced, in
/// the preprocessor (directives, the include handler) and in the token stream.

#include "SourceMgr.h"
#include "TokenStream.h"

#include "PPFixture.h"
#include "TestSourceMgr.h"
#include "test_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// The message of the fatal error of the error limit.
#define TEST_TOO_MANY "too many errors emitted, stopping now"

/// Describe the captured diagnostics of \p tsm, separated by " / ", each "KIND MESSAGE" with
/// KIND "error", "warning", "note" or "fatal", followed by "@?" if it has no location.
///
/// \param tsm The TestSourceMgr.
/// \param out Receives the description (initialized and empty).
static void describe(TestSourceMgr *tsm, StringBuffer *out) {
  static const char *const kNames[] = {"error", "warning", "note", "fatal"};
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(tsm); ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(tsm, i);
    if (i)
      StringBuffer_append(out, " / ");
    StringBuffer_appendSprintf(
        out, "%s %s%s", kNames[d->kind], d->message, d->primaryLoc ? "" : "@?");
  }
}

/// Check the description of the captured diagnostics of \p tsm (see describe()).
///
/// \param tsm The TestSourceMgr.
/// \param expected The expected description.
/// \param what What is checked, for the message.
static void expectDiags(TestSourceMgr *tsm, const char *expected, const char *what) {
  StringBuffer out;
  StringBuffer_init(&out);
  describe(tsm, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  %s\n  expected: '%s'\n  actual:   '%s'\n", what, expected, out.data);
    TEST_FAIL("unexpected diagnostics");
  }
  StringBuffer_done(&out);
}

/// A TestSourceMgr with a test buffer and an error limit.
///
/// \param tsm The TestSourceMgr to initialize.
/// \param limit The error limit.
/// \return the start of the test buffer, a location for the diagnostics.
static SMLoc initLimited(TestSourceMgr *tsm, unsigned limit) {
  TestSourceMgr_init(tsm);
  TestSourceMgr_setSource(tsm, "x\n", NULL);
  SourceMgr_setErrorLimit(&tsm->sm, limit);
  return BufferZ_getStart(&tsm->testBuffer->buffer);
}

/// Report \p count errors "eN" at \p loc, N counting from 1.
///
/// \param sm The SourceMgr.
/// \param loc The location.
/// \param count The number of errors.
static void reportErrors(SourceMgr *sm, SMLoc loc, unsigned count) {
  for (unsigned i = 1; i <= count; ++i)
    SourceMgr_reportError(sm, loc, "e%u", i);
}

/// 19 errors, then the fatal error without a location in place of the 20th, then nothing.
static void test_limit_19(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 19);
  reportErrors(&tsm.sm, loc, 19);
  TEST_ASSERT(!SourceMgr_errorLimitReached(&tsm.sm), "19 errors do not reach the limit");
  SourceMgr_reportError(&tsm.sm, loc, "e20");
  TEST_ASSERT(SourceMgr_errorLimitReached(&tsm.sm), "the 20th error reaches it");
  reportErrors(&tsm.sm, loc, 5);
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w");
  SourceMgr_reportNote(&tsm.sm, loc, "n");
  SourceMgr_reportFatal(&tsm.sm, loc, "f");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&tsm) == 20, "19 errors and the fatal error");
  for (unsigned i = 0; i < 19; ++i)
    TEST_ASSERT(TestSourceMgr_getDiagnostic(&tsm, i)->kind == DIAG_KIND_ERROR, "an error");
  CapturedDiagnostic *fatal = TestSourceMgr_getDiagnostic(&tsm, 19);
  TEST_ASSERT(fatal->kind == DIAG_KIND_FATAL, "then the fatal error");
  TEST_ASSERT(strcmp(fatal->message, TEST_TOO_MANY) == 0, "Clang's text");
  TEST_ASSERT(fatal->primaryLoc == NULL, "without a location");
  TEST_ASSERT(SourceMgr_getErrorCount(&tsm.sm) == 19, "nothing is counted after the limit");
  TEST_ASSERT(SourceMgr_getWarningCount(&tsm.sm) == 0, "not even a warning");
  TEST_ASSERT(SourceMgr_hasErrors(&tsm.sm), "the compilation fails");
  TestSourceMgr_done(&tsm);
}

/// -ferror-limit=3, =1 and =0.
static void test_other_limits(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 3);
  reportErrors(&tsm.sm, loc, 25);
  expectDiags(&tsm, "error e1 / error e2 / error e3 / fatal " TEST_TOO_MANY "@?", "limit 3");
  TestSourceMgr_done(&tsm);

  loc = initLimited(&tsm, 1);
  reportErrors(&tsm.sm, loc, 1);
  expectDiags(&tsm, "error e1", "limit 1, one error: no fatal error");
  TEST_ASSERT(!SourceMgr_errorLimitReached(&tsm.sm), "the limit is not reached");
  reportErrors(&tsm.sm, loc, 1);
  expectDiags(&tsm, "error e1 / fatal " TEST_TOO_MANY "@?", "limit 1, two errors");
  TestSourceMgr_done(&tsm);

  loc = initLimited(&tsm, 0);
  reportErrors(&tsm.sm, loc, 25);
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 25), "limit 0: no limit");
  TEST_ASSERT(!SourceMgr_errorLimitReached(&tsm.sm), "never reached");
  TestSourceMgr_done(&tsm);

  // The library's default is no limit.
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "x\n", NULL);
  reportErrors(&tsm.sm, BufferZ_getStart(&tsm.testBuffer->buffer), 25);
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&tsm, 25), "no limit by default");
  TestSourceMgr_done(&tsm);
}

/// Warnings do not count, and one after the last error allowed is reported until the next error
/// gives the fatal error; a warning made an error counts.
static void test_warnings(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 2);
  SourceMgr_reportError(&tsm.sm, loc, "e1");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w1");
  SourceMgr_reportError(&tsm.sm, loc, "e2");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w2");
  SourceMgr_reportError(&tsm.sm, loc, "e3");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w3");
  expectDiags(
      &tsm,
      "error e1 / warning w1 / error e2 / warning w2 / fatal " TEST_TOO_MANY "@?",
      "warnings do not count");
  TestSourceMgr_done(&tsm);

  loc = initLimited(&tsm, 1);
  SourceMgr_setWarningState(&tsm.sm, WARN_NONE, WARN_STATE_ERROR);
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w1");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w2");
  expectDiags(&tsm, "error w1 / fatal " TEST_TOO_MANY "@?", "a warning made an error counts");
  TestSourceMgr_done(&tsm);

  loc = initLimited(&tsm, 1);
  SourceMgr_setPedantic(&tsm.sm, false, true);
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_VA_ARGS_OUTSIDE_VARIADIC, "x1");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_EXTRA_TOKENS, "x2");
  expectDiags(
      &tsm,
      "error x1 / fatal " TEST_TOO_MANY "@?",
      "an extension made an error by -pedantic-errors");
  TestSourceMgr_done(&tsm);
}

/// The notes of an error allowed are reported; those of the error replaced by the fatal error
/// are not.
static void test_notes(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 1);
  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "n", .primaryLoc = loc};
  DiagnosticInfo e1 = {.kind = DIAG_KIND_ERROR, .message = "e1", .primaryLoc = loc};
  DiagnosticInfo_addNote(&e1, &note);
  DiagnosticInfo e2 = e1;
  e2.message = "e2";
  SourceMgr_reportDiagnostic(&tsm.sm, &e1);
  SourceMgr_reportDiagnostic(&tsm.sm, &e2);
  expectDiags(&tsm, "error e1 / note n / fatal " TEST_TOO_MANY "@?", "notes go with their error");
  TestSourceMgr_done(&tsm);
}

/// DiagnosticOptions::maxDiagnostics limits only the delivery: an error it drops still counts
/// toward the error limit, which is still reached.
static void test_with_max_diagnostics(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 3);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&tsm.sm);
  opts.maxDiagnostics = 2;
  SourceMgr_setDiagnosticOptions(&tsm.sm, &opts);
  reportErrors(&tsm.sm, loc, 5);
  expectDiags(&tsm, "error e1 / error e2 / note diagnostic limit reached", "both limits");
  TEST_ASSERT(SourceMgr_errorLimitReached(&tsm.sm), "the error limit is reached anyway");
  TEST_ASSERT(SourceMgr_getErrorCount(&tsm.sm) == 3, "three errors counted");
  TestSourceMgr_done(&tsm);
}

/// The default rendering prints the fatal error without "<unknown>: ".
static void test_rendering(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 1);
  char *text = NULL;
  size_t size = 0;
  FILE *stream = open_memstream(&text, &size);
  TEST_ASSERT(stream != NULL, "open_memstream");
  SourceMgr_setDiagnosticHandler(&tsm.sm, NULL, NULL);
  SourceMgr_setDiagnosticStream(&tsm.sm, stream);
  SourceMgr_reportError(&tsm.sm, NULL, "e1");
  SourceMgr_reportError(&tsm.sm, loc, "e2");
  fclose(stream);
  TEST_ASSERT(
      strcmp(text, "<unknown>: error: e1\nfatal error: " TEST_TOO_MANY "\n") == 0,
      "the fatal error has no prefix");
  free(text);
  TestSourceMgr_done(&tsm);
}

/// Any fatal error silences what follows it, but for the notes that follow it at once (its own
/// and those reported right after it), as in Clang.
static void test_any_fatal_silences(void) {
  TestSourceMgr tsm;
  SMLoc loc = initLimited(&tsm, 0);
  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "n1", .primaryLoc = loc};
  DiagnosticInfo fatal = {.kind = DIAG_KIND_FATAL, .message = "f", .primaryLoc = loc};
  DiagnosticInfo_addNote(&fatal, &note);
  SourceMgr_reportError(&tsm.sm, loc, "e1");
  SourceMgr_reportDiagnostic(&tsm.sm, &fatal);
  SourceMgr_reportNote(&tsm.sm, loc, "n2");
  SourceMgr_reportError(&tsm.sm, loc, "e2");
  SourceMgr_reportNote(&tsm.sm, loc, "n3");
  SourceMgr_reportWarning(&tsm.sm, loc, WARN_NONE, "w");
  SourceMgr_reportFatal(&tsm.sm, loc, "f2");
  expectDiags(&tsm, "error e1 / fatal f / note n1 / note n2", "after a fatal error");
  TEST_ASSERT(SourceMgr_getErrorCount(&tsm.sm) == 1, "nothing is counted after it");
  TEST_ASSERT(!SourceMgr_errorLimitReached(&tsm.sm), "it is not the error limit");
  TestSourceMgr_done(&tsm);

  // The fatal error of the limit: not even a note right after it.
  loc = initLimited(&tsm, 1);
  reportErrors(&tsm.sm, loc, 2);
  SourceMgr_reportNote(&tsm.sm, loc, "n");
  expectDiags(&tsm, "error e1 / fatal " TEST_TOO_MANY "@?", "no note after the limit");
  TestSourceMgr_done(&tsm);
}

/// A source of \p count lines "#error eN", N counting from 1.
///
/// \param out Receives the lines (initialized).
/// \param count The number of lines.
static void appendErrorLines(StringBuffer *out, unsigned count) {
  for (unsigned i = 1; i <= count; ++i)
    StringBuffer_appendSprintf(out, "#error e%u\n", i);
}

/// Start a preprocessor fixture on \p src with an error limit and \p files.
///
/// \param f The fixture to initialize.
/// \param limit The error limit.
/// \param files The files of the test handler, ending with an entry whose name is NULL.
/// \param src The NUL-terminated source.
static void initPP(PPFixture *f, unsigned limit, const PPTestFile *files, const char *src) {
  PPFixture_initUnstarted(f);
  PPFixture_setFiles(f, files, countTestFiles(files));
  SourceMgr_setErrorLimit(&f->tsm.sm, limit);
  PPFixture_startBuffer(f, src, strlen(src), "test.c");
}

/// After the limit the preprocessor goes on, silenced, as Clang's does: the #include after the
/// 20th error is looked for and entered, the errors in it and after it are not reported, and the
/// macros defined after the limit take effect.
static void test_pp_goes_on_after_limit(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  appendErrorLines(&src, 19);
  StringBuffer_append(
      &src, "#include \"a.h\"\n#error e20\n#include \"b.h\"\n#define M m\nM\n#error e21\n");
  PPFixture f;
  initPP(&f, 19, FILES(FILE_("a.h", "a\n"), FILE_("b.h", "#error in b\nb\n")), src.data);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  TEST_ASSERT(strcmp(out.data, "a $ b $ m $") == 0, "everything is preprocessed");
  TEST_ASSERT(
      strcmp(f.includeLog.data, "F\"a.h\"@0 L1 F\"b.h\"@0 L2") == 0,
      "b.h is looked for and loaded");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.tsm, 20), "19 errors and the fatal error");
  TEST_ASSERT(
      TestSourceMgr_getDiagnostic(&f.tsm, 19)->kind == DIAG_KIND_FATAL, "the fatal error last");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
  PPFixture_done(&f);
}

/// A token stream over a preprocessor fixture.
typedef struct StreamFixture {
  PPFixture pp; ///< The preprocessor
  IdentTable idents; ///< The identifier table over its identifiers
  TokenStream ts; ///< The stream
} StreamFixture;

/// After the limit the token stream goes on to the end of the file, the tokens of an included
/// file included.
static void test_stream_goes_on_after_limit(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int a;\n");
  appendErrorLines(&src, 20);
  StringBuffer_append(&src, "#include \"a.h\"\nint b;\n");
  StreamFixture f;
  initPP(&f.pp, 19, FILES(FILE_("a.h", "int c;\n")), src.data);
  IdentTable_init(&f.idents, &f.pp.idents, &f.pp.alloc);
  TokenStream_init(&f.ts, &f.pp.pp, &f.idents, NULL);
  StringBuffer out;
  StringBuffer_init(&out);
  const CToken *tok;
  while ((tok = TokenStream_next(&f.ts))->kind != TOK_EOF) {
    if (out.length)
      StringBuffer_pushBack(&out, ' ');
    StringBuffer_appendSequence(&out, tok->range.start, tok->range.end);
  }
  TEST_ASSERT(strcmp(out.data, "int a ; int c ; int b ;") == 0, "every token is given");
  TEST_ASSERT(SourceMgr_errorLimitReached(&f.pp.tsm.sm), "after the limit");
  TEST_ASSERT(TestSourceMgr_hasExactlyNErrors(&f.pp.tsm, 20), "19 errors and the fatal error");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
  TokenStream_done(&f.ts);
  IdentTable_done(&f.idents);
  PPFixture_done(&f.pp);
}

int test_error_limit_main(void) {
  printf("Running error limit tests...\n");
  test_limit_19();
  test_other_limits();
  test_warnings();
  test_notes();
  test_with_max_diagnostics();
  test_rendering();
  test_any_fatal_silences();
  PPFixture_runIsolated(test_pp_goes_on_after_limit, "pp_goes_on_after_limit");
  PPFixture_runIsolated(test_stream_goes_on_after_limit, "stream_goes_on_after_limit");
  TEST_PASS();
  return 0;
}
