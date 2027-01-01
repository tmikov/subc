/// \file test_sema_stmt_warn.c
/// Unit tests of the places statements keep for the warnings about how they are written, on the
/// tokens around conditions and bodies; and of these warnings for any number of statements, on one
/// line or many, and in macros in each other, in linear time.

#include "BodyReader.h"

#include "test_common.h"

#include <string.h>
#include <time.h>

/// The most seconds a source of 100,000 parts may take: with a step for each two of them it takes
/// 5,000,000,000 steps.
#define MAX_SECONDS TEST_MAX_SECONDS(3)

/// The separator of two diagnostics in an expectation.
#define SEP " / "

// ---------------------------------------------------------------------------------------------
// Places

/// Append a name and the column of a place, `-` for none.
///
/// \param r The reader.
/// \param name What it is.
/// \param loc The place.
static void appendPlace(BodyReader *r, const char *name, SMLoc loc) {
  SourceBufferLineInfo info;
  if (loc && SourceMgr_getLineInfo(r->sema->sm, loc, &info))
    StringBuffer_appendSprintf(&r->text, " %s%d", name, (int)(loc - info.lineContents.data) + 1);
  else
    StringBuffer_appendSprintf(&r->text, " %s-", name);
}

/// A BodyReader::read: write the places in each statement that has some, in the order of the
/// source, a `;` alone with an `m` if it is after an empty macro.
///
/// \param r The reader.
/// \param body The body.
static void describePlaces(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering)
      continue;
    switch (s->kind) {
    case STMT_IF:
      StringBuffer_append(&r->text, "if");
      appendPlace(r, ")", s->u.ifElse.rParenLoc);
      appendPlace(r, "else", s->u.ifElse.elseLoc);
      break;
    case STMT_SWITCH:
      StringBuffer_append(&r->text, "switch");
      appendPlace(r, "end", s->u.switchOn.condEndLoc);
      appendPlace(r, ")", s->u.switchOn.rParenLoc);
      break;
    case STMT_WHILE:
      StringBuffer_append(&r->text, "while");
      appendPlace(r, ")", s->u.loop.rParenLoc);
      break;
    case STMT_DO:
      StringBuffer_append(&r->text, "do");
      appendPlace(r, "while", s->u.loop.whileLoc);
      appendPlace(r, ")", s->u.loop.rParenLoc);
      break;
    case STMT_FOR:
      StringBuffer_append(&r->text, "for");
      appendPlace(r, ")", s->u.forLoop.rParenLoc);
      break;
    case STMT_NULL:
      StringBuffer_append(&r->text, s->isAfterEmptyMacro ? ";m" : ";");
      break;
    default:
      TEST_ASSERT(!s->isAfterEmptyMacro, "only a `;` is marked");
      continue;
    }
    StringBuffer_append(&r->text, ", ");
  }
  StmtWalk_done(&w);
}

/// Fail unless the places read are the expected ones.
///
/// \param r The reader.
/// \param expected What describePlaces() is to have written.
static void expectPlaces(const BodyReader *r, const char *expected) {
  if (strcmp(r->text.data, expected) != 0)
    printf("  expected: %s\n  actual:   %s\n", expected, r->text.data);
  TEST_ASSERT(strcmp(r->text.data, expected) == 0, "the places");
}

/// A body and its places.
typedef struct PlaceRow {
  /// The body, in the function `void f(int i, int j)`, on a line of its own.
  const char *body;
  /// What describePlaces() writes of it.
  const char *places;
} PlaceRow;

// clang-format off
static const PlaceRow kPlaces[] = {
    {"{ if (i) i = 1; }", "if )8 else-, "},
    {"{ if (i) i = 1; else i = 2; }", "if )8 else17, "},
    {"{ if (i) i = 1; else if (j) j = 1; else { } }", "if )8 else17, if )27 else36, "},
    {"{ if (((i))) { } }", "if )12 else-, "},
    {"{ while (i + (j)) i = 1; }", "while )17, "},
    {"{ do i = 1; while (i); }", "do while13 )21, "},
    {"{ do { } while ((i)); while (j) { } }", "do while10 )20, while )31, "},
    {"{ for (;;) i = 1; }", "for )10, "},
    {"{ for (int k = (1); k; k++) { } }", "for )27, "},
    {"{ switch (i) { } }", "switch end11 )12, "},
    {"{ switch (i + j) { } }", "switch end15 )16, "},
    {"{ switch ((i)) { } }", "switch end13 )14, "},
    {"{ switch (sizeof \"ab\" \"cd\") { } }", "switch end23 )27, "},
    {"{ ; ; }", ";, ;, "},
    // Every macro without a token before the `;`, on another line too; not one with something.
    {"{ E ; }", ";m, "},
    {"{ E; }", ";m, "},
    {"{ E E ; ; }", ";m, ;, "},
    {"{ E\n\n ; }", ";m, "},
    {"{ E /* i */ ; }", ";m, "},
    {"{ F() ; F(i j) ; F(;) ; }", ";m, ;m, ;m, "},
    {"{ ID() ; ID(E) ; }", ";m, ;m, "},
    {"{ BOTH(,) ; BOTH( E , E ) ; BOTH(,;) ; }", ";m, ;m, ;, ;, "},
    {"{ ID(;) ; }", ";, ;, "},
    {"{ ID(E ;) }", ";, "},
    {"{ SEMI SEMI ; }", ";, ;, ;, "},
    {"{ E SEMI }", ";, "},
    {"{ TWO ; }", ";, "},
    {"{ E i = 1; ; }", ";, "},
    {"{ i = 1 E ; ; }", ";, "},
    {"{ if (i) E ; else E ; }", "if )8 else14, ;m, ;m, "},
    {"{ E if (i) i = 1; }", "if )10 else-, "},
    {"{ if (i) i = 1; E else ; }", "if )8 else19, ;, "},
    {"{ L: E ; }", ";m, "},
    {"{ __attribute__(()) E ; E __attribute__(()) ; }", ";m, ;, "},
    // A directive, and `_Pragma`, is in between; `#pragma pack` too, which the parser reads.
    {"{ E\n#define G\n ; }", ";, "},
    {"{ E\n#\n ; }", ";, "},
    {"{ E\n#if 0\n#endif\n ; }", ";, "},
    {"{ E\n#pragma pack(1)\n ; }", ";, "},
    {"{\n#pragma pack(1)\n E ; }", ";m, "},
    {"{ E _Pragma(\"x\") ; }", ";, "},
    {"{ E _Pragma(\"mark x\") ; }", ";, "},
    {"{ _Pragma(\"x\") E ; }", ";m, "},
};
// clang-format on

/// The macros of the bodies.
#define MACROS                \
  "#define E\n#define F(x)\n" \
  "#define ID(x) x\n"         \
  "#define BOTH(x, y) x y\n"  \
  "#define SEMI ;\n"          \
  "#define TWO E E\n"         \
  "void f(int i, int j)\n"

/// The places of each kind of statement.
static void testPlaces(void) {
  for (size_t i = 0; i < sizeof(kPlaces) / sizeof(kPlaces[0]); ++i) {
    const PlaceRow *row = &kPlaces[i];
    printf("  row: %s\n", row->body);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, MACROS);
    StringBuffer_append(&src, row->body);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, describePlaces);
    TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
    expectPlaces(&r, row->places);
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Parse a source and check the places in its bodies and its diagnostics.
///
/// \param src The source.
/// \param places What describePlaces() writes of its bodies.
/// \param diags The diagnostics.
static void checkBroken(const char *src, const char *places, const char *diags) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src, &r, describePlaces);
  printf("  row: %s\n", src);
  ParserFixture_expectDiags(&f, diags);
  expectPlaces(&r, places);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
}

/// A `)` that an error left out, and one found after what an error skipped.
static void testBroken(void) {
  checkBroken(
      "void f(int i) { if (i { } ; }",
      "if )- else-, ;, ",
      "error 1:23 expected ')'" SEP "note 1:20 to match this '('");
  checkBroken(
      "void f(int i) { switch (i i = 1; }",
      "switch end25 )-, ;, ",
      "error 1:27 expected ')'" SEP "note 1:24 to match this '('" SEP
      "warning 1:32 switch statement has empty body" SEP
      "note 1:32 put the semicolon on a separate line to silence this warning");
  checkBroken(
      "void f(int i) { while (i i) ; { } }",
      "while )27, ;, ",
      "error 1:26 expected ')'" SEP "note 1:23 to match this '('" SEP
      "warning 1:29 while loop has empty body" SEP
      "note 1:29 put the semicolon on a separate line to silence this warning");
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Size

/// Append a text a number of times.
///
/// \param out Receives it.
/// \param text The text, a format for its number and the next one.
/// \param count How many times.
static void repeat(StringBuffer *out, const char *text, int count) {
  for (int i = 0; i < count; ++i)
    StringBuffer_appendSprintf(out, text, i, i + 1);
}

/// Parse a source of any size, and check the number of its warnings and the time it takes.
///
/// \param what What it is, for the messages.
/// \param head What the source starts with.
/// \param part What is repeated, a format for its number and the next one.
/// \param count How many times.
/// \param tail What it ends with.
/// \param diags The number of warnings and notes.
static void checkMany(
    const char *what,
    const char *head,
    const char *part,
    int count,
    const char *tail,
    size_t diags) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  repeat(&src, part, count);
  StringBuffer_append(&src, tail);
  ParserFixture f;
  BodyReader r;
  clock_t before = clock();
  BodyReader_parse(&f, src.data, &r, NULL);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  %s: %.3f s\n", what, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == diags, "the warnings of Clang");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Bodies of any size: the lines and the columns of all of them are looked for.
static void testMany(void) {
  const char *head = "void f(int i) { ";
  // The last one has none after it.
  checkMany("100,000 empty loops on a line", head, "while (i) ; ", 100000, "}", 2 * 99999);
  checkMany("100,000 empty loops on lines", head, "\nwhile (i) ;", 100000, "}", 0);
  checkMany("100,000 empty loops and blocks", head, "for (;i;) ; { }\n", 100000, "}", 200000);
  checkMany("100,000 empty loops over two lines", head, "while (i)\n; ", 100000, "}", 0);
  checkMany(
      "100,000 empty loops over joined lines", head, "while (i) \\\n; { } ", 100000, "}", 200000);
  checkMany("100,000 empty `if`s on a line", head, "if (i) ; ", 100000, "}", 200000);
  checkMany("100,000 empty `switch`es", head, "switch (i) ; ", 100000, "}", 200000);
  checkMany("100,000 empty macros", "#define E\nvoid f(int i) { if (i) ", "E ", 100000, "; }", 0);
  checkMany(
      "100,000 empty loops of a macro",
      "#define LOOP while (i) ;\nvoid f(int i) { ",
      "LOOP { } ",
      100000,
      "}",
      0);
  // Each loop is in all the expansions after it.
  checkMany(
      "20,000 empty loops in macros in each other",
      "#define M0 while (i) ;\n",
      "#define M%2$d M%1$d while (i) ;\n",
      20000,
      "void f(int i) { M20000 }",
      0);
  checkMany("100,000 `if`s and one `else`", head, "if (i) ", 100000, "i = 1; else i = 2; }", 1);
  // Of each two one has an `else`: that of the inner one.
  checkMany(
      "50,000 dangling `else`s", head, "if (i) if (i) i = 1; else ", 50000, "i = 1; }", 50000);
  checkMany("100,000 assignments", head, "if (i = 1) { }\n", 100000, "}", 300000);
  checkMany("100,000 comparisons", head, "if ((i == 1)) { }\n", 100000, "}", 300000);
  TEST_PASS();
}

/// Check the warnings about an empty body where a part of the source is in macros in each other.
///
/// \param before What is before the outermost macro in the body.
/// \param head What the innermost one is.
/// \param depth The number of expansions around it.
/// \param rest What follows the outermost macro in the body.
/// \param warns Whether the body is warned of.
static void
checkDepth(const char *before, const char *head, int depth, const char *rest, bool warns) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "#define M1 %s\n", head);
  for (int k = 2; k <= depth; ++k)
    StringBuffer_appendSprintf(&src, "#define M%d M%d\n", k, k - 1);
  StringBuffer_appendSprintf(&src, "void f(int i) { %sM%d %s }\n", before, depth, rest);
  printf("  row: %s%s in %d macros\n", before, head, depth);
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  // The warning and its note.
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == (warns ? 2 : 0), "as deep as said");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// White space that puts a statement to the right of one on the line before it.
#define FAR "                                "

/// The `)` before an empty body, and the columns a loop and the next statement start in, are looked
/// for through 100 expansions, not through more.
static void testDepth(void) {
  checkDepth("", "if (i)", 100, ";", true);
  checkDepth("", "if (i)", 101, ";", false);
  checkDepth("", "switch (i)", 100, ";", true);
  checkDepth("", "switch (i)", 101, ";", false);
  checkDepth("", "while (i)", 100, "; { }", true);
  checkDepth("", "while (i)", 101, "; { }", false);
  checkDepth("", "for (; i;)", 100, "; { }", true);
  checkDepth("", "for (; i;)", 101, "; { }", false);
  // The start of the loop, and that of the next statement, which stands more to the right.
  checkDepth("", "while", 100, "(i);\n" FAR "i++;", true);
  checkDepth("", "while", 101, "(i);\n" FAR "i++;", false);
  checkDepth("while (i);\n" FAR, "i++", 100, ";", true);
  checkDepth("while (i);\n" FAR, "i++", 101, ";", false);
  checkDepth("for (; i;);\n" FAR, "i++", 100, ";", true);
  checkDepth("for (; i;);\n" FAR, "i++", 101, ";", false);
  TEST_PASS();
}

int test_sema_stmt_warn_main(void) {
  testPlaces();
  testBroken();
  testDepth();
  testMany();
  return 0;
}
