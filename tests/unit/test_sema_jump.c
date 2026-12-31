/// \file test_sema_jump.c
/// Unit tests of the jumps into the scope of an identifier of variably modified type: which scope
/// is around which, the order of the errors and their notes, one function after another, and any
/// number of scopes, jumps and labels, nested as deep as wanted, in linear time.

#include "BodyReader.h"

#include "test_common.h"

#include <time.h>

/// The most seconds a source of 50,000 scopes and jumps may take: with a step for each scope
/// between a jump and its label it takes 1,250,000,000 of them.
#define MAX_SECONDS TEST_MAX_SECONDS(3)

/// The separator of two diagnostics in an expectation.
#define SEP " / "
/// The error of a `goto`, at "line:column".
#define GOTO(at) "error " at " cannot jump from this goto statement to its label"
/// The error of a `case` or a `default`.
#define CASE(at) "error " at " cannot jump from switch statement to this case label"
/// The note about an object of variably modified type.
#define VLA(at) "note " at " jump bypasses initialization of variable length array"

/// Parse a source and check its diagnostics.
///
/// \param src The source.
/// \param diags The expected diagnostics, Clang's.
static void checkFunctions(const char *src, const char *diags) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src, &r, NULL);
  printf("  row: %s\n", src);
  ParserFixture_expectDiags(&f, diags);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
}

/// A body and its diagnostics.
typedef struct JumpRow {
  /// The body of `void f(int n)`.
  const char *body;
  /// The diagnostics, Clang's.
  const char *diags;
} JumpRow;

// clang-format off
static const JumpRow kRows[] = {
    // The numbers of the jump scopes: one is around those that begin in it, not those after it.
    {"{ goto L; int a[n]; L: ; }", GOTO("1:17") SEP VLA("1:29")},
    {"{ goto L; int a[n]; { int b[n]; { int c[n]; } int d[n]; L: ; } }",
     GOTO("1:17") SEP VLA("1:65") SEP VLA("1:41") SEP VLA("1:29")},
    {"{ int a[n]; { int b[n]; { int c[n]; goto L; } } L: ; }", ""},
    {"{ int a[n]; L: ; { int b[n]; { int c[n]; goto L; } int d[n]; } }", ""},
    {"{ { int a[n]; { int b[n]; goto L; } } { int c[n]; { int d[n]; L: ; } } }",
     GOTO("1:41") SEP VLA("1:71") SEP VLA("1:59")},
    {"{ { { goto L; } int a[n]; } { int b[n]; { L: ; } } }", GOTO("1:21") SEP VLA("1:49")},
    {"{ { int a[n]; } { int b[n]; } goto L; { int c[n]; L: ; } }", GOTO("1:45") SEP VLA("1:59")},
    {"{ int a[n]; { int b[n]; } { goto L; } int c[n]; { L: ; } }", GOTO("1:43") SEP VLA("1:57")},
    {"{ { int a[n], b[n], c[n]; goto L; } int d[n]; L: ; }", GOTO("1:41") SEP VLA("1:55")},
    {"{ goto K; { int a[n]; K: goto L; } { int b[n]; L: goto K; } }",
     GOTO("1:65") SEP VLA("1:31") SEP GOTO("1:40") SEP VLA("1:56") SEP GOTO("1:17") SEP
     VLA("1:31")},
    // Those of each statement end where Clang ends them.
    {"{ if (n) { int a[n]; goto L; } else { int b[n]; L: ; } }", GOTO("1:36") SEP VLA("1:57")},
    {"{ for (int a[n]; n; ) { int b[n]; goto L; } L: ; for (int c[n]; n; ) L2: ; goto L2; }",
     GOTO("1:90") SEP VLA("1:73")},
    {"{ for (int a[n]; n; ) for (int b[n]; n; ) { int c[n]; L: ; } goto L; }",
     GOTO("1:76") SEP VLA("1:63") SEP VLA("1:46") SEP VLA("1:26")},
    {"{ while (n) { int a[n]; goto L; } do { int b[n]; L: ; } while (n); }",
     GOTO("1:39") SEP VLA("1:58")},
    {"{ goto L; K: J: int a[n]; if (n) L: ; goto K; goto J; }",
     "warning 1:31 label followed by a declaration is a C23 extension" SEP GOTO("1:17") SEP
     VLA("1:35")},
    {"{ switch (n) { case 1: int a[n]; } goto L; L: ; }",
     "warning 1:38 label followed by a declaration is a C23 extension"},
    // The order of the jumps, over all kinds of statements that hold another.
    {"{ goto A; goto B; int a[n]; A: ; int b[n]; B: ; goto A; }",
     GOTO("1:25") SEP VLA("1:52") SEP VLA("1:37") SEP GOTO("1:17") SEP VLA("1:37")},
    {"{ if (n) goto A; else goto B; while (n) goto A; for (; n; ) goto B; int a[n]; A: ; B: ; }",
     GOTO("1:75") SEP VLA("1:87") SEP GOTO("1:55") SEP VLA("1:87") SEP GOTO("1:37") SEP
     VLA("1:87") SEP GOTO("1:24") SEP VLA("1:87")},
    {"{ switch (n) { case 0: goto A; int a[n]; case 1: switch (n) { case 0: ; int b[n]; "
     "case 1: A: ; default: ; } case 2: ; } }",
     CASE("1:110") SEP VLA("1:91") SEP CASE("1:97") SEP VLA("1:91") SEP GOTO("1:38") SEP
     VLA("1:91") SEP VLA("1:50") SEP CASE("1:123") SEP VLA("1:50") SEP CASE("1:56") SEP
     VLA("1:50")},
    {"{ switch (n) { goto A; int a[n]; default: A: case 1: ; { int b[n]; case 2: goto A; } } }",
     GOTO("1:30") SEP VLA("1:42") SEP CASE("1:82") SEP VLA("1:76") SEP VLA("1:42") SEP
     CASE("1:48") SEP VLA("1:42") SEP CASE("1:60") SEP VLA("1:42")},
    {"{ int a[n]; switch (n) { case 1: ; int b[n]; } "
     "switch (n) { case 2: ; { int c[n]; case 3: ; } } }",
     CASE("1:97") SEP VLA("1:91")},
    // Of a `switch` that is dropped neither the labels nor the scopes are there.
    {"{ goto L; switch (n) { int a[n]; case 1: ; case 1: ; L: ; } }",
     "error 1:63 duplicate case value '1'" SEP "note 1:53 previous case defined here"},
    {"{ switch (n) { int a[n]; case 1: ; case 1: goto L; } int b[n]; L: ; }",
     "error 1:55 duplicate case value '1'" SEP "note 1:45 previous case defined here"},
};
// clang-format on

/// Each jump into a scope, with a note for each one it enters, the innermost first; the last jump
/// first. Nothing about the others.
static void testJumps(void) {
  for (size_t k = 0; k < sizeof(kRows) / sizeof(kRows[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "void f(int n) %s\n", kRows[k].body);
    checkFunctions(src.data, kRows[k].diags);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Each function is checked by itself, at its end: before the next one, after what is said of its
/// labels and of its definition, and before the warnings that wait for its end.
static void testFunctions(void) {
  checkFunctions(
      "void f(int n) { goto L; int a[n]; L: ; }\n"
      "void g(int n) { goto L; L: ; }\n"
      "void h(int n) { int a[n]; }\n"
      "void i(int n) { { int a[n]; L: ; } switch (n) { int b[n]; case 1: ; } goto L; }\n",
      GOTO("1:17") SEP VLA("1:29") SEP GOTO("4:71") SEP VLA("4:23") SEP CASE("4:59")
          SEP VLA("4:53"));
  checkFunctions(
      "void f(n) int n; { goto L; int a[n]; goto M; L: n = n << 40; }\n",
      "error 1:43 use of undeclared label 'M'" SEP
      "warning 1:6 a function definition without a prototype is deprecated in all versions of C "
      "and is not supported in C23" SEP GOTO("1:20") SEP VLA("1:32") SEP
      "warning 1:55 shift count >= width of type");
  // At the first statement that is no assembly, once the jumps are checked.
  checkFunctions(
      "__attribute__((naked)) void f(int n) { goto L; int a[n]; L: ; }\n",
      GOTO("1:40") SEP VLA("1:52") SEP
      "error 1:40 non-ASM statement in naked function is not supported" SEP
      "note 1:16 attribute is here");
  TEST_PASS();
}

/// Append a text many times.
///
/// \param src Receives it.
/// \param text The text.
/// \param count How many times.
static void repeat(StringBuffer *src, const char *text, int count) {
  for (int k = 0; k < count; ++k)
    StringBuffer_append(src, text);
}

/// Parse `void f(int n) {`, some text many times, and an end, and check the time and the
/// diagnostics.
///
/// \param what What it is, for the messages.
/// \param start What comes first in the body, on the line of the function.
/// \param middle What comes many times on the second line, or a format for the number of each.
/// \param count How many times.
/// \param end What comes last, on the third line.
/// \param diags The expected diagnostics.
static void checkMany(
    const char *what,
    const char *start,
    const char *middle,
    int count,
    const char *end,
    const char *diags) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "void f(int n) { %s\n", start);
  for (int k = 0; k < count; ++k)
    StringBuffer_appendSprintf(&src, middle, k);
  StringBuffer_appendSprintf(&src, "\n%s }\n", end);
  ParserFixture f;
  BodyReader r;
  clock_t before = clock();
  BodyReader_parse(&f, src.data, &r, NULL);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  %s: %.3f s\n", what, seconds);
  ParserFixture_expectDiags(&f, diags);
  BodyReader_expectClosed(&f);
  TEST_ASSERT(r.bodies == 1, "one body");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Many scopes, jumps and labels, and statements nested deep.
static void testMany(void) {
  // From more and more scopes back out of all of them, and into the first alone.
  checkMany("50,000 jumps out", "L: ;", "int a%d[n]; goto L;\n", 50000, "", "");
  checkMany("50,000 jumps back", "int a[n]; L: ;", "int a%d[n]; { goto L; }\n", 50000, "", "");
  const char *into = GOTO("1:17") SEP VLA("1:29");
  checkMany("200,000 `if`s", "goto L; int a[n];", "if (n) ", 200000, "L: ;", into);
  checkMany("200,000 labels", "goto L; int a[n];", "M%d: ", 200000, "L: ;", into);
  checkMany("100,000 blocks", "goto L; int a[n];", "{ int b[n]; }\n", 100000, "L: ;", into);
  checkMany(
      "100,000 cases",
      "goto L; int a[n]; L: switch (n) {",
      "case %d: { int b[n]; }\n",
      100000,
      "}",
      into);
  TEST_PASS();
}

/// The notes nobody sees after the error limit cost nothing: 40,000 jumps into 40,000 scopes have
/// 1,600,000,000 of them.
static void testLimit(void) {
  enum { COUNT = 40000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int n) {\n");
  repeat(&src, "goto L;\n", COUNT);
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "int a%d[n];\n", k);
  StringBuffer_append(&src, "L: ; }\n");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  SourceMgr_setErrorLimit(&f.pp.tsm.sm, 1);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  40,000 jumps into 40,000 scopes: %.3f s\n", seconds);
  // The error, its notes, and the fatal error in the place of the next one.
  TEST_ASSERT_INT_EQ(TestSourceMgr_getDiagnosticCount(&f.pp.tsm), COUNT + 2, "one jump alone");
  TEST_ASSERT(seconds < MAX_SECONDS, "the others take no time");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

int test_sema_jump_main(void) {
  testJumps();
  testFunctions();
  testMany();
  testLimit();
  return 0;
}
