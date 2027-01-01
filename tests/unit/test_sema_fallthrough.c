/// \file test_sema_fallthrough.c
/// Unit tests of the annotations `__attribute__((fallthrough));`: which are right before a label of
/// a `switch`, which are outside of one, where the error is, and bodies of any size.

#include "BodyReader.h"

#include "test_common.h"

#include <string.h>
#include <time.h>

/// The most seconds a source of 100,000 parts may take: with a step for each two of them it takes
/// 5,000,000,000 steps.
#define MAX_SECONDS TEST_MAX_SECONDS(3)

/// What is before each body.
#define HEAD "void g(int); void f(int x) "
/// An annotation.
#define ANNOTATION "__attribute__((fallthrough));"
/// The error about one at the wrong place.
#define MISPLACED "fallthrough annotation does not directly precede switch label"

/// A body with annotations.
typedef struct AnnotationRow {
  /// The body, `@` for an annotation.
  const char *body;
  /// For each annotation: `E` Clang has the error, `.` it has none.
  const char *errors;
} AnnotationRow;

// clang-format off
static const AnnotationRow kRows[] = {
    {"{ switch (x) { case 0: for (; x;) @ case 1: ; } }", "E"},
    {"{ switch (x) { case 0: for (;;) @ case 1: ; } }", "E"},
    {"{ switch (x) { case 0: if (x) { if (x) @ else @ } else @ case 1: ; } }", "..."},
    // `;`, blocks and the end of an `if` may be between, and what declares no object.
    {"{ switch (x) { case 0: @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ default: ; } }", "."},
    {"{ switch (x) { case 0: @ case 1: case 2: default: ; } }", "."},
    {"{ switch (x) { case 0: { @ } ; {} case 1: ; } }", "."},
    {"{ switch (x) { case 0: { @ { ; } } { case 1: ; } } }", "."},
    {"{ switch (x) { case 0: if (x) @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (x) @ else x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (x) x++; else @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (x) @ else @ case 1: ; } }", ".."},
    {"{ switch (x) { case 0: if (x) { if (x) @ else ; } else @ case 1: ; } }", ".."},
    {"{ switch (x) { case 0: if (x) @ else if (x) @ else { @ } case 1: ; } }", "..."},
    {"{ switch (x) { case 0: if (x) @ else return; case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (x) { @ case 1: ; } else @ case 2: ; } }", ".."},
    {"{ switch (x) { case 0: if (x) { @ } else { case 1: ; } case 2: ; } }", "."},
    {"{ switch (x) { case 0: if (x) case 1: @ else case 2: @ case 3: ; } }", ".."},
    {"{ switch (x) { case 0: @ typedef int T; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ typedef int T, U; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ _Static_assert(1, \"\"); case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ struct T { int a; }; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ enum { A }; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ int h(void); case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ extern int h(int [x]); case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ __extension__ typedef int T; case 1: ; } }", "."},
    {"{ switch (x) { case 0: x++; @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: (void)(x && x); @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: __attribute__((fallthrough, fallthrough)); case 1: ; } }", ""},
    // Behind a constant that subc does not compute; Clang never comes to the first one.
    {"{ switch (x) { case 0: if (__builtin_bitreverse8(1)) return; @ x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (__builtin_bitreverse8(1)) x++; @ x++; case 1: ; } }", "E"},
    // What runs may not, whatever is known of it before.
    {"{ switch (x) { case 0: @ x++; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ (void)0; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ (void)sizeof(x); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ __attribute__((nomerge)) g(1); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ if (0) x++; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ if (x) { case 1: ; } } }", "E"},
    {"{ switch (x) { case 0: if (x) @ else @ x++; case 1: ; } }", "EE"},
    {"{ switch (x) { case 0: if (x) case 1: @ else case 2: @ x++; case 3: ; } }", "EE"},
    {"{ switch (x) { case 0: if (1) @ x++; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: x++; @ x++; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ __builtin_unreachable(); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ int y; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ static int y; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ extern int y; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ int h(void), y; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ struct T { int a; } v; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ { typedef int T[x]; } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ { typedef int T, (*U)[x]; } case 1: ; } }", "E"},
    // A bound that is a constant for Clang and not computed: the name runs nothing.
    {"{ switch (x) { case 0: @ { typedef int T[__builtin_bitreverse8(1)]; } case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ { typedef int T[x][__builtin_bitreverse8(1)]; } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ { int y[__builtin_bitreverse8(1)]; } case 1: ; } }", "E"},
    // Another annotation.
    {"{ switch (x) { case 0: @ @ case 1: ; } }", "E."},
    {"{ switch (x) { case 0: @ @ @ x++; case 1: ; } }", "EEE"},
    {"{ switch (x) { case 0: if (x) { @ } @ case 1: ; } }", "E."},
    {"{ switch (x) { case 0: if (x) @ else @ @ case 1: ; } }", "EE."},
    {"{ switch (x) { case 0: @ x++; case 1: @ case 2: @ x--; case 3: ; } }", "E.E"},
    {"{ switch (x) { case 0: @ x++; @ x++; @ x++; @ x++; @ x++; case 1: ; } }", "EEEEE"},
    // Jumps, and labels.
    {"{ switch (x) { case 0: @ break; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ return; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ goto L; L: case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ goto L; L: ; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ L: ; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ L: { case 1: ; } } }", "."},
    {"{ switch (x) { case 0: @ L: M: ; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ { L: ; case 1: ; } } }", "."},
    {"{ switch (x) { case 0: goto L; L: ; @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (x) @ else goto L; x++; L: ; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: if (x) goto L; @ L: ; case 1: ; } }", "."},
    // Clang looks no further back than a label that is right on a `case`.
    {"{ switch (x) { case 0: @ L: case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ L: M: case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ L: default: ; } }", "E"},
    {"{ switch (x) { case 0: @ { L: case 1: ; } } }", "E"},
    // Loops: `do` starts with its body, and each end leads to a condition.
    {"{ switch (x) { case 0: do { @ } while (0); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: do { case 1: x++; @ } while (x); } }", "E"},
    {"{ switch (x) { case 0: do @ while (x); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: @ do { case 1: x++; } while (x); } }", "."},
    {"{ switch (x) { case 0: @ do { ; do case 1: x++; while (x); } while (x); } }", "."},
    {"{ switch (x) { case 0: @ do { } while (x); case 1: ; } }", "E"},
    {"{ switch (x) { case 0: while (x) { case 5: @ case 1: return; } } }", "."},
    {"{ switch (x) { case 0: while (x) { x++; @ } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: while (x) { @ break; } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: while (x) { @ continue; case 1: ; } } }", "E"},
    {"{ switch (x) { case 0: @ while (1) { case 1: x++; } } }", "E"},
    {"{ switch (x) { case 0: for (;;) { case 1: x++; @ } } }", "E"},
    {"{ switch (x) { case 0: for (;;) { @ case 1: x++; } } }", "."},
    {"{ switch (x) { case 0: @ for (;;) { case 1: x++; } } }", "E"},
    {"{ switch (x) { case 0: @ for (int i;;) { case 1: x++; } } }", "E"},
    // A `switch` in it: its condition runs, its end does nothing.
    {"{ switch (x) { case 0: @ switch (x) { case 7: ; } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: switch (x) { case 7: @ } case 1: ; } }", "."},
    {"{ switch (x) { case 0: switch (x) { case 7: @ case 8: ; } case 1: ; } }", "."},
    {"{ switch (x) { case 0: switch (x) { case 7: @ break; } case 1: ; } }", "E"},
    {"{ switch (x) { case 0: switch (x) { case 7: @ } x++; case 1: ; } }", "E"},
    {"{ switch (x) { case 0: switch (x) default: @ case 1: ; } }", "."},
    // The end of the `switch`.
    {"{ switch (x) { case 0: @ } }", "E"},
    {"{ switch (x) { case 0: { @ } } }", "E"},
    {"{ switch (x) { case 0: if (x) @ } }", "E"},
    {"{ switch (x) { case 0: case 1: x++; @ } }", "E"},
    // Control never comes to it.
    {"{ switch (x) { case 0: return; @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: return; @ x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: __builtin_unreachable(); @ x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: goto L; @ case 1: ; L: ; } }", "."},
    {"{ switch (x) { @ case 1: ; } }", "."},
    {"{ switch (x) { x++; @ x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: switch (x) @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: if (0) @ case 1: ; } }", "."},
    {"{ switch (x) { case 0: for (;;) ; @ x++; case 1: ; } }", "."},
    // Every label of a `switch` counts as reached.
    {"{ return; switch (x) { case 0: @ x++; case 1: ; } }", "E"},
    {"{ return; switch (x) { case 0: @ case 1: ; } }", "."},
    {"{ while (0) { switch (x) { case 0: @ x++; case 1: ; } } }", "E"},
    {"{ switch (1) { case 0: @ x++; case 1: ; } }", "E"},
    {"{ switch (1) { case 0: @ case 1: ; default: x++; @ x++; } }", ".E"},
    {"{ return; switch (x) { x++; @ x++; case 1: ; } }", "."},
    {"{ switch (x) { case 0: @ x++; } switch (x) { case 0: @ x++; case 1: @ default: ; } }", "EE."},
    {"{ if (x) switch (x) { case 0: @ } else switch (x) { case 1: ; } }", "E"},
    {"{ switch (x) { default: @ } switch (x) case 1: ; }", "E"},
};

/// Bodies with an annotation that control never comes to, of which Clang has the error: its graph
/// has something, or the end of a block, between the annotation and the label. subc has none.
static const char *const kUnreached[] = {
    "{ switch (x) { case 0: return; @ } }",
    "{ switch (x) { case 0: return; @ x++; } }",
    "{ switch (x) { case 0: return; @ while (x) { } case 1: ; } }",
    "{ switch (x) { case 0: return; @ goto L; L: case 1: ; } }",
    "{ switch (x) { case 0: return; @ break; case 1: ; } }",
    "{ switch (x) { case 0: goto L; @ L: case 1: ; } }",
    "{ switch (x) { case 0: if (0) @ x++; case 1: ; } }",
    "{ switch (x) { case 0: if (1) ; else @ x++; case 1: ; } }",
    "{ switch (x) { case 0: while (0) @ case 1: ; } }",
    "{ switch (x) @ }",
};
// clang-format on

/// Parse a body and check its errors.
///
/// \param body The body, `@` for an annotation.
/// \param errors For each annotation whether it has the error (see AnnotationRow); NULL for none.
static void checkBody(const char *body, const char *errors) {
  StringBuffer src, diags;
  StringBuffer_init(&src);
  StringBuffer_init(&diags);
  StringBuffer_append(&src, HEAD);
  size_t line = strlen(HEAD);
  for (const char *c = body; *c; ++c) {
    if (*c != '@') {
      StringBuffer_appendSequence(&src, c, c + 1);
      ++line;
      continue;
    }
    if (errors && *errors++ == 'E') {
      StringBuffer_appendSprintf(
          &diags, "%serror 1:%zu " MISPLACED, diags.length ? " / " : "", line + 1);
    }
    StringBuffer_append(&src, ANNOTATION);
    line += strlen(ANNOTATION);
  }
  printf("  row: %s\n", body);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  ParserFixture_expectDiags(&f, diags.length ? diags.data : "");
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&diags);
  StringBuffer_done(&src);
}

/// What may be between an annotation and its label.
static void testRows(void) {
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i)
    checkBody(kRows[i].body, kRows[i].errors);
  for (size_t i = 0; i < sizeof(kUnreached) / sizeof(kUnreached[0]); ++i)
    checkBody(kUnreached[i], NULL);
  TEST_PASS();
}

/// Parse a source and check its diagnostics.
///
/// \param src The source.
/// \param diags The expected diagnostics, Clang's.
static void checkText(const char *src, const char *diags) {
  printf("  source: %s\n", src);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src, &r, NULL);
  ParserFixture_expectDiags(&f, diags);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
}

/// An annotation outside of a `switch`, where the attribute itself is the place, and when the
/// others are reported.
static void testPlaces(void) {
#define OUTSIDE "fallthrough annotation is outside switch statement"
  checkText("void f(int x) { " ANNOTATION " }", "error 1:32 " OUTSIDE);
  // It does not stay on the statement.
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, "void f(int x) { " ANNOTATION " }", &r, BodyReader_countAndDump);
  TEST_ASSERT(strstr(r.text.data, "null") && !strstr(r.text.data, "attributed"), "it is dropped");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  checkText("void f(int x) { while (x) { " ANNOTATION " } }", "error 1:44 " OUTSIDE);
  checkText("void f(int x) { switch (x) { case 1: ; } " ANNOTATION " }", "error 1:57 " OUTSIDE);
  checkText(
      "void f(int x) { { __attribute__((fallthrough, __fallthrough__)); } }",
      "error 1:34 " OUTSIDE " / error 1:47 " OUTSIDE);
  // The first attribute of the statement is the place.
  checkText(
      "void f(int x) { switch (x) { case 0: __attribute__((__fallthrough__)) "
      "__attribute__((fallthrough)); } }",
      "error 1:38 " MISPLACED);
  // Another attribute that stays, before it.
  checkText(
      "void f(int x) { switch (x) { case 0: __attribute__((suppress(\"a\"), fallthrough)); "
      "x++; } }",
      "error 1:38 " MISPLACED);
  // After what waited and the end of the function; the next function comes after an error.
  checkText(
      "int f(int x) { switch (x) { case 0: " ANNOTATION
      " } x = x << 40; }"
      " int h(int x) { return x; x = x << 40; }",
      "warning 1:75 shift count >= width of type / "
      "warning 1:82 non-void function does not return a value / "
      "error 1:37 " MISPLACED " / warning 1:115 shift count >= width of type");
  // Not in a function with an error, nor after one.
  checkText(
      "void f(int x) { x = y; switch (x) { case 0: " ANNOTATION
      " } }"
      " void h(int x) { switch (x) { case 0: " ANNOTATION " } }",
      "error 1:21 use of undeclared identifier 'y'");
  TEST_PASS();
}

/// Parse a source of any size, and check that it has no diagnostic but \p errors errors, and the
/// time it takes.
///
/// \param what What it is, for the messages.
/// \param head What the source starts with.
/// \param part What is repeated 100,000 times, a format for its number.
/// \param middle What follows.
/// \param second What is repeated after that, as \p part; empty for nothing.
/// \param tail What it ends with.
/// \param errors The number of errors.
static void checkMany(
    const char *what,
    const char *head,
    const char *part,
    const char *middle,
    const char *second,
    const char *tail,
    unsigned errors) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  for (int i = 1; i <= 100000; ++i)
    StringBuffer_appendSprintf(&src, part, i);
  StringBuffer_append(&src, middle);
  for (int i = 1; *second && i <= 100000; ++i)
    StringBuffer_appendSprintf(&src, second, i);
  StringBuffer_append(&src, tail);
  ParserFixture f;
  BodyReader r;
  clock_t before = clock();
  BodyReader_parse(&f, src.data, &r, NULL);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  %s: %.3f s\n", what, seconds);
  TEST_ASSERT_INT_EQ(errors, TestSourceMgr_getDiagnosticCount(&f.pp.tsm), "the errors");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Bodies of any size.
static void testMany(void) {
  const char *head = "void f(int x) { switch (x) { case 0: ";
  const char *arm = "if (x) " ANNOTATION " else ";
  checkMany("a case after each", head, ANNOTATION " case %d: ;\n", "", "", " } }", 0);
  checkMany("one in each `else if`, many cases", head, arm, ";", " case %d: ;\n", " } }", 0);
  checkMany("one in each `else if`, no case", head, arm, "x = 1;", "", " x = 2; } }", 100000);
  checkMany("each after another", head, ANNOTATION "\n", "", "", "case 1: ; } }", 99999);
  checkMany("not reached", head, "return; " ANNOTATION " x = 1;\n", "", "", " } }", 0);
  TEST_PASS();
}

int test_sema_fallthrough_main(void) {
  testRows();
  testPlaces();
  testMany();
  return 0;
}
