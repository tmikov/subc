/// \file test_sema_flow_cond.c
/// Unit tests of what a condition is known to be before it runs: each rule of Clang's graph beside
/// what is nearest to it and is not decided, and a chain of any length in linear time.

#include "BodyReader.h"
#include "SemaFlow.h"

#include "test_common.h"

#include <time.h>

/// The most seconds a chain of 100,000 operators may take: asked anew at each of them it takes
/// 5,000,000,000 steps.
#define MAX_SECONDS TEST_MAX_SECONDS(3)

/// What the conditions are about.
#define CONTEXT                                                                              \
  "enum E { A, B, C }; enum F { X, Y = 7 };\n"                                               \
  "struct S { int m, k; int a[4]; struct { int an; }; struct S *next; };\n"                  \
  "int g(void); extern int ga[4]; static const int ci = 5, c0;\n"                            \
  "void f(int n, int m, unsigned u, long l, char c, _Bool b, double d, enum E e, int *ip,\n" \
  "    volatile int v, struct S s, struct S t, struct S *p, struct S *q) {\n"

/// A condition and what it is.
typedef struct CondRow {
  /// The condition.
  const char *text;
  /// What Clang's graph takes it for: which arm of an `if` on it it has a warning for.
  FlowTruth truth;
} CondRow;

// clang-format off
static const CondRow kRows[] = {
    // The evaluator, side effects ignored.
    {"n", FLOW_UNKNOWN},
    {"0", FLOW_FALSE},
    {"1", FLOW_TRUE},
    {"-1", FLOW_TRUE},
    {"3 - 3", FLOW_FALSE},
    {"0.0", FLOW_FALSE},
    {"0.5", FLOW_TRUE},
    {"\"s\"", FLOW_TRUE},
    {"ga", FLOW_TRUE},
    {"(void *)0", FLOW_FALSE},
    {"&n", FLOW_UNKNOWN},
    {"&ga[1]", FLOW_TRUE},
    {"&n == 0", FLOW_FALSE},
    {"&n ? 1 : 0", FLOW_TRUE},
    {"(long)&n", FLOW_UNKNOWN},
    {"(long)ga", FLOW_TRUE},
    {"(int[]){1}", FLOW_UNKNOWN},
    {"f", FLOW_TRUE},
    {"(n++, 0)", FLOW_FALSE},
    {"(g(), 5)", FLOW_TRUE},
    {"(n++, n)", FLOW_UNKNOWN},
    {"sizeof(int) == 4", FLOW_TRUE},
    {"sizeof(n++)", FLOW_TRUE},
    {"n = 0", FLOW_UNKNOWN},
    {"!0", FLOW_TRUE},
    {"!n", FLOW_UNKNOWN},
    {"!(n && 0)", FLOW_TRUE},
    {"(n && 0)", FLOW_FALSE},
    {"(n || 1)", FLOW_TRUE},
    {"(n && 0) ? 1 : 0", FLOW_FALSE},
    {"n ? 0 : 0", FLOW_UNKNOWN},
    {"0 ? n : 1", FLOW_TRUE},
    {"1 ? n : 1", FLOW_UNKNOWN},
    {"__builtin_constant_p(n)", FLOW_UNKNOWN},
    {"__builtin_constant_p(__builtin_constant_p(n))", FLOW_UNKNOWN},
    {"__builtin_constant_p(__builtin_constant_p(n) + 1)", FLOW_UNKNOWN},
    {"__builtin_constant_p(__builtin_constant_p(3))", FLOW_TRUE},
    {"__builtin_constant_p(n) * n", FLOW_UNKNOWN},
    {"__builtin_constant_p(n) & n", FLOW_UNKNOWN},
    {"__builtin_constant_p(n) * 0", FLOW_FALSE},
    {"__builtin_constant_p(n++) * n", FLOW_FALSE},
    {"__builtin_object_size(ga, 0) == 16", FLOW_TRUE},
    {"__builtin_object_size(ga, 0) != 16", FLOW_FALSE},
    {"__builtin_object_size((g(), ga), 0) != 16", FLOW_FALSE},
    {"__builtin_object_size(&s.k, 1) == 4", FLOW_TRUE},
    {"__builtin_object_size(p->a, 1) == 16", FLOW_TRUE},
    {"__builtin_object_size(p->a, 0)", FLOW_UNKNOWN},
    {"__builtin_object_size(p, 0)", FLOW_UNKNOWN},
    {"__builtin_object_size(ga + n, 0)", FLOW_UNKNOWN},
    {"__builtin_object_size(p++, 0)", FLOW_TRUE},
    {"__builtin_object_size(p++, 2)", FLOW_FALSE},
    {"n / 0", FLOW_UNKNOWN},
    {"1 / 0", FLOW_UNKNOWN},
    {"2147483647 + 1", FLOW_TRUE},
    {"(_Bool)4", FLOW_TRUE},
    {"(char)256", FLOW_FALSE},
    {"A", FLOW_FALSE},
    {"B", FLOW_TRUE},
    {"ci", FLOW_TRUE},
    {"+0", FLOW_FALSE},
    {"-n", FLOW_UNKNOWN},
    {"c0", FLOW_UNKNOWN},
    {"*&ci", FLOW_TRUE},
    {"n ?: 1", FLOW_UNKNOWN},
    {"0 ?: n", FLOW_UNKNOWN},
    {"1 ?: n", FLOW_TRUE},
    {"((n && 1) == 0)", FLOW_UNKNOWN},
    // `*` and `&`.
    {"n * 0", FLOW_FALSE},
    {"0 * n", FLOW_FALSE},
    {"n & 0", FLOW_FALSE},
    {"0 & n", FLOW_FALSE},
    {"n & A", FLOW_FALSE},
    {"n * (1 - 1)", FLOW_FALSE},
    {"n * 0L", FLOW_FALSE},
    {"n * 1", FLOW_UNKNOWN},
    {"n & 1", FLOW_UNKNOWN},
    {"(n * 0)", FLOW_UNKNOWN},
    {"(n & 0)", FLOW_UNKNOWN},
    {"n *= 0", FLOW_UNKNOWN},
    {"n &= 0", FLOW_UNKNOWN},
    {"d * 0", FLOW_UNKNOWN},
    {"n + 0", FLOW_UNKNOWN},
    {"n % 1", FLOW_UNKNOWN},
    {"n * (0, 0)", FLOW_FALSE},
    {"n++ * 0", FLOW_FALSE},
    {"n & (n * 0)", FLOW_UNKNOWN},
    {"n * 0 + 1", FLOW_UNKNOWN},
    // `&&` and `||` by their operands.
    {"n && 0", FLOW_FALSE},
    {"0 && n", FLOW_FALSE},
    {"n || 1", FLOW_TRUE},
    {"1 || n", FLOW_TRUE},
    {"n && 1", FLOW_UNKNOWN},
    {"1 && n", FLOW_UNKNOWN},
    {"n || 0", FLOW_UNKNOWN},
    {"0 || n", FLOW_UNKNOWN},
    {"1 && 1", FLOW_TRUE},
    {"1 && 0", FLOW_FALSE},
    {"0 || 0", FLOW_FALSE},
    {"0 || 2", FLOW_TRUE},
    {"n && m", FLOW_UNKNOWN},
    {"n || m", FLOW_UNKNOWN},
    {"n && m && 0", FLOW_FALSE},
    {"0 && n && m", FLOW_FALSE},
    {"n && 0 || m", FLOW_UNKNOWN},
    {"n && 0 || 1", FLOW_TRUE},
    {"(n && 0) || 0", FLOW_FALSE},
    {"n || m || 1", FLOW_TRUE},
    {"n || (m && 0)", FLOW_UNKNOWN},
    {"n || m && 0", FLOW_UNKNOWN},
    {"1 && (n || 1)", FLOW_TRUE},
    {"(1, 0) && n", FLOW_FALSE},
    {"g() && 0", FLOW_FALSE},
    {"n && (g(), 0)", FLOW_FALSE},
    // `x && !x`.
    {"n && !n", FLOW_FALSE},
    {"!n && n", FLOW_FALSE},
    {"n || !n", FLOW_TRUE},
    {"!n || n", FLOW_TRUE},
    {"(n) && !(n)", FLOW_FALSE},
    {"n && !m", FLOW_UNKNOWN},
    {"n && !!n", FLOW_UNKNOWN},
    {"!n && !n", FLOW_UNKNOWN},
    {"!!n && !n", FLOW_UNKNOWN},
    {"n + 1 && !(n + 1)", FLOW_UNKNOWN},
    {"g() && !g()", FLOW_UNKNOWN},
    {"s.m && !s.m", FLOW_FALSE},
    {"s.m && !s.k", FLOW_UNKNOWN},
    {"s.m && !t.m", FLOW_UNKNOWN},
    {"s.an && !s.an", FLOW_FALSE},
    {"p->m && !p->m", FLOW_FALSE},
    {"p->m && !q->m", FLOW_UNKNOWN},
    {"p->next->m && !p->next->m", FLOW_FALSE},
    {"p->next->m && !p->m", FLOW_UNKNOWN},
    {"p->next->m && !q->next->m", FLOW_UNKNOWN},
    {"(*p).m && !(*p).m", FLOW_UNKNOWN},
    {"ga[1] && !ga[1]", FLOW_FALSE},
    {"ga[1] && !ga[2]", FLOW_UNKNOWN},
    {"ga[1] && !ga[1L]", FLOW_FALSE},
    {"ga[1] && !ga[(1)]", FLOW_UNKNOWN},
    {"ga[n] && !ga[n]", FLOW_FALSE},
    {"ga[n] && !ga[m]", FLOW_UNKNOWN},
    {"ga[n] && !1[ga]", FLOW_UNKNOWN},
    {"1[ga] && !ga[1]", FLOW_FALSE},
    {"ga[1] && !1[ga]", FLOW_FALSE},
    {"ga[ga[n]] && !ga[ga[n]]", FLOW_FALSE},
    {"ga[ga[n]] && !ga[ga[m]]", FLOW_UNKNOWN},
    {"ga[A] && !ga[A]", FLOW_FALSE},
    {"ga[A] && !ga[B]", FLOW_UNKNOWN},
    {"ga[-1] && !ga[-1]", FLOW_UNKNOWN},
    {"s.a[2] && !s.a[2]", FLOW_FALSE},
    {"s.a[2] && !t.a[2]", FLOW_UNKNOWN},
    {"ip && !ip", FLOW_FALSE},
    {"*ip && !*ip", FLOW_UNKNOWN},
    {"c && !c", FLOW_UNKNOWN},
    {"(int)c && !c", FLOW_UNKNOWN},
    {"(char)n && !(char)n", FLOW_UNKNOWN},
    {"v && !v", FLOW_FALSE},
    {"b && !b", FLOW_UNKNOWN},
    {"d && !d", FLOW_FALSE},
    {"d || !d", FLOW_TRUE},
    {"p && !p", FLOW_FALSE},
    {"n && !n && m", FLOW_FALSE},
    {"m && n && !n", FLOW_UNKNOWN},
    // In parentheses it is the evaluator's, which has no such rule.
    {"m && (n && !n)", FLOW_UNKNOWN},
    {"m || (n || !n)", FLOW_UNKNOWN},
    {"!(n && !n)", FLOW_UNKNOWN},
    // Two comparisons with constants.
    {"n == 3 && n == 4", FLOW_FALSE},
    {"n == 3 && n == 3", FLOW_UNKNOWN},
    {"n != 3 || n != 4", FLOW_TRUE},
    {"n != 3 || n != 3", FLOW_UNKNOWN},
    {"n < 3 && n > 5", FLOW_FALSE},
    {"n > 5 && n < 3", FLOW_FALSE},
    {"n > 3 && n < 5", FLOW_UNKNOWN},
    {"n > 3 && n < 4", FLOW_FALSE},
    {"n > 3 || n < 5", FLOW_TRUE},
    {"n > 5 || n < 3", FLOW_UNKNOWN},
    {"n >= 3 || n < 3", FLOW_TRUE},
    {"n >= 3 || n <= 3", FLOW_TRUE},
    {"n >= 3 && n < 3", FLOW_FALSE},
    {"3 < n && n < 3", FLOW_FALSE},
    {"3 > n || 3 <= n", FLOW_TRUE},
    {"3 == n && 4 == n", FLOW_FALSE},
    {"n == 3 && m == 4", FLOW_UNKNOWN},
    {"n == 3 && 4 == n", FLOW_FALSE},
    {"(n == 3) && ((n) == 4)", FLOW_FALSE},
    {"n == -3 && n == 4", FLOW_FALSE},
    {"n == 3 && n == (4)", FLOW_FALSE},
    {"n == 3 && n == -(4)", FLOW_UNKNOWN},
    {"n == 3 && n == (-4)", FLOW_FALSE},
    {"n == 3 && n == - -4", FLOW_UNKNOWN},
    {"n == 3 && n == +4", FLOW_UNKNOWN},
    {"n == 3 && n == ~4", FLOW_UNKNOWN},
    {"n == 3 && n == 'a'", FLOW_UNKNOWN},
    {"n == 3 && n == (int)4L", FLOW_FALSE},
    {"n == 3 && n == (int)(4L)", FLOW_UNKNOWN},
    {"n == 3 && n == (char)4", FLOW_UNKNOWN},
    {"n == 3 && n == 2 + 2", FLOW_UNKNOWN},
    {"n == 3 && n == A", FLOW_UNKNOWN},
    {"n == A && n == B", FLOW_FALSE},
    {"e == A && e == B", FLOW_FALSE},
    {"e == A && e == Y", FLOW_UNKNOWN},
    {"e == A && e == (B)", FLOW_FALSE},
    {"e == (int)A && e == B", FLOW_UNKNOWN},
    {"u == 3 && u == 4", FLOW_FALSE},
    {"u == 3u && u == 4u", FLOW_FALSE},
    {"u == 3 && u == 4u", FLOW_FALSE},
    {"l == 3 && l == 4", FLOW_FALSE},
    {"l == 3L && l == 4", FLOW_FALSE},
    {"c == 3 && c == 4", FLOW_FALSE},
    {"u < 0 && u > 5", FLOW_FALSE},
    {"u > 5 || u <= 5", FLOW_TRUE},
    {"u >= 0 || u == 3", FLOW_TRUE},
    // As values without a sign.
    {"u > 0x80000000u && u < 5u", FLOW_FALSE},
    {"u < 0x80000000u || u > 5u", FLOW_TRUE},
    {"n < -2147483647 && n == 4", FLOW_FALSE},
    {"n > 2147483647 && n < 5", FLOW_FALSE},
    {"n == 2147483647 && n == 5", FLOW_FALSE},
    {"n <= 2147483647 || n == 5", FLOW_TRUE},
    {"n < 0x80000000 && n > 0x80000001", FLOW_FALSE},
    {"ga[1] == 3 && ga[1] == 4", FLOW_FALSE},
    {"s.m == 3 && s.m == 4", FLOW_FALSE},
    {"p->m == 3 && p->m == 4", FLOW_FALSE},
    {"g() == 3 && g() == 4", FLOW_UNKNOWN},
    {"n + 1 == 3 && n + 1 == 4", FLOW_UNKNOWN},
    {"n == 3 && !n", FLOW_UNKNOWN},
    {"d == 3 && d == 4", FLOW_UNKNOWN},
    {"1 == 3 && n == 3", FLOW_FALSE},
    {"n == 3 && n == 4 && m", FLOW_FALSE},
    {"m && n == 3 && n == 4", FLOW_UNKNOWN},
    {"n == 3 || n == 4", FLOW_UNKNOWN},
    {"p == 0 && p == 1", FLOW_UNKNOWN},
    {"n % 2 == 0 && n == 3", FLOW_UNKNOWN},
    // `==` and `!=`.
    {"(n & 8) == 4", FLOW_FALSE},
    {"(n & 8) != 4", FLOW_TRUE},
    {"4 == (n & 8)", FLOW_FALSE},
    {"(8 & n) == 4", FLOW_FALSE},
    {"(n & 8) == 8", FLOW_UNKNOWN},
    {"(n & 8) == 0", FLOW_UNKNOWN},
    {"(n & 12) == 4", FLOW_UNKNOWN},
    {"(n | 8) == 4", FLOW_FALSE},
    {"(n | 8) != 4", FLOW_TRUE},
    {"(n | 8) == 12", FLOW_UNKNOWN},
    {"(n | 8) == 0", FLOW_FALSE},
    {"(n | 8) == 8", FLOW_UNKNOWN},
    {"(n & -8) == -4", FLOW_FALSE},
    {"(n & ~7) == 4", FLOW_FALSE},
    {"(n & 8) == -(4)", FLOW_FALSE},
    {"(n & 8) == !5", FLOW_UNKNOWN},
    {"(n & !5) == 1", FLOW_FALSE},
    {"(n & 8) == 4L", FLOW_UNKNOWN},
    {"(l & 8) == 4", FLOW_UNKNOWN},
    {"(l & 8L) == 4L", FLOW_FALSE},
    {"(l & 8L) == 4", FLOW_UNKNOWN},
    {"(n & A) == 4", FLOW_UNKNOWN},
    {"(n & 8) == B", FLOW_UNKNOWN},
    {"(n & 'a') == 2", FLOW_UNKNOWN},
    {"(n & m) == 4", FLOW_UNKNOWN},
    {"(n ^ 8) == 4", FLOW_UNKNOWN},
    {"(n < m) == 2", FLOW_FALSE},
    {"(n < m) != 2", FLOW_TRUE},
    {"2 == (n < m)", FLOW_FALSE},
    {"(n < m) == 1", FLOW_UNKNOWN},
    {"(n < m) == 0", FLOW_UNKNOWN},
    {"(n < m) == -1", FLOW_FALSE},
    {"(n < m) == (2)", FLOW_FALSE},
    {"(n < m) == 'a'", FLOW_UNKNOWN},
    {"(n < m) == B", FLOW_UNKNOWN},
    {"!n == 2", FLOW_FALSE},
    {"b == 2", FLOW_FALSE},
    {"(b & 1) == 2", FLOW_FALSE},
    {"(b | 1) == 2", FLOW_FALSE},
    {"(n && m) == 2", FLOW_FALSE},
    {"(n < m) == 2u", FLOW_FALSE},
    {"(n < m) == 2L", FLOW_FALSE},
    {"((n < m) == 2)", FLOW_UNKNOWN},
    {"n == 2", FLOW_UNKNOWN},
    {"n == n", FLOW_UNKNOWN},
    // `<`, `>`, `<=`, `>=`.
    {"(n < m) < 2", FLOW_TRUE},
    {"(n < m) <= 2", FLOW_TRUE},
    {"(n < m) > 2", FLOW_FALSE},
    {"(n < m) >= 2", FLOW_FALSE},
    {"2 > (n < m)", FLOW_TRUE},
    {"2 >= (n < m)", FLOW_TRUE},
    {"2 < (n < m)", FLOW_FALSE},
    {"2 <= (n < m)", FLOW_FALSE},
    {"(n < m) < 1", FLOW_UNKNOWN},
    {"(n < m) > 0", FLOW_UNKNOWN},
    {"(n < m) > -1", FLOW_UNKNOWN},
    {"(n < m) < -2", FLOW_UNKNOWN},
    {"(n < m) < 'a'", FLOW_UNKNOWN},
    {"(n < m) < 0xffffffff", FLOW_TRUE},
    {"b < 2", FLOW_TRUE},
    {"b < (2)", FLOW_TRUE},
    {"b < 2L", FLOW_TRUE},
    {"!n > 5", FLOW_FALSE},
    {"n < 2", FLOW_UNKNOWN},
    {"((n < m) < 2)", FLOW_UNKNOWN},
    {"u < 0", FLOW_UNKNOWN},
    {"u >= 0", FLOW_UNKNOWN},
    {"n < n", FLOW_UNKNOWN},
    // `|`.
    {"n | 1", FLOW_TRUE},
    {"1 | n", FLOW_TRUE},
    {"n | 0", FLOW_UNKNOWN},
    {"n | A", FLOW_UNKNOWN},
    {"n | B", FLOW_TRUE},
    {"n | -1", FLOW_TRUE},
    {"n | - -1", FLOW_UNKNOWN},
    {"n | (1)", FLOW_TRUE},
    {"n | 1L", FLOW_TRUE},
    {"n | (int)1L", FLOW_TRUE},
    {"n | 'a'", FLOW_UNKNOWN},
    {"n | m", FLOW_UNKNOWN},
    {"n | 2 + 1", FLOW_UNKNOWN},
    {"(n | 1)", FLOW_UNKNOWN},
    {"1 | 2", FLOW_TRUE},
    {"0 | 0", FLOW_FALSE},
    {"n | m | 1", FLOW_TRUE},
    {"n | 1 | m", FLOW_UNKNOWN},
    {"n |= 1", FLOW_UNKNOWN},
    {"n ^ 1", FLOW_UNKNOWN},
    // A constant for Clang whose value subc does not know.
    {"__builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(n)", FLOW_UNKNOWN},
    {"!__builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"(n++, __builtin_bitreverse8(1))", FLOW_NOT_COMPUTED},
    {"4.0 * __builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"n + __builtin_bitreverse8(1)", FLOW_UNKNOWN},
    {"n * __builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(1) & n", FLOW_NOT_COMPUTED},
    {"d * __builtin_bitreverse8(1)", FLOW_UNKNOWN},
    {"0 * __builtin_bitreverse8(1)", FLOW_FALSE},
    {"n | __builtin_bitreverse8(1)", FLOW_UNKNOWN},
    {"__builtin_bitreverse8(1) && n", FLOW_NOT_COMPUTED},
    {"n && __builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(1) && 1", FLOW_NOT_COMPUTED},
    {"1 && __builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(1) && 0", FLOW_FALSE},
    {"0 && __builtin_bitreverse8(1)", FLOW_FALSE},
    {"__builtin_bitreverse8(1) || 0", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(1) || n", FLOW_NOT_COMPUTED},
    {"n || __builtin_bitreverse8(1)", FLOW_NOT_COMPUTED},
    {"__builtin_bitreverse8(1) || 1", FLOW_TRUE},
    {"1 || __builtin_bitreverse8(1)", FLOW_TRUE},
    {"__builtin_object_size(ga, __builtin_bitreverse8(0))", FLOW_NOT_COMPUTED},
    {"__builtin_object_size(p++, __builtin_bitreverse8(0))", FLOW_NOT_COMPUTED},
    {"__builtin_object_size(p, __builtin_bitreverse8(0))", FLOW_UNKNOWN},
};
// clang-format on

/// The number of rows.
#define ROW_COUNT (sizeof(kRows) / sizeof(kRows[0]))

/// \param truth What a condition is.
/// \return its name.
static const char *nameOf(FlowTruth truth) {
  return truth == FLOW_TRUE ? "true" : truth == FLOW_FALSE ? "false" : "unknown";
}

/// What the conditions of the `if`s of a body are, in their order.
static FlowTruth gFound[ROW_COUNT];
/// How many they are.
static size_t gFoundCount;

/// Ask what the condition of each `if` in a body is (a BodyReader::read).
static void askConditions(BodyReader *r, Stmt *body) {
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *st = body->u.compound.items[i];
    TEST_ASSERT(st->kind == STMT_IF && gFoundCount < ROW_COUNT, "an if");
    gFound[gFoundCount++] = Sema_conditionTruth(r->sema, st->u.ifElse.cond);
  }
}

/// Each rule and its nearest exceptions.
static void testRules(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, CONTEXT);
  for (size_t i = 0; i < ROW_COUNT; ++i)
    StringBuffer_appendSprintf(&src, "if (%s) ;\n", kRows[i].text);
  StringBuffer_append(&src, "}\n");
  ParserFixture f;
  BodyReader r;
  gFoundCount = 0;
  BodyReader_parse(&f, src.data, &r, askConditions);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(gFoundCount == ROW_COUNT, "every condition");
  bool ok = true;
  for (size_t i = 0; i < gFoundCount; ++i) {
    if (gFound[i] != kRows[i].truth) {
      printf("  %s: %s, expected %s\n", kRows[i].text, nameOf(gFound[i]), nameOf(kRows[i].truth));
      ok = false;
    }
  }
  TEST_ASSERT(ok, "each condition is what it is for Clang");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// Ask what the one `if` of a body has as its condition (a BodyReader::read).
static void askOne(BodyReader *r, Stmt *body) {
  clock_t before = clock();
  gFound[0] = Sema_conditionTruth(r->sema, body->u.compound.items[0]->u.ifElse.cond);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  a chain: %.3f s\n", seconds);
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
}

/// Check a condition of 100,000 operators.
///
/// \param term An operand and the operator after it.
/// \param last The last operand.
/// \param truth What the condition is.
static void checkLong(const char *term, const char *last, FlowTruth truth) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, CONTEXT "if (");
  for (int i = 0; i < 100000; ++i)
    StringBuffer_append(&src, term);
  StringBuffer_appendSprintf(&src, "%s) ; }\n", last);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, askOne);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(gFound[0] == truth, "what the whole chain is");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Chains of any length.
static void testLong(void) {
  checkLong("n && ", "m", FLOW_UNKNOWN);
  checkLong("n && ", "0", FLOW_FALSE);
  checkLong("1 && ", "2", FLOW_TRUE);
  checkLong("n && m || ", "1", FLOW_TRUE);
  checkLong("n || 0 && ", "m", FLOW_UNKNOWN);
  TEST_PASS();
}

int test_sema_flow_cond_main(void) {
  testRules();
  testLong();
  return 0;
}
