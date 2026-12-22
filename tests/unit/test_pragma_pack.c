/// \file test_pragma_pack.c
/// Unit tests for PragmaPack: the value and the stack of `#pragma pack` and Clang's warnings,
/// each sequence as Clang 18 runs it (`clang -fsyntax-only`, the same on the four targets) on
/// each target, but for a pop to a label that is not on the stack, which follows GCC 13 on the
/// Linux targets.

#include "PragmaPack.h"

#include "TestSourceMgr.h"
#include "test_common.h"

/// A PragmaPack with a source of one `#pragma pack` line per step, where its warnings go.
typedef struct PackFixture {
  /// Captures the warnings.
  TestSourceMgr tsm;
  /// The state under test.
  PragmaPack pp;
  /// The start of the source.
  const char *src;
  /// The number of the next line, from 1.
  unsigned line;
} PackFixture;

/// The number of lines of the fixture's source.
#define PACK_LINES 128
/// The length of each line, `#pragma pack\n`.
#define PACK_LINE_LEN 13

/// Start a fixture.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
static void PackFixture_init(PackFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  TestSourceMgr_init(&f->tsm);
  char text[PACK_LINES * PACK_LINE_LEN + 1];
  for (unsigned i = 0; i < PACK_LINES; ++i)
    memcpy(text + i * PACK_LINE_LEN, "#pragma pack\n", PACK_LINE_LEN);
  text[PACK_LINES * PACK_LINE_LEN] = '\0';
  TestSourceMgr_setSource(&f->tsm, text, NULL);
  f->src = TestSourceMgr_getSourceRange(&f->tsm).start;
  PragmaPack_init(&f->pp, target);
  f->line = 1;
}

/// Free a fixture.
///
/// \param f The fixture.
static void PackFixture_done(PackFixture *f) {
  PragmaPack_done(&f->pp);
  TestSourceMgr_done(&f->tsm);
}

/// Apply one pragma at the word `pack` of the next line.
///
/// \param f The fixture.
/// \param action The action.
/// \param hasValue Whether a value is given.
/// \param value The value.
/// \param label The label, or NULL.
/// \return the line of the pragma.
static unsigned apply(
    PackFixture *f,
    PragmaPackAction action,
    bool hasValue,
    unsigned value,
    const UniqString *label) {
  TEST_ASSERT(f->line <= PACK_LINES, "the source has room for the step");
  unsigned line = f->line++;
  SMLoc loc = f->src + (line - 1) * PACK_LINE_LEN + 8;
  PragmaPack_apply(&f->pp, &f->tsm.sm, loc, action, hasValue, value, label);
  return line;
}

/// Check that exactly the warnings so far were reported, the last one at \p line with \p text,
/// and none since the previous check.
///
/// \param f The fixture.
/// \param line The line of the warning.
/// \param text The text of the warning.
static void expectWarning(PackFixture *f, unsigned line, const char *text) {
  if (!TestSourceMgr_hasExactlyNWarnings(&f->tsm, 1) ||
      !TestSourceMgr_hasWarningAt(&f->tsm, line, 9, text)) {
    TestSourceMgr_dumpDiagnostics(&f->tsm);
    printf("  expected at %u:9: %s\n", line, text);
    TEST_FAIL("the warning expected");
  }
  TestSourceMgr_clearDiagnostics(&f->tsm);
}

/// Check that no warning was reported since the last check.
///
/// \param f The fixture.
static void expectNoWarning(PackFixture *f) {
  if (TestSourceMgr_getDiagnosticCount(&f->tsm) != 0) {
    TestSourceMgr_dumpDiagnostics(&f->tsm);
    TEST_FAIL("no warning");
  }
}

/// The text of `show` for a value.
///
/// \param f The fixture.
/// \param expected The value Clang shows.
static void expectShow(PackFixture *f, unsigned expected) {
  unsigned line = apply(f, PRAGMA_PACK_SHOW, false, 0, NULL);
  char text[64];
  snprintf(text, sizeof(text), "value of #pragma pack(show) == %u", expected);
  expectWarning(f, line, text);
}

/// \param f The fixture.
/// \param text A NUL-terminated label.
/// \return \p text interned.
static const UniqString *label(PackFixture *f, const char *text) {
  return StringTable_getString(&f->tsm.st, StringRef_fromCString(text));
}

/// pack(N), pack(), pack(0) and show; an invalid value is ignored with a warning.
///
/// \param targetName The target.
static void testSetResetShow(const char *targetName) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "no packing at first");
  expectShow(&f, 8);
  apply(&f, PRAGMA_PACK_SET, true, 4, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 4, "pack(4)");
  expectShow(&f, 4);
  apply(&f, PRAGMA_PACK_SET, true, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "pack(0) resets");
  expectShow(&f, 8);
  apply(&f, PRAGMA_PACK_SET, true, 16, NULL);
  apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "pack() resets");
  apply(&f, PRAGMA_PACK_SET, true, 2, NULL);
  unsigned line = apply(&f, PRAGMA_PACK_SET, true, 3, NULL);
  expectWarning(&f, line, "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'");
  TEST_ASSERT(PragmaPack_current(&f.pp) == 2, "an invalid value is ignored");
  line = apply(&f, PRAGMA_PACK_PUSH, true, 32, NULL);
  expectWarning(&f, line, "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'");
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectWarning(&f, f.line - 1, "#pragma pack(pop, ...) failed: stack empty");
  TEST_ASSERT(PragmaPack_current(&f.pp) == 2, "the push with an invalid value pushed nothing");
  PackFixture_done(&f);
}

/// push and pop, nested, with values.
///
/// \param targetName The target.
static void testPushPop(const char *targetName) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  apply(&f, PRAGMA_PACK_PUSH, true, 1, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 1, "push, 1 sets 1");
  apply(&f, PRAGMA_PACK_SET, true, 2, NULL);
  apply(&f, PRAGMA_PACK_PUSH, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 2, "push alone keeps the value");
  apply(&f, PRAGMA_PACK_SET, true, 8, NULL);
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 2, "pop restores the inner push's value");
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "pop restores the outer push's value");
  expectNoWarning(&f);

  // pack() does not touch the stack; pop, N pops and then sets N.
  apply(&f, PRAGMA_PACK_PUSH, true, 2, NULL);
  apply(&f, PRAGMA_PACK_PUSH, true, 4, NULL);
  apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  expectShow(&f, 8);
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectShow(&f, 2);
  apply(&f, PRAGMA_PACK_POP, true, 1, NULL);
  expectShow(&f, 1);
  expectNoWarning(&f);
  PackFixture_done(&f);
}

/// pop on an empty stack warns and changes nothing, but sets a value given with it.
///
/// \param targetName The target.
static void testPopEmpty(const char *targetName) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  apply(&f, PRAGMA_PACK_SET, true, 4, NULL);
  unsigned line = apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");
  expectShow(&f, 4);
  line = apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "x"));
  expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");
  line = apply(&f, PRAGMA_PACK_POP, true, 16, NULL);
  expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");
  expectShow(&f, 16);
  PackFixture_done(&f);
}

/// Labels: pop to a label removes it and everything pushed after it; a label and a value on a
/// pop warn.
///
/// \param targetName The target.
static void testLabels(const char *targetName) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  apply(&f, PRAGMA_PACK_PUSH, true, 1, label(&f, "yes"));
  expectShow(&f, 1);
  // pack(pop, yes, 2): pops to yes, then sets 2.
  unsigned line = apply(&f, PRAGMA_PACK_POP, true, 2, label(&f, "yes"));
  expectWarning(&f, line, "specifying both a name and alignment to 'pop' is undefined");
  expectShow(&f, 2);
  line = apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");

  // push 16 / push a / push b, 2 / push 8 / pop a: 16; pop: 0; pop: empty.
  apply(&f, PRAGMA_PACK_SET, true, 0, NULL);
  apply(&f, PRAGMA_PACK_PUSH, true, 16, NULL);
  apply(&f, PRAGMA_PACK_PUSH, false, 0, label(&f, "a"));
  apply(&f, PRAGMA_PACK_PUSH, true, 2, label(&f, "b"));
  apply(&f, PRAGMA_PACK_PUSH, true, 8, NULL);
  apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "a"));
  expectShow(&f, 16);
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectShow(&f, 8);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "back to no packing");
  line = apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");

  // The newest entry with the label is the one popped to.
  apply(&f, PRAGMA_PACK_PUSH, true, 1, label(&f, "a"));
  apply(&f, PRAGMA_PACK_PUSH, true, 2, label(&f, "a"));
  apply(&f, PRAGMA_PACK_PUSH, true, 4, NULL);
  apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "a"));
  TEST_ASSERT(PragmaPack_current(&f.pp) == 1, "the value pushed by the newest 'a'");
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "the older 'a' is still there");
  expectNoWarning(&f);
  PackFixture_done(&f);
}

/// A pop to a label that is not on the stack: ignored silently on the macOS targets, as Clang
/// does; on the Linux targets one entry is popped with a warning, as GCC 13 does.
///
/// \param targetName The target.
/// \param gcc Whether the target follows GCC there.
static void testPopUnknownLabel(const char *targetName, bool gcc) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  static const char kWarning[] =
      "'#pragma pack(pop, b)' encountered without matching '#pragma pack(push, b)'";
  // pack(push, a, 1) / pack(pop, b): `struct { char c; long l; }` has `l` at 8 with GCC (the
  // push popped), at 1 with Clang.
  apply(&f, PRAGMA_PACK_PUSH, true, 1, label(&f, "a"));
  unsigned line = apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "b"));
  if (gcc) {
    expectWarning(&f, line, kWarning);
    TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "GCC popped the push");
    line = apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "a"));
    expectWarning(&f, line, "#pragma pack(pop, ...) failed: stack empty");
  } else {
    expectNoWarning(&f);
    TEST_ASSERT(PragmaPack_current(&f.pp) == 1, "Clang popped nothing");
    apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "a"));
    TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "a is still on the stack");
  }

  // pack(push, a, 1) / pack(push, 2) / pack(pop, b): GCC pops only the newest entry (`l` at 1),
  // Clang nothing (`l` at 2).
  apply(&f, PRAGMA_PACK_PUSH, true, 1, label(&f, "a"));
  apply(&f, PRAGMA_PACK_PUSH, true, 2, NULL);
  line = apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "b"));
  if (gcc)
    expectWarning(&f, line, kWarning);
  TEST_ASSERT(PragmaPack_current(&f.pp) == (gcc ? 1u : 2u), "the newest entry or nothing");
  apply(&f, PRAGMA_PACK_POP, false, 0, label(&f, "a"));
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "a is still on the stack");
  expectNoWarning(&f);
  PackFixture_done(&f);
}

/// A stack deeper than any initial capacity.
///
/// \param targetName The target.
static void testDeepStack(const char *targetName) {
  PackFixture f;
  PackFixture_init(&f, targetName);
  static const unsigned kValues[5] = {1, 2, 4, 8, 16};
  for (unsigned i = 0; i < 40; ++i)
    apply(&f, PRAGMA_PACK_PUSH, true, kValues[i % 5], NULL);
  for (unsigned i = 40; i-- > 1;) {
    apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
    TEST_ASSERT(PragmaPack_current(&f.pp) == kValues[(i - 1) % 5], "each pop restores");
  }
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 0, "the first push saved no packing");
  expectNoWarning(&f);
  PackFixture_done(&f);
}

/// Leave the included file entered last, at the #include of the next line, and check whether it
/// is warned about: at that line, with the note at line \p noteLine.
///
/// \param f The fixture.
/// \param noteLine The line of the pragma that gave the value, or 0 for no warning.
static void leaveInclude(PackFixture *f, unsigned noteLine) {
  unsigned line = f->line++;
  PragmaPack_includeLeft(&f->pp, &f->tsm.sm, f->src + (line - 1) * PACK_LINE_LEN + 8);
  if (noteLine == 0) {
    expectNoWarning(f);
    return;
  }
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f->tsm) == 2, "a warning and its note");
  const CapturedDiagnostic *note = TestSourceMgr_getDiagnostic(&f->tsm, 1);
  TEST_ASSERT(note->kind == DIAG_KIND_NOTE && note->line == noteLine, "the note's line");
  TEST_ASSERT(
      TestSourceMgr_hasWarningAt(
          &f->tsm,
          line,
          9,
          "the current #pragma pack alignment value is modified in the included file"),
      "the warning's line and text");
  TestSourceMgr_clearDiagnostics(&f->tsm);
}

/// An included file that leaves another state than it found is warned about: `pack(0)` is not
/// the state of `pack()`, a push that sets nothing is no change.
///
/// \param target The target.
static void testInclude(const char *target) {
  PackFixture f;
  PackFixture_init(&f, target);

  PragmaPack_includeEntered(&f.pp);
  unsigned set = apply(&f, PRAGMA_PACK_SET, true, 1, NULL);
  leaveInclude(&f, set);

  // Nested: the inner file changes nothing, the outer one does.
  PragmaPack_includeEntered(&f.pp);
  unsigned zero = apply(&f, PRAGMA_PACK_SET, true, 0, NULL);
  PragmaPack_includeEntered(&f.pp);
  apply(&f, PRAGMA_PACK_PUSH, false, 0, NULL);
  apply(&f, PRAGMA_PACK_SET, true, 8, NULL);
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  leaveInclude(&f, 0);
  // pack(0) over pack(1).
  leaveInclude(&f, zero);

  // pack(0) is a value set; pack() is none, as at the start of a translation unit.
  apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  PragmaPack_includeEntered(&f.pp);
  unsigned zeroAgain = apply(&f, PRAGMA_PACK_SET, true, 0, NULL);
  leaveInclude(&f, zeroAgain);

  apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  PragmaPack_includeEntered(&f.pp);
  apply(&f, PRAGMA_PACK_SET, true, 2, NULL);
  apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  leaveInclude(&f, 0);
  PackFixture_done(&f);
}

/// Check the diagnostic at \p index: of \p kind, at \p line (column 9 unless \p line is 0, for no
/// location), with \p text.
///
/// \param f The fixture.
/// \param index The index of the diagnostic.
/// \param kind Its kind.
/// \param line Its line, or 0 for none.
/// \param text Its text.
static void expectDiagnostic(
    PackFixture *f,
    unsigned index,
    DiagnosticKind kind,
    unsigned line,
    const char *text) {
  TEST_ASSERT(index < TestSourceMgr_getDiagnosticCount(&f->tsm), "the diagnostic exists");
  const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, index);
  TEST_ASSERT(d->kind == kind, "the diagnostic's kind");
  TEST_ASSERT(d->line == line && d->column == (line ? 9u : 0u), "the diagnostic's location");
  TEST_ASSERT(strcmp(d->message, text) == 0, "the diagnostic's text");
}

/// The text of the warning at an unterminated push.
#define UNTERMINATED "unterminated '#pragma pack (push, ...)' at end of file"
/// The text of the note suggesting a pop.
#define POP_INSTEAD "did you intend to use '#pragma pack (pop)' instead of '#pragma pack()'?"

/// At the end of the translation unit each push left on the stack is warned about, the newest
/// first, the newest with the note at the pragma that gave the value in force if that value is
/// the default one (`pack()` gives it, `pack(0)` does not; with no pragma, no location).
///
/// \param target The target.
static void testUnterminated(const char *target) {
  PackFixture f;
  PackFixture_init(&f, target);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  expectNoWarning(&f);
  // Balanced pushes are not warned about.
  apply(&f, PRAGMA_PACK_PUSH, true, 1, NULL);
  apply(&f, PRAGMA_PACK_POP, false, 0, NULL);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  expectNoWarning(&f);

  // A push with nothing set before it: the note has no location.
  unsigned first = apply(&f, PRAGMA_PACK_PUSH, false, 0, NULL);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "a warning and its note");
  expectDiagnostic(&f, 0, DIAG_KIND_WARNING, first, UNTERMINATED);
  expectDiagnostic(&f, 1, DIAG_KIND_NOTE, 0, POP_INSTEAD);
  TestSourceMgr_clearDiagnostics(&f.tsm);

  // pack(0) is not the default value: no note.
  unsigned second = apply(&f, PRAGMA_PACK_PUSH, true, 2, label(&f, "a"));
  apply(&f, PRAGMA_PACK_SET, true, 0, NULL);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "two warnings");
  expectDiagnostic(&f, 0, DIAG_KIND_WARNING, second, UNTERMINATED);
  expectDiagnostic(&f, 1, DIAG_KIND_WARNING, first, UNTERMINATED);
  TestSourceMgr_clearDiagnostics(&f.tsm);

  // pack() is: the note at it, after the newest push's warning only.
  unsigned reset = apply(&f, PRAGMA_PACK_RESET, false, 0, NULL);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 3, "two warnings and a note");
  expectDiagnostic(&f, 0, DIAG_KIND_WARNING, second, UNTERMINATED);
  expectDiagnostic(&f, 1, DIAG_KIND_NOTE, reset, POP_INSTEAD);
  expectDiagnostic(&f, 2, DIAG_KIND_WARNING, first, UNTERMINATED);
  TestSourceMgr_clearDiagnostics(&f.tsm);

  // A value set after the push: no note.
  apply(&f, PRAGMA_PACK_SET, true, 4, NULL);
  PragmaPack_reportUnterminated(&f.pp, &f.tsm.sm);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.tsm) == 2, "two warnings");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  PackFixture_done(&f);
}

/// An included file left that was never entered (the observer was set inside it) is left
/// without a warning, and the state is unchanged.
///
/// \param target The target.
static void testLeftNotEntered(const char *target) {
  PackFixture f;
  PackFixture_init(&f, target);
  apply(&f, PRAGMA_PACK_SET, true, 2, NULL);
  leaveInclude(&f, 0);
  TEST_ASSERT(PragmaPack_current(&f.pp) == 2, "the value stays");
  // Entered and left after it, the files are compared as usual.
  PragmaPack_includeEntered(&f.pp);
  unsigned set = apply(&f, PRAGMA_PACK_SET, true, 1, NULL);
  leaveInclude(&f, set);
  leaveInclude(&f, 0);
  PackFixture_done(&f);
}

int test_pragma_pack_main(void) {
  static const char *const kTargets[4] = {
      "x86_64-linux-gnu",
      "aarch64-linux-gnu",
      "arm64-apple-macos",
      "x86_64-apple-macos",
  };
  for (unsigned i = 0; i < 4; ++i) {
    testSetResetShow(kTargets[i]);
    testPushPop(kTargets[i]);
    testPopEmpty(kTargets[i]);
    testLabels(kTargets[i]);
    testPopUnknownLabel(kTargets[i], i < 2);
    testDeepStack(kTargets[i]);
    testInclude(kTargets[i]);
    testUnterminated(kTargets[i]);
    testLeftNotEntered(kTargets[i]);
  }
  return 0;
}
