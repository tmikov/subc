/// \file test_sema_availability.c
/// Unit tests of the uses of deprecated and unavailable declarations (SemaAvailability.h): each
/// attribute of what is used with each of the declaration around, in every kind of declaration;
/// that nothing is left waiting, after errors too; the time of many uses. What is said, and in
/// which order, is in the FileCheck tests.

#include "ParserFixture.h"

#include "test_common.h"

#include <string.h>
#include <time.h>

/// The attribute of a declaration.
typedef enum Marking { PLAIN, DEPRECATED, UNAVAILABLE, BOTH, MARKINGS } Marking;

/// The attributes as written.
static const char *const kAttributes[MARKINGS] = {
    "",
    "__attribute__((deprecated))",
    "__attribute__((unavailable))",
    "__attribute__((deprecated, unavailable))",
};

/// What is used: `@` stands for its attribute.
static const char kUsed[] =
    "typedef int T @; struct @ S { int m; }; enum @ E { A };\n"
    "int f(int) @; extern int v @; struct M { int m @; int n; };\n"
    "typedef struct S S2 __attribute__((unused));\n";

/// A declaration with uses of the above in it.
typedef struct AroundRow {
  /// The declaration: `$` stands for its attribute.
  const char *text;
  /// The number of uses in it that its attribute decides about.
  int uses;
  /// The number of those that it does not.
  int others;
} AroundRow;

static const AroundRow kAround[] = {
    // Objects.
    {"T x $;", 1, 0},
    {"$ T x;", 1, 0},
    {"struct S x $;", 1, 0},
    {"S2 *x $;", 1, 0},
    {"enum E x $ = A;", 2, 0},
    {"int x $ = sizeof(T) + A;", 2, 0},
    {"int x[A + sizeof(struct S)] $;", 2, 0},
    {"int *x $ = &v;", 1, 0},
    {"int (*x)(int) $ = f;", 1, 0},
    {"struct M x $ = {1, 2}, y $ = {.m = 1};", 2, 0},
    {"__typeof__(v) x $;", 1, 0},
    {"T x $, y;", 1, 0},
    {"T x, y $;", 0, 1},
    {"int x $, y = A;", 0, 1},
    // Functions: a parameter does not count, what it uses is in the function.
    {"T x(void) $;", 1, 0},
    {"int x(T) $;", 1, 0},
    {"int x(T a $);", 0, 1},
    {"int x(int a[A + 1] $);", 0, 1},
    {"$ int x(void) { T a; return f(v) + a; }", 3, 0},
    {"$ int x(void) { { struct { T a; } b; for (T c;;) ; } }", 2, 0},
    {"$ void x(void) { struct L { T a; struct S b; } c; }", 2, 0},
    {"$ void x(void) { enum L { B = A }; }", 1, 0},
    {"$ void x(struct M *p) { p->m = 1; (void)__builtin_offsetof(struct S, m); }", 2, 0},
    {"$ int x(a) int a; { return A; }", 1, 0},
    {"void x(void) { T a $; }", 0, 1},
    {"void x(void) { const T a $; }", 1, 0},
    {"void x(void) { struct S a $; }", 1, 0},
    // The name of a type that a statement starts with does not wait for the declaration.
    {"$ void x(void) { T a(void); }", 1, 0},
    // What a block declares with linkage is not in its function.
    {"$ void x(void) { extern T a; }", 0, 1},
    {"$ void x(void) { const T a(void); }", 0, 1},
    // Types. A structure with a tag is not in the one its definition is written in.
    {"typedef T X $;", 1, 0},
    {"typedef struct { T a; } X $;", 0, 1},
    {"struct $ X { T a; struct S *b; int c : sizeof(T); };", 3, 0},
    // An attribute after the members is too late for them, one after the constants is not.
    {"struct X { T a; } $;", 0, 1},
    {"struct X { T a $; T b; };", 1, 1},
    {"union $ X { struct { T a; }; struct { struct S b; } c; };", 2, 0},
    {"struct $ X { struct Y { T a; } b; };", 0, 1},
    {"struct $ X { struct X *a; int b[A + 1]; };", 1, 0},
    {"enum $ X { B = A };", 1, 0},
    {"enum { B = A } $;", 1, 0},
    {"enum { B $ = A, C = A };", 1, 1},
};

/// Append a text with its placeholder replaced.
///
/// \param out Receives the text.
/// \param text The text.
/// \param mark The placeholder.
/// \param attribute What takes its place.
static void appendMarked(StringBuffer *out, const char *text, char mark, Marking attribute) {
  for (const char *c = text; *c; ++c) {
    if (*c == mark)
      StringBuffer_append(out, kAttributes[attribute]);
    else
      StringBuffer_pushBack(out, *c);
  }
}

/// Check that nothing waits after a parse.
///
/// \param f The fixture.
static void expectEmpty(const ParserFixture *f) {
  TEST_ASSERT(!f->sema.uses_.used, "no use waits after the parse");
  TEST_ASSERT(!f->sema.usesWait_, "none is to wait");
}

/// Count the diagnostics about uses.
///
/// \param f The fixture, after the parse.
/// \param state "deprecated" or "unavailable".
/// \param kind The kind of the diagnostic.
/// \return the number.
static int countUses(ParserFixture *f, const char *state, DiagnosticKind kind) {
  char part[40];
  snprintf(part, sizeof(part), "' is %s", state);
  int count = 0;
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(&f->pp.tsm); ++i) {
    const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->pp.tsm, i);
    if (d->kind == kind && strstr(d->message, part))
      ++count;
  }
  return count;
}

/// Each attribute of what is used, in declarations with each.
static void testAround(void) {
  for (size_t i = 0; i < sizeof(kAround) / sizeof(kAround[0]); ++i) {
    const AroundRow *row = &kAround[i];
    printf("  %s\n", row->text);
    for (int used = 0; used < MARKINGS; ++used) {
      for (int around = 0; around < MARKINGS; ++around) {
        bool isError = used == UNAVAILABLE || used == BOTH;
        bool silent = isError ? around == UNAVAILABLE || around == BOTH : around != PLAIN;
        int expected = used == PLAIN ? 0 : row->others + (silent ? 0 : row->uses);
        StringBuffer src;
        StringBuffer_init(&src);
        appendMarked(&src, kUsed, '@', used);
        // The uses among these are said once, in a file of their own.
        ParserFixture alone;
        ParserFixture_init(&alone, "x86_64-linux-gnu", src.data);
        ParserFixture_parse(&alone);
        int before = countUses(&alone, "deprecated", DIAG_KIND_WARNING) +
            countUses(&alone, "unavailable", DIAG_KIND_ERROR);
        ParserFixture_done(&alone);
        appendMarked(&src, row->text, '$', around);
        ParserFixture f;
        ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
        ParserFixture_parse(&f);
        int warnings = countUses(&f, "deprecated", DIAG_KIND_WARNING);
        int errors = countUses(&f, "unavailable", DIAG_KIND_ERROR);
        int given = warnings + errors - before;
        if (given != expected || (isError ? warnings : errors))
          printf(
              "    %s in %s: %d, not %d\n",
              kAttributes[used],
              kAttributes[around],
              given,
              expected);
        TEST_ASSERT(!(isError ? warnings : errors), "the attribute that counts");
        TEST_ASSERT(given == expected, "the uses that Clang reports");
        TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm) || errors, "no other error");
        expectEmpty(&f);
        ParserFixture_done(&f);
        StringBuffer_done(&src);
      }
    }
  }
  TEST_PASS();
}

/// Sources that end or go wrong while uses wait.
static void testAbandoned(void) {
  static const char *const kRows[] = {
      "T",
      "T x",
      "T x[A",
      "T x(T",
      "T x = A",
      "T x = {A, {T",
      "T x[A], y[-1], z[",
      "T *; T (; T x[-1];",
      "struct X { T a; T b",
      "struct X { T a[A]; struct { T c; enum { B = A, C = ",
      "enum { B = A, C = nothing + A, D",
      "enum { B = sizeof(struct { T a; enum { C = A",
      "void x(void) { T a; for (T b; ; ) { const T c = A",
      "int x(a, b) T a; T b",
      "int x(a, b) T a; T b; ;",
      "int x(T a, T b) { return sizeof(struct { T a",
      "int x(T a, nothing b, T c) ; T y",
      "_Static_assert(sizeof(T) == A",
      "_Static_assert(sizeof(T) == A, 1); int y;",
      "int x = _Generic(1, int: A, T *: ",
      "int x = (T)",
      "int x = (struct S *)",
      "int x __attribute__((aligned(A",
      "int x[] = {[0 ... 3] = A",
      "struct M x[] = {[0 ... 3].m = A, [nothing].m = ",
      "typedef T",
      "@",
      "T x; } T y;",
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    printf("  %s\n", kRows[i]);
    for (int used = DEPRECATED; used < MARKINGS; ++used) {
      StringBuffer src;
      StringBuffer_init(&src);
      appendMarked(&src, kUsed, '@', used);
      StringBuffer_append(&src, kRows[i]);
      ParserFixture f;
      ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
      ParserFixture_parse(&f);
      TEST_ASSERT(SourceMgr_hasErrors(&f.pp.tsm.sm), "an error");
      expectEmpty(&f);
      ParserFixture_done(&f);
      StringBuffer_done(&src);
    }
  }
  TEST_PASS();
}

/// An undeclared identifier in the operand of a cast does not hide the use of its type.
static void testCastOfUndeclared(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "struct __attribute__((deprecated)) S { int m; };\n"
      "void f(void) { (struct S *)unknownThing; (struct S *)(1 + ); }");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 2:28 use of undeclared identifier 'unknownThing' / "
      "warning 2:24 'S' is deprecated / "
      "note 1:23 'S' has been explicitly marked deprecated here / "
      "error 2:59 expected expression");
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Parse a source and check the number of uses of deprecated declarations that are reported and the
/// time it takes.
///
/// \param what What it is, for the messages.
/// \param src The source, after kUsed.
/// \param warnings The number of uses.
/// \param maxWaiting How much Sema::uses_ may have taken, in bytes.
static void checkTime(const char *what, const StringBuffer *src, int warnings, size_t maxWaiting) {
  StringBuffer whole;
  StringBuffer_init(&whole);
  StringBuffer_append(
      &whole,
      "typedef int T __attribute__((deprecated)); enum { A __attribute__((deprecated)) = 1 };\n"
      "struct M { int m __attribute__((deprecated)); int n; };\n");
  StringBuffer_append(&whole, src->data);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", whole.data);
  clock_t before = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  int given = countUses(&f, "deprecated", DIAG_KIND_WARNING);
  printf("  %s: %d uses, %.3f s, %zu bytes\n", what, given, seconds, f.sema.uses_.capacity);
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(&f.pp.tsm); ++i) {
    const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.pp.tsm, i);
    if (d->kind == DIAG_KIND_ERROR || d->kind == DIAG_KIND_FATAL) {
      printf("    %zu:%zu %s\n", d->line, d->column, d->message);
      break;
    }
  }
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(given == warnings, "each use that is not in a deprecated declaration, once");
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(3), "the time is linear");
  TEST_ASSERT(f.sema.uses_.capacity <= maxWaiting, "what waits is given back");
  expectEmpty(&f);
  ParserFixture_done(&f);
  StringBuffer_done(&whole);
}

/// checkTime() of `head part part ... tail`.
///
/// \param what What it is, for the messages.
/// \param head What it starts with.
/// \param part What is repeated.
/// \param count How many times.
/// \param tail What it ends with.
/// \param warnings The number of uses reported.
/// \param maxWaiting How much Sema::uses_ may have taken, in bytes.
static void checkLong(
    const char *what,
    const char *head,
    const char *part,
    size_t count,
    const char *tail,
    int warnings,
    size_t maxWaiting) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  for (size_t i = 0; i < count; ++i)
    StringBuffer_append(&src, part);
  StringBuffer_append(&src, tail);
  checkTime(what, &src, warnings, maxWaiting);
  StringBuffer_done(&src);
}

#define OLD "__attribute__((deprecated))"

/// 100,000 uses and more: in one declarator, in the specifiers of one, of several and of those that
/// have uses too, in one declaration, in many; in lists of parameters in each other as deep as the
/// parser takes them; in the elements of a range.
static void testMany(void) {
  enum { COUNT = 100000, DEPTH = 125, LISTS = 800, SMALL = 1 << 16, LARGE = 1 << 25 };
  checkLong("in one declarator", "int x = 0", " + A", COUNT, ";", COUNT, LARGE);
  checkLong("in a deprecated one", "int x " OLD " = 0", " + A", COUNT, ";", 0, LARGE);
  checkLong("in one bound", "int x[1", " + A", COUNT, "] " OLD ";", 0, LARGE);
  checkLong("in one list", "int x[] = {0", ", A", COUNT, "};", COUNT, LARGE);
  checkLong("in specifiers", "__typeof__(1", " + A", COUNT, ") x;", COUNT, LARGE);
  checkLong("in those of two", "__typeof__(1", " + A", COUNT, ") x, *y;", COUNT, LARGE);
  checkLong(
      "and in declarators",
      "__typeof__(1",
      " + A",
      COUNT,
      ") x[A], y, z[A + A] = {A};",
      COUNT + 4,
      LARGE);
  checkLong(
      "and in parameters", "__typeof__(1", " + A", COUNT, ") *f(T, T), g(T);", COUNT + 3, LARGE);
  checkLong(
      "the first one deprecated", "__typeof__(1", " + A", COUNT, ") x " OLD ", y[A];", 1, LARGE);
  checkLong("in declarators", "T *x", ", *x", COUNT, ";", 1, SMALL);
  checkLong("in declarators with bounds", "int x[1]", ", x[A]", COUNT, ";", COUNT, SMALL);
  checkLong("in declarations", "", "extern T x;\n", COUNT, "", COUNT, SMALL);
  checkLong("in parameters", "int f(T", ", T", COUNT, ");", COUNT + 1, LARGE);
  checkLong("in members", "struct X {", " T : 1;", COUNT, "};", COUNT, SMALL);
  checkLong("in a body", "void f(void) {", " sizeof(T);", COUNT, "}", COUNT, SMALL);
  StringBuffer src;
  StringBuffer_init(&src);
  for (int i = 0; i < LISTS; ++i) {
    StringBuffer_append(&src, "int f(");
    for (int k = 0; k < DEPTH; ++k)
      StringBuffer_append(&src, "T (*)(");
    StringBuffer_append(&src, "T");
    for (int k = 0; k < DEPTH; ++k)
      StringBuffer_append(&src, ")");
    StringBuffer_append(&src, ");\n");
  }
  checkTime("in nested lists of parameters", &src, LISTS * (DEPTH + 1), SMALL);
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "enum { B = A");
  for (int i = 0; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, ", B%d = A", i);
  StringBuffer_append(&src, "};");
  checkTime("in constants of an enumeration", &src, COUNT + 1, LARGE);
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "struct M x[] = { [0 ... 99999].m = 1 };");
  checkTime("in a range", &src, COUNT, SMALL);
  StringBuffer_clear(&src);
  StringBuffer_append(
      &src, "struct M x[1 << 20][1 << 20] " OLD " = { [0 ... 1048575][0 ... 1048575].m = 1 };");
  checkTime("in a range that is deprecated", &src, 0, SMALL);
  StringBuffer_done(&src);
  TEST_PASS();
}

int test_sema_availability_main(void) {
  testAround();
  testAbandoned();
  testCastOfUndeclared();
  testMany();
  return 0;
}
