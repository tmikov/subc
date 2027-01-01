/// \file test_sema_waiting.c
/// Unit tests of the warnings that wait for the end of a function body and are given only if
/// control comes to both of two expressions (Sema_warnWhenBothRun()): which marks give one, in the
/// record of a GNU range, in an operand that is built again, and without marks.

#include "ParserFixture.h"
#include "SemaExprInternal.h"
#include "SemaFlow.h"

#include "test_common.h"

/// The mark of an expression that the warning does not enter.
#define NOT_ENTERED (-1)

/// A warning over the operands of `x + y`, and what is known of them.
typedef struct WaitingRow {
  /// What it is.
  const char *what;
  /// The two expressions: `x` and `y` for the operands, `(` for `x` in parentheses.
  char e, other;
  /// The marks of `x` and `y`: a FlowMark, or NOT_ENTERED.
  int x, y;
  /// Whether it is given.
  bool given;
} WaitingRow;

static const WaitingRow kRows[] = {
    {"both reached", 'x', 'y', FLOW_REACHED, FLOW_REACHED, true},
    {"the first dead", 'x', 'y', FLOW_DEAD, FLOW_REACHED, false},
    {"the second dead", 'x', 'y', FLOW_REACHED, FLOW_DEAD, false},
    {"neither", 'x', 'y', FLOW_DEAD, FLOW_DEAD, false},
    {"the first not met", 'x', 'y', FLOW_NOT_MET, FLOW_REACHED, true},
    {"the second not met", 'x', 'y', FLOW_REACHED, FLOW_NOT_MET, true},
    {"one not met, the other dead", 'x', 'y', FLOW_NOT_MET, FLOW_DEAD, false},
    {"the same twice, reached", 'x', 'x', FLOW_REACHED, NOT_ENTERED, true},
    {"the same twice, dead", 'x', 'x', FLOW_DEAD, NOT_ENTERED, false},
    {"in parentheses, dead", '(', 'y', FLOW_DEAD, FLOW_REACHED, false},
    {"in parentheses, the other way round", 'y', '(', FLOW_DEAD, FLOW_REACHED, false},
};

/// How the warning of a row comes to the queue.
typedef enum WaitingPath {
  /// As it is.
  PATH_PLAIN,
  /// In the record of an element of a GNU range, for three elements.
  PATH_RECORD,
  /// In the operand of a `sizeof` that runs, which is built a second time.
  PATH_AGAIN,
  /// In an operand that is given where it is and is built again after it, which nothing asks for.
  PATH_REPLACED,
  /// After an error: no marks, each is given.
  PATH_ERROR,
  /// In a function that nothing is said of: none is.
  PATH_DROP,
} WaitingPath;

/// Check the entry of an expression in the marks, and set it.
///
/// \param marks The marks.
/// \param e The expression.
/// \param mark What it becomes; NOT_ENTERED if it is not to be there.
static void setMark(UintptrVoidTable *marks, const Expr *e, int mark) {
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(marks, (uintptr_t)e);
  TEST_ASSERT((entry != NULL) == (mark != NOT_ENTERED), "the expressions that decide are entered");
  if (entry)
    entry->value = (void *)(uintptr_t)mark;
}

/// Give the warning of a row in a function body, and check how many times it is reported.
///
/// \param row The row.
/// \param path How it comes to the queue.
/// \param times The number of times.
static void check(const WaitingRow *row, WaitingPath path, size_t times) {
  printf("  %s (%d)\n", row->what, (int)path);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "1 + 2");
  Expr *sum = ParserFixture_parseExpr(&f);
  const Expr *x = sum->u.binary.lhs, *y = sum->u.binary.rhs;
  Sema *s = &f.sema;
  // Not a literal, which is not built again.
  Expr *name = Expr_create(s->cur, EXPR_DECL_REF, x->type, x->range, x->loc);
  name->u.declRef.decl = NULL;
  x = name;
  Expr *paren = Expr_create(s->cur, EXPR_PAREN, x->type, x->range, x->loc);
  paren->u.paren.sub = (Expr *)x;
  const Expr *e = row->e == 'x' ? x : row->e == 'y' ? y : paren;
  const Expr *other = row->other == 'x' ? x : row->other == 'y' ? y : paren;
  EvalContext around = Sema_enterContext(s, EVAL_PLACE_BODY);
  if (path == PATH_RECORD)
    DiagRecorder_begin(&s->recorder, s->cur);
  EvalContext body = s->context;
  size_t mark = Sema_markAgain(s);
  if (path == PATH_AGAIN)
    Sema_enterContext(s, EVAL_PLACE_OPERAND);
  if (path == PATH_REPLACED)
    s->context.again = EVAL_AGAIN_OPEN;
  Sema_warnWhenBothRun(s, e, other, e->loc, WARN_TAUTOLOGICAL_COMPARE, "of %d", 2);
  Sema_leaveContext(s, body);
  if (path == PATH_AGAIN || path == PATH_REPLACED)
    Sema_finishOperand(s, mark, path == PATH_AGAIN ? OPERAND_RUN : OPERAND_RUN_NONE);
  if (path == PATH_RECORD)
    Sema_replayDiags(s, DiagRecorder_end(&s->recorder), 2);
  ParserFixture_expectDiags(&f, "");
  UintptrVoidTable marks;
  UintptrVoidTable_initWithCapacity(&marks, 8);
  bool judged = path != PATH_ERROR && path != PATH_DROP;
  if (judged) {
    TEST_ASSERT(Sema_collectWaiting(s, &marks), "something decides");
    setMark(&marks, x, row->x);
    setMark(&marks, y, row->y);
    TEST_ASSERT(!UintptrVoidTable_find(&marks, (uintptr_t)paren), "parentheses do not decide");
  }
  WaitingVerdict verdict = judged ? WAITING_BY_MARKS
      : path == PATH_ERROR        ? WAITING_GIVE
                                  : WAITING_DROP;
  Sema_flushWaiting(s, verdict, judged ? &marks : NULL);
  UintptrVoidTable_done(&marks);
  Sema_leaveContext(s, around);
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == times, "the times it is given");
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  ParserFixture_done(&f);
}

static void testBothRun(void) {
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    const WaitingRow *row = &kRows[i];
    check(row, PATH_PLAIN, row->given ? 1 : 0);
    check(row, PATH_RECORD, row->given ? 3 : 0);
    check(row, PATH_AGAIN, row->given ? 1 : 0);
    check(row, PATH_ERROR, 1);
    check(row, PATH_DROP, 0);
  }
  TEST_PASS();
}

/// Clang's graph has what is built the second time, not the expressions of the first, but for a
/// literal, of which there is one: it alone decides.
static void testReplaced(void) {
  static const WaitingRow kReplaced[] = {
      {"replaced", 'x', 'y', NOT_ENTERED, FLOW_REACHED, true},
      {"replaced, the literal dead", 'x', 'y', NOT_ENTERED, FLOW_DEAD, false},
      {"replaced, the literal first and dead", 'y', 'x', NOT_ENTERED, FLOW_DEAD, false},
  };
  for (size_t i = 0; i < sizeof(kReplaced) / sizeof(kReplaced[0]); ++i)
    check(&kReplaced[i], PATH_REPLACED, kReplaced[i].given ? 1 : 0);
  TEST_PASS();
}

int test_sema_waiting_main(void) {
  testBothRun();
  testReplaced();
  return 0;
}
