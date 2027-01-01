/// \file test_sema_compare_warn.c
/// Unit tests of the warnings about comparisons whose result is always the same: what differs by
/// target, constants that subc does not know, and operands of any size in linear time, without
/// recursion. The forms are those of the FileCheck tests `tautological-*`.

#include "ParserFixture.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <time.h>

#define SEP " / "
#define RANGE(place, value, type, result)                                                      \
  "warning " place " result of comparison of constant " value " with expression of type " type \
  " is always " result
#define SELF(place, result) "warning " place " self-comparison always evaluates to " result
#define INEXACT(place, result, type)                              \
  "warning " place " floating-point comparison is always " result \
  "; constant cannot be represented exactly in type " type

/// The targets; `char` is unsigned on the second alone.
static const char *const kTargets[] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos"};
enum { TARGET_COUNT = sizeof(kTargets) / sizeof(kTargets[0]), AARCH64_LINUX = 1 };

/// Parse a source for a target and check its diagnostics.
///
/// \param target The target.
/// \param src The source.
/// \param diags The diagnostics.
static void check(const char *target, const char *src, const char *diags) {
  printf("  row: %s: %s\n", target, src);
  ParserFixture f;
  ParserFixture_init(&f, target, src);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, diags);
  ParserFixture_done(&f);
}

/// Whether `char` has a sign, and the types that are the same on each target.
static void testTargets(void) {
  static const char kChar[] = "void f(char c) { (void)(c == 200); (void)(c == -1); }";
  static const char kWide[] =
      "void f(long l, unsigned u) { (void)(l == 5000000000); (void)(u == 5000000000); }";
  static const char kEnum[] = "enum E { A } e; void f(void) { (void)(e == -1L); (void)(e < 0); }";
  static const char kQuad[] =
      "void f(__int128 v, unsigned long l) { (void)(l == (__int128)1 << 64); (void)(v == 1); }";
  for (unsigned i = 0; i < TARGET_COUNT; ++i) {
    check(
        kTargets[i],
        kChar,
        i == AARCH64_LINUX ? RANGE("1:45", "-1", "'char'", "false")
                           : RANGE("1:27", "200", "'char'", "false"));
    check(kTargets[i], kWide, RANGE("1:64", "5000000000", "'unsigned int'", "false"));
    check(kTargets[i], kEnum, RANGE("1:41", "-1", "'enum E'", "false"));
    check(kTargets[i], kQuad, RANGE("1:48", "18446744073709551616", "'unsigned long'", "false"));
  }
  TEST_PASS();
}

/// A constant for Clang that subc does not know is no reason for a warning: two constants give
/// none.
static void testUnknown(void) {
  for (unsigned i = 0; i < TARGET_COUNT; ++i) {
    // Whether the host does not have the values of `long double`.
    const Target *target = Target_find(StringRef_fromCString(kTargets[i]));
    bool isUnknown = !ConstFloat_canFold(target->longDoubleFormat);
    check(kTargets[i], "void f(void) { (void)((unsigned char)1.5L == 300); }", "");
    // Clang gives this one everywhere: 0.1L is not in `float`.
    check(
        kTargets[i],
        "void f(float x) { (void)(x == 0.1L); (void)(x == 0.5L); }",
        isUnknown ? "" : INEXACT("1:28", "false", "'float'"));
    // No integer constant expression, whatever its value: Clang gives this one everywhere.
    check(
        kTargets[i],
        "void f(void) { (void)((unsigned char)(long)(1.5L * 1.5L) == 300); }",
        isUnknown ? "" : RANGE("1:58", "300", "'unsigned char'", "false"));
    // A call of a library function is one, for Clang.
    check(
        kTargets[i],
        "unsigned long strlen(const char *); void f(void) {\n"
        "(void)((unsigned char)strlen(\"abc\") == 300); }",
        "");
    check(kTargets[i], "void f(void) { (void)((char)__builtin_strlen(\"abc\") == 300); }", "");
    // An operand of unknown value inside of one that is no constant.
    check(
        kTargets[i],
        "void f(int i) { (void)((unsigned char)(i + (int)1.5L) == 300); }",
        RANGE("1:55", "300", "'unsigned char'", "false"));
  }
  TEST_PASS();
}

/// Append a balanced tree of comparisons.
///
/// \param out Receives the text.
/// \param depth Its depth.
/// \param leaf A leaf, a comparison in parentheses.
static void appendBalanced(StringBuffer *out, unsigned depth, const char *leaf) {
  if (!depth) {
    StringBuffer_append(out, leaf);
    return;
  }
  StringBuffer_append(out, "(");
  appendBalanced(out, depth - 1, leaf);
  StringBuffer_append(out, " == ");
  appendBalanced(out, depth - 1, leaf);
  StringBuffer_append(out, ")");
}

/// Parse an expression in a function, and check the number of its warnings and the time it takes.
///
/// \param what What it is, for the messages.
/// \param dimensions Those of an array `m` that it uses; 0 if it does not.
/// \param expr The expression.
/// \param warnings The number of warnings.
static void checkTime(const char *what, int dimensions, const char *expr, size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(
      &src,
      "struct N { struct N *n, *a[2]; int v; } *p; int i, j; unsigned char c;\n"
      "struct { enum N1 { N } n; enum W { W = 0x1ffffffff } w; enum S { S = -1 } s; } e;\n");
  if (dimensions) {
    StringBuffer_append(&src, "int m");
    for (int i = 0; i < dimensions; ++i)
      StringBuffer_append(&src, "[1]");
    StringBuffer_append(&src, ";\n");
  }
  StringBuffer_append(&src, "void f(void) {\n(void)(");
  StringBuffer_append(&src, expr);
  StringBuffer_append(&src, ");\n}");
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

/// checkTime() of `head part part ... tail`, or of two of them compared.
///
/// \param what What it is, for the messages.
/// \param head What it starts with.
/// \param part What is repeated.
/// \param count How many times.
/// \param tail What it ends with.
/// \param tail2 With what the second operand ends; NULL if there is none.
/// \param warnings The number of warnings.
static void checkLong(
    const char *what,
    const char *head,
    const char *part,
    size_t count,
    const char *tail,
    const char *tail2,
    size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  for (int side = 0; side < (tail2 ? 2 : 1); ++side) {
    if (side)
      StringBuffer_append(&src, " == ");
    StringBuffer_append(&src, head);
    for (size_t i = 0; i < count; ++i)
      StringBuffer_append(&src, part);
    StringBuffer_append(&src, side ? tail2 : tail);
  }
  checkTime(what, 0, src.data, warnings);
  StringBuffer_done(&src);
}

/// Operands of 100,000 parts and more: nothing is walked for each comparison around it, and no part
/// needs a frame of the stack.
static void testLong(void) {
  enum { COUNT = 100000 };
  // The same operand twice, and two that differ only in the part that is compared last.
  checkLong("members", "p", "->n", COUNT, "", "", 1);
  checkLong("members of another", "p", "->n", COUNT, "->v", "->n->v", 0);
  checkLong("elements of members", "p", "->a[0]", COUNT, "", "", 0);
  StringBuffer src;
  StringBuffer_init(&src);
  for (int variant = 0; variant < 3; ++variant) {
    // An array of as many dimensions, whose first index is the one compared last.
    static const char *const kSame[] = {"[0]", "[i]", "[0]"};
    StringBuffer_clear(&src);
    for (int side = 0; side < 2; ++side) {
      StringBuffer_append(&src, side ? " == m" : "m");
      StringBuffer_append(&src, variant == 2 && side ? "[i]" : kSame[variant]);
      for (int i = 1; i < COUNT; ++i)
        StringBuffer_append(&src, kSame[variant]);
    }
    checkTime(
        variant == 0       ? "elements"
            : variant == 1 ? "elements of a variable index"
                           : "elements, another first one",
        COUNT,
        src.data,
        variant < 2);
  }
  StringBuffer_done(&src);
  // Fewer: Sema_checkArrayAccess() looks through all of them at each one.
  checkLong("`__extension__`s", "", "__extension__ ", COUNT / 10, "i", "i", 1);
  checkLong("sums", "", "i + ", COUNT, "i", "i", 0);
  // The comparisons are the operands of each other.
  checkLong("comparisons, to the left", "i == i", " == i", COUNT, "", NULL, 1);
  checkLong("comparisons, not the same", "i", " == j", COUNT, "", NULL, 0);
  checkLong("comparisons with a constant", "i", " == 1", COUNT, "", NULL, 0);
  checkLong("comparisons with a constant out of range", "i", " == 2", COUNT, "", NULL, COUNT - 1);
  checkLong("comparisons of constants", "1", " == 1", COUNT, "", NULL, 0);
  checkLong(
      "comparisons of a constant that does not fold",
      "1 / (i - i)",
      " == 2",
      COUNT,
      "",
      NULL,
      COUNT - 1);
  checkLong("comparisons of what has no value", "1 % 0", " == 2", COUNT, "", NULL, COUNT);
  checkLong("comparisons where nothing is evaluated", "0 && 1", " == 2", COUNT, "", NULL, 0);
  // The range of an operand, and comparisons in one.
  checkLong("a range of sums", "300000000000 == ", "i + ", COUNT, "i", NULL, 1);
  checkLong("a range of conversions", "300 == ", "(unsigned char)", COUNT, "i", NULL, 1);
  checkLong("a range of `?:`s", "300000000000 == (", "i ? i : ", COUNT, "i)", NULL, 1);
  checkLong("a range of `?:`s that are chosen", "300 == (", "0 ? i : ", COUNT, "c)", NULL, 0);
  // And one that `c` is modified more than once.
  checkLong("a range of assignments", "300 == (", "c = ", COUNT, "c)", NULL, 2);
  // Conversions between enumerations, each of which asks for the range of the assignment in it.
  checkLong(
      "conversions to a narrower enumeration", "", "e.n = e.w = ", COUNT / 2, "0", NULL, COUNT - 1);
  checkLong(
      "conversions of a sum", "", "e.s = i + e.w, e.n = e.s = ", COUNT / 2, "0", NULL, COUNT / 2);
  checkLong(
      "comparisons in the conditions of ranges",
      "",
      "i == 5000000000 ? i : ",
      COUNT / 2,
      "i",
      NULL,
      COUNT / 2);
  StringBuffer tree;
  StringBuffer_init(&tree);
  appendBalanced(&tree, 16, "(i == i)");
  checkTime("a balanced tree of comparisons of the same", 0, tree.data, 65536);
  StringBuffer_clear(&tree);
  appendBalanced(&tree, 16, "(c == 300)");
  checkTime("a balanced tree of constants out of range", 0, tree.data, 65536);
  StringBuffer_clear(&tree);
  appendBalanced(&tree, 16, "(1 == 1)");
  checkTime("a balanced tree of constants", 0, tree.data, 0);
  StringBuffer_done(&tree);
  TEST_PASS();
}

/// An operand compared with itself keeps its warning when the operand of a `sizeof` is built again,
/// and is then given once.
static void testBuiltAgain(void) {
  check(
      "x86_64-linux-gnu",
      "void f(int n) { (void)sizeof(int[n == n]); (void)sizeof(n == n); }",
      SELF("1:36", "true"));
  TEST_PASS();
}

/// A truth value compared with the argument of 20,000 macros in each other, in each of them: which
/// macro names the constant is looked for through a limited number.
static void testNest(void) {
  enum { DEPTH = 20000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "#define M1(x) ((i < 5) > x)\n");
  for (int k = 2; k <= DEPTH; ++k)
    StringBuffer_appendSprintf(&src, "#define M%d(x) M%d(x) + ((i < 5) > x)\n", k, k - 1);
  StringBuffer_appendSprintf(&src, "int f(int i) { return M%d(1); }", DEPTH);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  an argument of %d macros in each other: %.3f s\n", DEPTH, seconds);
  // Clang says nothing of a constant from a macro.
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

int test_sema_compare_warn_main(void) {
  testTargets();
  testUnknown();
  testBuiltAgain();
  testLong();
  testNest();
  return 0;
}
