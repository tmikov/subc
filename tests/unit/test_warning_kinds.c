/// \file test_warning_kinds.c
/// Unit tests for the kinds of warning (WarningKind): what each becomes by default, under
/// -pedantic, -pedantic-errors and -w, inside `__extension__`, with a WarningState set by the
/// user, and in a system header; and the kinds of the warnings that exist.

#include "SourceMgr.h"

#include "PPFixture.h"
#include "TestSourceMgr.h"
#include "test_common.h"

#include <stdio.h>
#include <string.h>

/// What a warning becomes.
typedef enum Outcome {
  OC_DROP, ///< Not reported
  OC_WARN, ///< Reported as a warning
  OC_ERR, ///< Reported as an error
} Outcome;

/// The settings of a SourceMgr that decide what a warning becomes.
typedef struct Mode {
  const char *name; ///< The name, for the messages
  bool pedantic; ///< -pedantic
  bool pedanticErrors; ///< -pedantic-errors
  bool noWarnings; ///< -w
  unsigned extensionDepth; ///< The depth of `__extension__`
} Mode;

/// The modes of the rows, in the order of the columns of Row::outcomes.
static const Mode kModes[] = {
    {"default", false, false, false, 0},
    {"-pedantic", true, false, false, 0},
    {"-pedantic-errors", false, true, false, 0},
    {"-pedantic -pedantic-errors", true, true, false, 0},
    {"-w", false, false, true, 0},
    {"-w -pedantic-errors", false, true, true, 0},
    {"__extension__", false, false, false, 1},
    {"-pedantic __extension__", true, false, false, 1},
    {"-pedantic-errors __extension__ x2", false, true, false, 2},
};

/// The number of kModes.
#define TEST_MODE_COUNT (sizeof(kModes) / sizeof(kModes[0]))

/// A kind of warning in a state, and what it becomes in each mode.
typedef struct Row {
  const char *name; ///< The name, for the messages
  WarningKind kind; ///< The kind
  WarningState state; ///< The state
  Outcome outcomes[TEST_MODE_COUNT]; ///< What it becomes, indexed like kModes
} Row;

/// Clang's rules (DiagnosticIDs::getDiagnosticSeverity()), as measured with Clang 18.
static const Row kRows[] = {
    // default, -pedantic, -pedantic-errors, both, -w, -w -pedantic-errors, __extension__,
    // -pedantic __extension__, -pedantic-errors __extension__ x2
    {"Warning",
     WARN_KIND_WARNING,
     WARN_STATE_DEFAULT,
     {OC_WARN, OC_WARN, OC_WARN, OC_WARN, OC_DROP, OC_DROP, OC_WARN, OC_WARN, OC_WARN}},
    {"Warning DefaultIgnore",
     WARN_KIND_WARNING_OFF,
     WARN_STATE_DEFAULT,
     {OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
    {"ExtWarn",
     WARN_KIND_EXT_WARN,
     WARN_STATE_DEFAULT,
     {OC_WARN, OC_WARN, OC_ERR, OC_ERR, OC_DROP, OC_DROP, OC_WARN, OC_WARN, OC_ERR}},
    {"Extension",
     WARN_KIND_EXTENSION,
     WARN_STATE_DEFAULT,
     {OC_DROP, OC_WARN, OC_ERR, OC_ERR, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
    {"DefaultError",
     WARN_KIND_DEFAULT_ERROR,
     WARN_STATE_DEFAULT,
     {OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR}},
    // A state set by the user is left alone by -pedantic and -pedantic-errors.
    {"Warning DefaultIgnore, enabled",
     WARN_KIND_WARNING_OFF,
     WARN_STATE_ENABLED,
     {OC_WARN, OC_WARN, OC_WARN, OC_WARN, OC_DROP, OC_DROP, OC_WARN, OC_WARN, OC_WARN}},
    {"ExtWarn, enabled",
     WARN_KIND_EXT_WARN,
     WARN_STATE_ENABLED,
     {OC_WARN, OC_WARN, OC_WARN, OC_WARN, OC_DROP, OC_DROP, OC_WARN, OC_WARN, OC_WARN}},
    {"Extension, enabled",
     WARN_KIND_EXTENSION,
     WARN_STATE_ENABLED,
     {OC_WARN, OC_WARN, OC_WARN, OC_WARN, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
    {"DefaultError, enabled (lowered)",
     WARN_KIND_DEFAULT_ERROR,
     WARN_STATE_ENABLED,
     {OC_WARN, OC_WARN, OC_WARN, OC_WARN, OC_DROP, OC_DROP, OC_WARN, OC_WARN, OC_WARN}},
    // An error made by the user is dropped by -w, unless it is an error by default.
    {"Warning, error",
     WARN_KIND_WARNING,
     WARN_STATE_ERROR,
     {OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_DROP, OC_DROP, OC_ERR, OC_ERR, OC_ERR}},
    {"Extension, error",
     WARN_KIND_EXTENSION,
     WARN_STATE_ERROR,
     {OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
    {"DefaultError, error",
     WARN_KIND_DEFAULT_ERROR,
     WARN_STATE_ERROR,
     {OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR, OC_ERR}},
    {"DefaultError, disabled",
     WARN_KIND_DEFAULT_ERROR,
     WARN_STATE_DISABLED,
     {OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
    {"ExtWarn, disabled",
     WARN_KIND_EXT_WARN,
     WARN_STATE_DISABLED,
     {OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP, OC_DROP}},
};

/// \return the name of \p outcome.
static const char *outcomeName(Outcome outcome) {
  return outcome == OC_DROP ? "dropped" : outcome == OC_WARN ? "warning" : "error";
}

/// Apply \p mode to \p sm.
///
/// \param sm The SourceMgr, outside `__extension__`.
/// \param mode The mode.
static void applyMode(SourceMgr *sm, const Mode *mode) {
  SourceMgr_setPedantic(sm, mode->pedantic, mode->pedanticErrors);
  SourceMgr_setIgnoreAllWarnings(sm, mode->noWarnings);
  for (unsigned i = 0; i < mode->extensionDepth; ++i)
    SourceMgr_pushExtensionsSilenced(sm);
}

/// Undo the `__extension__` of \p mode.
///
/// \param sm The SourceMgr.
/// \param mode The mode applied with applyMode().
static void leaveMode(SourceMgr *sm, const Mode *mode) {
  for (unsigned i = 0; i < mode->extensionDepth; ++i)
    SourceMgr_popExtensionsSilenced(sm);
}

/// Each kind in each state and each mode, through SourceMgr_resolveWarning().
static void test_resolve_rows(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  unsigned failures = 0;
  for (size_t r = 0; r < sizeof(kRows) / sizeof(kRows[0]); ++r) {
    const Row *row = &kRows[r];
    for (size_t m = 0; m < TEST_MODE_COUNT; ++m) {
      applyMode(&sm, &kModes[m]);
      DiagnosticKind kind = DIAG_KIND_NOTE;
      Outcome got = OC_DROP;
      if (SourceMgr_resolveWarning(&sm, row->kind, row->state, &kind))
        got = kind == DIAG_KIND_ERROR ? OC_ERR : OC_WARN;
      leaveMode(&sm, &kModes[m]);
      if (got != row->outcomes[m]) {
        printf(
            "  %s under %s: expected %s, got %s\n",
            row->name,
            kModes[m].name,
            outcomeName(row->outcomes[m]),
            outcomeName(got));
        ++failures;
      }
    }
  }
  SourceMgr_done(&sm);
  TEST_ASSERT(failures == 0, "each kind becomes what Clang makes of it");
}

/// What a warning of \p id at the start of the test buffer of \p tsm becomes, after the
/// diagnostics captured so far are cleared.
///
/// \param tsm The TestSourceMgr, with a test buffer.
/// \param id The warning.
/// \return the outcome.
static Outcome reportAt(TestSourceMgr *tsm, WarningID id) {
  TestSourceMgr_clearDiagnostics(tsm);
  SourceMgr_reportWarning(&tsm->sm, BufferZ_getStart(&tsm->testBuffer->buffer), id, "w");
  CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(tsm, 0);
  if (!d)
    return OC_DROP;
  return d->kind == DIAG_KIND_ERROR ? OC_ERR : OC_WARN;
}

/// A real warning of each kind that exists, reported through the SourceMgr, in each mode, in the
/// test buffer and then in a system header, where every one is dropped.
static void test_report_real_warnings(void) {
  static const struct {
    WarningID id; ///< The warning
    WarningKind kind; ///< Its kind
  } kReal[] = {
      {WARN_PP_OVERFLOW, WARN_KIND_WARNING},
      {WARN_EXTRA_TOKENS, WARN_KIND_EXT_WARN},
      {WARN_VA_ARGS_OUTSIDE_VARIADIC, WARN_KIND_EXTENSION},
  };
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "x\n", NULL);
  unsigned failures = 0;
  for (size_t i = 0; i < sizeof(kReal) / sizeof(kReal[0]); ++i) {
    const Row *row = NULL;
    for (size_t r = 0; r < sizeof(kRows) / sizeof(kRows[0]); ++r) {
      if (kRows[r].kind == kReal[i].kind && kRows[r].state == WARN_STATE_DEFAULT)
        row = &kRows[r];
    }
    TEST_ASSERT(row != NULL, "the kind has a row");
    TEST_ASSERT(SourceMgr_getWarningKind(kReal[i].id) == kReal[i].kind, "the warning's kind");
    for (size_t m = 0; m < TEST_MODE_COUNT; ++m) {
      applyMode(&tsm.sm, &kModes[m]);
      SourceBuffer_setSystemHeader(tsm.testBuffer, false);
      Outcome got = reportAt(&tsm, kReal[i].id);
      SourceBuffer_setSystemHeader(tsm.testBuffer, true);
      Outcome inSystem = reportAt(&tsm, kReal[i].id);
      leaveMode(&tsm.sm, &kModes[m]);
      if (got != row->outcomes[m] || inSystem != OC_DROP) {
        printf(
            "  %s under %s: expected %s and dropped in a system header, got %s and %s\n",
            row->name,
            kModes[m].name,
            outcomeName(row->outcomes[m]),
            outcomeName(got),
            outcomeName(inSystem));
        ++failures;
      }
    }
  }
  TestSourceMgr_done(&tsm);
  TEST_ASSERT(failures == 0, "each real warning is reported as its kind says");
}

/// SourceMgr_shouldReportWarning() follows the kind and the mode.
static void test_should_report(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  TEST_ASSERT(SourceMgr_shouldReportWarning(&sm, WARN_EXTRA_TOKENS), "an ExtWarn is on");
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_VA_ARGS_OUTSIDE_VARIADIC), "an Extension is off");
  SourceMgr_setPedantic(&sm, true, false);
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_VA_ARGS_OUTSIDE_VARIADIC),
      "-pedantic turns an Extension on");
  SourceMgr_pushExtensionsSilenced(&sm);
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_VA_ARGS_OUTSIDE_VARIADIC),
      "__extension__ turns it off");
  SourceMgr_popExtensionsSilenced(&sm);
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_VA_ARGS_OUTSIDE_VARIADIC), "and back on at its end");
  SourceMgr_setIgnoreAllWarnings(&sm, true);
  TEST_ASSERT(!SourceMgr_shouldReportWarning(&sm, WARN_EXTRA_TOKENS), "-w turns everything off");
  SourceMgr_done(&sm);
}

/// SourceMgr_hasUncompilableError(): only what is an error by itself keeps the program from being
/// compiled, not what a setting makes one of.
static void test_uncompilable(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "x\n", NULL);
  SourceMgr *sm = &tsm.sm;
  SourceMgr_setPedantic(sm, false, true);
  TEST_ASSERT(reportAt(&tsm, WARN_VA_ARGS_OUTSIDE_VARIADIC) == OC_ERR, "an extension");
  TEST_ASSERT(reportAt(&tsm, WARN_EXTRA_TOKENS) == OC_ERR, "an extension warning");
  TEST_ASSERT(reportAt(&tsm, WARN_PP_OVERFLOW) == OC_WARN, "a warning");
  SourceMgr_setWarningState(sm, WARN_PP_OVERFLOW, WARN_STATE_ERROR);
  TEST_ASSERT(reportAt(&tsm, WARN_PP_OVERFLOW) == OC_ERR, "a warning made an error");
  TEST_ASSERT(SourceMgr_hasErrors(sm), "all of them are errors");
  TEST_ASSERT(!SourceMgr_hasUncompilableError(sm), "but none that keeps the program from it");
  TEST_ASSERT(reportAt(&tsm, WARN_INT_CONVERSION) == OC_ERR, "an error by default");
  TEST_ASSERT(SourceMgr_hasUncompilableError(sm), "it keeps the program from being compiled");
  TestSourceMgr_done(&tsm);
  for (int fatal = 0; fatal < 2; ++fatal) {
    TestSourceMgr_init(&tsm);
    TestSourceMgr_setSource(&tsm, "x\n", NULL);
    SMLoc loc = BufferZ_getStart(&tsm.testBuffer->buffer);
    SourceMgr_reportNote(&tsm.sm, loc, "n");
    TEST_ASSERT(!SourceMgr_hasUncompilableError(&tsm.sm), "a note");
    if (fatal)
      SourceMgr_reportFatal(&tsm.sm, loc, "f");
    else
      SourceMgr_reportError(&tsm.sm, loc, "e");
    TEST_ASSERT(SourceMgr_hasUncompilableError(&tsm.sm), "an error or a fatal one");
    TestSourceMgr_done(&tsm);
  }
}

/// SourceMgr_dropsWarningsAt(): by -w, or in a system header, but with -Wsystem-headers.
static void test_drops_warnings(void) {
  TestSourceMgr tsm;
  TestSourceMgr_init(&tsm);
  TestSourceMgr_setSource(&tsm, "x\n", NULL);
  SMLoc loc = BufferZ_getStart(&tsm.testBuffer->buffer);
  for (int bits = 0; bits < 8; ++bits) {
    bool noWarnings = bits & 1, inSystem = bits & 2, systemWarnings = bits & 4;
    SourceMgr_setIgnoreAllWarnings(&tsm.sm, noWarnings);
    SourceBuffer_setSystemHeader(tsm.testBuffer, inSystem);
    SourceMgr_setSystemHeaderWarnings(&tsm.sm, systemWarnings);
    bool drops = SourceMgr_dropsWarningsAt(&tsm.sm, loc);
    TEST_ASSERT(drops == (noWarnings || (inSystem && !systemWarnings)), "each combination");
    TEST_ASSERT(drops == (reportAt(&tsm, WARN_PP_OVERFLOW) == OC_DROP), "as a warning there is");
  }
  TestSourceMgr_done(&tsm);
}

/// The kinds of the warnings that exist, as Clang 18 has them; the preprocessor's extensions in
/// particular.
static void test_existing_kinds(void) {
  static const struct {
    WarningID id; ///< The warning
    WarningKind kind; ///< Clang's kind
  } kKinds[] = {
      {WARN_NONE, WARN_KIND_WARNING},
      {WARN_EXTRA_TOKENS, WARN_KIND_EXT_WARN},
      {WARN_OBJMACRO_NO_SPACE, WARN_KIND_EXT_WARN},
      {WARN_MACRO_REDEFINED, WARN_KIND_EXT_WARN},
      {WARN_BUILTIN_MACRO_REDEFINED, WARN_KIND_EXT_WARN},
      {WARN_PP_OVERFLOW, WARN_KIND_WARNING},
      {WARN_PP_SIGN_CONVERSION, WARN_KIND_WARNING},
      {WARN_IMPLICITLY_UNSIGNED_LITERAL, WARN_KIND_EXT_WARN},
      {WARN_MULTICHAR, WARN_KIND_WARNING},
      {WARN_EXPANSION_TO_DEFINED, WARN_KIND_WARNING},
      {WARN_FUNCTION_EXPANSION_TO_DEFINED, WARN_KIND_EXTENSION},
      {WARN_PP_WARNING_DIRECTIVE, WARN_KIND_WARNING},
      {WARN_INCLUDE_NEXT_OUTSIDE_HEADER, WARN_KIND_WARNING},
      {WARN_PRAGMA_ONCE_OUTSIDE_HEADER, WARN_KIND_WARNING},
      {WARN_LITERAL_RANGE, WARN_KIND_WARNING},
      {WARN_VA_ARGS_OUTSIDE_VARIADIC, WARN_KIND_EXTENSION},
      {WARN_ZERO_VARIADIC_ARGS, WARN_KIND_EXTENSION},
  };
  for (size_t i = 0; i < sizeof(kKinds) / sizeof(kKinds[0]); ++i) {
    if (SourceMgr_getWarningKind(kKinds[i].id) != kKinds[i].kind) {
      printf(
          "  warning %d has kind %d, not %d\n",
          (int)kKinds[i].id,
          (int)SourceMgr_getWarningKind(kKinds[i].id),
          (int)kKinds[i].kind);
      TEST_FAIL("a warning has Clang's kind");
    }
  }
}

/// The depth of `__extension__` nests, and popping at depth 0 asserts.
static void test_extension_nesting(void) {
  SourceMgr sm;
  SourceMgr_init(&sm);
  SourceMgr_setPedantic(&sm, true, false);
  SourceMgr_pushExtensionsSilenced(&sm);
  SourceMgr_pushExtensionsSilenced(&sm);
  SourceMgr_popExtensionsSilenced(&sm);
  TEST_ASSERT(
      !SourceMgr_shouldReportWarning(&sm, WARN_ZERO_VARIADIC_ARGS),
      "still inside the outer __extension__");
  SourceMgr_popExtensionsSilenced(&sm);
  TEST_ASSERT(
      SourceMgr_shouldReportWarning(&sm, WARN_ZERO_VARIADIC_ARGS), "outside every __extension__");
#ifndef NDEBUG
  TEST_ASSERT_ABORTS(SourceMgr_popExtensionsSilenced(&sm), "a pop without a push asserts");
#endif
  SourceMgr_done(&sm);
}

/// A source for the preprocessor and its diagnostics in some modes.
typedef struct PPKindRow {
  const char *src; ///< The NUL-terminated source
  const char *byDefault; ///< The diagnostics by default (see PPFixture_describeDiags())
  const char *pedantic; ///< Under -pedantic
  const char *pedanticErrors; ///< Under -pedantic-errors
} PPKindRow;

/// The expansion notes of `defined` written by O, invoked by G.
#define TEST_OG_NOTES "note 2:13 expanded from macro 'G' / note 1:11 expanded from macro 'O'"

/// The preprocessor's own warnings of each kind.
static const PPKindRow kPPKindRows[] = {
    // Extension: `__VA_ARGS__` outside a variadic macro.
    {"#define V __VA_ARGS__\n",
     "",
     "warning 1:11 __VA_ARGS__ can only appear in the expansion of a variadic macro",
     "error 1:11 __VA_ARGS__ can only appear in the expansion of a variadic macro"},
    // Extension: no argument for the '...'.
    {"#define W(a, ...) a\nW(1)\n",
     "",
     "warning 2:4 ISO C requires at least one argument for the \"...\" in a variadic macro",
     "error 2:4 ISO C requires at least one argument for the \"...\" in a variadic macro"},
    // Extension: `defined` written by a function-like macro.
    {"#define F() defined(X)\n#if F()\n#endif\n",
     "",
     "warning 2:5 macro expansion producing 'defined' has undefined behavior / note 1:13 expanded "
     "from macro 'F'",
     "error 2:5 macro expansion producing 'defined' has undefined behavior / note 1:13 expanded "
     "from macro 'F'"},
    // Warning: `defined` in an argument, or written by an object-like macro.
    {"#define FA(x) x\n#if FA(defined(X))\n#endif\n",
     "warning 2:8 macro expansion producing 'defined' has undefined behavior",
     "warning 2:8 macro expansion producing 'defined' has undefined behavior",
     "warning 2:8 macro expansion producing 'defined' has undefined behavior"},
    {"#define O defined(X)\n#define G() O\n#if G()\n#endif\n",
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / " TEST_OG_NOTES,
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / " TEST_OG_NOTES,
     "warning 3:5 macro expansion producing 'defined' has undefined behavior / " TEST_OG_NOTES},
    // ExtWarn: a macro redefined.
    {"#define A 1\n#define A 2\n",
     "warning 2:9 'A' macro redefined / note 1:9 previous definition is here",
     "warning 2:9 'A' macro redefined / note 1:9 previous definition is here",
     "error 2:9 'A' macro redefined / note 1:9 previous definition is here"},
};

/// Run \p src through a preprocessor in a mode and check its diagnostics.
///
/// \param src The source.
/// \param pedantic -pedantic.
/// \param pedanticErrors -pedantic-errors.
/// \param expected The expected diagnostics.
/// \return true if they match; otherwise the details have been printed.
static bool checkPPKind(const char *src, bool pedantic, bool pedanticErrors, const char *expected) {
  PPFixture f;
  PPFixture_initUnstarted(&f);
  SourceMgr_setPedantic(&f.tsm.sm, pedantic, pedanticErrors);
  PPFixture_startBuffer(&f, src, strlen(src), "test.c");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  StringBuffer_clear(&out);
  PPFixture_describeDiags(&f, false, &out);
  bool ok = strcmp(out.data, expected) == 0;
  if (!ok) {
    printf(
        "  source: %s  pedantic %d, errors %d\n  expected: '%s'\n  actual:   '%s'\n",
        src,
        pedantic,
        pedanticErrors,
        expected,
        out.data);
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
  return ok;
}

/// The preprocessor's warnings of each kind by default, under -pedantic and under
/// -pedantic-errors.
static void test_pp_kinds(void) {
  unsigned failures = 0;
  for (size_t i = 0; i < sizeof(kPPKindRows) / sizeof(kPPKindRows[0]); ++i) {
    const PPKindRow *row = &kPPKindRows[i];
    failures += !checkPPKind(row->src, false, false, row->byDefault);
    failures += !checkPPKind(row->src, true, false, row->pedantic);
    failures += !checkPPKind(row->src, false, true, row->pedanticErrors);
  }
  TEST_ASSERT(failures == 0, "the preprocessor's warnings have Clang's kinds");
}

int test_warning_kinds_main(void) {
  printf("Running warning kinds tests...\n");
  test_resolve_rows();
  test_report_real_warnings();
  test_should_report();
  test_uncompilable();
  test_drops_warnings();
  test_existing_kinds();
  test_extension_nesting();
  PPFixture_runIsolated(test_pp_kinds, "pp_kinds");
  TEST_PASS();
  return 0;
}
