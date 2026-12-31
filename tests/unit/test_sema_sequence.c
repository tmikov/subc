/// \file test_sema_sequence.c
/// Unit tests of the warnings about modifications that are not sequenced (SemaSequence.c): which
/// expressions are looked at, what is said where a constant is not known or code does not run, and
/// the time that long expressions take. What Clang says of each form is in unsequenced.check.c.

#include "BodyReader.h"
#include "StringBuffer.h"

#include "test_common.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

/// The descriptions of diagnostics.
#define TWICE(place) "warning " place " multiple unsequenced modifications to 'i'"
#define USED(place) "warning " place " unsequenced modification and access to 'i'"
#define SEP " / "

/// Check that nothing of an expression is left in the working memory.
///
/// \param f The fixture.
static void expectEmpty(ParserFixture *f) {
  for (int i = 0; i < SEQUENCE_BUFFER_COUNT; ++i)
    TEST_ASSERT(f->sema.sequence_[i].used == 0, "the working memory is empty");
}

/// Parse a source for a target and check its diagnostics.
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
  expectEmpty(&f);
  ParserFixture_done(&f);
}

/// A BodyReader::read: write for each statement that is an expression whether it is marked as one
/// that modifies an object.
///
/// \param r The reader.
/// \param body The body.
static void readMarks(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *stmt;
  bool entering;
  while (StmtWalk_next(&w, &stmt, &entering)) {
    if (entering && stmt->kind == STMT_EXPR)
      StringBuffer_append(
          &r->text, Expr_hasFlag(stmt->u.expr.expr, EXPR_FLAG_MODIFIES) ? "M" : "-");
  }
  StmtWalk_done(&w);
}

/// EXPR_FLAG_MODIFIES, which says what is looked at.
static void testMarks(void) {
  static const struct {
    /// Statements.
    const char *stmts;
    /// The mark of each: `M` or `-`.
    const char *marks;
  } kRows[] = {
      {"i = 1; i += 1; i++; ++i; i--; --i; (i) = 1; (__extension__ (i))++;", "MMMMMMMM"},
      {"i; -i; i + 1; f(i); &i; (void)0;", "------"},
      {"*a = 1; a[i] = 1; s.m = 1; s.m++; ++*a; p->m;", "------"},
      {"*a++; a[i++] = 1; s.m = i++; (i++, &s)->m; a[i = 1];", "MMMMM"},
      {"-i++; (i++); i++ + 1; 1 + i++; i ? i++ : 0; i ? 0 : i++; i++ ? 0 : 0; i++ ?: 1;",
       "MMMMMMMM"},
      {"f(i++); g[i++](1); (void)i++; (long)i++; i && i++; i++, 1;", "MMMMMM"},
      {"_Generic(1, int: i++, default: 1); _Generic(1, int: 1, default: i++);", "M-"},
      {"_Generic(i++, int: 1);", "-"},
      {"__builtin_choose_expr(1, i++, 1); __builtin_choose_expr(0, i++, 1);", "M-"},
      {"(struct S){ i++ }; (struct S){ i };", "M-"},
      {"(struct S){ .m = (i = 1) }; (int[2][1]){ { 1 }, { i-- } };", "MM"},
      {"(int[2]){ [0 ... 1] = i++ }; (int){ i++ }; __builtin_va_arg(*(i++, &ap), int);", "MMM"},
      {"sizeof(i++); sizeof(int[i++]); _Alignof(int); __builtin_offsetof(struct S, m);", "----"},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "struct S { int m; } *p; int f(int), (*g[2])(int); void t(int i, int *a, struct S s, "
        "struct S *p, __builtin_va_list ap) { %s }",
        kRows[i].stmts);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, readMarks);
    printf("  %s: %s\n", kRows[i].stmts, r.text.data);
    TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
    TEST_ASSERT(strcmp(r.text.data, kRows[i].marks) == 0, "the marks");
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Nothing is said that depends on a constant that subc does not know, and all that does not.
static void testUnknown(void) {
  static const struct {
    /// The expression, `U` a constant that is not known.
    const char *expr;
    /// The column of the warning in it, 0 if there is none.
    int used;
  } kRows[] = {
      {"(U ? i++ : 0) + i", 0},
      {"(U ? 0 : i++) + i", 0},
      {"(U ? i++ : i++) + i", 0},
      {"(U && i++) + i", 0},
      {"(U || i++) + i", 0},
      {"U && i++ + i", 0},
      {"(j = (U ? i++ : 0, 1)) + i", 0},
      {"(U ? i : 0) + i++", 0},
      // One of the two: which one is not known.
      {"(U ? i : 0) + i++ + i++", 0},
      {"i++ + (U ? i : 0) + i++", 0},
      // Before it, after it and beside it.
      {"i++ + i + (U ? i : 0)", 2},
      {"(U ? 1 : 0) + i++ + i", 16},
      {"(U, i++) + i", 6},
      {"(j = i++ + i, U ? 1 : 0)", 7},
      {"(U ? i++ : 0, i++) + (i++, 1)", 0},
      // What is certain replaces what is sequenced before it.
      {"(j = U ? i : 0), j = i++ + i", 23},
      // Whatever it is, the right operand runs.
      {"((U && 0) || i++) + i", 15},
      {"((U || 1) && i++) + i", 15},
      // The value is known, but not whether Clang asks for it.
      {"((U && 0) && i++) + i", 0},
      {"((U || 1) || i++) + i", 0},
      {"((U && 0) ? i++ : 0) + i", 0},
      {"((U && 0) ? i : 0) + i++ + i++", 0},
      // One without a value says that both run.
      {"((U + j) ? i++ : 0) + i", 13},
      {"((j && U) || i++) + i", 15},
  };
  static const char *const kUnknown[] = {"1.5L", "__builtin_bitreverse8(1)"};
  // After an error all that waits is given, wherever it is.
  static const char *const kEnds[] = {"", "\nbad;"};
  for (size_t i = 0; i < 4 * sizeof(kRows) / sizeof(kRows[0]); ++i) {
    const char *expr = kRows[i / 4].expr;
    StringBuffer src, want;
    StringBuffer_init(&src);
    StringBuffer_init(&want);
    StringBuffer_appendSprintf(
        &src,
        "void f(int i, int j, int k) {\nk =\n#define U %s\n%s;%s\n}",
        kUnknown[i % 2],
        expr,
        kEnds[i / 2 % 2]);
    if (i / 2 % 2)
      StringBuffer_append(&want, "error 5:1 use of undeclared identifier 'bad'");
    if (kRows[i / 4].used)
      StringBuffer_appendSprintf(
          &want,
          "%swarning 4:%d unsequenced modification and access to 'i'",
          want.length ? " / " : "",
          kRows[i / 4].used);
    ParserFixture f;
    ParserFixture_init(&f, UNKNOWN_LONG_DOUBLE_TARGET, src.data);
    ParserFixture_parse(&f);
    printf("  row: %s\n", expr);
    ParserFixture_expectDiags(&f, want.data);
    ParserFixture_done(&f);
    StringBuffer_done(&want);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Where the code does not run, after an error, and in an operand that is built again.
static void testPlaces(void) {
  static const char kTarget[] = "x86_64-linux-gnu";
  check(kTarget, "void f(int i) { if (0) i = i++; i = i++; }", TWICE("1:38"));
  check(kTarget, "void f(int i) { return; i = i++; }", "");
  // One of the two alone.
  check(kTarget, "_Noreturn int d(void); void f(int i) { i = (i = 1) + (d(), i); }", "");
  // It may run: subc does not know.
  check(kTarget, "void f(int i) { if (__builtin_bitreverse8(1)) i = i++; }", "");
  // An error in the expression, and one after it: then the place does not matter.
  check(
      kTarget,
      "void f(int i) { i = i++ + bad; i = i++; }",
      "error 1:27 use of undeclared identifier 'bad'" SEP TWICE("1:37"));
  check(
      kTarget,
      "void f(int i) { if (0) i = i++; bad; }",
      "error 1:33 use of undeclared identifier 'bad'" SEP TWICE("1:29"));
  check(
      kTarget,
      "void f(int i) { i = i++ + (int)sizeof(bad); int a[2] = { i++, i, bad }; }",
      "error 1:39 use of undeclared identifier 'bad'" SEP
      "error 1:66 use of undeclared identifier 'bad'");
  // Also one that nothing depends on.
  check(
      kTarget,
      "void f(int i) { i = i++ + __builtin_choose_expr(1, 1, bad); }",
      "error 1:55 use of undeclared identifier 'bad'");
  check(
      kTarget,
      "int g(int); void f(int i) { int a[3] = { i++, i, __builtin_choose_expr(1, 1, g()) }; }",
      "error 1:80 too few arguments to function call, expected 1, have 0 / "
      "note 1:5 'g' declared here");
  // Once, though the bound is checked twice.
  check(kTarget, "void f(int i) { (void)sizeof(int[i++ + i]); }", USED("1:35"));
  check(kTarget, "void f(int i) { (void)sizeof(int[sizeof(int[i++ + i])]); }", USED("1:46"));
  check(
      kTarget,
      "void f(int i) { (void)sizeof(i++ + i); }",
      "warning 1:29 expression with side effects has no effect in an unevaluated context");
  // At file scope, where nothing waits.
  check(kTarget, "int i; int k = sizeof(int) ? 1 : i++ + i;", "");
  TEST_PASS();
}

/// Parse a function, and check the number of its warnings about modifications that are not
/// sequenced and the time it takes.
///
/// \param what What it is, for the messages.
/// \param body The body.
/// \param warnings The number of warnings.
static void checkTime(const char *what, const char *body, size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int i, int j) {\n");
  StringBuffer_append(&src, body);
  StringBuffer_append(&src, ";\n}");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = 0;
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(&f.pp.tsm); ++i)
    given += TestSourceMgr_getDiagnostic(&f.pp.tsm, i)->warningId == WARN_UNSEQUENCED;
  printf("  %s: %zu warnings, %.3f s\n", what, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == warnings, "the warnings of Clang");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  expectEmpty(&f);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// checkTime() of `head part part ... tail`.
///
/// \param what What it is, for the messages.
/// \param head What it starts with.
/// \param part What is repeated.
/// \param count How many times.
/// \param tail What it ends with.
/// \param warnings The number of warnings.
static void checkLong(
    const char *what,
    const char *head,
    const char *part,
    size_t count,
    const char *tail,
    size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  for (size_t i = 0; i < count; ++i)
    StringBuffer_append(&src, part);
  StringBuffer_append(&src, tail);
  checkTime(what, src.data, warnings);
  StringBuffer_done(&src);
}

/// Append a balanced tree of an operator.
///
/// \param out Receives the text.
/// \param depth Its depth.
/// \param op The operator.
/// \param leaf A leaf.
static void appendBalanced(StringBuffer *out, unsigned depth, const char *op, const char *leaf) {
  if (!depth) {
    StringBuffer_append(out, leaf);
    return;
  }
  StringBuffer_append(out, "(");
  appendBalanced(out, depth - 1, op, leaf);
  StringBuffer_append(out, op);
  appendBalanced(out, depth - 1, op, leaf);
  StringBuffer_append(out, ")");
}

/// Expressions of 100,000 parts and more: the time is linear, but for a logarithm, and no part
/// needs a frame of the stack.
static void testLong(void) {
  enum { COUNT = 100000, DEPTH = 17 };
  checkLong("a sum of modifications", "", "i++ + ", COUNT, "i++", 1);
  checkLong("a sum of uses", "i = i++ + ", "i + ", COUNT, "i", 1);
  checkLong("assignments", "", "i = ", COUNT, "0", 1);
  checkLong("compound assignments", "", "i += ", COUNT, "0", 1);
  // Regions in each other to the left and to the right, and what is noted in all of them.
  checkLong("commas", "i++", ", i++", COUNT, "", 0);
  checkLong("commas, then a use", "i = (i++", ", i++", COUNT, ") + i", 1);
  checkLong("`&&`s", "i++", " && i++", COUNT, "", 0);
  checkLong("`||`s with a sum", "i", " || (i++, 1) + j", COUNT / 2, "", 0);
  checkLong("`?:`s", "(void)(", "i++ ? i++ : ", COUNT, "i++)", 0);
  checkLong("`?:`s around a conflict", "(void)(", "i++ ? j : ", COUNT, "i++ + i)", 1);
  checkLong("`?:`s with a conflict around", "(void)(i++ + (", "i ? j : ", COUNT, "i))", 1);
  // Each constant is evaluated once, not again for each operator around it.
  checkLong("`&&`s of constants", "(void)(i = (1", " && 1", COUNT, " && i++))", 1);
  checkLong("`||`s of constants", "(void)(i = (0", " || 0", COUNT, " || i++))", 1);
  checkLong("`?:`s of constants", "(void)(i = (", "0 ? i : ", COUNT, "i++))", 1);
  checkLong(
      "`&&`s of a constant that is not known",
      "(void)(i = (1",
      " && __builtin_bitreverse8(1)",
      COUNT,
      " && i++))",
      0);
  checkLong("`&&`s without a value", "(void)(i = (j", " && j", COUNT, " && i++))", 1);
  static const struct {
    /// The operator and a leaf.
    const char *op, *leaf;
    /// The number of warnings.
    size_t warnings;
  } kTrees[] = {
      {" + ", "i++", 1},
      {", ", "i++", 0},
      {" && ", "i++", 0},
      {" && ", "1", 0},
      {" ?: ", "i++", 0}};
  for (size_t i = 0; i < sizeof(kTrees) / sizeof(kTrees[0]); ++i) {
    StringBuffer tree;
    StringBuffer_init(&tree);
    StringBuffer_append(&tree, "(void)(j++, ");
    appendBalanced(&tree, DEPTH - 1, kTrees[i].op, kTrees[i].leaf);
    StringBuffer_append(&tree, ")");
    checkTime(kTrees[i].op, tree.data, kTrees[i].warnings);
    StringBuffer_done(&tree);
  }
  TEST_PASS();
}

/// Many objects in one expression, and then many expressions of few.
static void testObjects(void) {
  enum { COUNT = 40000, STATEMENTS = 5000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int v0");
  for (int i = 1; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, ", v%d", i);
  StringBuffer_append(&src, ";\ni = 0");
  for (int i = 0; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, " + v%d++", i);
  for (int i = 0; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, " + v%d", i);
  // The first object, found again among ten.
  for (int i = 0; i < STATEMENTS; ++i)
    StringBuffer_append(&src, ";\n(void)(v0++ + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v0)");
  checkTime("objects", src.data, COUNT + STATEMENTS);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// The elements of GNU ranges, which share one initializer: it is walked a few times, whatever the
/// number of elements and of the places that are left of the range.
static void testRanges(void) {
  enum { COUNT = 50000, LEVELS = 40, TERMS = 5000 };
  checkTime("a long range", "int a[] = { [0 ... 99999999] = i++ }", 1);
  checkTime("one run of it", "int a[] = { [0 ... 99999999] = i++, [0] = 0, [1] = 0 }", 1);
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int a[] = { [0 ... 999999] = i++ + (j");
  for (int i = 0; i < TERMS; ++i)
    StringBuffer_append(&src, " + j");
  StringBuffer_append(&src, ")");
  for (int i = 0; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, ", [%d] = 0", 2 * i);
  StringBuffer_append(&src, " }");
  checkTime("a range in many parts", src.data, 1);
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "char a");
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&src, "[2]");
  StringBuffer_append(&src, " = { ");
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&src, "[0 ... 1]");
  StringBuffer_append(&src, " = i++ }");
  checkTime("ranges in ranges", src.data, 1);
  StringBuffer_done(&src);
  TEST_PASS();
}

int test_sema_sequence_main(void) {
  testMarks();
  testUnknown();
  testPlaces();
  testLong();
  testObjects();
  testRanges();
  return 0;
}
