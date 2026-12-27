/// \file test_stmt.c
/// Unit tests for the statements: the walk over each kind and over deep nestings, leaving out what
/// is in a statement, and the marks of errors.

#include "Stmt.h"

#include "StringBuffer.h"
#include "test_common.h"

/// No place in the source.
static const SMRange kNowhere = {NULL, NULL};

/// \param s A statement.
/// \return the letter that stands for its kind in the expected events.
static char letter(const Stmt *s) {
  switch (s->kind) {
  case STMT_NULL:
    return 'n';
  case STMT_COMPOUND:
    return 'C';
  case STMT_DECL:
    return 'd';
  case STMT_EXPR:
    return 'e';
  case STMT_IF:
    return 'I';
  case STMT_SWITCH:
    return 'S';
  case STMT_CASE:
    return 'K';
  case STMT_DEFAULT:
    return 'D';
  case STMT_WHILE:
    return 'W';
  case STMT_DO:
    return 'O';
  case STMT_FOR:
    return 'F';
  case STMT_LABEL:
    return 'L';
  case STMT_GOTO:
    return 'g';
  case STMT_BREAK:
    return 'b';
  case STMT_CONTINUE:
    return 'c';
  case STMT_RETURN:
    return 'r';
  case STMT_ATTRIBUTED:
    return 'A';
  }
  return '?';
}

/// Check the events of a walk: a statement's letter when it is entered, `(` before what is in it
/// and `)` when it is left.
///
/// \param root The statement, or NULL.
/// \param skip The kind of the statements whose insides are left out; STMT_NULL for none.
/// \param expected The events.
static void checkWalk(Stmt *root, StmtKind skip, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  StmtWalk w;
  StmtWalk_init(&w, root);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering) {
      StringBuffer_append(&out, ")");
      continue;
    }
    StringBuffer_appendSprintf(&out, "%c(", letter(s));
    if (skip != STMT_NULL && s->kind == skip)
      StmtWalk_skip(&w);
  }
  TEST_ASSERT(!StmtWalk_next(&w, &s, &entering), "the walk stays at its end");
  StmtWalk_done(&w);
  if (strcmp(out.data, expected) != 0)
    printf("  got:      %s\n  expected: %s\n", out.data, expected);
  TEST_ASSERT(strcmp(out.data, expected) == 0, "the events");
  StringBuffer_done(&out);
}

/// Every kind: its parts in the order of the source, the ones left out passed over, a reference to
/// another statement not followed.
static void testKinds(void) {
  BumpAlloc a;
  BumpAlloc_init(&a, 4096, 65536, 1024);
#define NEW(kind) Stmt_create(&a, kind, kNowhere)
  checkWalk(NULL, STMT_NULL, "");
  static const StmtKind kLeaves[] = {
      STMT_NULL, STMT_DECL, STMT_EXPR, STMT_GOTO, STMT_BREAK, STMT_CONTINUE, STMT_RETURN};
  static const char *const kLeafEvents[] = {"n()", "d()", "e()", "g()", "b()", "c()", "r()"};
  for (size_t i = 0; i < sizeof(kLeaves) / sizeof(kLeaves[0]); ++i)
    checkWalk(NEW(kLeaves[i]), STMT_NULL, kLeafEvents[i]);

  checkWalk(NEW(STMT_COMPOUND), STMT_NULL, "C()");
  Stmt *items[] = {NEW(STMT_EXPR), NEW(STMT_NULL), NEW(STMT_RETURN)};
  Stmt *compound = NEW(STMT_COMPOUND);
  compound->u.compound.items = items;
  compound->u.compound.count = 3;
  checkWalk(compound, STMT_NULL, "C(e()n()r())");

  Stmt *ifElse = NEW(STMT_IF);
  ifElse->u.ifElse.then = NEW(STMT_EXPR);
  checkWalk(ifElse, STMT_NULL, "I(e())");
  ifElse->u.ifElse.otherwise = NEW(STMT_NULL);
  checkWalk(ifElse, STMT_NULL, "I(e()n())");

  Stmt *loop = NEW(STMT_WHILE);
  Stmt *leave = NEW(STMT_BREAK);
  leave->u.jump.target = loop;
  loop->u.loop.body = leave;
  checkWalk(loop, STMT_NULL, "W(b())");
  loop = NEW(STMT_DO);
  loop->u.loop.body = NEW(STMT_CONTINUE);
  loop->u.loop.body->u.jump.target = loop;
  checkWalk(loop, STMT_NULL, "O(c())");
  Stmt *switchOn = NEW(STMT_SWITCH);
  switchOn->u.switchOn.body = compound;
  checkWalk(switchOn, STMT_NULL, "S(C(e()n()r()))");

  Stmt *forLoop = NEW(STMT_FOR);
  forLoop->u.forLoop.body = NEW(STMT_NULL);
  checkWalk(forLoop, STMT_NULL, "F(n())");
  forLoop->u.forLoop.init = NEW(STMT_DECL);
  checkWalk(forLoop, STMT_NULL, "F(d()n())");

  Stmt *caseLabel = NEW(STMT_CASE);
  caseLabel->u.caseLabel.body = NEW(STMT_DEFAULT);
  caseLabel->u.caseLabel.body->u.caseLabel.body = NEW(STMT_NULL);
  checkWalk(caseLabel, STMT_NULL, "K(D(n()))");
  Stmt *label = NEW(STMT_LABEL);
  label->u.label.body = NEW(STMT_GOTO);
  checkWalk(label, STMT_NULL, "L(g())");
  Stmt *attributed = NEW(STMT_ATTRIBUTED);
  attributed->u.attributed.body = label;
  checkWalk(attributed, STMT_NULL, "A(L(g()))");
  BumpAlloc_done(&a);
}

/// StmtWalk_skip() leaves out what is in a statement and no more; StmtWalk_parent() at both events.
static void testSkipAndParent(void) {
  BumpAlloc a;
  BumpAlloc_init(&a, 4096, 65536, 1024);
  Stmt *inner = NEW(STMT_COMPOUND);
  Stmt *innerItems[] = {NEW(STMT_EXPR), NEW(STMT_EXPR)};
  inner->u.compound.items = innerItems;
  inner->u.compound.count = 2;
  Stmt *loop = NEW(STMT_WHILE);
  loop->u.loop.body = inner;
  Stmt *outer = NEW(STMT_COMPOUND);
  Stmt *outerItems[] = {loop, NEW(STMT_RETURN)};
  outer->u.compound.items = outerItems;
  outer->u.compound.count = 2;
  checkWalk(outer, STMT_NULL, "C(W(C(e()e()))r())");
  checkWalk(outer, STMT_WHILE, "C(W()r())");
  checkWalk(outer, STMT_COMPOUND, "C()");
  checkWalk(outer, STMT_EXPR, "C(W(C(e()e()))r())");

  StmtWalk w;
  StmtWalk_init(&w, outer);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    const Stmt *parent = s == outer ? NULL
        : s == loop                 ? outer
        : s == inner                ? loop
        : s->kind == STMT_RETURN    ? outer
                                    : inner;
    TEST_ASSERT(StmtWalk_parent(&w, s) == parent, "the statement it is a part of");
  }
  StmtWalk_done(&w);
  // Given up in the middle, its memory is freed all the same.
  StmtWalk_init(&w, outer);
  StmtWalk_next(&w, &s, &entering);
  StmtWalk_done(&w);
  BumpAlloc_done(&a);
}

/// 200,000 statements, each in the one before it.
static void testDeep(void) {
  enum { DEPTH = 200000 };
  BumpAlloc a;
  BumpAlloc_init(&a, 65536, 1048576, 1024);
  Stmt *root = NEW(STMT_NULL);
  for (unsigned i = 1; i < DEPTH; ++i) {
    static const StmtKind kKinds[] = {STMT_CASE, STMT_IF, STMT_WHILE, STMT_LABEL, STMT_FOR};
    Stmt *s = NEW(kKinds[i % 5]);
    switch (s->kind) {
    case STMT_CASE:
      s->u.caseLabel.body = root;
      break;
    case STMT_IF:
      s->u.ifElse.otherwise = root;
      break;
    case STMT_WHILE:
      s->u.loop.body = root;
      break;
    case STMT_LABEL:
      s->u.label.body = root;
      break;
    default:
      s->u.forLoop.body = root;
      break;
    }
    root = s;
  }
  StmtWalk w;
  StmtWalk_init(&w, root);
  Stmt *s;
  bool entering;
  unsigned open = 0, deepest = 0, visited = 0;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering) {
      --open;
      continue;
    }
    ++visited;
    if (++open > deepest)
      deepest = open;
  }
  StmtWalk_done(&w);
  TEST_ASSERT_INT_EQ(visited, DEPTH, "each statement once");
  TEST_ASSERT_INT_EQ(deepest, DEPTH, "each in the one before it");
  TEST_ASSERT_INT_EQ(open, 0, "each left");
  BumpAlloc_done(&a);
}

/// An error in a part, a statement or an expression, marks the statement; without one the mark
/// stays as it was.
static void testErrors(void) {
  BumpAlloc a;
  BumpAlloc_init(&a, 4096, 65536, 1024);
  QualType none = {NULL, 0};
  Expr *good = Expr_create(&a, EXPR_INT_LITERAL, none, kNowhere, NULL);
  Expr *bad = Expr_create(&a, EXPR_INT_LITERAL, none, kNowhere, NULL);
  bad->flags |= EXPR_FLAG_HAS_ERROR;

  Stmt *s = NEW(STMT_IF);
  s->u.ifElse.cond = good;
  s->u.ifElse.then = NEW(STMT_NULL);
  Stmt_noteErrors(s);
  TEST_ASSERT(!s->hasError, "no part has an error");
  s->u.ifElse.otherwise = NEW(STMT_NULL);
  s->u.ifElse.otherwise->hasError = true;
  Stmt_noteErrors(s);
  TEST_ASSERT(s->hasError, "the last part has an error");
  s->u.ifElse.otherwise = NULL;
  Stmt_noteErrors(s);
  TEST_ASSERT(s->hasError, "an error stays noted");

#define CHECK_BAD(kind, field)                                     \
  do {                                                             \
    s = NEW(kind);                                                 \
    s->field = good;                                               \
    Stmt_noteErrors(s);                                            \
    TEST_ASSERT(!s->hasError, "an expression without an error");   \
    s->field = bad;                                                \
    Stmt_noteErrors(s);                                            \
    TEST_ASSERT(s->hasError, "an expression with an error in it"); \
  } while (0)
  CHECK_BAD(STMT_EXPR, u.expr.expr);
  CHECK_BAD(STMT_IF, u.ifElse.cond);
  CHECK_BAD(STMT_SWITCH, u.switchOn.cond);
  CHECK_BAD(STMT_WHILE, u.loop.cond);
  CHECK_BAD(STMT_DO, u.loop.cond);
  CHECK_BAD(STMT_CASE, u.caseLabel.value);
  CHECK_BAD(STMT_CASE, u.caseLabel.last);
  CHECK_BAD(STMT_FOR, u.forLoop.cond);
  CHECK_BAD(STMT_FOR, u.forLoop.step);
  CHECK_BAD(STMT_RETURN, u.ret.value);
#undef CHECK_BAD

  // A reference is no part.
  s = NEW(STMT_BREAK);
  s->u.jump.target = NEW(STMT_WHILE);
  s->u.jump.target->hasError = true;
  Stmt_noteErrors(s);
  TEST_ASSERT(!s->hasError, "the loop a break leaves is not in it");
  BumpAlloc_done(&a);
}

int test_stmt_main(void) {
  testKinds();
  testSkipAndParent();
  testDeep();
  testErrors();
  return 0;
}
