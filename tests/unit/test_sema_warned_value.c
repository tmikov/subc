/// \file test_sema_warned_value.c
/// Unit tests of what a warning takes for the value of an expression (Sema_foldForWarning(),
/// Sema_evaluateForWarning()), and of whether there may be one that is not known
/// (Sema_hasUnknownValue()): apart from what the other evaluations make of it, whichever is asked
/// first, and in linear time. Of Sema_isIntegerConstantExpr(), whose results are remembered beside
/// them, the same.

#include "BodyReader.h"
#include "SemaExprInternal.h"
#include "Tree.h"

#include "test_common.h"

#include <pthread.h>
#include <string.h>
#include <time.h>

/// The most seconds a chain of 100,000 operators may take: each asks for the value of its operands,
/// which takes 5,000,000,000 steps if none is kept.
#define MAX_SECONDS TEST_MAX_SECONDS(4)

/// What is asked of an expression.
typedef enum Question {
  /// Sema_foldConstant().
  ASK_CONSTANT,
  /// Sema_foldWrapped().
  ASK_WRAPPED,
  /// Sema_foldIgnoringEffects(), for what control does.
  ASK_CONTROL,
  /// Sema_foldForWarning() with FOLD_STRICT.
  ASK_STRICT,
  /// Sema_foldForWarning() with FOLD_SIDE_EFFECTS.
  ASK_EFFECTS,
  /// Sema_evaluateForWarning() with FOLD_STRICT.
  ASK_VALUE_STRICT,
  /// Sema_evaluateForWarning() with FOLD_SIDE_EFFECTS.
  ASK_VALUE_EFFECTS,
  /// The number of questions.
  QUESTION_COUNT,
} Question;

/// The names of the questions.
static const char *const kQuestions[QUESTION_COUNT] = {
    "constant",
    "wrapped",
    "control",
    "strict",
    "side effects",
    "value, strict",
    "value, side effects",
};

/// The answer if there is no value.
#define NONE INT64_MIN

/// The biggest `int`.
#define MAX "2147483647"

/// Operators that change no value, enough for a value to be worth an entry of the table.
#define LONG " + 0 + 0 + 0 + 0 + 0"

/// 1 where a constant is required, 0 for a warning.
#define DIFFERS "__builtin_constant_p(__builtin_object_size(arr + __builtin_constant_p(n), 0))"

/// \param s The state of sema.
/// \param e An expression.
/// \param q A question.
/// \return the answer: an integer, or NONE.
static int64_t ask(Sema *s, const Expr *e, Question q) {
  ConstValue v;
  bool known = false;
  switch (q) {
  case ASK_CONSTANT:
    known = Sema_foldConstant(s, e, &v);
    break;
  case ASK_WRAPPED:
    known = Sema_foldWrapped(s, e, &v);
    break;
  case ASK_CONTROL:
    known = Sema_foldIgnoringEffects(s, e, &v);
    break;
  case ASK_STRICT:
    known = Sema_foldForWarning(s, e, FOLD_STRICT, &v);
    break;
  case ASK_EFFECTS:
    known = Sema_foldForWarning(s, e, FOLD_SIDE_EFFECTS, &v);
    break;
  case ASK_VALUE_STRICT:
    known = Sema_evaluateForWarning(s, e, FOLD_STRICT, &v);
    break;
  case ASK_VALUE_EFFECTS:
    known = Sema_evaluateForWarning(s, e, FOLD_SIDE_EFFECTS, &v);
    break;
  case QUESTION_COUNT:
    break;
  }
  return known ? (int64_t)ConstValue_int(&v).lo : NONE;
}

/// An expression, and one that has it as a part.
typedef struct Pair {
  /// The part.
  const char *part;
  /// What is before it in the whole.
  const char *before;
  /// What is after it.
  const char *after;
  /// The answers about the part.
  int64_t partAnswers[QUESTION_COUNT];
  /// The answers about the whole.
  int64_t wholeAnswers[QUESTION_COUNT];
} Pair;

/// The answers of an expression: what is the same with a value of any type is there once.
#define ANSWERS(constant, wrapped, control, strict, effects) \
  { constant, wrapped, control, strict, effects, strict, effects }

/// INT_MIN, to which MAX + 1 wraps.
#define MIN (-INT64_C(2147483648))

// clang-format off
static const Pair kPairs[] = {
    {"__builtin_constant_p(n)", "", " + 1",
     ANSWERS(0, 0, NONE, NONE, NONE), ANSWERS(1, 1, NONE, NONE, NONE)},
    {"__builtin_constant_p(n++)", "", " + 1",
     ANSWERS(0, 0, 0, 0, 0), ANSWERS(1, 1, 1, 1, 1)},
    {"(g(), 3)", "", " + 1",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 4, NONE, 4)},
    // As Clang has it, a shift by as much as there is, and no undefined behaviour.
    {"(1 << 40)", "", " + 1",
     ANSWERS(MIN, MIN, MIN, MIN, MIN), ANSWERS(MIN + 1, MIN + 1, MIN + 1, MIN + 1, MIN + 1)},
    {"n", "", " + 1",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(1 / 0)", "", " + 1",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    // The division is what is passed over.
    {"((1 / 0), 3)", "", " + 1",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 4, NONE, 4)},
    {"(" MAX " + 1)", "", " + 1",
     ANSWERS(NONE, MIN, MIN, NONE, MIN), ANSWERS(NONE, MIN + 1, MIN + 1, NONE, MIN + 1)},
    // Long enough for the table: a side effect and an overflow in it count for the whole.
    {"((g(), 3)" LONG ")", "", " + 1",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 4, NONE, 4)},
    {"((g(), 3)" LONG ")", "", " + __builtin_constant_p(1)",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((" MAX " + 1)" LONG ")", "", " + 1",
     ANSWERS(NONE, MIN, MIN, NONE, MIN), ANSWERS(NONE, MIN + 1, MIN + 1, NONE, MIN + 1)},
    // After a side effect a `__builtin_constant_p` is not 1, however deep.
    {"(__builtin_constant_p(1) << 9)", "(g(), ", ")",
     ANSWERS(512, 512, 512, 512, 512), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((__builtin_constant_p(1) << 9)" LONG ")", "(g(), ", ")",
     ANSWERS(512, 512, 512, 512, 512), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((__builtin_constant_p(1) << 9)" LONG ")", "(g(), ", LONG ")",
     ANSWERS(512, 512, 512, 512, 512), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(__builtin_constant_p(n) << 9)", "(g(), ", ")",
     ANSWERS(0, 0, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((__builtin_constant_p(n++) << 9)" LONG ")", "(g(), ", ")",
     ANSWERS(0, 0, 0, 0, 0), ANSWERS(NONE, NONE, 0, NONE, 0)},
    {"(5" LONG ")", "(g(), ", ")",
     ANSWERS(5, 5, 5, 5, 5), ANSWERS(NONE, NONE, 5, NONE, 5)},
    {"(n << 9)", "(g(), ", ")",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    // This one has a value only after a side effect: 0 for what is constant but may have some.
    {"(5 / !__builtin_constant_p(0 && g()))", "(g(), ", ")",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, 5, NONE, 5)},
    // One that is not evaluated counts for nothing; what has no value may be there.
    {"(1 / 0)", "0 && ", "",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(0, 0, 0, 0, 0)},
    {"(5" LONG ")", "0 && ", "",
     ANSWERS(5, 5, 5, 5, 5), ANSWERS(0, 0, 0, 0, 0)},
    {"((g(), 3)" LONG ")", "1 ? 2 : ", "",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(2, 2, 2, 2, 2)},
    {"((g(), 3)" LONG ")", "__builtin_constant_p(", ")",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(0, 0, 0, 0, 0)},
    {"((n, 3)" LONG ")", "__builtin_constant_p(", ")",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(0, 0, NONE, NONE, NONE)},
    // Side effects are not passed over there, but in a cast to `void`.
    {"((g(), 3)" LONG ")", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(((void)n, 3)" LONG ")", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 3, NONE, 3)},
    {"(5" LONG ")", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(5, 5, 5, 5, 5), ANSWERS(5, 5, 5, 5, 5)},
    // The value of the condition is that of the second operand, with what is recorded there.
    {"((" MAX " + 1)" LONG ")", "", " ?: 2",
     ANSWERS(NONE, MIN, MIN, NONE, MIN), ANSWERS(NONE, MIN, MIN, NONE, MIN)},
    // A compound literal is evaluated as part of what reads it.
    {"(int){(g(), 3)}", "", " + 1",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 4, NONE, 4)},
    {"(int){(g(), 3)}", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((int){(g(), 3)}" LONG ")", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(int){((void)n, 3)}", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, 3, NONE, 3)},
    {"(int){__builtin_constant_p(1) ? (g(), 3) : 0}", "1 ? ", " : 0",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(int){(int){(g(), 3)}}", "__builtin_constant_p(1) ? ", " : 0",
     ANSWERS(NONE, NONE, 3, NONE, 3), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"(int){__builtin_constant_p(n)}", "", " + 1",
     ANSWERS(0, 0, NONE, NONE, NONE), ANSWERS(1, 1, NONE, NONE, NONE)},
    {"(int){" DIFFERS "}", "", " + 1",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(2, 2, 1, 1, 1)},
    {"((int){" DIFFERS "}" LONG ")", "(0, ", ")",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(1, 1, 0, 0, 0)},
    {"(int){" DIFFERS "}", "(g(), ", ")",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(NONE, NONE, 0, NONE, 0)},
    {"(int){" DIFFERS "}", "__builtin_constant_p(1) ? ", " : 5",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(1, 1, 0, 0, 0)},
    {"((struct S){1, " DIFFERS "}).b", "__builtin_constant_p(n++) ? 5 : ", "",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(1, 1, 0, 0, 0)},
    {"(int){(int){" DIFFERS "}}", "", " + 1",
     ANSWERS(1, 1, 0, 0, 0), ANSWERS(2, 2, 1, 1, 1)},
    {"((struct S){__builtin_constant_p(1), (g(), 2)}).a", "", " + 1",
     ANSWERS(NONE, NONE, 1, NONE, 1), ANSWERS(NONE, NONE, 2, NONE, 2)},
    // The same of a value of a structure, and of one that is copied.
    {"(0, (struct S){__builtin_constant_p(1), (g(), 2)}).b", "", " + 1",
     ANSWERS(NONE, NONE, 2, NONE, 2), ANSWERS(NONE, NONE, 3, NONE, 3)},
    {"((struct O){(struct S){__builtin_constant_p(1), (g(), 2)}}).s.a", "", " + 1",
     ANSWERS(NONE, NONE, 1, NONE, 1), ANSWERS(NONE, NONE, 2, NONE, 2)},
    {"((struct S)(struct S){(g(), 1), __builtin_constant_p(n++)}).b", "", " + 1",
     ANSWERS(NONE, NONE, 0, NONE, 0), ANSWERS(NONE, NONE, 1, NONE, 1)},
    {"((struct S){(g(), 2), __builtin_constant_p(1)}).b", "", " + 1",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((struct S){(g(), 2), __builtin_constant_p(n++)}).b", "", " + 1",
     ANSWERS(NONE, NONE, 0, NONE, 0), ANSWERS(NONE, NONE, 1, NONE, 1)},
    {"((int){__builtin_constant_p(0 && g())}" LONG ")", "(g(), ", ")",
     ANSWERS(1, 1, 1, 1, 1), ANSWERS(NONE, NONE, 0, NONE, 0)},
    {"((int){__builtin_constant_p(1)}" LONG ")", "(g(), ", ")",
     ANSWERS(1, 1, 1, 1, 1), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"((int){" MAX " + 1}" LONG ")", "", " + 1",
     ANSWERS(NONE, MIN, MIN, NONE, MIN), ANSWERS(NONE, MIN + 1, MIN + 1, NONE, MIN + 1)},
    // One in the operand of a `sizeof` counts for nothing.
    {"(int){(g(), " DIFFERS ")}", "(int)sizeof(", ")",
     ANSWERS(NONE, NONE, 0, NONE, 0), ANSWERS(4, 4, 4, 4, 4)},
    // A constant object of a block has the value of its initializer for a warning, whatever reads it.
    {"differs", "", " + 1",
     ANSWERS(0, 0, 0, 0, 0), ANSWERS(1, 1, 1, 1, 1)},
    {"unknown", "", " + 1",
     ANSWERS(NONE, NONE, NONE, NONE, NONE), ANSWERS(NONE, NONE, NONE, NONE, NONE)},
    {"copied.b", "(g(), ", ")",
     ANSWERS(0, 0, 0, 0, 0), ANSWERS(NONE, NONE, 0, NONE, 0)},
    {"always", "(g(), ", ")",
     ANSWERS(1, 1, 1, 1, 1), ANSWERS(NONE, NONE, 1, NONE, 1)},
};
// clang-format on

/// The pair being checked.
static const Pair *gPair;
/// What is asked first, and then.
static Question gFirst, gThen;
/// Whether the part is asked about first, and then the whole.
static bool gPartFirst;
/// Whether every answer was right.
static bool gRight;

/// Ask one question about one of the expressions.
///
/// \param s The state of sema.
/// \param e The expression.
/// \param isPart Whether it is the part.
/// \param q The question.
static void check(Sema *s, const Expr *e, bool isPart, Question q) {
  int64_t expected = isPart ? gPair->partAnswers[q] : gPair->wholeAnswers[q];
  int64_t found = ask(s, e, q);
  if (found == expected)
    return;
  printf(
      "  %s of %s%s%s, %s: %lld, expected %lld (first %s, then %s, %s first)\n",
      isPart ? "part" : "whole",
      gPair->before,
      gPair->part,
      gPair->after,
      kQuestions[q],
      (long long)found,
      (long long)expected,
      kQuestions[gFirst],
      kQuestions[gThen],
      gPartFirst ? "part" : "whole");
  gRight = false;
}

/// \param whole An expression.
/// \param text The text of a part of it.
/// \return the part, the outermost node written so.
static const Expr *findPart(Expr *whole, const char *text) {
  const Expr *found = NULL;
  size_t size = strlen(text);
  TreeWalk w;
  TreeWalk_init(&w, (TreeRef){.sort = TREE_EXPR, .node = whole});
  TreeStep step;
  while (!found && TreeWalk_next(&w, &step)) {
    if (step.ref.sort != TREE_EXPR || !step.ref.node)
      continue;
    const Expr *e = step.ref.node;
    // The range of a compound literal ends before its brace.
    size_t length = SMRange_size(e->range) + (e->kind == EXPR_COMPOUND_LITERAL);
    if (length == size && memcmp(e->range.start, text, size) == 0)
      found = e;
  }
  TreeWalk_done(&w);
  TEST_ASSERT(found, "the part is there");
  return found;
}

/// A BodyReader::read: ask both questions, each twice, the second time of what is remembered.
static void askBoth(BodyReader *r, Stmt *body) {
  Stmt *last = body->u.compound.items[body->u.compound.count - 1];
  const Expr *whole = Expr_ignoreParens(last->u.expr.expr);
  const Expr *part = findPart((Expr *)whole, gPair->part);
  Question order[] = {gFirst, gThen, gFirst, gThen};
  for (size_t i = 0; i < 4; ++i) {
    bool isPart = (i % 2 == 0) == gPartFirst;
    check(r->sema, isPart ? part : whole, isPart, order[i]);
  }
}

/// Each two questions, in both orders, of the part and then of the whole and the other way round:
/// every answer is the one it is alone.
static void testQuestions(void) {
  gRight = true;
  for (size_t i = 0; i < sizeof(kPairs) / sizeof(kPairs[0]); ++i) {
    gPair = &kPairs[i];
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "int g(void), arr[4];\nstruct S { int a, b; };\nstruct O { struct S s; };\nvoid f(int n) {\n"
        "const int differs = " DIFFERS
        ", unknown = __builtin_constant_p(n), always = "
        "__builtin_constant_p(1);\nconst struct S copied = (struct S){1, " DIFFERS
        "};\n"
        "%s%s%s;\n}\n",
        gPair->before,
        gPair->part,
        gPair->after);
    for (int k = 0; k < 2 * QUESTION_COUNT * QUESTION_COUNT; ++k) {
      gPartFirst = k % 2;
      gFirst = (Question)(k / 2 % QUESTION_COUNT);
      gThen = (Question)(k / 2 / QUESTION_COUNT);
      ParserFixture f;
      BodyReader r;
      BodyReader_parse(&f, src.data, &r, askBoth);
      TEST_ASSERT(r.bodies == 1 && !SourceMgr_hasErrors(&f.pp.tsm.sm), "it was read");
      StringBuffer_done(&r.text);
      ParserFixture_done(&f);
    }
    StringBuffer_done(&src);
  }
  TEST_ASSERT(gRight, "each answer is the one it is alone");
  TEST_PASS();
}

/// An expression that is an integer constant expression or not, and its value for a warning.
typedef struct Required {
  /// The expression, long enough for the table.
  const char *text;
  /// The value where a constant is required, or NONE.
  int64_t constant;
  /// The value for a warning, with FOLD_STRICT, or NONE.
  int64_t strict;
} Required;

static const Required kRequired[] = {
    {"5" LONG, 5, 5},
    {"n" LONG, NONE, NONE},
    {"__builtin_constant_p(n)" LONG, 0, NONE},
    {DIFFERS LONG, 1, 0},
    {"(" DIFFERS LONG ") + 1", 2, 1},
    {"(int)strlen(\"ab\")" LONG, NONE, NONE},
};

/// The row being checked.
static const Required *gRequired;
/// Whether it is asked first whether it is a constant expression.
static bool gConstantFirst;

/// A BodyReader::read: ask for both values, twice.
static void askRequired(BodyReader *r, Stmt *body) {
  const Expr *e = body->u.compound.items[0]->u.expr.expr;
  for (int i = 0; i < 4; ++i) {
    bool constant = (i % 2 == 0) == gConstantFirst;
    int64_t expected = constant ? gRequired->constant : gRequired->strict;
    int64_t found;
    if (constant) {
      ConstValue v;
      bool known = Sema_isIntegerConstantExpr(r->sema, e, &v);
      found = known ? (int64_t)ConstValue_int(&v).lo : NONE;
    } else {
      found = ask(r->sema, e, ASK_STRICT);
    }
    if (found == expected)
      continue;
    printf(
        "  %s, %s, question %d: %lld, expected %lld\n",
        gRequired->text,
        constant ? "constant expression" : "for a warning",
        i + 1,
        (long long)found,
        (long long)expected);
    gRight = false;
  }
}

/// What is remembered of a constant expression is not its value for a warning, nor the other way
/// round.
static void testRequired(void) {
  gRight = true;
  for (size_t i = 0; i < sizeof(kRequired) / sizeof(kRequired[0]) * 2; ++i) {
    gRequired = &kRequired[i / 2];
    gConstantFirst = i % 2;
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "int arr[4];\nunsigned long strlen(const char *);\nvoid f(int n) { %s; }\n",
        gRequired->text);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, askRequired);
    TEST_ASSERT(r.bodies == 1 && !SourceMgr_hasErrors(&f.pp.tsm.sm), "it was read");
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_ASSERT(gRight, "each value is the one it is alone");
  TEST_PASS();
}

/// A BodyReader::read: a value that is no integer.
static void askFloats(BodyReader *r, Stmt *body) {
  const Expr *e = body->u.compound.items[0]->u.expr.expr;
  ConstValue v;
  TEST_ASSERT(!Sema_foldForWarning(r->sema, e, FOLD_SIDE_EFFECTS, &v), "no integer");
  TEST_ASSERT(!Sema_evaluateForWarning(r->sema, e, FOLD_STRICT, &v), "a side effect");
  TEST_ASSERT(Sema_evaluateForWarning(r->sema, e, FOLD_SIDE_EFFECTS, &v), "a value");
  TEST_ASSERT(v.kind == CONST_VALUE_FLOAT, "a floating value");
  e = body->u.compound.items[1]->u.expr.expr;
  TEST_ASSERT(!Sema_evaluateForWarning(r->sema, e, FOLD_SIDE_EFFECTS, &v), "an address");
  // Of an address converted to an integer the value is not known.
  e = body->u.compound.items[2]->u.expr.expr;
  TEST_ASSERT(!Sema_foldForWarning(r->sema, e, FOLD_SIDE_EFFECTS, &v), "an address");
}

/// Values that are no integers.
static void testOtherValues(void) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(
      &f, "int a[2], g(void);\nvoid f(void) { (g(), 1.5); a + 1; (long)a; }\n", &r, askFloats);
  TEST_ASSERT(r.bodies == 1, "it was read");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// A call that Clang folds and subc does not.
#define NOT_FOLDED "__builtin_bitreverse8(1)"

/// An expression, and whether it may have a value that is not known.
typedef struct Unknown {
  /// The expression.
  const char *text;
  /// With FOLD_STRICT.
  bool strict;
  /// With FOLD_SIDE_EFFECTS.
  bool effects;
} Unknown;

static const Unknown kUnknown[] = {
    // Neither computed, nor a value of another format; and beside them what has a value, or none.
    {NOT_FOLDED, true, true},
    {"__builtin_bitreverse8(n)", false, false},
    {"__builtin_popcount(3)", false, false},
    {"strlen(\"ab\")", true, true},
    {"(long)strlen(\"ab\") + 1", true, true},
    {"strlen(\"ab\") + n", false, false},
    {"strlen(s)", false, false},
    {"n", false, false},
    {"h()", false, false},
    {"1 / 0", false, false},
    {"5", false, false},
    {"(int)4.0L", true, true},
    {"(int)4.0", false, false},
    {"(int)d", false, false},
    {"(int)(d + 4.0L)", false, false},
    // Under casts and operators.
    {"(enum E)(long)(" NOT_FOLDED ")", true, true},
    {"(enum E)(long)n", false, false},
    {"-(3 + " NOT_FOLDED ")", true, true},
    {"n + " NOT_FOLDED, false, false},
    {NOT_FOLDED " + 1 / 0", false, false},
    {"1 / (int)4.0L", true, true},
    {"1 / " NOT_FOLDED, true, true},
    {"4.0L > 3", true, true},
    {"d > 3", false, false},
    {"__extension__ (" NOT_FOLDED ")", true, true},
    {"_Generic(n, int: " NOT_FOLDED ")", true, true},
    {"(int){" NOT_FOLDED "}", true, true},
    {"(int){n}", false, false},
    {"k", true, true},
    {"kn", false, false},
    // In a comma: what is passed over matters to a warning that passes over nothing, if there is a
    // value.
    {"(0, " NOT_FOLDED ")", true, true},
    {"(n, " NOT_FOLDED ")", true, true},
    {"(n, (int)4.0L)", false, true},
    {"(n, n)", false, false},
    {"(" NOT_FOLDED ", 3)", true, false},
    {"((void)" NOT_FOLDED ", 3)", true, false},
    {"((int)4.0L, 3)", false, false},
    {"((1 / 0), 3)", false, false},
    {"((int){(" NOT_FOLDED ", 3)} + 0 + 0 + 0 + 0 + 0 + 0)", true, false},
    {"((int){((1 / 0), 3)} + 0 + 0 + 0 + 0 + 0 + 0)", false, false},
    {"(" NOT_FOLDED ", __builtin_constant_p(1))", true, true},
    {"((1 / 0), __builtin_constant_p(1))", false, false},
    // Only what is selected matters.
    {"1 ? 2 : " NOT_FOLDED, false, false},
    {"0 ? 2 : " NOT_FOLDED, true, true},
    {"1 ? n : " NOT_FOLDED, false, false},
    {"1 ? 2 : (int)4.0L", false, false},
    {"0 ? 2 : (int)4.0L", true, true},
    {NOT_FOLDED " ? 1 : 2", true, true},
    {"4.0L ? 1 : n", true, true},
    {"n ? 1 : " NOT_FOLDED, false, false},
    {"0 && " NOT_FOLDED, false, false},
    {"1 && " NOT_FOLDED, true, true},
    {NOT_FOLDED " && n", true, true},
    // Its value depends on an error.
    {"h(1) + 1", true, true},
    // Objects initialized by one.
    {"kl", true, true},
    {"o.a + 1", true, true},
    {"a[1]", true, true},
    {"((int[2]){1, " NOT_FOLDED "})[1]", false, false},
    {"kd[0]", true, true},
    {"kd2[1]", true, true},
    // Whether an operand that is not computed is a constant is not known either.
    {"__builtin_constant_p(strlen(\"ab\"))", true, true},
    {"__builtin_constant_p(" NOT_FOLDED ") + 1", true, true},
    {"__builtin_constant_p(strlen(s))", false, false},
    {"__builtin_constant_p(n)", false, false},
    {"__builtin_constant_p(n + " NOT_FOLDED ")", false, false},
    {"__builtin_constant_p(__builtin_constant_p(" NOT_FOLDED "))", true, true},
    {"__builtin_constant_p(" NOT_FOLDED ") ? 1 : n", true, true},
    {"kp", true, true},
    {"kq", true, true},
    {"kr.a + 1", true, true},
    {"kp0", false, false},
    // Characters that no constant expression reads.
    {"strlen(buf)", false, false},
    {"strlen(&buf[1])", false, false},
    {"strlen(bi)", false, false},
    {"strlen(o2.s)", false, false},
    {"strlen((char *)&n)", false, false},
    {"strlen(n ? \"a\" : \"b\")", false, false},
    {"strlen(cs)", false, false},
    {"strlen(cn)", false, false},
    {"strlen(ext)", false, false},
    {"strlen(0)", false, false},
    {"strcmp(o2.s, \"GET\")", false, false},
    {"strcmp(\"GET\", o2.s)", false, false},
    {"strncmp(buf, \"GET\", 3)", false, false},
    // Those it reads, and none.
    {"strlen(ck)", true, true},
    {"strlen(&ck[1])", true, true},
    {"strlen(kc)", true, true},
    {"strlen(o3.s)", true, true},
    {"strlen((n, \"ab\"))", true, true},
    {"strncmp(\"GET\", ck, " NOT_FOLDED ")", true, true},
    {"strncmp(buf, \"GET\", 0)", true, true},
    {"(int){strncmp(buf, \"GET\", 0)}", true, true},
    {"kb", true, true},
    {"memcpy(buf, ck, 0) == 0", true, true},
    {"memcpy(buf, ck, 1) == 0", false, false},
    // Of an allocation nothing is known but its size.
    {"malloc(4) == 0", false, false},
    {"__builtin_object_size(malloc(4), 0)", true, true},
    {"alloc(4) == 0", false, false},
    {"__builtin_object_size(alloc(4), 0)", true, true},
    // It goes by the types.
    {"__builtin_os_log_format_buffer_size(\"%d\", n)", true, true},
};

/// The row being checked.
static const Unknown *gUnknown;
/// Whether a value is asked for before.
static bool gFoldFirst;

/// A BodyReader::read: ask whether the value is unknown, in both ways, twice.
static void askUnknown(BodyReader *r, Stmt *body) {
  const Expr *e = body->u.compound.items[body->u.compound.count - 1]->u.expr.expr;
  if (gFoldFirst) {
    ask(r->sema, e, ASK_EFFECTS);
    ask(r->sema, e, ASK_STRICT);
  }
  for (int i = 0; i < 2; ++i) {
    bool effects = Sema_hasUnknownValue(r->sema, e, FOLD_SIDE_EFFECTS);
    bool strict = Sema_hasUnknownValue(r->sema, e, FOLD_STRICT);
    if (strict == gUnknown->strict && effects == gUnknown->effects)
      continue;
    printf("  %s: strict %d, side effects %d\n", gUnknown->text, strict, effects);
    gRight = false;
  }
}

/// Whether there may be a value that is not known, for both causes, whatever is asked before.
static void testUnknown(void) {
  gRight = true;
  for (size_t i = 0; i < 2 * sizeof(kUnknown) / sizeof(kUnknown[0]); ++i) {
    gUnknown = &kUnknown[i / 2];
    gFoldFirst = i % 2;
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "enum E { A }; int h(void); unsigned long strlen(const char *);\n"
        "int strcmp(const char *, const char *); void *malloc(unsigned long);\n"
        "int strncmp(const char *, const char *, unsigned long);\n"
        "void *memcpy(void *, const void *, unsigned long);\n"
        "void *alloc(int) __attribute__((alloc_size(1)));\n"
        "extern const char ext[]; char buf[8], bi[] = \"four\"; struct T { char s[4]; } o2;\n"
        "const char ck[] = \"four\"; const struct T o3 = {\"abc\"};\n"
        "void f(int n, double d, char *s) {\nconst int k = " NOT_FOLDED
        ", kn = n;\n"
        "const int kl = strlen(\"four\"), a[2] = {1, strlen(\"four\")};\n"
        "const int kb = (int){strncmp(buf, \"GET\", 0)};\n"
        "const struct { int a; } o = {strlen(\"four\")};\n"
        "const int kd[1] = {4.0L ? n : 2}, kd2[2] = {4.0L ? n : 2, 1};\n"
        "const int kp = __builtin_constant_p(strlen(\"four\"));\n"
        "static const int kq = __builtin_constant_p(strlen(\"four\"));\n"
        "static const struct { int a; } kr = {__builtin_constant_p(strlen(\"four\"))};\n"
        "static const int kp0 = __builtin_constant_p(n);\n"
        "const char *const cn = s; const char *const kc = \"four\"; const char cs[2] = {n, 0};\n"
        "%s;\n}\n",
        gUnknown->text);
    ParserFixture f;
    BodyReader r;
    BodyReader_parseFor(&f, UNKNOWN_LONG_DOUBLE_TARGET, src.data, &r, askUnknown);
    TEST_ASSERT(r.bodies == 1, "it was read");
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_ASSERT(gRight, "what is not known is told from what is none");
  TEST_PASS();
}

/// A BodyReader::read: ask about each node of the first expression.
static void askEach(BodyReader *r, Stmt *body) {
  TreeWalk w;
  TreeWalk_init(&w, (TreeRef){.sort = TREE_EXPR, .node = body->u.compound.items[0]->u.expr.expr});
  TreeStep step;
  size_t unknown = 0;
  while (TreeWalk_next(&w, &step)) {
    if (step.ref.sort == TREE_EXPR && step.ref.node)
      unknown += Sema_hasUnknownValue(r->sema, step.ref.node, FOLD_STRICT);
  }
  TreeWalk_done(&w);
  TEST_ASSERT(unknown >= 100000, "each operator");
}

/// Ask about each of 100,000 operators in each other whether its value is unknown.
///
/// \param first The innermost operand, whose value is not known.
static void checkLongUnknown(const char *first) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "void f(void) { %s", first);
  for (int i = 0; i < 100000; ++i)
    StringBuffer_append(&src, " + 1");
  StringBuffer_append(&src, "; }\n");
  clock_t start = clock();
  ParserFixture f;
  BodyReader r;
  BodyReader_parseFor(&f, UNKNOWN_LONG_DOUBLE_TARGET, src.data, &r, askEach);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  printf("  %s + 1...: %.3f s\n", first, seconds);
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Each operator of a chain asked about, for both causes.
static void testLongUnknown(void) {
  checkLongUnknown(NOT_FOLDED);
  checkLongUnknown("(int)4.0L");
  checkLongUnknown("(" NOT_FOLDED ", 3)");
  TEST_PASS();
}

/// The expressions asked about by askAgain().
static const Expr *gAsked[2];

/// A BodyReader::read: the value of the statement is ten times the number of the function.
static void askAgain(BodyReader *r, Stmt *body) {
  const Expr *e = body->u.compound.items[0]->u.expr.expr;
  gAsked[r->bodies - 1] = e;
  int64_t value = 10 * (int64_t)r->bodies;
  TEST_ASSERT(ask(r->sema, e, ASK_EFFECTS) == value, "its own value");
  TEST_ASSERT(ask(r->sema, e, ASK_EFFECTS) == value, "the value it had");
  TEST_ASSERT(!UintptrVoidTable_isEmpty(&r->sema->warnedValues_), "it was kept");
}

/// What was kept of a function is forgotten with it: the next one has its nodes at the same
/// addresses.
static void testNextDeclaration(void) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(
      &f, "void f(void) { 10" LONG "; }\nvoid g(void) { 20" LONG "; }\n", &r, askAgain);
  TEST_ASSERT(r.bodies == 2, "both were read");
  // The arena gives its memory back at once in a build with the sanitizer.
  TEST_ASSERT(COMPILER_ADDRESS_SANITIZER || gAsked[0] == gAsked[1], "at the same address");
  TEST_ASSERT(UintptrVoidTable_isEmpty(&f.sema.warnedValues_), "nothing is kept at the end");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Parse a chain of 100,000 operators, which warnings ask about while it is parsed.
///
/// \param before What is before the chain in a function.
/// \param term An operand with an operator.
/// \param after What is after the chain.
static void checkLong(const char *before, const char *term, const char *after) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(
      &src, "int g(void);\nvoid f(int n, int m, signed char c, int *a) { %s", before);
  for (int i = 0; i < 100000; ++i)
    StringBuffer_append(&src, term);
  StringBuffer_appendSprintf(&src, "%s; }\n", after);
  clock_t start = clock();
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  printf("  %s%s...%s: %.3f s\n", before, term, after, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Chains of operators each of which is asked about: those that fold, that do not, that fold with a
/// side effect or an overflow in them, and with an operand that is not evaluated.
static void testLong(void) {
  checkLong("n = 1", " << 0", "");
  checkLong("n = 1", " + (1 << 0)", "");
  checkLong("n = 0", " + (0, 1 << 0)", "");
  checkLong("n = 0", " + (char)(1 << 0)", "");
  checkLong("n = 1L", " << 0", "");
  checkLong("c = 1", " + 1L", "");
  checkLong("n = m", " << 0", "");
  checkLong("n = (g(), 1)", " << 0", "");
  checkLong("n = (" MAX " + 1)", " << 0", "");
  checkLong("n = 1 / 0", " << 0", "");
  checkLong("n = 1", " << __builtin_constant_p(n)", "");
  checkLong("n = 1", " << (__builtin_constant_p(1) - 1)", "");
  checkLong("n = 1", " && 1", "");
  checkLong("n = 0", " || 0", "");
  checkLong("n = m", " && 1", "");
  checkLong("c = ", "1 ? 1 << 0 : ", "1");
  checkLong("c = ", "0 ? 1 << 0 : ", "1");
  checkLong("c = ", "__builtin_constant_p(n) ? 1 << 0 : ", "1");
  checkLong("c = ", "__builtin_constant_p(n++) ? 1 << 0 : ", "1");
  checkLong("c = ", "- ", "1 << 0");
  checkLong("n = a[0", " + 0", "]");
  TEST_PASS();
}

/// Operators in each other on a small machine stack: what is asked of them takes none of it.
///
/// \param unused Unused.
/// \return NULL.
static void *askDeep(void *unused) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int n, signed char c) { c = ");
  for (int i = 0; i < 200000; ++i)
    StringBuffer_append(&src, "~ ");
  StringBuffer_append(&src, "1; }\n");
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src.data, &r, NULL);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  return unused;
}

/// askDeep() on a stack of 256 KB.
static void testDeep(void) {
  pthread_attr_t attr;
  pthread_t thread;
  TEST_ASSERT(!pthread_attr_init(&attr), "the attributes");
  TEST_ASSERT(!pthread_attr_setstacksize(&attr, 256 * 1024), "a small stack");
  TEST_ASSERT(!pthread_create(&thread, &attr, askDeep, NULL), "a thread");
  TEST_ASSERT(!pthread_join(thread, NULL), "it ends");
  pthread_attr_destroy(&attr);
  TEST_PASS();
}

int test_sema_warned_value_main(void) {
  testQuestions();
  testRequired();
  testOtherValues();
  testUnknown();
  testLongUnknown();
  testNextDeclaration();
  testLong();
  testDeep();
  return 0;
}
