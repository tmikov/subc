/// \file test_expansion_loc.c
/// Tests for the resolution of locations in macro expansions: the spelling, file and expansion
/// locations, the spelling of ranges, and the reporting of diagnostics in expansions
/// (SourceMgrExpansion.c).

#include "ExpansionWriter.h"
#include "TestSourceMgr.h"
#include "test_common.h"

#include "xmalloc.h"

#include <string.h>

/// The source of t.c: a macro invoked from an argument of another.
static const char *const kSource =
    "#define ADD(a, b)  (a + b)\n"
    "#define FOO(a)     ADD(a, \"\\xNN\")\n"
    ";FOO(\"\\xTT\")\n";

/// The test setup: t.c, a second source buffer and two expansion buffers.
typedef struct ExpFixture {
  /// The SourceMgr, whose test buffer is t.c.
  TestSourceMgr tsm;
  /// The expansion buffers 0 and 1.
  ExpansionWriter exp[2];
  /// The start of u.c, which has the text "zz".
  SMLoc other;
  /// The locations of the tokens of the two expansions made by buildFoo().
  FooLocs l;
} ExpFixture;

/// Initialize a fixture whose t.c has the text \p source.
static void ExpFixture_initSource(ExpFixture *f, const char *source) {
  memset(f, 0, sizeof(*f));
  TestSourceMgr_init(&f->tsm);
  TestSourceMgr_setSource(&f->tsm, "zz", "u.c");
  f->other = f->tsm.testBuffer->buffer.start;
  ExpansionWriter_init(&f->exp[0], &f->tsm.sm, &f->tsm.st, 4096);
  ExpansionWriter_init(&f->exp[1], &f->tsm.sm, &f->tsm.st, 4096);
  TestSourceMgr_setSource(&f->tsm, source, "t.c");
}

/// Initialize a fixture whose t.c is kSource.
static void ExpFixture_init(ExpFixture *f) {
  ExpFixture_initSource(f, kSource);
}

/// Finalize a fixture.
static void ExpFixture_done(ExpFixture *f) {
  ExpansionWriter_done(&f->exp[0]);
  ExpansionWriter_done(&f->exp[1]);
  TestSourceMgr_done(&f->tsm);
}

/// \return the location of line \p line, column \p col (both 1-based) of t.c.
static SMLoc at(ExpFixture *f, unsigned line, unsigned col) {
  return SourceBuffer_getPhysicalLineStart(f->tsm.testBuffer, line - 1) + (col - 1);
}

/// Build the two expansions of FOO("\xTT"): of FOO in buffer 0, and of the ADD that came out of
/// it in buffer 1, whose invocation is in buffer 0.
static void buildFoo(ExpFixture *f) {
  ExpansionWriter_writeFoo(
      &f->exp[0], &f->exp[1], f->tsm.testBuffer->buffer.start, f->other, &f->l);
}

/// Check the three resolutions of \p loc.
static void checkResolve(
    ExpFixture *f,
    SMLoc loc,
    SMLoc spelling,
    SMLoc file,
    SMLoc expansion,
    const char *message) {
  const SourceMgr *sm = &f->tsm.sm;
  TEST_ASSERT(SourceMgr_getSpellingLoc(sm, loc) == spelling, message);
  TEST_ASSERT(SourceMgr_getFileLoc(sm, loc) == file, message);
  TEST_ASSERT(SourceMgr_getExpansionLoc(sm, loc) == expansion, message);
}

/// The spelling, file and expansion locations of locations in expansions, in the source and in
/// no buffer, and the expansion info of a location.
static void testResolve(void) {
  printf("Testing the resolution of locations...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);
  const SourceMgr *sm = &f.tsm.sm;

  checkResolve(&f, f.l.nn2 + 1, at(&f, 2, 28), at(&f, 3, 2), at(&f, 3, 2), "inside a literal");
  checkResolve(&f, f.l.tt2 + 1, at(&f, 3, 7), at(&f, 3, 7), at(&f, 3, 2), "an argument as written");
  checkResolve(&f, f.l.plus, at(&f, 1, 23), at(&f, 3, 2), at(&f, 3, 2), "a body token");
  checkResolve(&f, f.l.nn1, at(&f, 2, 27), at(&f, 3, 2), at(&f, 3, 2), "the literal in buffer 0");
  TEST_ASSERT(SourceMgr_getSpellingLoc(sm, f.l.nn2 + 6) == at(&f, 2, 33), "end of the token");
  checkResolve(&f, at(&f, 2, 5), at(&f, 2, 5), at(&f, 2, 5), at(&f, 2, 5), "not in an expansion");
  checkResolve(&f, NULL, NULL, NULL, NULL, "NULL");
  char c = 0;
  checkResolve(&f, &c, &c, &c, &c, "in no buffer");

  SourceExpansionInfo info;
  TEST_ASSERT(SourceMgr_getExpansionInfo(sm, f.l.nn2, &info), "nn2 is in an expansion");
  TEST_ASSERT(strcmp(info.macroName->data, "ADD") == 0, "macro name");
  TEST_ASSERT(info.invocationLoc == f.l.add && info.originLoc == f.l.nn1, "invocation and origin");
  TEST_ASSERT(info.isArgument, "an argument token");
  TEST_ASSERT(!SourceMgr_getExpansionInfo(sm, at(&f, 2, 5), &info), "source is not an expansion");
  TEST_ASSERT(!SourceMgr_getExpansionInfo(sm, NULL, &info), "NULL is not an expansion");
  TEST_ASSERT(!SourceMgr_getExpansionInfo(sm, &c, &info), "no buffer, no expansion");

  SourceBuffer *buf = (SourceBuffer *)1;
  TEST_ASSERT(
      SourceMgr_getExpansionLocAndBuffer(sm, f.l.plus, &buf) == at(&f, 3, 2) &&
          buf == f.tsm.testBuffer,
      "the expansion location and its buffer");
  buf = (SourceBuffer *)1;
  TEST_ASSERT(
      SourceMgr_getExpansionLocAndBuffer(sm, at(&f, 2, 5), &buf) == at(&f, 2, 5) &&
          buf == f.tsm.testBuffer,
      "a source location and its buffer");
  buf = (SourceBuffer *)1;
  TEST_ASSERT(SourceMgr_getExpansionLocAndBuffer(sm, &c, &buf) == &c && buf == NULL, "no buffer");
  buf = (SourceBuffer *)1;
  TEST_ASSERT(SourceMgr_getExpansionLocAndBuffer(sm, NULL, &buf) == NULL && buf == NULL, "NULL");

  ExpFixture_done(&f);
  printf("  ✓ Resolution of locations\n");
}

/// Check that spelling \p range gives {\p start, \p end}.
static void checkRange(ExpFixture *f, SMRange range, SMLoc start, SMLoc end, const char *message) {
  SMRange r = SourceMgr_getSpellingRange(&f->tsm.sm, range);
  TEST_ASSERT(r.start == start && r.end == end, message);
}

/// The spelling of ranges in expansions, and the ranges that have no spelling.
static void testSpellingRange(void) {
  printf("Testing the spelling of ranges...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  checkRange(
      &f, (SMRange){f.l.nn2 + 1, f.l.nn2 + 3}, at(&f, 2, 28), at(&f, 2, 30), "inside a literal");
  // The end is the separator after the token plus one, the start of the next token.
  checkRange(&f, (SMRange){f.l.tt2, f.l.tt2 + 7}, at(&f, 3, 6), at(&f, 3, 13), "does not jump");
  checkRange(&f, (SMRange){f.l.lp, f.l.zz + 2}, NULL, NULL, "ends in different buffers");
  checkRange(&f, (SMRange){f.l.tt2, f.l.plus + 1}, NULL, NULL, "the end is before the start");
  checkRange(&f, (SMRange){f.l.lp, f.l.tt2 + 3}, at(&f, 1, 20), at(&f, 3, 9), "different tokens");
  checkRange(&f, (SMRange){f.l.tt2 + 1, f.l.tt2 + 1}, at(&f, 3, 7), at(&f, 3, 7), "an empty range");
  checkRange(&f, (SMRange){at(&f, 1, 1), at(&f, 1, 8)}, at(&f, 1, 1), at(&f, 1, 8), "source");
  checkRange(&f, (SMRange){NULL, NULL}, NULL, NULL, "NULL");
  checkRange(&f, (SMRange){NULL, at(&f, 1, 8)}, NULL, NULL, "NULL start");
  checkRange(&f, (SMRange){at(&f, 1, 1), NULL}, NULL, NULL, "NULL end");
  // Locations that are in no buffer are returned as given.
  char local[8];
  checkRange(&f, (SMRange){local + 1, local + 5}, local + 1, local + 5, "in no buffer");

  ExpFixture_done(&f);
  printf("  ✓ Spelling of ranges\n");
}

/// Check the captured diagnostic \p index of \p f.
///
/// \param message The expected message, or NULL to match any
static void checkDiag(
    ExpFixture *f,
    unsigned index,
    DiagnosticKind kind,
    const char *message,
    SMLoc loc,
    SMRange range,
    const char *what) {
  CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, index);
  if (d == NULL || d->kind != kind || (message && strcmp(d->message, message) != 0) ||
      d->primaryLoc != loc || d->primaryRange.start != range.start ||
      d->primaryRange.end != range.end)
    TestSourceMgr_dumpDiagnostics(&f->tsm);
  TEST_ASSERT(d != NULL, what);
  TEST_ASSERT(d->kind == kind, what);
  TEST_ASSERT(message == NULL || strcmp(d->message, message) == 0, what);
  TEST_ASSERT(d->primaryLoc == loc, what);
  TEST_ASSERT(d->primaryRange.start == range.start && d->primaryRange.end == range.end, what);
}

/// Check that \p f captured exactly \p n diagnostics.
static void checkCount(ExpFixture *f, unsigned n, const char *what) {
  if (TestSourceMgr_getDiagnosticCount(&f->tsm) != n)
    TestSourceMgr_dumpDiagnostics(&f->tsm);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f->tsm) == n, what);
}

/// \return whether \p loc is in one of the expansion buffers of \p f.
static bool inExpansionBuffer(ExpFixture *f, SMLoc loc) {
  return SourceBuffer_isValidLocation(f->exp[0].sb, loc) ||
      SourceBuffer_isValidLocation(f->exp[1].sb, loc);
}

/// Check that no captured location or end of a range of \p f is in an expansion buffer.
static void checkNoExpansionLocs(ExpFixture *f) {
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(&f->tsm); ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, i);
    TEST_ASSERT(!inExpansionBuffer(f, d->primaryLoc), "a location in an expansion buffer");
    TEST_ASSERT(!inExpansionBuffer(f, d->primaryRange.start), "a range in an expansion buffer");
    TEST_ASSERT(!inExpansionBuffer(f, d->primaryRange.end), "a range in an expansion buffer");
  }
}

/// No range.
#define NO_RANGE ((SMRange){NULL, NULL})

/// An error in a body token is reported at the macro name of the outermost invocation, with a
/// note at the spelling.
static void testReportBodyToken(void) {
  printf("Testing an error in a body token...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  SourceMgr_reportErrorWithRange(&f.tsm.sm, (SMRange){f.l.nn2 + 1, f.l.nn2 + 3}, "bad");
  checkCount(&f, 2, "an error and one note");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "error");
  checkDiag(
      &f,
      1,
      DIAG_KIND_NOTE,
      "expanded from macro 'FOO'",
      at(&f, 2, 28),
      (SMRange){at(&f, 2, 28), at(&f, 2, 30)},
      "note for FOO");

  ExpFixture_done(&f);
  printf("  ✓ Error in a body token\n");
}

/// An error in an argument the user wrote is reported there, without notes.
static void testReportArgument(void) {
  printf("Testing an error in an argument...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  SourceMgr_reportErrorWithRange(&f.tsm.sm, (SMRange){f.l.tt2 + 1, f.l.tt2 + 3}, "bad");
  checkCount(&f, 1, "no notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 7), (SMRange){at(&f, 3, 7), at(&f, 3, 9)}, "error");

  ExpFixture_done(&f);
  printf("  ✓ Error in an argument\n");
}

/// An error in a token of a macro whose name was produced by another macro has a note for each
/// of the two macros.
static void testReportMacroName(void) {
  printf("Testing an error in a macro produced by a macro...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  SourceMgr_reportError(&f.tsm.sm, f.l.plus, "bad");
  checkCount(&f, 3, "an error and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "error");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 20), NO_RANGE, "note for FOO");
  checkDiag(
      &f, 2, DIAG_KIND_NOTE, "expanded from macro 'ADD'", at(&f, 1, 23), NO_RANGE, "note for ADD");

  ExpFixture_done(&f);
  printf("  ✓ Error in a macro produced by a macro\n");
}

/// An error in an argument of a macro whose name was produced by another macro is reported at the
/// argument, with a note for the macro that produced the name.
static void testReportArgumentAfterInvocation(void) {
  printf("Testing an error in an argument of a macro produced by a macro...\n");
  ExpFixture f;
  ExpFixture_initSource(&f, "#define G F\n#define F(a) a\nG(@)\n");
  // G(@): G expands to F in buffer 0, and F(@) to the argument @ in buffer 1.
  ExpansionWriter_lineBegin(&f.exp[0], "G", at(&f, 3, 1), at(&f, 3, 1));
  SMLoc fLoc = ExpansionWriter_lineAdd(&f.exp[0], "F", at(&f, 1, 11), false);
  ExpansionWriter_lineEnd(&f.exp[0]);
  ExpansionWriter_lineBegin(&f.exp[1], "F", fLoc, fLoc);
  SMLoc atLoc = ExpansionWriter_lineAdd(&f.exp[1], "@", at(&f, 3, 3), true);
  ExpansionWriter_lineEnd(&f.exp[1]);

  SourceMgr_reportErrorWithRange(&f.tsm.sm, (SMRange){atLoc, atLoc + 1}, "bad");
  checkCount(&f, 2, "an error and one note");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 3), (SMRange){at(&f, 3, 3), at(&f, 3, 4)}, "error");
  // The note follows a step to an invocation, so it has no range.
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'G'", at(&f, 1, 11), NO_RANGE, "note for G");

  ExpFixture_done(&f);
  printf("  ✓ Error in an argument of a macro produced by a macro\n");
}

/// Secondary locations and the diagnostic's own notes in expansions are resolved, and a note in
/// an expansion gets expansion notes of its own.
static void testReportSecondaryAndNotes(void) {
  printf("Testing secondary locations and notes in expansions...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "own note", .primaryLoc = f.l.tt2};
  DiagnosticInfo info = {.kind = DIAG_KIND_ERROR, .message = "bad", .primaryLoc = f.l.nn2};
  DiagnosticInfo_addSecondaryLoc(&info, f.l.plus, "sec");
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(&f.tsm.sm, &info);
  checkCount(&f, 4, "the error, its secondary location and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "error");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "sec", at(&f, 3, 2), NO_RANGE, "secondary location");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 27), NO_RANGE, "FOO");
  checkDiag(&f, 3, DIAG_KIND_NOTE, "own note", at(&f, 3, 6), NO_RANGE, "own note");
  checkNoExpansionLocs(&f);

  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportNote(&f.tsm.sm, f.l.nn2, "a note");
  checkCount(&f, 2, "a note has expansion notes");
  checkDiag(
      &f, 0, DIAG_KIND_NOTE, "a note", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "note");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 27), NO_RANGE, "FOO");

  // Only the secondary location is in an expansion.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  DiagnosticInfo info2 = {.kind = DIAG_KIND_ERROR, .message = "bad", .primaryLoc = at(&f, 1, 1)};
  DiagnosticInfo_addSecondaryLoc(&info2, f.l.plus, "sec");
  SourceMgr_reportDiagnostic(&f.tsm.sm, &info2);
  checkCount(&f, 2, "the error and its secondary location");
  checkDiag(&f, 0, DIAG_KIND_ERROR, "bad", at(&f, 1, 1), NO_RANGE, "error");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "sec", at(&f, 3, 2), NO_RANGE, "secondary location");

  ExpFixture_done(&f);
  printf("  ✓ Secondary locations and notes in expansions\n");
}

/// The source of the chain of macros built by buildChain().
static const char *const kChainSource =
    "#define M0 M1\n"
    "#define M1 M2\n"
    "#define M2 M3\n"
    "#define M3 M4\n"
    "#define M4 M5\n"
    "#define M5 M6\n"
    "#define M6 M7\n"
    "#define M7 @\n"
    "M0\n";

/// Build the eight expansions of the M0 on line 9 of kChainSource in buffer 0, one line each.
///
/// \return the location of the @ in the last line.
static SMLoc buildChain(ExpFixture *f) {
  SMLoc invocation = at(f, 9, 1);
  for (unsigned i = 0; i < 8; ++i) {
    char name[3] = {'M', (char)('0' + i), '\0'};
    char body[3] = {'M', (char)('1' + i), '\0'};
    ExpansionWriter_lineBegin(&f->exp[0], name, invocation, invocation);
    invocation = ExpansionWriter_lineAdd(&f->exp[0], i == 7 ? "@" : body, at(f, i + 1, 12), false);
    ExpansionWriter_lineEnd(&f->exp[0]);
  }
  return invocation;
}

/// Report an error at the end of the chain with macro backtrace limit \p limit and check that the
/// notes are for the macros \p expected (a string of digits, '-' for the skipping note).
///
/// \param skipped The number in the skipping note
static void checkLimit(unsigned limit, const char *expected, unsigned skipped) {
  ExpFixture f;
  ExpFixture_initSource(&f, kChainSource);
  SMLoc at7 = buildChain(&f);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.tsm.sm);
  opts.macroBacktraceLimit = limit;
  SourceMgr_setDiagnosticOptions(&f.tsm.sm, &opts);

  SourceMgr_reportError(&f.tsm.sm, at7, "bad");
  unsigned n = (unsigned)strlen(expected);
  checkCount(&f, n + 1, "the error and its notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 9, 1), (SMRange){at(&f, 9, 1), at(&f, 9, 3)}, "error");
  for (unsigned i = 0; i < n; ++i) {
    char message[64];
    if (expected[i] == '-') {
      snprintf(message, sizeof(message), "(skipping %u macro expansions)", skipped);
      checkDiag(&f, i + 1, DIAG_KIND_NOTE, message, NULL, NO_RANGE, "the skipping note");
    } else {
      unsigned m = (unsigned)(expected[i] - '0');
      snprintf(message, sizeof(message), "expanded from macro 'M%u'", m);
      checkDiag(&f, i + 1, DIAG_KIND_NOTE, message, at(&f, m + 1, 12), NO_RANGE, "a macro note");
    }
  }
  ExpFixture_done(&f);
}

/// The default macro backtrace limit, and how a limit keeps the first and last notes with a
/// skipping note between them.
static void testBacktraceLimit(void) {
  printf("Testing the macro backtrace limit...\n");
  SourceMgr sm;
  SourceMgr_init(&sm);
  TEST_ASSERT(SourceMgr_getDiagnosticOptions(&sm)->macroBacktraceLimit == 6, "default limit");
  SourceMgr_done(&sm);

  checkLimit(0, "01234567", 0);
  checkLimit(6, "012-567", 2);
  checkLimit(5, "01-567", 3);
  checkLimit(8, "01234567", 0);
  printf("  ✓ Macro backtrace limit\n");
}

/// Report two errors at a body token with a diagnostic limit of 1, the second as a warning
/// promoted to an error if \p warning is true.
static void checkLimitNote(bool warning) {
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.tsm.sm);
  opts.maxDiagnostics = 1;
  SourceMgr_setDiagnosticOptions(&f.tsm.sm, &opts);
  SourceMgr_setWarningState(&f.tsm.sm, WARN_NONE, WARN_STATE_ERROR);

  SourceMgr_reportError(&f.tsm.sm, f.l.nn2, "first");
  if (warning)
    SourceMgr_reportWarning(&f.tsm.sm, f.l.nn2, WARN_NONE, "second");
  else
    SourceMgr_reportError(&f.tsm.sm, f.l.nn2, "second");
  checkCount(&f, 3, "the first error, its note and the limit note");
  checkDiag(
      &f,
      0,
      DIAG_KIND_ERROR,
      "first",
      at(&f, 3, 2),
      (SMRange){at(&f, 3, 2), at(&f, 3, 5)},
      "first");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 27), NO_RANGE, "FOO");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "diagnostic limit reached", at(&f, 3, 2), NO_RANGE, "limit");
  checkNoExpansionLocs(&f);
  ExpFixture_done(&f);
}

/// The diagnostic limit note of a diagnostic in an expansion is at its file location.
static void testLimitNoteInExpansion(void) {
  printf("Testing the diagnostic limit note in an expansion...\n");
  checkLimitNote(false);
  checkLimitNote(true);
  printf("  ✓ Diagnostic limit note in an expansion\n");
}

/// The context of reportOnce().
typedef struct ReentryContext {
  /// The SourceMgr to report the inner error to.
  SourceMgr *sm;
  /// The location of the inner error.
  SMLoc loc;
  /// The message of the diagnostic whose delivery triggers the inner error.
  const char *trigger;
  /// Whether the inner error was reported.
  bool fired;
  /// The messages received, separated by " / ".
  char received[512];
} ReentryContext;

/// A diagnostic handler that appends each message to \p context's \c received and, on the first
/// diagnostic whose message is \c trigger, reports an error "inner" from inside the callback.
static void reportOnce(const DiagnosticInfo *info, void *context) {
  ReentryContext *c = context;
  size_t len = strlen(c->received);
  snprintf(c->received + len, sizeof(c->received) - len, "%s%s", len ? " / " : "", info->message);
  if (!c->fired && strcmp(info->message, c->trigger) == 0) {
    c->fired = true;
    SourceMgr_reportError(c->sm, c->loc, "inner");
  }
}

/// Report an error at the end of the chain of buildChain() with a diagnostic limit of 1 and a
/// handler that reports another error when it receives \p trigger, and check that the handler
/// received exactly \p expected (see ReentryContext::received).
static void checkReentry(const char *trigger, const char *expected) {
  ExpFixture f;
  ExpFixture_initSource(&f, kChainSource);
  SMLoc at7 = buildChain(&f);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.tsm.sm);
  opts.maxDiagnostics = 1;
  SourceMgr_setDiagnosticOptions(&f.tsm.sm, &opts);
  ReentryContext c = {.sm = &f.tsm.sm, .loc = at7, .trigger = trigger};
  SourceMgr_setDiagnosticHandler(&f.tsm.sm, reportOnce, &c);

  SourceMgr_reportError(&f.tsm.sm, at7, "outer");
  if (strcmp(c.received, expected) != 0)
    printf("  expected: '%s'\n  actual:   '%s'\n", expected, c.received);
  TEST_ASSERT(c.fired, "the inner error was reported");
  TEST_ASSERT(strcmp(c.received, expected) == 0, "nothing is delivered after the limit");
  ExpFixture_done(&f);
}

/// A diagnostic reported by the handler during the delivery of a diagnostic in an expansion, or of
/// one of its notes, can reach the diagnostic limit: the remaining notes are then dropped.
static void testLimitReachedDuringDelivery(void) {
  printf("Testing the diagnostic limit reached during the delivery of notes...\n");
  checkReentry("outer", "outer / diagnostic limit reached");
  checkReentry(
      "expanded from macro 'M0'", "outer / expanded from macro 'M0' / diagnostic limit reached");
  checkReentry(
      "(skipping 2 macro expansions)",
      "outer / expanded from macro 'M0' / expanded from macro 'M1' / expanded from macro 'M2' / "
      "(skipping 2 macro expansions) / diagnostic limit reached");
  printf("  ✓ Diagnostic limit reached during the delivery of notes\n");
}

/// A diagnostic handler that records the last diagnostic it receives in \p context.
static void recordInfo(const DiagnosticInfo *info, void *context) {
  *(const DiagnosticInfo **)context = info;
}

/// A diagnostic with no location in an expansion is delivered to the handler unchanged.
static void testUntouchedOutsideExpansion(void) {
  printf("Testing a diagnostic outside expansions...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);
  const DiagnosticInfo *received = NULL;
  SourceMgr_setDiagnosticHandler(&f.tsm.sm, recordInfo, &received);

  DiagnosticInfo info = {
      .kind = DIAG_KIND_ERROR,
      .message = "bad",
      .primaryLoc = at(&f, 3, 6),
      .primaryRange = {at(&f, 3, 6), at(&f, 3, 12)}};
  DiagnosticInfo_addSecondaryLoc(&info, at(&f, 1, 1), "sec");
  SourceMgr_reportDiagnostic(&f.tsm.sm, &info);
  TEST_ASSERT(received == &info, "delivered as the same object");

  ExpFixture_done(&f);
  printf("  ✓ Diagnostic outside expansions\n");
}

/// A primary range in an expansion (all of it, or only its end), with the primary location in the
/// source, is replaced by its spelling, without notes.
static void testRangeInExpansionOnly(void) {
  printf("Testing a range in an expansion at a location in the source...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  buildFoo(&f);

  SourceMgr_reportDiagnostic(
      &f.tsm.sm,
      &(DiagnosticInfo){
          .kind = DIAG_KIND_ERROR,
          .message = "bad",
          .primaryLoc = at(&f, 1, 1),
          .primaryRange = {f.l.tt2, f.l.tt2 + 6}});
  checkCount(&f, 1, "no notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 1, 1), (SMRange){at(&f, 3, 6), at(&f, 3, 12)}, "error");

  // Only the end of the range is in an expansion.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(&f.tsm.sm, (SMRange){at(&f, 1, 1), f.l.tt2 + 6}, "end");
  checkCount(&f, 1, "no notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "end", at(&f, 1, 1), (SMRange){at(&f, 1, 1), at(&f, 3, 12)}, "end");

  ExpFixture_done(&f);
  printf("  ✓ Range in an expansion at a location in the source\n");
}

/// Add the scratch buffer of ExpansionWriter_addScratch() to \p f, with the operator location
/// at(2, 20) for its first line.
///
/// \param f The fixture.
/// \return the start of the buffer.
static SMLoc addScratch(ExpFixture *f) {
  return ExpansionWriter_addScratch(&f->tsm.sm, &f->tsm.st, at(f, 2, 20));
}

/// The operator location of a line, and of locations that have none.
static void testOperatorLoc(void) {
  printf("Testing operator locations...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  SMLoc sc = addScratch(&f);
  const SourceMgr *sm = &f.tsm.sm;

  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, sc + 2) == at(&f, 2, 20), "the first line");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, sc + 5) == NULL, "the second line has none");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, at(&f, 1, 1)) == NULL, "the source has none");
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, NULL) == NULL, "NULL");
  char c = 0;
  TEST_ASSERT(SourceMgr_getOperatorLoc(sm, &c) == NULL, "in no buffer");

  ExpFixture_done(&f);
  printf("  ✓ Operator locations\n");
}

/// Set the macro backtrace limit of \p f.
///
/// \param f The fixture.
/// \param limit The new limit (0 = unlimited).
static void setBacktraceLimit(ExpFixture *f, unsigned limit) {
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f->tsm.sm);
  opts.macroBacktraceLimit = limit;
  SourceMgr_setDiagnosticOptions(&f->tsm.sm, &opts);
}

/// A token made by an operator has a note at the operator and one "expanded from here" at its
/// text; a token in a scratch line without an operator location has one note.
static void testReportMadeToken(void) {
  printf("Testing an error in a token made by an operator...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  SMLoc sc = addScratch(&f);
  SourceMgr *sm = &f.tsm.sm;

  ExpansionWriter_lineBegin(&f.exp[0], "FOO", at(&f, 3, 2), at(&f, 3, 2));
  SMLoc m = ExpansionWriter_lineAdd(&f.exp[0], "12zz", sc, false);
  SMLoc n = ExpansionWriter_lineAdd(&f.exp[0], "ab", sc + 5, false);
  ExpansionWriter_lineEnd(&f.exp[0]);

  SourceMgr_reportErrorWithRange(sm, (SMRange){m, m + 3}, "bad");
  checkCount(&f, 3, "an error and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "error");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 20), NO_RANGE, "operator");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, (SMRange){sc, sc + 3}, "text");

  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportError(sm, n, "bad");
  checkCount(&f, 2, "a line without an operator location: one note");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "n");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", sc + 5, NO_RANGE, "note of n");

  // Each of the two notes counts against the limit.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  setBacktraceLimit(&f, 1);
  SourceMgr_reportErrorWithRange(sm, (SMRange){m, m + 3}, "bad");
  checkCount(&f, 3, "an error, the skipping note and one note");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "limit");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "(skipping 1 macro expansions)", NULL, NO_RANGE, "skipping");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, (SMRange){sc, sc + 3}, "kept note");
  setBacktraceLimit(&f, 6);

  // The made token passed on as an argument twice.
  ExpansionWriter_lineBegin(&f.exp[1], "ADD", at(&f, 3, 2), at(&f, 3, 2));
  SMLoc a = ExpansionWriter_lineAdd(&f.exp[1], "12zz", m, true);
  ExpansionWriter_lineEnd(&f.exp[1]);
  ExpansionWriter_lineBegin(&f.exp[0], "ADD", at(&f, 3, 2), at(&f, 3, 2));
  SMLoc a2 = ExpansionWriter_lineAdd(&f.exp[0], "12zz", a, true);
  ExpansionWriter_lineEnd(&f.exp[0]);
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportError(sm, a2, "bad");
  checkCount(&f, 3, "through arguments: an error and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "a2");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 20), NO_RANGE, "a2 operator");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, NO_RANGE, "a2 text");
  // With a range: the steps through arguments are not steps to an invocation, so the note of the
  // text keeps the range.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(sm, (SMRange){a2, a2 + 3}, "bad");
  checkCount(&f, 3, "through arguments with a range: an error and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "a2 r");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 20), NO_RANGE, "a2 r operator");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, (SMRange){sc, sc + 3}, "a2 r text");

  // The made token is the name of a macro, BAD, whose body has the error.
  ExpansionWriter_lineBegin(&f.exp[1], "BAD", m, m);
  SMLoc z = ExpansionWriter_lineAdd(&f.exp[1], "12zz", at(&f, 1, 20), false);
  ExpansionWriter_lineEnd(&f.exp[1]);
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(sm, (SMRange){z, z + 2}, "bad");
  checkCount(&f, 4, "a made macro name: an error and three notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), (SMRange){at(&f, 3, 2), at(&f, 3, 5)}, "z");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 20), NO_RANGE, "z operator");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, NO_RANGE, "z text");
  checkDiag(
      &f,
      3,
      DIAG_KIND_NOTE,
      "expanded from macro 'BAD'",
      at(&f, 1, 20),
      (SMRange){at(&f, 1, 20), at(&f, 1, 22)},
      "note of BAD");
  checkNoExpansionLocs(&f);

  ExpFixture_done(&f);
  printf("  ✓ Error in a token made by an operator\n");
}

/// The end of the outermost invocation that a location came out of.
static void testExpansionEndLoc(void) {
  printf("Testing the end of the outermost invocation...\n");
  ExpFixture f;
  ExpFixture_init(&f);
  const SourceMgr *sm = &f.tsm.sm;

  // ;FOO("\xTT") on line 3: FOO ends at the ')' in column 12.
  ExpansionWriter_lineBegin(&f.exp[0], "FOO", at(&f, 3, 2), at(&f, 3, 12));
  SMLoc add = ExpansionWriter_lineAdd(&f.exp[0], "ADD(", at(&f, 2, 20), false);
  SMLoc tt = ExpansionWriter_lineAdd(&f.exp[0], "\"\\xTT\"", at(&f, 3, 6), true);
  SMLoc rp = ExpansionWriter_lineAdd(&f.exp[0], ")", at(&f, 2, 33), false);
  ExpansionWriter_lineEnd(&f.exp[0]);
  // ADD, invoked in the line of FOO, ends at the ')' of that line.
  ExpansionWriter_lineBegin(&f.exp[1], "ADD", add, rp);
  SMLoc lp = ExpansionWriter_lineAdd(&f.exp[1], "(", at(&f, 1, 20), false);
  SMLoc plus = ExpansionWriter_lineAdd(&f.exp[1], "+", at(&f, 1, 23), false);
  ExpansionWriter_lineEnd(&f.exp[1]);
  // A third level, invoked at the '(' of the line of ADD and ending at its '+'.
  ExpansionWriter_lineBegin(&f.exp[0], "IN", lp, plus);
  SMLoc in = ExpansionWriter_lineAdd(&f.exp[0], "zz", f.other, false);
  ExpansionWriter_lineEnd(&f.exp[0]);
  // An expansion whose end is an argument token: the end of the line that contains it is
  // followed, not the origin of the token.
  ExpansionWriter_lineBegin(&f.exp[1], "ARG", at(&f, 1, 1), tt);
  SMLoc arg = ExpansionWriter_lineAdd(&f.exp[1], "zz", f.other, false);
  ExpansionWriter_lineEnd(&f.exp[1]);

  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, at(&f, 2, 5)) == at(&f, 2, 5), "a file location");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, add + 1) == at(&f, 3, 12), "one expansion");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, tt + 2) == at(&f, 3, 12), "an argument of FOO");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, plus) == at(&f, 3, 12), "two expansions");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, in + 1) == at(&f, 3, 12), "three expansions");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, arg) == at(&f, 3, 12), "an end in an argument");
  char c = 0;
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, &c) == &c, "in no buffer");
  TEST_ASSERT(SourceMgr_getExpansionEndLoc(sm, NULL) == NULL, "NULL");
  // The other resolutions do not use the ends.
  TEST_ASSERT(SourceMgr_getExpansionLoc(sm, in) == at(&f, 3, 2), "the expansion location");

  ExpFixture_done(&f);
  printf("  ✓ End of the outermost invocation\n");
}

/// The source of t.c for testReportPredefinedToken(): a predefined macro written in the source and
/// in the body of FOO, and a stringified argument.
static const char *const kPredefinedSource =
    "#define S(x) #x\n"
    "#define FOO(a) __FILE__ a\n"
    ";__FILE__ FOO(1)\n"
    "S(a)\n";

/// The text of the buffer added by addPredefinedScratch().
static const char kPredefinedScratch[] = "\"a\"\n\"t.c\"\nab\n";

/// Add a buffer named "<scratch space>" with the text kPredefinedScratch to \p f: a token made by
/// the # at(1, 14), a token made by a predefined macro (its line is its own operator location), and
/// a line without an operator location. The text is static: it is not freed with the buffer.
///
/// \param f The fixture, whose t.c is kPredefinedSource.
/// \return the start of the buffer.
static SMLoc addPredefinedScratch(ExpFixture *f) {
  BufferZ bz;
  BufferZ_init(
      &bz, kPredefinedScratch, kPredefinedScratch + sizeof(kPredefinedScratch) - 1, NULL, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bz, StringTable_getString(&f->tsm.st, StringRef_fromCString("<scratch space>")), NULL);
  SourceBuffer_addOperatorLoc(sb, at(f, 1, 14));
  SourceBuffer_addOperatorLoc(sb, kPredefinedScratch + 4);
  SourceBuffer_addOperatorLoc(sb, NULL);
  SourceMgr_addBuffer(&f->tsm.sm, sb);
  return kPredefinedScratch;
}

/// A token spelled on a scratch line that is its own operator location (made by a predefined
/// macro) has the single note "expanded from here", and no note for the macro whose expansion it
/// is; inside another macro, the note of that macro comes first.
static void testReportPredefinedToken(void) {
  printf("Testing an error in a token of a predefined macro...\n");
  ExpFixture f;
  ExpFixture_initSource(&f, kPredefinedSource);
  SMLoc sc = addPredefinedScratch(&f);
  SMLoc file = sc + 4; // "t.c" with its quotes.
  SourceMgr *sm = &f.tsm.sm;
  SMRange name1 = {at(&f, 3, 2), at(&f, 3, 10)}; // The __FILE__ on line 3.
  SMRange foo = {at(&f, 3, 11), at(&f, 3, 14)};

  // The __FILE__ on line 3, and S(a) on line 4.
  ExpansionWriter_lineBegin(&f.exp[0], "__FILE__", at(&f, 3, 2), at(&f, 3, 2));
  SMLoc t = ExpansionWriter_lineAdd(&f.exp[0], "\"t.c\"", file, false);
  ExpansionWriter_lineEnd(&f.exp[0]);
  ExpansionWriter_lineBegin(&f.exp[0], "S", at(&f, 4, 1), at(&f, 4, 4));
  SMLoc made = ExpansionWriter_lineAdd(&f.exp[0], "\"a\"", sc, false);
  ExpansionWriter_lineEnd(&f.exp[0]);

  SourceMgr_reportErrorWithRange(sm, (SMRange){t, t + 5}, "bad");
  checkCount(&f, 2, "an error and one note");
  checkDiag(&f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), name1, "the error");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from here", file, (SMRange){file, file + 5}, "here");

  // Inside the token: still one note, at the location inside the text.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(sm, (SMRange){t + 2, t + 3}, "bad");
  checkCount(&f, 2, "inside the token: an error and one note");
  checkDiag(&f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 2), name1, "inside");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from here", file + 2, (SMRange){file + 2, file + 3}, "in");

  // A token of a line made by an operator, in the same scratch buffer, keeps its two notes.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(sm, (SMRange){made, made + 3}, "bad");
  checkCount(&f, 3, "made by an operator: an error and two notes");
  checkDiag(
      &f, 0, DIAG_KIND_ERROR, "bad", at(&f, 4, 1), (SMRange){at(&f, 4, 1), at(&f, 4, 2)}, "op");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from macro 'S'", at(&f, 1, 14), NO_RANGE, "op");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", sc, (SMRange){sc, sc + 3}, "op text");

  // With the limit 1 the single note is kept, without a skipping note.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  setBacktraceLimit(&f, 1);
  SourceMgr_reportErrorWithRange(sm, (SMRange){t, t + 5}, "bad");
  checkCount(&f, 2, "limit 1: an error and one note");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from here", file, (SMRange){file, file + 5}, "l1");
  setBacktraceLimit(&f, 6);

  // The __FILE__ in the body of FOO: FOO(1) in buffer 1, the predefined macro invoked in its line.
  ExpansionWriter_lineBegin(&f.exp[1], "FOO", at(&f, 3, 11), at(&f, 3, 16));
  SMLoc name = ExpansionWriter_lineAdd(&f.exp[1], "__FILE__", at(&f, 2, 16), false);
  ExpansionWriter_lineAdd(&f.exp[1], "1", at(&f, 3, 15), true);
  ExpansionWriter_lineEnd(&f.exp[1]);
  ExpansionWriter_lineBegin(&f.exp[0], "__FILE__", name, name);
  SMLoc u = ExpansionWriter_lineAdd(&f.exp[0], "\"t.c\"", file, false);
  ExpansionWriter_lineEnd(&f.exp[0]);

  TestSourceMgr_clearDiagnostics(&f.tsm);
  SourceMgr_reportErrorWithRange(sm, (SMRange){u + 1, u + 4}, "bad");
  checkCount(&f, 3, "in a macro: an error and two notes");
  checkDiag(&f, 0, DIAG_KIND_ERROR, "bad", at(&f, 3, 11), foo, "in a macro");
  checkDiag(
      &f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 16), NO_RANGE, "FOO first");
  checkDiag(
      &f, 2, DIAG_KIND_NOTE, "expanded from here", file + 1, (SMRange){file + 1, file + 4}, "then");

  // The limit 1 keeps the last note, the limit 2 both.
  TestSourceMgr_clearDiagnostics(&f.tsm);
  setBacktraceLimit(&f, 1);
  SourceMgr_reportErrorWithRange(sm, (SMRange){u, u + 5}, "bad");
  checkCount(&f, 3, "limit 1: an error, the skipping note and one note");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "(skipping 1 macro expansions)", NULL, NO_RANGE, "skipping");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", file, (SMRange){file, file + 5}, "kept");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  setBacktraceLimit(&f, 2);
  SourceMgr_reportErrorWithRange(sm, (SMRange){u, u + 5}, "bad");
  checkCount(&f, 3, "limit 2: an error and two notes");
  checkDiag(&f, 1, DIAG_KIND_NOTE, "expanded from macro 'FOO'", at(&f, 2, 16), NO_RANGE, "l2");
  checkDiag(&f, 2, DIAG_KIND_NOTE, "expanded from here", file, (SMRange){file, file + 5}, "l2");
  checkNoExpansionLocs(&f);

  ExpFixture_done(&f);
  printf("  ✓ Error in a token of a predefined macro\n");
}

int test_expansion_loc_main(void) {
  printf("Running expansion location tests...\n");

  testResolve();
  testSpellingRange();
  testReportBodyToken();
  testReportArgument();
  testReportMacroName();
  testReportArgumentAfterInvocation();
  testReportSecondaryAndNotes();
  testBacktraceLimit();
  testLimitNoteInExpansion();
  testLimitReachedDuringDelivery();
  testUntouchedOutsideExpansion();
  testRangeInExpansionOnly();
  testOperatorLoc();
  testReportMadeToken();
  testExpansionEndLoc();
  testReportPredefinedToken();

  TEST_PASS();
  return 0;
}
