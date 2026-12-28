/// \file test_sema_switch.c
/// Unit tests of `switch` and of labels in sema: the list of the labels of a `switch`, their
/// constants, `goto` and its label, the names of labels from one function to the next, and any
/// number of each in linear time.

#include "BodyReader.h"

#include "CompilerSupport.h"
#include "ConstValue.h"
#include "StmtDump.h"
#include "test_common.h"

#include <time.h>

/// The most seconds a body of 100,000 labels may take, in any build, optimized or not; an address
/// sanitizer makes it slower. A quiet machine needs half a second at most and a loaded one twice as
/// long; a check of each label against all those before it takes 5,000,000,000 steps.
#define MAX_SECONDS (COMPILER_ADDRESS_SANITIZER ? 10.0 : 3.0)

/// Parse a source of any size and check its diagnostics and the time it takes.
///
/// \param what What it is, for the messages.
/// \param f The fixture to initialize; the caller frees it.
/// \param src The source.
/// \param r The reader to initialize; the caller frees its text.
/// \param read Called with each body, or NULL.
/// \param diags The expected diagnostics.
static void parseInTime(
    const char *what,
    ParserFixture *f,
    const char *src,
    BodyReader *r,
    void (*read)(BodyReader *r, Stmt *body),
    const char *diags) {
  clock_t start = clock();
  BodyReader_parse(f, src, r, read);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  printf("  %s: %.3f s\n", what, seconds);
  ParserFixture_expectDiags(f, diags);
  BodyReader_expectClosed(f);
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
}

// ---------------------------------------------------------------------------------------------
// The labels of a `switch`

/// A BodyReader::read: write the labels of each `switch`, in the order of its list: the value of a
/// `case`, `?` for one that has none, `default`. Each must be a label of that `switch`.
static void writeLabels(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering || s->kind != STMT_SWITCH)
      continue;
    StringBuffer_append(&r->text, r->text.length ? " [" : "[");
    const Stmt *last = NULL;
    for (const Stmt *l = s->u.switchOn.firstLabel; l; l = l->u.caseLabel.next) {
      TEST_ASSERT(l->u.caseLabel.target == s, "a label of this switch");
      if (last)
        StringBuffer_append(&r->text, " ");
      if (l->kind == STMT_DEFAULT) {
        TEST_ASSERT(l == s->u.switchOn.defaultLabel, "the switch knows its default");
        TEST_ASSERT(!l->u.caseLabel.value && !l->u.caseLabel.constant, "it has no constant");
        StringBuffer_append(&r->text, "default");
      } else if (l->u.caseLabel.constant) {
        ConstValue_format(r->sema->types, l->u.caseLabel.constant, &r->text);
      } else {
        StringBuffer_append(&r->text, "?");
      }
      last = l;
    }
    TEST_ASSERT(s->u.switchOn.lastLabel == last, "the end of the list");
    StringBuffer_append(&r->text, "]");
  }
  StmtWalk_done(&w);
}

/// A body and the labels of each `switch` in it.
typedef struct LabelRow {
  /// The statements.
  const char *src;
  /// The labels, as writeLabels() writes them, the outer `switch` first.
  const char *labels;
  /// The diagnostics, Clang's.
  const char *diags;
} LabelRow;

// clang-format off
static const LabelRow kLabels[] = {
    {"switch (i) { }", "[]", ""},
    {"switch (i) { case 3: ; case 1: case 2: ; default: ; case -4: ; }", "[3 1 2 default -4]", ""},
    {"switch (i) { default: case 1: case 2: ; case 3: ; }", "[1 2 default 3]", ""},
    {"switch (i) { while (i) { if (i) case 1: ; else { case 2: ; } } L: default: ; }",
     "[1 2 default]", ""},
    {"switch (i) { case 1: switch (l) { case 1: ; default: ; } case 2: ; }", "[1 2] [1 default]",
     ""},
    // Each constant has the value it is converted to.
    {"switch (i) { case 0xffffffff: ; case 0x100000005: ; case 'a': ; case EC: ; }",
     "[-1 5 97 7]", ""},
    {"switch (u) { case -1: ; case EC: ; }", "[4294967295 7]", ""},
    {"switch (l) { case -1: ; case 0xffffffff: ; }", "[-1 4294967295]", ""},
    {"switch (c) { case 300: ; }", "[300]", ""},
    // One with an error is a label without a value, or none; nothing is left of a `switch` with a
    // label that is there twice.
    {"switch (nope) { case 1: ; case 1: ; }", "[? ?]",
     "error 2:24 use of undeclared identifier 'nope'"},
    {"switch (i) { case i: ; case 2: ; }", "[2]",
     "error 2:34 expression is not an integer constant expression"},
    {"switch (i) { case 2: ; case 1: ; case 2: ; }", "",
     "error 2:54 duplicate case value '2' / note 2:34 previous case defined here"},
    {"switch (i) { case 1: ; switch (i) { default: ; default: ; } case 2: ; }", "[1 2]",
     "error 2:52 multiple default labels in one switch / note 2:63 previous case defined here"},
};
// clang-format on

/// The list of the labels of each `switch`, of the parts of its body in other statements too.
static void testLabelLists(void) {
  size_t failures = 0;
  for (size_t k = 0; k < sizeof(kLabels) / sizeof(kLabels[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "int i; unsigned u; long l; char c; enum E { EC = 7 };\nvoid f(void) { %s }\n",
        kLabels[k].src);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, writeLabels);
    printf("  row: %s\n", kLabels[k].src);
    ParserFixture_expectDiags(&f, kLabels[k].diags);
    BodyReader_expectClosed(&f);
    if (strcmp(r.text.data, kLabels[k].labels) != 0) {
      printf("    %s, expected %s\n", r.text.data, kLabels[k].labels);
      ++failures;
    }
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_ASSERT(!failures, "the labels of each switch");
  TEST_PASS();
}

/// A BodyReader::read: count the labels of the first `switch` of the body.
static void countLabels(BodyReader *r, Stmt *body) {
  const Stmt *s = body->u.compound.items[0];
  TEST_ASSERT(s->kind == STMT_SWITCH, "the switch is there");
  for (const Stmt *l = s->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    ++r->statements;
}

/// Parse a `switch` over many labels and check its time, how many it has, and its diagnostics.
///
/// \param what What they are, for the messages.
/// \param format The label of a number, with a `%d`.
/// \param count The number of labels.
/// \param end What follows them in the body of the `switch`.
/// \param diags The expected diagnostics.
static void checkManyLabels(
    const char *what,
    const char *format,
    int count,
    const char *end,
    const char *diags) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i; void f(void) { switch (i) {\n");
  // Neither in order nor in the reverse order: 7919 is prime to each count.
  for (int k = 0; k < count; ++k)
    StringBuffer_appendSprintf(&src, format, (int)(7919LL * k % count));
  StringBuffer_appendSprintf(&src, "%s } }\n", end);
  ParserFixture f;
  BodyReader r;
  parseInTime(what, &f, src.data, &r, *diags ? NULL : countLabels, diags);
  TEST_ASSERT(r.bodies == 1, "one body");
  if (!*diags)
    TEST_ASSERT(r.statements == (size_t)count, "each label is in the list");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// 100,000 `case`s and more, on statements of their own and all on one, with and without one that
/// is there twice.
static void testManyLabels(void) {
  checkManyLabels("100,000 cases", "case %d: ;\n", 100000, "", "");
  checkManyLabels("200,000 cases on one statement", "case %d:\n", 200000, ";", "");
  checkManyLabels(
      "100,000 cases, one twice",
      "case %d: ;\n",
      100000,
      "case 0: ;",
      "error 100002:6 duplicate case value '0' / note 2:6 previous case defined here");
  TEST_PASS();
}

/// A BodyReader::read: write the dump of the body.
static void dumpBody(BodyReader *r, Stmt *body) {
  StmtDump_print(r->sema, body, 0, &r->text);
}

/// The dump of 200,000 labels on one statement has a line for each, of the same indentation.
static void testDumpManyLabels(void) {
  enum { COUNT = 100000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int i) { switch (i)\n");
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "case %d: L%d:\n", k, k);
  StringBuffer_append(&src, "default: ; }\n");
  ParserFixture f;
  BodyReader r;
  parseInTime("the dump of 200,000 labels", &f, src.data, &r, dumpBody, "");
  TEST_ASSERT(r.text.length < COUNT * (size_t)80, "the dump is linear");
  const char *end = r.text.data + r.text.length;
  const char *last = "\n    label L99999\n    default -> switch 1:17\n    null\n";
  TEST_ASSERT(strcmp(end - strlen(last), last) == 0, "the last lines");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Labels and `goto`

/// Check that each `goto` of a body goes to the statement of its name in the body, and count them.
static void followGotos(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering)
      continue;
    if (s->kind == STMT_LABEL)
      TEST_ASSERT(s->u.label.decl->u.label.stmt == s, "a label knows its statement");
    if (s->kind != STMT_GOTO)
      continue;
    const Stmt *to = s->u.label.decl->u.label.stmt;
    TEST_ASSERT(to && to->kind == STMT_LABEL, "it goes to a label");
    TEST_ASSERT(to->range.start > body->range.start, "of this function");
    TEST_ASSERT(to->range.start < body->range.end, "and of no other");
    ++r->statements;
  }
  StmtWalk_done(&w);
}

/// 10,000 labels, a `goto` to each before it and one after it.
static void testManyGotos(void) {
  enum { COUNT = 10000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(void) {\n");
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "goto L%d; ", COUNT - 1 - k);
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "L%d: ", k);
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "goto L%d; ", k);
  StringBuffer_append(&src, "}\n");
  ParserFixture f;
  BodyReader r;
  parseInTime("10,000 labels", &f, src.data, &r, followGotos, "");
  TEST_ASSERT(r.statements == 2 * COUNT, "each goto");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// The names of labels are those of one function: the next one has its own, and may name one that
/// is only in the one before, which is an error.
static void testFunctionsApart(void) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(
      &f,
      "void f(void) { L: goto M; M: goto L; }\n"
      "void g(void) { goto L; { M: ; } L: goto M; }\n"
      "void h(void) { goto L; M: ; }\n"
      "void k(void) { L: ; }\n",
      &r,
      NULL);
  ParserFixture_expectDiags(&f, "error 3:21 use of undeclared label 'L'");
  TEST_ASSERT(r.bodies == 4, "each body");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);

  BodyReader_parse(
      &f,
      "void f(void) { L: goto M; M: goto L; }\nvoid g(void) { goto L; { M: ; } L: goto M; }\n",
      &r,
      followGotos);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(r.statements == 4, "each goto");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// A reader that keeps a label.
typedef struct LabelReader {
  /// The reader; the first field.
  BodyReader base;
  /// The label the body starts with.
  const Decl *label;
} LabelReader;

/// A BodyReader::read of a LabelReader: keep the declaration of the label the body starts with.
static void keepLabel(BodyReader *r, Stmt *body) {
  const Stmt *s = body->u.compound.items[0];
  TEST_ASSERT(s->kind == STMT_LABEL, "a label");
  TEST_ASSERT(s->u.label.decl->u.label.stmt == s, "it is on its statement");
  ((LabelReader *)r)->label = s->u.label.decl;
}

/// The declaration of a label is there after its function, and has no pointer into the body, which
/// is not; its name is not a label any more.
static void testReleased(void) {
  ParserFixture f;
  LabelReader r = {.label = NULL};
  BodyReader_parse(&f, "void f(void) { L: goto L; }\n", &r.base, keepLabel);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(r.label && r.label->kind == DECL_LABEL, "the declaration");
  TEST_ASSERT(strcmp(Decl_name(r.label), "L") == 0, "its name");
  TEST_ASSERT(!r.label->u.label.stmt, "its statement has gone");
  TEST_ASSERT(!r.label->ident->label, "the name is free");
  TEST_ASSERT(!f.sema.bodyLabels_.used, "no label is left");
  StringBuffer_done(&r.base.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

int test_sema_switch_main(void) {
  testLabelLists();
  testManyLabels();
  testDumpManyLabels();
  testManyGotos();
  testFunctionsApart();
  testReleased();
  return 0;
}
