/// \file test_sema_unused.c
/// Unit tests of the warnings about a value that nothing uses: what differs by target, and
/// expressions of any size in linear time, without recursion. The forms are those of the FileCheck
/// tests `unused-results*`.

#include "ParserFixture.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <time.h>

#define SEP " / "
#define UNUSED(place) "warning " place " expression result unused"
#define IGNORED(place, attr) \
  "warning " place " ignoring return value of function declared with " attr " attribute"

/// Parse a source and check its diagnostics.
///
/// \param target The target.
/// \param src The source.
/// \param diags The diagnostics.
static void check(const char *target, const char *src, const char *diags) {
  printf("  row: %s\n", src);
  ParserFixture f;
  ParserFixture_init(&f, target, src);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, diags);
  ParserFixture_done(&f);
}

/// The functions of the mathematical library that set no `errno` on macOS have the attribute
/// `const` there.
static void testTargets(void) {
  static const char kSrc[] = "void f(void) { __builtin_sqrt(1); __builtin_abs(1); }";
  check("x86_64-linux-gnu", kSrc, IGNORED("1:35", "const"));
  check("aarch64-linux-gnu", kSrc, IGNORED("1:35", "const"));
  check("arm64-apple-macos", kSrc, IGNORED("1:16", "const") SEP IGNORED("1:35", "const"));
  check("x86_64-apple-macos", kSrc, IGNORED("1:16", "const") SEP IGNORED("1:35", "const"));
  TEST_PASS();
}

/// Parse a statement of any size, and check the number of its warnings, the place of the last one
/// and the time it takes.
///
/// \param what What it is, for the messages.
/// \param head What the statement starts with.
/// \param part What is repeated.
/// \param count How many times.
/// \param tail What it ends with.
/// \param warnings The number of warnings.
/// \param last The place in the statement, from 0, of what the last one is about; if there is one.
static void checkLong(
    const char *what,
    const char *head,
    const char *part,
    size_t count,
    const char *tail,
    size_t warnings,
    size_t last) {
  static const char kStart[] =
      "int i, g(void), must(void) __attribute__((warn_unused_result)); void f(void) {\n";
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, kStart);
  StringBuffer_append(&src, head);
  for (size_t i = 0; i < count; ++i)
    StringBuffer_append(&src, part);
  StringBuffer_append(&src, tail);
  StringBuffer_append(&src, "\n}");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = TestSourceMgr_getDiagnosticCount(&f.pp.tsm);
  printf("  %s: %zu warnings, %.3f s\n", what, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == warnings, "the warnings of Clang");
  if (warnings) {
    const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.pp.tsm, warnings - 1);
    TEST_ASSERT(d->line == 2 && d->column == last + 1, "the place of the last one");
  }
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Statements of 100,000 parts: nothing is walked twice, and no part needs a frame of the stack.
static void testLong(void) {
  enum { COUNT = 100000 };
  checkLong("prefix operators", "", "- ", COUNT, "i;", 1, 0);
  checkLong("`__extension__`s", "", "__extension__ ", COUNT, "i;", 1, 14 * COUNT);
  checkLong("`__extension__`s, a call", "", "__extension__ ", COUNT, "must();", 1, 14 * COUNT);
  checkLong("casts", "", "(int)", COUNT, "g();", 1, 0);
  checkLong("terms of a sum", "", "i + ", COUNT, "1;", 1, 4 * COUNT - 2);
  checkLong("terms of `&&`", "", "i && ", COUNT, "1;", 1, 5 * COUNT - 3);
  checkLong("terms of `&&`, the first a call", "g() && ", "i && ", COUNT, "1;", 0, 0);
  checkLong("terms of `||`, the last a call", "", "i || ", COUNT, "g();", 0, 0);
  checkLong("`?:`s in each other", "", "i ? 1 : ", COUNT, "2;", 1, 8 * COUNT);
  checkLong("`?:`s, the last a call", "", "i ? 1 : ", COUNT, "g();", 0, 0);
  checkLong("`?:`s without a second operand", "", "i ?: ", COUNT, "2;", 1, 5 * COUNT);
  checkLong("commas", "", "i, ", COUNT, "g();", COUNT, 3 * COUNT - 3);
  checkLong("commas, calls", "", "g(), ", COUNT, "i;", 1, 5 * COUNT);
  checkLong(
      "commas in `?:`s in each other", "", "i ? (i, 1) : ", COUNT, "2;", COUNT + 1, 13 * COUNT);
  checkLong("`?:`s to the left of commas", "", "i ? 1 : 2, ", COUNT, "g();", COUNT, 11 * COUNT - 3);
  checkLong("statements", "", "i; ", COUNT, "", COUNT, 3 * COUNT - 3);
  TEST_PASS();
}

/// Parse the argument of macros in each other as a statement in parentheses in each of them, and
/// check the number of warnings and the time.
///
/// \param depth The number of macros.
/// \param each Whether each has the statement; if not, the innermost one has the only one.
/// \param warnings The number of warnings.
static void checkNest(int depth, bool each, size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define M1(x) (x);\n");
  for (int k = 2; k <= depth; ++k)
    StringBuffer_appendSprintf(&src, "#define M%d(x) M%d(x) %s\n", k, k - 1, each ? "(x);" : "");
  StringBuffer_appendSprintf(&src, "int i; void f(void) { M%d(i) }", depth);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = TestSourceMgr_getDiagnosticCount(&f.pp.tsm);
  printf("  %d macros in each other: %zu warnings, %.3f s\n", depth, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == warnings, "the warnings through as many macros as said");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Whether the outermost macro that a parenthesized name comes from is UNREFERENCED_PARAMETER is
/// looked for through 100 expansions; of one in more nothing is said.
static void testNest(void) {
  checkNest(1, false, 1);
  checkNest(100, false, 1);
  checkNest(101, false, 0);
  checkNest(20000, true, 100);
  TEST_PASS();
}

int test_sema_unused_main(void) {
  testTargets();
  testLong();
  testNest();
  return 0;
}
