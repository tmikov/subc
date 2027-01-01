/// \file test_parse_stmt.c
/// Unit tests of the parser of function bodies: nestings and lists of any size on a small stack,
/// the bracket limit, what an error in one statement makes of those around it, where `break` and
/// `continue` go, and bodies cut off anywhere.
///
/// The expectations of the tables are Clang 18's.

#include "BodyReader.h"

#include "test_common.h"
#include "xmalloc.h"

#include <pthread.h>
#include <stdint.h>

// ---------------------------------------------------------------------------------------------
// Sizes

/// The nestings that no brackets bound.
typedef struct Nesting {
  /// What it is.
  const char *name;
  /// What is repeated before the innermost statement.
  const char *open;
  /// The innermost statement.
  const char *inner;
  /// What is repeated after it.
  const char *close;
  /// The number of statements of a level.
  unsigned perLevel;
  /// How many of them are in each other.
  unsigned deep;
  /// The warning about them, or NULL.
  const char *warning;
} Nesting;

static const Nesting kNestings[] = {
    {"if",
     "if (i) ",
     ";",
     "",
     1,
     1,
     "warning 1:21023 if statement has empty body / note 1:21023 put the semicolon on a separate "
     "line to silence this warning / "},
    {"else if", "if (i) i = 1; else ", ";", "", 2, 1, NULL},
    {"while", "while (i) ", "break;", "", 1, 1, NULL},
    {"for", "for (;;) ", "continue;", "", 1, 1, NULL},
    {"do", "do ", ";", " while (i);", 1, 1, NULL},
    {"switch", "switch (i) ", "break;", "", 1, 1, NULL},
    {"case", "switch (i) case 1: ", ";", "", 2, 2, NULL},
    {"default", "switch (i) default: ", ";", "", 2, 2, NULL},
};

/// How deep they are nested.
#define LEVELS 3000

/// Parse, walk and dump one of them.
///
/// \param nesting The nesting.
static void checkNesting(const Nesting *nesting) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i; void f(void) { ");
  for (int k = 0; k < LEVELS; ++k)
    StringBuffer_append(&src, nesting->open);
  StringBuffer_append(&src, nesting->inner);
  for (int k = 0; k < LEVELS; ++k)
    StringBuffer_append(&src, nesting->close);
  StringBuffer_append(&src, " }\nint after = \"\" * 1;\n");
  ParserFixture *f = xmalloc(sizeof(ParserFixture));
  BodyReader r;
  BodyReader_parse(f, src.data, &r, BodyReader_countAndDump);
  printf("  %s: %zu statements, %zu deep\n", nesting->name, r.statements, r.depth);
  StringBuffer diags;
  StringBuffer_init(&diags);
  StringBuffer_append(&diags, nesting->warning ? nesting->warning : "");
  StringBuffer_append(
      &diags, "error 2:16 invalid operands to binary expression ('char[1]' and 'int')");
  ParserFixture_expectDiags(f, diags.data);
  StringBuffer_done(&diags);
  BodyReader_expectClosed(f);
  TEST_ASSERT(r.bodies == 1, "one body");
  TEST_ASSERT(r.statements == (size_t)LEVELS * nesting->perLevel + 2, "each level is there");
  TEST_ASSERT(r.depth == (size_t)LEVELS * nesting->deep + 2, "each is in the one before");
  size_t lines = 0;
  for (size_t k = 0; k < r.text.length; ++k)
    lines += r.text.data[k] == '\n';
  TEST_ASSERT(lines >= r.statements, "each has a line");
  StringBuffer_done(&r.text);
  ParserFixture_done(f);
  free(f);
  StringBuffer_done(&src);
}

/// The start of the thread with a small stack.
static void *nestOnThread(void *unused) {
  (void)unused;
  for (size_t k = 0; k < sizeof(kNestings) / sizeof(kNestings[0]); ++k)
    checkNesting(&kNestings[k]);
  return NULL;
}

/// The nestings on a stack of 256 KB: a level takes none of it.
static void testNestings(void) {
  pthread_attr_t attr;
  pthread_t thread;
  TEST_ASSERT(!pthread_attr_init(&attr), "the attributes of a thread");
  TEST_ASSERT(!pthread_attr_setstacksize(&attr, 256 * 1024), "a small stack");
  TEST_ASSERT(!pthread_create(&thread, &attr, nestOnThread, NULL), "a thread");
  TEST_ASSERT(!pthread_join(thread, NULL), "its end");
  pthread_attr_destroy(&attr);
  TEST_PASS();
}

/// 100,000 statements in a block.
static void testManyStatements(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i; void f(void) {\n");
  for (int k = 0; k < 100000; ++k)
    StringBuffer_append(&src, "i = 1;\n");
  StringBuffer_append(&src, "}\nint after = \"\" * 1;\n");
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, BodyReader_countAndDump);
  ParserFixture_expectDiags(
      &f, "error 100003:16 invalid operands to binary expression ('char[1]' and 'int')");
  BodyReader_expectClosed(&f);
  TEST_ASSERT(r.statements == 100001, "each statement is there");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// Parse a body with nested brackets, one opener in a line, and check the diagnostics.
///
/// \param braces The number of `{`, that of the function included.
/// \param parens The number of `(` in the innermost.
/// \param expected The expected diagnostics.
static void checkBrackets(int braces, int parens, const char *expected) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i; void f(void)");
  for (int k = 0; k < braces; ++k)
    StringBuffer_append(&src, "\n{");
  StringBuffer_append(&src, "i = ");
  for (int k = 0; k < parens; ++k)
    StringBuffer_append(&src, "\n(");
  StringBuffer_append(&src, "1");
  for (int k = 0; k < parens; ++k)
    StringBuffer_append(&src, ")");
  StringBuffer_append(&src, ";");
  for (int k = 0; k < braces; ++k)
    StringBuffer_append(&src, "}");
  StringBuffer_append(&src, "\nint after = \"\" * 1;\n");
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  printf("  %d braces, %d parentheses\n", braces, parens);
  ParserFixture_expectDiags(&f, expected);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// The bracket limit: 256 of each kind, counted apart.
static void testBrackets(void) {
  static const char kLimit[] =
      "fatal 258:1 bracket nesting level exceeded maximum of 256 / note "
      "258:1 use -fbracket-depth=N to increase maximum nesting level";
  checkBrackets(255, 0, "error 257:16 invalid operands to binary expression ('char[1]' and 'int')");
  checkBrackets(256, 0, "error 258:16 invalid operands to binary expression ('char[1]' and 'int')");
  checkBrackets(257, 0, kLimit);
  checkBrackets(300, 0, kLimit);
  checkBrackets(256, 2, "error 260:16 invalid operands to binary expression ('char[1]' and 'int')");
  checkBrackets(1, 256, "error 259:16 invalid operands to binary expression ('char[1]' and 'int')");
  checkBrackets(
      1,
      257,
      "fatal 259:1 bracket nesting level exceeded maximum of 256 / note 259:1 use "
      "-fbracket-depth=N to increase maximum nesting level");
  TEST_PASS();
}

/// The machine stack a compound statement takes.
static void testStackPerLevel(void) {
  static const struct {
    const char *what;
    const char *open;
  } kRows[] = {
      {"compound statements", "{ "},
      {"compound statements in `if`", "if (1) { "},
      {"compound statements in `for`", "for (;;) { "},
      {"compound statements in `else`", "if (1) ; else { "},
      {"compound statements in `do`", "do { "},
  };
  for (size_t row = 0; row < sizeof(kRows) / sizeof(kRows[0]); ++row) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, "void f(void) { ");
    for (int k = 0; k < 256; ++k)
      StringBuffer_append(&src, kRows[row].open);
    ParserFixture_checkStackPerLevel(kRows[row].what, src.data, true, 256);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// What is left of a statement

/// Statements in each other, nothing left of the innermost one: `i[1];`, or the `)` that no
/// statement starts with (after a condition it is one too many, and is dropped); and labels that
/// are not left, before a statement that is.
typedef struct PairRow {
  /// The statements; ` j;` follows them.
  const char *src;
  /// The shape of the body.
  const char *shape;
} PairRow;

// clang-format off
static const PairRow kPairs[] = {
    {"while (i) i[1];", "{e}"},
    {"while (i) )", "{while(e)}"},
    {"while (i) while (i) i[1];", "{e}"},
    {"while (i) while (i) )", "{while(while(e))}"},
    {"while (i) for (;;) i[1];", "{e}"},
    {"while (i) for (;;) )", "{}"},
    {"while (i) do i[1]; while (i);", "{e}"},
    {"while (i) do ) while (i);", "{e}"},
    {"while (i) if (i) i[1];", "{e}"},
    {"while (i) if (i) )", "{while(if(e))}"},
    {"while (i) if (i) i[1]; else ;", "{while(if(;, ;)) e}"},
    {"while (i) if (i) ) else ;", "{e}"},
    {"while (i) if (i) ; else i[1];", "{while(if(;, ;)) e}"},
    {"while (i) if (i) ; else )", "{while(if(;, ;))}"},
    {"while (i) if (i) i[1]; else i[1];", "{e}"},
    {"while (i) if (i) ) else i[1];", "{e}"},
    {"for (;;) i[1];", "{e}"},
    {"for (;;) )", "{}"},
    {"for (;;) while (i) i[1];", "{e}"},
    {"for (;;) while (i) )", "{for(while(e))}"},
    {"for (;;) for (;;) i[1];", "{e}"},
    {"for (;;) for (;;) )", "{}"},
    {"for (;;) do i[1]; while (i);", "{e}"},
    {"for (;;) do ) while (i);", "{e}"},
    {"for (;;) if (i) i[1];", "{e}"},
    {"for (;;) if (i) )", "{for(if(e))}"},
    {"for (;;) if (i) i[1]; else ;", "{for(if(;, ;)) e}"},
    {"for (;;) if (i) ) else ;", "{e}"},
    {"for (;;) if (i) ; else i[1];", "{for(if(;, ;)) e}"},
    {"for (;;) if (i) ; else )", "{for(if(;, ;))}"},
    {"for (;;) if (i) i[1]; else i[1];", "{e}"},
    {"for (;;) if (i) ) else i[1];", "{e}"},
    {"do i[1]; while (i);", "{e}"},
    {"do ) while (i);", "{e}"},
    {"do while (i) i[1]; while (i);", "{e}"},
    {"do while (i) ) while (i);", "{}"},
    {"do for (;;) i[1]; while (i);", "{e}"},
    {"do for (;;) ) while (i);", "{e}"},
    {"do do i[1]; while (i); while (i);", "{e}"},
    {"do do ) while (i); while (i);", "{e}"},
    {"do if (i) i[1]; while (i);", "{e}"},
    {"do if (i) ) while (i);", "{}"},
    {"do if (i) i[1]; else ; while (i);", "{do(if(;, ;)) e}"},
    {"do if (i) ) else ; while (i);", "{e}"},
    {"do if (i) ; else i[1]; while (i);", "{do(if(;, ;)) e}"},
    {"do if (i) ; else ) while (i);", "{}"},
    {"do if (i) i[1]; else i[1]; while (i);", "{e}"},
    {"do if (i) ) else i[1]; while (i);", "{e}"},
    {"if (i) i[1];", "{e}"},
    {"if (i) )", "{if(e)}"},
    {"if (i) while (i) i[1];", "{e}"},
    {"if (i) while (i) )", "{if(while(e))}"},
    {"if (i) for (;;) i[1];", "{e}"},
    {"if (i) for (;;) )", "{}"},
    {"if (i) do i[1]; while (i);", "{e}"},
    {"if (i) do ) while (i);", "{e}"},
    {"if (i) if (i) i[1];", "{e}"},
    {"if (i) if (i) )", "{if(if(e))}"},
    {"if (i) if (i) i[1]; else ;", "{if(if(;, ;)) e}"},
    {"if (i) if (i) ) else ;", "{e}"},
    {"if (i) if (i) ; else i[1];", "{if(if(;, ;)) e}"},
    {"if (i) if (i) ; else )", "{if(if(;, ;))}"},
    {"if (i) if (i) i[1]; else i[1];", "{e}"},
    {"if (i) if (i) ) else i[1];", "{e}"},
    {"if (i) i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) ) else ;", "{e}"},
    {"if (i) while (i) i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) while (i) ) else ;", "{e}"},
    {"if (i) for (;;) i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) for (;;) ) else ;", "{e}"},
    {"if (i) do i[1]; while (i); else ;", "{if(;, ;) e}"},
    {"if (i) do ) while (i); else ;", "{if(;, ;) e}"},
    {"if (i) if (i) i[1]; else ;", "{if(if(;, ;)) e}"},
    {"if (i) if (i) ) else ;", "{e}"},
    {"if (i) if (i) i[1]; else ; else ;", "{if(if(;, ;), ;) e}"},
    {"if (i) if (i) ) else ; else ;", "{if(if(;, ;)) e}"},
    {"if (i) if (i) ; else i[1]; else ;", "{if(if(;, ;), ;) e}"},
    {"if (i) if (i) ; else ) else ;", "{if(if(;, ;)) e}"},
    {"if (i) if (i) i[1]; else i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) if (i) ) else i[1]; else ;", "{if(if(;, ;)) e}"},
    {"if (i) ; else i[1];", "{if(;, ;) e}"},
    {"if (i) ; else )", "{if(;, ;)}"},
    {"if (i) ; else while (i) i[1];", "{if(;, ;) e}"},
    {"if (i) ; else while (i) )", "{if(;, while(e))}"},
    {"if (i) ; else for (;;) i[1];", "{if(;, ;) e}"},
    {"if (i) ; else for (;;) )", "{if(;, ;)}"},
    {"if (i) ; else do i[1]; while (i);", "{if(;, ;) e}"},
    {"if (i) ; else do ) while (i);", "{if(;, ;) e}"},
    {"if (i) ; else if (i) i[1];", "{if(;, ;) e}"},
    {"if (i) ; else if (i) )", "{if(;, if(e))}"},
    {"if (i) ; else if (i) i[1]; else ;", "{if(;, if(;, ;)) e}"},
    {"if (i) ; else if (i) ) else ;", "{if(;, ;) e}"},
    {"if (i) ; else if (i) ; else i[1];", "{if(;, if(;, ;)) e}"},
    {"if (i) ; else if (i) ; else )", "{if(;, if(;, ;))}"},
    {"if (i) ; else if (i) i[1]; else i[1];", "{if(;, ;) e}"},
    {"if (i) ; else if (i) ) else i[1];", "{if(;, ;) e}"},
    {"if (i) i[1]; else i[1];", "{e}"},
    {"if (i) ) else i[1];", "{e}"},
    {"if (i) while (i) i[1]; else i[1];", "{e}"},
    {"if (i) while (i) ) else i[1];", "{e}"},
    {"if (i) for (;;) i[1]; else i[1];", "{e}"},
    {"if (i) for (;;) ) else i[1];", "{e}"},
    {"if (i) do i[1]; while (i); else i[1];", "{e}"},
    {"if (i) do ) while (i); else i[1];", "{e}"},
    {"if (i) if (i) i[1]; else i[1];", "{e}"},
    {"if (i) if (i) ) else i[1];", "{e}"},
    {"if (i) if (i) i[1]; else ; else i[1];", "{if(if(;, ;), ;) e}"},
    {"if (i) if (i) ) else ; else i[1];", "{e}"},
    {"if (i) if (i) ; else i[1]; else i[1];", "{if(if(;, ;), ;) e}"},
    {"if (i) if (i) ; else ) else i[1];", "{if(if(;, ;)) e}"},
    {"if (i) if (i) i[1]; else i[1]; else i[1];", "{e}"},
    {"if (i) if (i) ) else i[1]; else i[1];", "{e}"},
    {"i[1];", "{e}"},
    {")", "{}"},
    {"goto;", "{e}"},
    {"case 1.0: ;", "{; e}"},
    {"case 1.0: i[1];", "{e}"},
    {"case 1: case 1: ;", "{; e}"},
    {"default: default: ;", "{; e}"},
    {"case 1: i[1];", "{e}"},
    {"case 1: )", "{}"},
    {"L: i[1];", "{L(;) e}"},
    {"L: )", "{L(;)}"},
    {"L: L: ;", "{L(;) e}"},
    {"L: L: i[1];", "{L(;) e}"},
    {"case 5: M: case 1.0: ;", "{M(;) e}"},
    {"case 5: M: case 1.0: i[1];", "{M(;) e}"},
    {"switch (i) )", "{switch(e)}"},
    {"switch (i) i[1];", "{e}"},
    {"switch (i) )", "{switch(e)}"},
    {"switch (i) goto;", "{e}"},
    {"switch (i) case 1.0: ;", "{switch(;) e}"},
    {"switch (i) case 1.0: i[1];", "{e}"},
    {"switch (i) case 1: case 1: ;", "{e}"},
    {"switch (i) default: default: ;", "{e}"},
    {"switch (i) case 1: i[1];", "{switch(case(;)) e}"},
    {"switch (i) case 1: )", "{switch(case(;))}"},
    {"switch (i) L: i[1];", "{switch(L(;)) e}"},
    {"switch (i) L: )", "{switch(L(;))}"},
    {"switch (i) L: L: ;", "{switch(L(;)) e}"},
    {"switch (i) L: L: i[1];", "{switch(L(;)) e}"},
    {"switch (i) case 5: M: case 1.0: ;", "{switch(case(M(;))) e}"},
    {"switch (i) case 5: M: case 1.0: i[1];", "{switch(case(M(;))) e}"},
    {"switch (i) switch (i) )", "{switch(switch(e))}"},
    {"switch (i) { i[1]; }", "{switch({}) e}"},
    {"switch (i) { ) }", "{switch({}) e}"},
    {"switch (i) { goto; }", "{switch({}) e}"},
    {"switch (i) { case 1.0: ; }", "{switch({;}) e}"},
    {"switch (i) { case 1.0: i[1]; }", "{switch({}) e}"},
    {"switch (i) { case 1: case 1: ; }", "{e}"},
    {"switch (i) { default: default: ; }", "{e}"},
    {"switch (i) { case 1: i[1]; }", "{switch({case(;)}) e}"},
    {"switch (i) { case 1: ) }", "{switch({case(;)}) e}"},
    {"switch (i) { L: i[1]; }", "{switch({L(;)}) e}"},
    {"switch (i) { L: ) }", "{switch({L(;)}) e}"},
    {"switch (i) { L: L: ; }", "{switch({L(;)}) e}"},
    {"switch (i) { L: L: i[1]; }", "{switch({L(;)}) e}"},
    {"switch (i) { case 5: M: case 1.0: ; }", "{switch({case(M(;))}) e}"},
    {"switch (i) { case 5: M: case 1.0: i[1]; }", "{switch({case(M(;))}) e}"},
    {"switch (i) { switch (i) ) }", "{switch({}) e}"},
    {"K: i[1];", "{K(;) e}"},
    {"K: )", "{K(;)}"},
    {"K: goto;", "{K(;) e}"},
    {"K: case 1.0: ;", "{K(;) e}"},
    {"K: case 1.0: i[1];", "{K(;) e}"},
    {"K: case 1: case 1: ;", "{K(;) e}"},
    {"K: default: default: ;", "{K(;) e}"},
    {"K: case 1: i[1];", "{K(;) e}"},
    {"K: case 1: )", "{K(;)}"},
    {"K: L: i[1];", "{K(L(;)) e}"},
    {"K: L: )", "{K(L(;))}"},
    {"K: L: L: ;", "{K(L(;)) e}"},
    {"K: L: L: i[1];", "{K(L(;)) e}"},
    {"K: case 5: M: case 1.0: ;", "{K(M(;)) e}"},
    {"K: case 5: M: case 1.0: i[1];", "{K(M(;)) e}"},
    {"K: switch (i) )", "{K(switch(e))}"},
    {"while (i) i[1];", "{e}"},
    {"while (i) )", "{while(e)}"},
    {"while (i) goto;", "{e}"},
    {"while (i) case 1.0: ;", "{while(;) e}"},
    {"while (i) case 1.0: i[1];", "{e}"},
    {"while (i) case 1: case 1: ;", "{while(;) e}"},
    {"while (i) default: default: ;", "{while(;) e}"},
    {"while (i) case 1: i[1];", "{e}"},
    {"while (i) case 1: )", "{}"},
    {"while (i) L: i[1];", "{while(L(;)) e}"},
    {"while (i) L: )", "{while(L(;))}"},
    {"while (i) L: L: ;", "{while(L(;)) e}"},
    {"while (i) L: L: i[1];", "{while(L(;)) e}"},
    {"while (i) case 5: M: case 1.0: ;", "{while(M(;)) e}"},
    {"while (i) case 5: M: case 1.0: i[1];", "{while(M(;)) e}"},
    {"while (i) switch (i) )", "{while(switch(e))}"},
    {"if (i) i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) ) else ;", "{e}"},
    {"if (i) goto; else ;", "{if(;, ;) e}"},
    {"if (i) case 1.0: ; else ;", "{if(;, ;) e}"},
    {"if (i) case 1.0: i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) case 1: case 1: ; else ;", "{if(;, ;) e}"},
    {"if (i) default: default: ; else ;", "{if(;, ;) e}"},
    {"if (i) case 1: i[1]; else ;", "{if(;, ;) e}"},
    {"if (i) case 1: ) else ;", "{e}"},
    {"if (i) L: i[1]; else ;", "{if(L(;), ;) e}"},
    {"if (i) L: ) else ;", "{if(L(;)) e}"},
    {"if (i) L: L: ; else ;", "{if(L(;), ;) e}"},
    {"if (i) L: L: i[1]; else ;", "{if(L(;), ;) e}"},
    {"if (i) case 5: M: case 1.0: ; else ;", "{if(M(;), ;) e}"},
    {"if (i) case 5: M: case 1.0: i[1]; else ;", "{if(M(;), ;) e}"},
    {"if (i) switch (i) ) else ;", "{e}"},
    {"do i[1]; while (i);", "{e}"},
    {"do ) while (i);", "{e}"},
    {"do goto; while (i);", "{e}"},
    {"do case 1.0: ; while (i);", "{do(;) e}"},
    {"do case 1.0: i[1]; while (i);", "{e}"},
    {"do case 1: case 1: ; while (i);", "{do(;) e}"},
    {"do default: default: ; while (i);", "{do(;) e}"},
    {"do case 1: i[1]; while (i);", "{e}"},
    {"do case 1: ) while (i);", "{e}"},
    {"do L: i[1]; while (i);", "{do(L(;)) e}"},
    {"do L: ) while (i);", "{}"},
    {"do L: L: ; while (i);", "{do(L(;)) e}"},
    {"do L: L: i[1]; while (i);", "{do(L(;)) e}"},
    {"do case 5: M: case 1.0: ; while (i);", "{do(M(;)) e}"},
    {"do case 5: M: case 1.0: i[1]; while (i);", "{do(M(;)) e}"},
    {"do switch (i) ) while (i);", "{}"},
    {"switch (i) { case 7: K: i[1]; j; }", "{switch({case(K(;)) e}) e}"},
    {"switch (i) { case 7: K: ) j; }", "{switch({case(K(;))}) e}"},
    {"switch (i) { case 7: K: goto; j; }", "{switch({case(K(;)) e}) e}"},
    {"switch (i) { case 7: K: case 1.0: ; j; }", "{switch({case(K(;)) e}) e}"},
    {"switch (i) { case 7: K: case 1.0: i[1]; j; }", "{switch({case(K(;)) e}) e}"},
    {"switch (i) { case 7: K: case 1: case 1: ; j; }", "{e}"},
    {"switch (i) { case 7: K: default: default: ; j; }", "{e}"},
    {"switch (i) { case 7: K: case 1: i[1]; j; }", "{switch({case(K(case(;))) e}) e}"},
    {"switch (i) { case 7: K: case 1: ) j; }", "{switch({case(K(case(;)))}) e}"},
    {"switch (i) { case 7: K: L: i[1]; j; }", "{switch({case(K(L(;))) e}) e}"},
    {"switch (i) { case 7: K: L: ) j; }", "{switch({case(K(L(;)))}) e}"},
    {"switch (i) { case 7: K: L: L: ; j; }", "{switch({case(K(L(;))) e}) e}"},
    {"switch (i) { case 7: K: L: L: i[1]; j; }", "{switch({case(K(L(;))) e}) e}"},
    {"switch (i) { case 7: K: case 5: M: case 1.0: ; j; }", "{switch({case(K(case(M(;)))) e}) e}"},
    {"switch (i) { case 7: K: case 5: M: case 1.0: i[1]; j; }",
     "{switch({case(K(case(M(;)))) e}) e}"},
    {"switch (i) { case 7: K: switch (i) ) j; }", "{switch({case(K(switch(e)))}) e}"},
    // Without a constant and a `:` nothing is left of a `case`, nor of those right before it.
    {"switch (i) { case 1: case ; j; }", "{switch({; e}) e}"},
    {"switch (i) case 1: case ;", "{; e}"},
    {"switch (i) { case 1: case 2: case ; j; }", "{switch({; e}) e}"},
    {"switch (i) { case 1: { case 2: case ; j; } }", "{switch({case({; e})}) e}"},
    {"switch (i) { case 1: while (i) case 2: case ; j; }", "{switch({case(;) ; e}) e}"},
    {"switch (i) { case 1: L: case 2: case ; j; }", "{switch({case(L(;)) ; e}) e}"},
    {"switch (i) case 1: { case ; }", "{switch(case({;})) e}"},
};
// clang-format on

/// What is left of each statement around one of which nothing is.
static void testNothingInside(void) {
  size_t failures = 0;
  for (size_t k = 0; k < sizeof(kPairs) / sizeof(kPairs[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i, j; void f(void) { %s j; }\n", kPairs[k].src);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, BodyReader_describe);
    BodyReader_expectClosed(&f);
    if (strcmp(r.text.data, kPairs[k].shape) != 0) {
      printf("  %s: %s, expected %s\n", kPairs[k].src, r.text.data, kPairs[k].shape);
      ++failures;
    }
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_ASSERT(!failures, "the shapes are Clang's");
  TEST_PASS();
}

/// Statements, and the text of the range of each.
typedef struct RangeRow {
  /// The statements.
  const char *src;
  /// The texts, each after a `|`, in the order of the walk, without the body itself.
  const char *texts;
} RangeRow;

// clang-format off
static const RangeRow kRanges[] = {
    {"i = 1; ; i j;", "|i = 1;|;|i|j;"},
    {"if (i) ; else j;", "|if (i) ; else j;|;|j;"},
    {"if (i) ; else ) i; j;", "|if (i) ; else|;||j;"},
    {"if (i) i[1]; else j;", "|if (i) i[1]; else j;||j;"},
    {"while (i) break; for (j; i; j) continue;",
     "|while (i) break;|break;|for (j; i; j) continue;|j|continue;"},
    {"while (i) break j; j;", "|while (i) break|break|;|j;"},
    {"do ; while (i) ;", "|do ; while (i) ;|;"},
    {"do ; while (i) j; j;", "|do ; while (i)|;|;|j;"},
    {"do ; while () j; j;", "|do ; while ()|;|;|j;"},
    {"if (i) do ; while (i) j; j;", "|if (i) do ; while (i)|do ; while (i)|;|;|j;"},
    {"return ; return 1; return (1) j;", "|return ;|return 1;|return (1)|;"},
    {"{ i; } { j; ) }", "|{ i; }|i;|{ j; ) }|j;"},
};
// clang-format on

/// A BodyReader::read: the text of each statement in the body.
static void appendTexts(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering || s == body)
      continue;
    StringBuffer_append(&r->text, "|");
    size_t length = (size_t)(s->range.end - s->range.start);
    StringBuffer_appendSprintf(&r->text, "%.*s", (int)length, s->range.start);
  }
  StmtWalk_done(&w);
}

/// The ranges of statements, with errors in them too.
static void testRanges(void) {
  size_t failures = 0;
  for (size_t k = 0; k < sizeof(kRanges) / sizeof(kRanges[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i, j; void f(void) { %s }\n", kRanges[k].src);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, appendTexts);
    if (strcmp(r.text.data, kRanges[k].texts) != 0) {
      printf("  %s: %s, expected %s\n", kRanges[k].src, r.text.data, kRanges[k].texts);
      ++failures;
    }
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_ASSERT(!failures, "each range goes from the first token to the last");
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The targets of `break` and `continue`

/// A BodyReader::read: append for each `break` and `continue` which statement of the walk, counted
/// from 0, it leaves or continues.
static void numberTargets(BodyReader *r, Stmt *body) {
  enum { MAX = 1000 };
  const Stmt *seen[MAX];
  size_t count = 0;
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering)
      continue;
    TEST_ASSERT(count < MAX, "room for each statement");
    seen[count++] = s;
    if (s->kind != STMT_BREAK && s->kind != STMT_CONTINUE)
      continue;
    size_t k = 0;
    while (k < count && seen[k] != s->u.jump.target)
      ++k;
    TEST_ASSERT(k < count, "the target is a statement around it");
    StringBuffer_appendSprintf(
        &r->text, "%s%s %zu", r->text.length ? ", " : "", s->kind == STMT_BREAK ? "b" : "c", k);
  }
  StmtWalk_done(&w);
}

/// Check the targets in a body.
///
/// \param src The statements.
/// \param expected The numbers of the targets (see numberTargets()).
static void checkTargets(const char *src, const char *expected) {
  StringBuffer unit;
  StringBuffer_init(&unit);
  StringBuffer_appendSprintf(&unit, "int i, j; void f(void) { %s }\n", src);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, unit.data, &r, numberTargets);
  bool same = strcmp(r.text.data, expected) == 0;
  if (!same)
    printf("  %.60s: '%s', expected '%s'\n", src, r.text.data, expected);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(same, "the targets");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&unit);
}

/// `break` and `continue` point to the statement they leave, whatever is parsed in between.
static void testTargets(void) {
  // The body is 0.
  checkTargets("while (i) break;", "b 1");
  checkTargets("while (i) for (;;) { break; continue; }", "b 2, c 2");
  checkTargets("while (i) { for (;;) break; continue; }", "b 3, c 1");
  checkTargets("while (i) { do break; while (j); break; for (;;) { } continue; }", "b 3, b 1, c 1");
  checkTargets(
      "for (i = 0; ; ) { if (i) break; else { while (j) continue; continue; } }", "b 1, c 7, c 1");
  // A `switch` takes the `break`s in it and leaves the `continue`s to the loop around it.
  checkTargets("while (i) switch (j) { case 1: break; default: continue; }", "b 2, c 1");
  checkTargets(
      "while (i) { switch (j) L: break; break; if (i) goto L; continue; }", "b 3, b 1, c 1");
  checkTargets(
      "switch (i) { case 1: while (j) { break; continue; } break; default: switch (j) break; }",
      "b 4, c 4, b 1, b 10");
  checkTargets("do switch (i) while (j) continue; while (i);", "c 3");
  // The stacks of the parser grow between the `for` and the `continue`.
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "for (;;) if (i) break; else ");
  for (int k = 0; k < 200; ++k)
    StringBuffer_append(&src, "if (i) ; else ");
  StringBuffer_append(&src, "continue;");
  checkTargets(src.data, "b 1, c 1");
  StringBuffer_done(&src);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Bodies cut off

/// A statement cut off after each of its tokens, a function with an error after it.
typedef struct CutRow {
  /// The statement, a space after each token.
  const char *src;
  /// For each number of tokens left, from none, whether Clang reaches the error (`1`) when ` }`
  /// follows them.
  const char *brace;
  /// The same when ` ; }` follows them.
  const char *semi;
} CutRow;

static const CutRow kCuts[] = {
    {"i = 1 ;", "11111", "11111"},
    {"i ;", "111", "111"},
    {"f1 ( i ) ;", "110111", "110111"},
    {"arr [ i ] = 2 ;", "11111111", "11111111"},
    {"p = & i ;", "111111", "111111"},
    {"( i ) ++ ;", "101111", "111111"},
    {"i ? j : 1 ;", "1111111", "1111111"},
    {"sizeof ( int ) ;", "110111", "111111"},
    {"( int ) i ;", "101111", "111111"},
    {"{ i = 1 ; }", "1000001", "1000001"},
    {"{ { } ; }", "100001", "100001"},
    {"if ( i ) j = 1 ;", "100111111", "111111111"},
    {"if ( i ) j = 1 ; else j = 2 ;", "10011111111111", "11111111111111"},
    {"if ( i ) { } else if ( j ) { } else { }", "10011011001101101", "11111011111101101"},
    {"while ( i ) i -- ;", "10011111", "11111111"},
    {"while ( i < 3 ) { if ( j ) break ; }", "100101100000001", "111111100000001"},
    {"do i ++ ; while ( i ) ;", "1100001111", "1000111111"},
    {"do { } while ( i , j ) ;", "11000111111", "10011111111"},
    {"for ( i = 0 ; i < 3 ; i ++ ) j = i ;", "100000000011111111", "110000111111111111"},
    {"for ( ; ; ) { continue ; }", "1000110001", "1101110001"},
    {"for ( ; ; ) if ( i ) break ; else continue ;", "100011001111111", "110111111111111"},
    {"return ;", "111", "111"},
    {"return i ;", "1111", "1111"},
    {"return ( i + 1 ) ;", "11010111", "11111111"},
    {"if ( i ) while ( j ) for ( ; ; ) do return ; while ( i ) ;",
     "1001100110001111001111",
     "1111111111011100111111"},
    {"switch ( i ) j = 1 ;", "100111111", "111111111"},
    {"switch ( i ) { case 1 : j ; break ; default : ; }", "10011000000000001", "11111000000000001"},
    {"switch ( i ) case 1 : case 2 + 1 : j ;", "100111111111111", "111111111111111"},
    {"switch ( i ) { case 1 : { } default : }", "10011000000001", "11111000000001"},
    {"case 1 : i ;", "111111", "111111"},
    {"default : i ;", "11111", "11111"},
    {"L : i = 1 ;", "1111111", "1111111"},
    {"L : { M : } goto L ;", "1110001111", "1110001111"},
    {"goto L ; L : ;", "1111111", "1111111"},
    {"switch ( i ) { 1 : i ; }", "10011000001", "11111000001"},
    {"if ( i ) L : i ; else goto L ;", "1001111111111", "1111111111111"},
    {"nope ;", "111", "111"},
    {"nope = 1 ;", "11111", "11111"},
    {"i = nope ;", "11111", "11111"},
    {"__extension__ i ;", "1011", "1111"},
    {"\"a\" \"b\" ;", "1111", "1111"},
};

/// Parse a statement cut off, and see whether the function after it is parsed.
///
/// \param tokens The statement.
/// \param length The length of what is left of it.
/// \param end What follows it.
/// \return whether the error in the next function is reported.
static bool reachesNext(const char *tokens, size_t length, const char *end) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(
      &src,
      "int i, j, *p, arr[3]; int f1(int); void f(int x) { %.*s%s\nvoid g(void) { 1 = 2; }\n",
      (int)length,
      tokens,
      end);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  BodyReader_expectClosed(&f);
  bool found = false;
  for (unsigned k = 0; k < TestSourceMgr_getDiagnosticCount(&f.pp.tsm); ++k)
    found = found || strstr(TestSourceMgr_getDiagnostic(&f.pp.tsm, k)->message, "not assignable");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  return found;
}

/// Each statement cut off after each of its tokens.
static void testCutOff(void) {
  size_t cases = 0, reached = 0, failures = 0;
  static const char *const kEndings[] = {"", " }", " ; }"};
  for (size_t row = 0; row < sizeof(kCuts) / sizeof(kCuts[0]); ++row) {
    const char *src = kCuts[row].src;
    size_t length = 0;
    for (size_t left = 0;; ++left) {
      for (size_t e = 0; e < 3; ++e) {
        // Without its `}` the body goes on to the end of the file.
        bool expected = e && (e == 1 ? kCuts[row].brace : kCuts[row].semi)[left] == '1';
        bool found = reachesNext(src, length, kEndings[e]);
        ++cases;
        reached += found;
        if (found != expected) {
          printf("  %.*s%s: %d, expected %d\n", (int)length, src, kEndings[e], found, expected);
          ++failures;
        }
      }
      if (!src[length])
        break;
      length += strcspn(src + length + (length != 0), " ") + (length != 0);
    }
  }
  printf("  %zu of %zu cases reach the next function\n", reached, cases);
  TEST_ASSERT(!failures, "the parse goes on where Clang's does");
  TEST_ASSERT(2 * reached >= cases, "most cases reach the next function");
  TEST_PASS();
}

/// The end of the file in a body.
typedef struct EndRow {
  /// The source, after a line of declarations.
  const char *src;
  /// The diagnostics.
  const char *diags;
} EndRow;

// clang-format off
static const EndRow kEnds[] = {
    {"void f(void) {", "error 2:15 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { i = 1;", "error 2:22 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { i = 1",
     "error 2:21 expected ';' after expression / error 2:21 expected '}' / note 2:14 to "
     "match this '{'"},
    {"void f(void) { i",
     "error 2:17 expected ';' after expression / error 2:17 expected '}' / note 2:14 to "
     "match this '{' / warning 2:16 expression result unused"},
    {"void f(void) { if (i) {",
     "error 2:24 expected '}' / note 2:23 to match this '{' / error 2:24 expected '}' / "
     "note 2:14 to match this '{'"},
    {"void f(void) { if (i)",
     "error 2:22 expected expression / error 2:22 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { if (",
     "error 2:20 expected expression / error 2:20 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { if (i",
     "error 2:21 expected ')' / note 2:19 to match this '(' / error 2:21 expected "
     "expression / error 2:21 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { f1(",
     "error 2:19 expected expression / error 2:19 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { do",
     "error 2:18 expected expression / error 2:18 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { do ;",
     "error 2:20 expected 'while' in do/while loop / note 2:16 to match this 'do' / error "
     "2:20 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { do ; while",
     "error 2:26 expected '(' after 'do/while' / error 2:26 expected '}' / note 2:14 to "
     "match this '{'"},
    {"void f(void) { do ; while (i)",
     "error 2:30 expected ';' after do/while statement / error 2:30 expected '}' / note "
     "2:14 to match this '{'"},
    {"void f(void) { for (;;",
     "error 2:23 expected expression / error 2:23 expected ')' / note 2:20 to match this "
     "'(' / error 2:23 expected expression / error 2:23 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { return",
     "error 2:22 expected expression / error 2:22 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { return 1",
     "error 2:16 void function 'f' should not return a value / error 2:24 expected ';' "
     "after return statement / error 2:24 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { else",
     "error 2:16 expected expression / error 2:20 expected '}' / note 2:14 to match this "
     "'{'"},
    {"void f(void) { { { {",
     "error 2:21 expected '}' / note 2:20 to match this '{' / error 2:21 expected '}' / "
     "note 2:18 to match this '{' / error 2:21 expected '}' / note 2:16 to match this '{' / "
     "error 2:21 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { switch",
     "error 2:22 expected '(' after 'switch' / error 2:22 expected '}' / note 2:14 to "
     "match this '{'"},
    {"void f(void) { switch (",
     "error 2:24 expected expression / error 2:24 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { switch (i)",
     "error 2:26 expected expression / error 2:26 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { switch (i) {",
     "error 2:28 expected '}' / note 2:27 to match this '{' / error 2:28 expected '}' "
     "/ note 2:14 to match this '{'"},
    {"void f(void) { switch (i) { case",
     "error 2:33 expected expression / error 2:33 expected '}' / note 2:27 to match "
     "this '{' / error 2:33 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { switch (i) { case 1",
     "error 2:35 expected ':' after 'case' / error 2:35 expected expression / error "
     "2:35 expected '}' / note 2:27 to match this '{' / error 2:35 expected '}' / "
     "note 2:14 to match this '{'"},
    {"void f(void) { switch (i) { case 1:",
     "error 2:36 expected expression / error 2:36 expected '}' / note 2:27 to match "
     "this '{' / error 2:36 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { switch (i) { default",
     "error 2:36 expected ':' after 'default' / error 2:36 expected expression / "
     "error 2:36 expected '}' / note 2:27 to match this '{' / error 2:36 expected '}' "
     "/ note 2:14 to match this '{'"},
    {"void f(void) { switch (i) { default:",
     "error 2:37 expected expression / error 2:37 expected '}' / note 2:27 to match "
     "this '{' / error 2:37 expected '}' / note 2:14 to match this '{'"},
    {"void f(void) { switch (i) case 1:",
     "error 2:34 expected expression / error 2:34 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { L:",
     "error 2:18 expected expression / error 2:18 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { L",
     "error 2:16 use of undeclared identifier 'L' / error 2:17 expected '}' / note "
     "2:14 to match this '{'"},
    {"void f(void) { goto",
     "error 2:20 expected identifier / error 2:20 expected '}' / note 2:14 to match "
     "this '{'"},
    {"void f(void) { goto L",
     "error 2:22 expected ';' after goto statement / error 2:22 expected '}' / note "
     "2:14 to match this '{' / error 2:21 use of undeclared label 'L'"},
    {"void f(void) { goto L;",
     "error 2:23 expected '}' / note 2:14 to match this '{' / error 2:21 use of "
     "undeclared label 'L'"},
    {"void f(void) { L: ; goto M; { goto L;",
     "error 2:38 expected '}' / note 2:29 to match this '{' / error 2:38 expected '}' "
     "/ note 2:14 to match this '{' / error 2:26 use of undeclared label 'M'"},
    {"void f(void) { switch (i) { 1",
     "error 2:30 expected ';' after expression / error 2:30 expected '}' / note 2:27 "
     "to match this '{' / error 2:30 expected '}' / note 2:14 to match this '{' / "
     "warning 2:29 expression result unused"},
    {"void f(void) { switch (i) { 1:",
     "error 2:29 expected 'case' keyword before expression / error 2:31 expected "
     "expression / error 2:31 expected '}' / note 2:27 to match this '{' / error 2:31 "
     "expected '}' / note 2:14 to match this '{'"},
    // The `{` of a list that is left open does not count after its statement.
    {"void f(void) { { (int[]){ 1 ] } ( } } void g(void) { 1 = 2; }",
     "error 2:29 expected '}' / note 2:25 to match this '{' / error 2:35 expected "
     "expression / error 2:62 expected '}' / note 2:14 to match this '{'"},
};
// clang-format on

/// What is reported at the end of the file, the open statement first.
static void testEndOfFile(void) {
  for (size_t k = 0; k < sizeof(kEnds) / sizeof(kEnds[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i, *p; int f1(int);\n%s", kEnds[k].src);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, NULL);
    printf("  row: %s\n", kEnds[k].src);
    ParserFixture_expectDiags(&f, kEnds[k].diags);
    BodyReader_expectClosed(&f);
    TEST_ASSERT(r.bodies == 1, "the function has a body all the same");
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// The bodies of invalid functions and of second definitions are parsed as any other, and the
/// declaration has none once the parse is over.
static void testBodies(void) {
  static const char kSrc[] =
      "struct I; struct I f(int a) { a; } int g(void) { return 1; }\n"
      "int g(void) { return 2; } int k(a) int a; { return 3; }\n";
  static const char kDiags[] =
      "error 1:20 incomplete result type 'struct I' in function definition / note 1:8 forward "
      "declaration of 'struct I' / warning 1:31 expression result unused / error 2:5 redefinition "
      "of 'g' / note 1:40 previous definition is here / warning 2:31 a function definition without "
      "a prototype is deprecated in all versions of C and is not supported in C23";
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, kSrc, &r, BodyReader_countAndDump);
  ParserFixture_expectDiags(&f, kDiags);
  TEST_ASSERT(r.bodies == 4, "each of them");
  TEST_ASSERT(!ParserFixture_lookup(&f, "g")->u.function.body, "the body has gone");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

int test_parse_stmt_main(void) {
  testNestings();
  testManyStatements();
  testBrackets();
  testStackPerLevel();
  testNothingInside();
  testRanges();
  testTargets();
  testCutOff();
  testEndOfFile();
  testBodies();
  return 0;
}
