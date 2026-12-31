/// \file test_sema_return_address.c
/// Unit tests of the warnings about the address of a local object that a function returns: what is
/// left out where nothing would be printed, and that the work is linear in the source and in what
/// is printed, without recursion, however the constant objects lead to one another. The forms are
/// those of the FileCheck test `return-stack-address`.

#include "ParserFixture.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <time.h>

/// A function that is read: its source, in parts that are repeated.
typedef struct LongSource {
  /// The text.
  StringBuffer text;
} LongSource;

/// Append a text a number of times, each `#` in it replaced by the number of the time and each `@`
/// by the one before.
///
/// \param src The source.
/// \param part The text.
/// \param first The first number.
/// \param count How many times.
static void repeat(LongSource *src, const char *part, unsigned first, unsigned count) {
  for (unsigned i = first; i < first + count; ++i) {
    for (const char *p = part; *p; ++p) {
      if (*p == '#' || *p == '@')
        StringBuffer_appendSprintf(&src->text, "%u", *p == '#' ? i : i - 1);
      else
        StringBuffer_appendSequence(&src->text, p, p + 1);
    }
  }
}

/// Begin a function whose text starts so.
///
/// \param src The source.
/// \param head Its start.
static void start(LongSource *src, const char *head) {
  StringBuffer_init(&src->text);
  StringBuffer_append(&src->text, head);
}

/// End a function, parse it, and check the number of its diagnostics and the time.
///
/// \param src The source, given back.
/// \param what What it is, for the messages.
/// \param tail The end of the function.
/// \param ignoreWarnings Whether warnings are not reported (-w).
/// \param diags The number of warnings and notes.
static void
check(LongSource *src, const char *what, const char *tail, bool ignoreWarnings, size_t diags) {
  StringBuffer_append(&src->text, tail);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src->text.data);
  SourceMgr_setIgnoreAllWarnings(&f.pp.tsm.sm, ignoreWarnings);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  size_t given = TestSourceMgr_getDiagnosticCount(&f.pp.tsm);
  printf("  %s: %zu warnings and notes, %.3f s\n", what, given, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == diags, "the warnings of Clang");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src->text);
}

/// A value of any size.
static void testLongValues(void) {
  LongSource s;
  start(&s, "int *f(void) { int x[2]; return x");
  repeat(&s, "+1", 0, 100000);
  check(&s, "operators", ";}", false, 1);

  start(&s, "int *f(int *p) { return p");
  repeat(&s, "+1", 0, 100000);
  check(&s, "operators, no address", ";}", false, 0);

  start(&s, "int *f(int i) { int x; return ");
  repeat(&s, "i ? &x : ", 0, 50000);
  check(&s, "arms", "&x;}", false, 50001);

  start(&s, "int *f(void) { int x; return ");
  repeat(&s, "&*", 0, 50000);
  check(&s, "addresses", "&x;}", false, 1);

  start(&s, "int *f(void) { int x; int *const a[] = {");
  repeat(&s, "&x,", 0, 100000);
  check(&s, "elements", "}; return a[0];}", false, 200000);

  start(&s, "int *f(void) { static int x; int *const a[] = {");
  repeat(&s, "&x,", 0, 100000);
  repeat(&s, "}; return a[0]; {", 0, 1);
  repeat(&s, "return a[0];", 0, 20000);
  check(&s, "elements, no address", "}}", false, 0);
  TEST_PASS();
}

/// Constant objects that lead to one another.
static void testChains(void) {
  LongSource s;
  start(&s, "int *f(void) { int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = p@;", 1, 1000);
  repeat(&s, "return p1000;", 0, 100);
  check(&s, "a chain", "}", false, 100 * 1002);

  start(&s, "int *f(void) { static int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = p@;", 1, 20000);
  repeat(&s, "return p20000;", 0, 20000);
  check(&s, "a chain, no address", "}", false, 0);

  start(&s, "int *f(int i) { int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = i ? p@ : p@;", 1, 12);
  check(&s, "two ways", "return p12; }", false, 4096 * 14);

  start(&s, "int *f(int i) { static int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = i ? p@ : p@;", 1, 20000);
  repeat(&s, "return p20000;", 0, 20000);
  check(&s, "two ways, no address", "}", false, 0);

  // Each reads one object more than there is.
  start(&s, "int *f(int i) { int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = i ? *(int *const *)p@ : *(int *const *)p@;", 1, 20000);
  repeat(&s, "return p20000;", 0, 20000);
  check(&s, "two ways, read too often", "}", false, 0);

  start(&s, "int *f(int i) { int x; int *const p0 = &x;");
  repeat(&s, "int *const p# = i ? p@ : p@;", 1, 20000);
  repeat(&s, "return p20000;", 0, 20000);
  check(&s, "two ways, not reported", "}", true, 0);

  start(&s, "void *f(int i) { int x; void *const p0 = &x;");
  repeat(&s, "void *const p# = i ? p@ : p@;", 1, 20000);
  StringBuffer_append(
      &s.text, "void *const q = &x; void *const r = i ? p20000 : (void *)&q; return *(void **)r;");
  check(&s, "two ways, read once more than they are", "}", false, 3);
  TEST_PASS();
}

/// Initializers that more than one element has are looked into once.
static void testRanges(void) {
  LongSource s;
  start(
      &s, "int *f(void) { int x, y; int *const a[300][300] = {[0 ... 299] = {[0 ... 299] = &x}};");
  check(&s, "ranges in ranges", "return a[1][1]; }", false, 2 * 300 * 300);

  start(
      &s, "int *f(void) { int x, y; int *const a[3][3] = {[0 ... 2] = {&x, [2] = &y}, [1] = {}};");
  check(&s, "a part of a range", "return a[1][1]; }", false, 2 + 2 * 4);

  start(&s, "int *f(void) { static int x; int *const a");
  repeat(&s, "[60]", 0, 8);
  StringBuffer_append(&s.text, " = ");
  repeat(&s, "{[0 ... 59] = ", 0, 8);
  StringBuffer_append(&s.text, "&x");
  repeat(&s, "}", 0, 8);
  StringBuffer_append(&s.text, ", *const *p = 0; return *a");
  repeat(&s, "[0]", 0, 7);
  check(&s, "ranges in ranges, no address", ";}", false, 0);

  // What the ranges have is read once too often, what comes before them is not.
  start(
      &s,
      "void *f(void) { int x; void *const p0 = &x; void *const p1 = (void *)&p0;"
      " void *const p2 = (void *)&p1; void *const a[2]");
  repeat(&s, "[60]", 0, 8);
  StringBuffer_append(&s.text, " = {{{{{{{{{p2}}}}}}}}, ");
  repeat(&s, "{[0 ... 59] = ", 0, 8);
  StringBuffer_append(&s.text, "&x");
  repeat(&s, "}", 0, 8);
  StringBuffer_append(&s.text, "}; return **(void *const *const *)a[0]");
  repeat(&s, "[0]", 0, 8);
  check(&s, "ranges in ranges, read once more than they are", ";}", false, 5);

  start(
      &s,
      "int *f(void) { static int x; int *const a[0x10000000000] = {[0 ... 0xffffffffff] = &x};");
  check(&s, "a long range, no address", "return a[1]; }", false, 0);

  start(
      &s,
      "int *f(void) { int x, y; int *const a[0x10000000000] = "
      "{&y, [0xfffffffff0 ... 0xfffffffff4] = &x, [0xfffffffff8 ... 0xfffffffff9] = 0};");
  check(&s, "a run of elements", "return a[1]; }", false, 2 * (1 + 5));

  start(
      &s,
      "int *f(void) { int x; int *const a[0x10000000000] = "
      "{[0xfffffffff0 ... 0xfffffffff5] = &x, [0xfffffffff0] = 0, 0};");
  // The first four are about the elements that are overridden.
  check(&s, "a run without its first elements", "return a[1]; }", false, 4 + 2 * 4);

  start(
      &s,
      "int *f(void) { static int x; int y; int *const a[0x10000000000] = "
      "{&y, [0xfffffffff0 ... 0xfffffffff4] = &x};");
  check(&s, "a run without an address", "return a[1]; }", false, 2);

  // Clang gives one for each element, subc for as many of a run; the first and the last element of
  // the range are entries of their own.
  start(&s, "int *f(void) { int x; int *const a[0x10000000000] = {[0 ... 0xffffffffff] = &x};");
  check(&s, "a long range", "return a[1]; }", false, 2 * ((1 << 20) + 2));

  start(&s, "int *f(void) { int x; int *const a[0x10000000000] = {[0 ... 0xffffffffff] = &x};");
  check(&s, "a long range, not reported", "return a[1]; }", true, 0);
  TEST_PASS();
}

/// An address is followed through as many reads as subc remembers, and no further.
static void testReads(void) {
  LongSource s;
  start(&s, "void *f(void) { int x; void *const p0 = &x;");
  repeat(&s, "void *const p# = (void *)&p@;", 1, 30);
  StringBuffer_append(&s.text, "return ");
  repeat(&s, "*(void *const *)", 0, 30);
  check(&s, "31 reads", "p30; }", false, 32);

  start(&s, "void *f(void) { int x; void *const p0 = &x;");
  repeat(&s, "void *const p# = (void *)&p@;", 1, 31);
  StringBuffer_append(&s.text, "return ");
  repeat(&s, "*(void *const *)", 0, 31);
  check(&s, "32 reads", "p31; }", false, 0);
  TEST_PASS();
}

/// Run the tests.
///
/// \return 0 if they pass.
int test_sema_return_address_main(void) {
  testLongValues();
  testChains();
  testRanges();
  testReads();
  return 0;
}
