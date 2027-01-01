/// \file test_sema_call_warn.c
/// Unit tests of the warnings by what a function says of its arguments and its value (`nonnull`,
/// `sentinel`, `[static N]`, `returns_nonnull`): what differs by target, what is not known, and
/// calls of any size in linear time, without recursion. The forms are those of the FileCheck tests
/// `nonnull`, `nonnull-truth`, `sentinel` and `static-array-argument`.

#include "ParserFixture.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <time.h>

#define SEP " / "
#define NONNULL "__attribute__((nonnull)) "
#define PASSED(place) "warning " place " null passed to a callee that requires a non-null argument"

/// A row: a source and its diagnostics.
typedef struct Row {
  /// The source.
  const char *src;
  /// The diagnostics.
  const char *diags;
} Row;

/// Parse sources and check their diagnostics.
///
/// \param target The target.
/// \param rows The rows.
/// \param count Their number.
static void checkRows(const char *target, const Row *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, target, rows[i].src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, rows[i].diags);
    ParserFixture_done(&f);
  }
}

/// A constant expression has no warning about what runs (Clang has a note there); after an
/// error the warnings of a body are given, reached or not.
static void testContexts(void) {
  static const Row kRows[] = {
      {NONNULL "int a(int *);\nenum { X = a(0) };",
       "error 2:12 expression is not an integer constant expression"},
      {NONNULL "int a(int *);\nvoid f(int v) { switch (v) { case a(0):; } }",
       "error 2:35 expression is not an integer constant expression"},
      {NONNULL "int a(int *);\nint x = a(0);",
       PASSED("2:12") SEP "error 2:9 initializer element is not a compile-time constant"},
      {NONNULL "int a(int *);\nvoid f(void) { return; a(0); }", ""},
      {NONNULL "int a(int *);\nvoid f(void) { return; a(0); b; }",
       "error 2:30 use of undeclared identifier 'b'" SEP PASSED("2:27")},
      {NONNULL "int a(int *, ...);\nvoid f(void) { a(0, b); }",
       "error 2:21 use of undeclared identifier 'b'"},
      {"int a(int, ...) __attribute__((sentinel));\nvoid f(void) { a(1, b); a(b); }",
       "error 2:21 use of undeclared identifier 'b'" SEP
       "error 2:27 use of undeclared identifier 'b'"},
      {"int a(int [static 3]);\nvoid f(void) { a(0, 1); }",
       "error 2:21 too many arguments to function call, expected 1, have 2" SEP
       "note 1:5 'a' declared here"},
  };
  checkRows("x86_64-linux-gnu", kRows, sizeof(kRows) / sizeof(kRows[0]));
  TEST_PASS();
}

/// Where the value of an argument, or whether control comes to it, is not known to subc, nothing
/// is said.
static void testUnknown(void) {
  static const Row kRows[] = {
      {NONNULL "int a(int *);\nvoid f(void) { a((int *)(long)__builtin_bitreverse8(0)); }", ""},
      {NONNULL "int a(int *);\nvoid f(void) { a(__builtin_bitreverse8(1) ? 0 : (int *)1); }", ""},
      {NONNULL "int a(int *);\nvoid f(void) { a(((void)__builtin_bitreverse8(1), (int *)0)); }",
       PASSED("2:60")},
      {NONNULL "int a(int *);\nvoid f(void) { if (__builtin_bitreverse8(1)) a(0); }", ""},
      {"int a(int, ...) __attribute__((sentinel));\n"
       "void f(void) { a(1, (int *)(long)(__builtin_bitreverse8(128) - 1)); }",
       ""},
      {"int a(int, ...) __attribute__((sentinel(4294967295)));\n"
       "void f(void) { a(1, (void *)0); }",
       "warning 2:17 not enough variable arguments in 'a' declaration to fit a sentinel" SEP
       "note 1:5 function has been explicitly marked sentinel here"},
  };
  checkRows("x86_64-linux-gnu", kRows, sizeof(kRows) / sizeof(kRows[0]));
  TEST_PASS();
}

/// Block pointers are pointers, and what a block pointer calls has other texts.
static void testBlocks(void) {
  static const Row kRows[] = {
      {NONNULL "int a(void (^)(void), int);\nvoid f(void) { a(0, 0); }", PASSED("2:22")},
      {"void (^b)(int, ...) __attribute__((sentinel));\nvoid f(void) { b(1, 2); b(1); }",
       "warning 2:22 missing sentinel in block call" SEP
       "note 1:8 block has been explicitly marked sentinel here" SEP
       "warning 2:26 not enough variable arguments in 'b' declaration to fit a sentinel" SEP
       "note 1:8 block has been explicitly marked sentinel here"},
      {"void f(void (^b)(int *) __attribute__((nonnull(1)))) { b(0); }", PASSED("1:58")},
  };
  checkRows("arm64-apple-macos", kRows, sizeof(kRows) / sizeof(kRows[0]));
  TEST_PASS();
}

/// Parse a function whose body repeats a text, and check the number of its warnings and the time.
///
/// \param what What it is, for the messages.
/// \param head What the source starts with.
/// \param part What is repeated.
/// \param middle What is there once.
/// \param tail What is repeated after it.
/// \param end What it ends with.
/// \param count How many times.
/// \param warnings The number of warnings.
static void checkLong(
    const char *what,
    const char *head,
    const char *part,
    const char *middle,
    const char *tail,
    const char *end,
    size_t count,
    size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  for (size_t i = 0; i < count; ++i)
    StringBuffer_append(&src, part);
  StringBuffer_append(&src, middle);
  for (size_t i = 0; i < count; ++i)
    StringBuffer_append(&src, tail);
  StringBuffer_append(&src, end);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = TestSourceMgr_getDiagnosticCount(&f.pp.tsm);
  printf("  %s: %zu warnings, %.3f s\n", what, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == warnings, "the warnings of Clang");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Calls of any size.
static void testLong(void) {
  static const char kDecls[] =
      "int *a(int *, ...) __attribute__((nonnull, returns_nonnull)), i;\n"
      "int s(int *, ...) __attribute__((sentinel)); int t(int [static 2]);\n"
      "void f(int *p) {";
  checkLong("operators in an argument", kDecls, "", "a((int *)0", "+0", ");}", 100000, 1);
  checkLong("operators, not constant", kDecls, "", "a(p", "+i", ");}", 100000, 0);
  checkLong("commas", kDecls, "", "a((0", ",(int *)0", "));}", 100000, 100001);
  checkLong("arguments", kDecls, "", "a(p", ",0L,(int *)0", ");}", 100000, 100000);
  checkLong("a sentinel", kDecls, "", "s(p", ",1", ",(void *)0);}", 100000, 0);
  checkLong("calls in calls", kDecls, "a(", "0", ")", ";}", 200, 1);
  checkLong("calls", kDecls, "a(0);", "", "s(p);", "}", 50000, 150000);
  checkLong(
      "arrays",
      "int t(int [static 2]); int e[1]; void f(void) {",
      "t(e);",
      "",
      "t(0);",
      "}",
      50000,
      200000);
  checkLong("truth values", kDecls, "", "i = !a(p)", "+!a(p)", ";}", 50000, 100002);
  checkLong("a parameter", NONNULL "int f(int *p) {return 0", "", "", "+!p", ";}", 50000, 100000);
  TEST_PASS();
}

/// Parse tests of a pointer parameter that is never null, the argument of macros in each other, and
/// check the number of warnings and the time.
///
/// \param depth The number of macros.
/// \param each Whether each tests the argument in its replacement list; if not, the test is the
///   argument, and the only one.
/// \param warnings The number of warnings, each with a note.
static void checkNest(int depth, bool each, size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "#define M1(x) %sx\n", each ? "!" : "");
  for (int k = 2; k <= depth; ++k)
    StringBuffer_appendSprintf(&src, "#define M%d(x) M%d(x)%s\n", k, k - 1, each ? " + !x" : "");
  StringBuffer_appendSprintf(
      &src, NONNULL "int f(int *p) {\nreturn M%d(%sp); }", depth, each ? "" : "!");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = TestSourceMgr_getDiagnosticCount(&f.pp.tsm);
  printf("  an argument of %d macros in each other: %zu, %.3f s\n", depth, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == 2 * warnings, "the warnings through as many macros as said");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Whether a test comes from the replacement list of a macro, where nothing is said of it, is
/// looked for through the arguments of 100 expansions; of one in more nothing is said.
static void testNest(void) {
  checkNest(1, false, 1);
  checkNest(100, false, 1);
  checkNest(101, false, 0);
  checkNest(20000, true, 0);
  TEST_PASS();
}

/// Run the tests.
///
/// \return 0 if they pass.
int test_sema_call_warn_main(void) {
  testContexts();
  testUnknown();
  testBlocks();
  testLong();
  testNest();
  return 0;
}
