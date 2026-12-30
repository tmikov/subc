/// \file test_sema_gnu_conditional.c
/// Unit tests of GNU `a ?: b`, on x86_64-linux-gnu: its second operand in the tree, the value of
/// the condition (EXPR_OPAQUE_VALUE) under the conversions to the type of the result; its value as
/// a constant, that of the second operand by itself too; that the condition is there once for the
/// uses, the side effects and the diagnostics; chains of thousands of them; and its text.
///
/// The expected trees, values and diagnostics are Clang 18's.

#include "../../src/SemaConstInternal.h"
#include "../../src/SemaExprInternal.h"
#include "DeclDump.h"
#include "ParserFixture.h"
#include "Stmt.h"
#include "test_common.h"

#include <string.h>

/// Check the second operands of the conditional operators without one written that are under \p e
/// through the operands of conditional operators, parentheses and conversions. Recursive: for small
/// trees.
///
/// \param e An expression.
/// \return the number of those operators.
static unsigned checkOmitted(const Expr *e) {
  e = Expr_ignoreParenImpCasts(e);
  if (e->kind != EXPR_CONDITIONAL)
    return 0;
  const Expr *cond = e->u.conditional.cond, *lhs = e->u.conditional.lhs;
  TEST_ASSERT(lhs, "it has a second operand");
  unsigned count = checkOmitted(cond) + checkOmitted(e->u.conditional.rhs);
  const Expr *value = lhs;
  while (value->kind == EXPR_IMPLICIT_CAST)
    value = value->u.cast.operand;
  if (!e->u.conditional.omitted) {
    TEST_ASSERT(value->kind != EXPR_OPAQUE_VALUE, "an operand that is written");
    return count + checkOmitted(lhs);
  }
  TEST_ASSERT(value->kind == EXPR_OPAQUE_VALUE, "the value of an expression");
  TEST_ASSERT(value->u.opaque.source == cond, "of the condition");
  TEST_ASSERT(
      value->type.type == cond->type.type && value->type.quals == cond->type.quals &&
          value->category == cond->category,
      "of its type and category");
  TEST_ASSERT(
      value->range.start == cond->range.start && value->range.end == cond->range.end &&
          value->loc == cond->loc && SemaConst_exprLoc(value) == SemaConst_exprLoc(cond),
      "at its place");
  const unsigned flags =
      EXPR_FLAG_BOOLEAN | EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_NOT_ICE | EXPR_ERROR_MARKS;
  TEST_ASSERT(((value->flags ^ cond->flags) & flags) == 0, "as constant, boolean and valid as it");
  TEST_ASSERT(
      Expr_isUnchecked(e) || QualType_isSame(lhs->type, e->type) ||
          QualType_isSameUnqualified(lhs->type, e->type),
      "converted to the type of the result");
  return count + 1;
}

// ---------------------------------------------------------------------------------------------
// The tree

/// A function whose body ends with an expression statement, and what that is.
typedef struct TreeRow {
  /// The declaration before it, and its parameters: `decls void f(params) { expr; }`.
  const char *decls;
  /// The parameters.
  const char *params;
  /// The expression.
  const char *expr;
  /// Its tree, as ParserFixture_describeExpr() describes it, with the implicit conversions.
  const char *tree;
  /// Its type.
  const char *type;
  /// The number of operators without a second operand.
  unsigned omitted;
} TreeRow;

/// A ParserBodyObserver that checks the last statement of a body against a TreeRow.
///
/// \param context The TreeRow.
/// \param fn The definition.
static void checkTree(void *context, const Decl *fn) {
  const TreeRow *row = context;
  const Stmt *body = fn->u.function.body;
  const Stmt *s = body->u.compound.items[body->u.compound.count - 1];
  TEST_ASSERT(s->kind == STMT_EXPR, "an expression statement");
  ParserFixture_expectTree(s->u.expr.expr, true, row->tree);
  ParserFixture_expectTypeSpelled(s->u.expr.expr->type, row->type);
  TEST_ASSERT(checkOmitted(s->u.expr.expr) == row->omitted, "the operators without an operand");
}

/// The value of a variable, read.
#define READ(T, N) "(implicit " T " LValueToRValue " N ")"
/// The value of a parameter `i`.
#define I READ("int", "i")

/// The second operand has the conversions of an operand that is written, over the value of the
/// condition, which has its own; none if that is of the type of the result.
static void testTrees(void) {
  static const TreeRow rows[] = {
      {"",
       "int i",
       "i ?: 2.0",
       "(?: " I " (implicit double IntegralToFloating <omitted>) 2.0)",
       "double",
       1},
      {"",
       "int *p",
       "p ?: 0",
       "(?: " READ("int *", "p") " <omitted> (implicit int * NullToPointer 0))",
       "int *",
       1},
      {"",
       "int *p",
       "0 ?: p",
       "(?: 0 (implicit int * NullToPointer <omitted>) " READ("int *", "p") ")",
       "int *",
       1},
      {"",
       "int i",
       "(void *)0 ?: &i",
       "(?: (cast void * 0) (implicit int * NullToPointer <omitted>) (& i))",
       "int *",
       1},
      {"",
       "int *p, void *v",
       "p ?: v",
       "(?: " READ("int *", "p") " (implicit void * BitCast <omitted>) " READ("void *", "v") ")",
       "void *",
       1},
      {"",
       "int *p, const void *v",
       "v ?: p",
       "(?: (implicit const void * LValueToRValue v) <omitted> (implicit const void * "
       "BitCast (implicit int * LValueToRValue p)))",
       "const void *",
       1},
      {"",
       "int *p, const int *q",
       "p ?: q",
       "(?: (implicit int * LValueToRValue p) (implicit const int * BitCast <omitted>) "
       "(implicit const int * LValueToRValue q))",
       "const int *",
       1},
      {"",
       "int (*p)[], int (*q)[3]",
       "p ?: q",
       "(?: (implicit int (*)[] LValueToRValue p) (implicit int (*)[3] BitCast <omitted>) "
       "(implicit int (*)[3] LValueToRValue q))",
       "int (*)[3]",
       1},
      {"",
       "int i, int *p",
       "i ?: p",
       "(?: " I " (implicit int * IntegralToPointer <omitted>) " READ("int *", "p") ")",
       "int *",
       1},
      {"",
       "int i",
       "i ?: (void)0",
       "(?: " I " (implicit void ToVoid <omitted>) (cast void 0))",
       "void",
       1},
      {"",
       "_Atomic int a",
       "a ?: 1L",
       "(?: (implicit int AtomicToNonAtomic (implicit _Atomic(int) LValueToRValue a)) "
       "(implicit long IntegralCast <omitted>) 1L)",
       "long",
       1},
      // The promotion of the condition is not one with the conversion of its value.
      {"",
       "unsigned char c, unsigned u",
       "c ?: u",
       "(?: (implicit int IntegralCast (implicit unsigned char LValueToRValue c)) (implicit "
       "unsigned int IntegralCast <omitted>) (implicit unsigned int LValueToRValue u))",
       "unsigned int",
       1},
      {"",
       "int i, _Complex double z",
       "i ?: z",
       "(?: (implicit int LValueToRValue i) (implicit _Complex double FloatingRealToComplex "
       "(implicit double IntegralToFloating <omitted>)) (implicit _Complex double "
       "LValueToRValue z))",
       "_Complex double",
       1},
      {"",
       "_Complex float z, double d",
       "z ?: d",
       "(?: (implicit _Complex float LValueToRValue z) (implicit _Complex double "
       "FloatingComplexCast <omitted>) (implicit _Complex double FloatingRealToComplex "
       "(implicit double LValueToRValue d)))",
       "_Complex double",
       1},
      {"int g(void); int h(void);",
       "void",
       "g ?: h",
       "(?: (implicit int (*)(void) FunctionToPointerDecay g) <omitted> (implicit int "
       "(*)(void) FunctionToPointerDecay h))",
       "int (*)(void)",
       1},
      {"",
       "int a, int b, long c",
       "a ?: b ?: c",
       "(?: (implicit int LValueToRValue a) (implicit long IntegralCast <omitted>) (?: "
       "(implicit int LValueToRValue b) (implicit long IntegralCast <omitted>) (implicit "
       "long LValueToRValue c)))",
       "long",
       2},
      {"",
       "int a, int b, long c",
       "(a ?: b) ?: c",
       "(?: paren((?: (implicit int LValueToRValue a) <omitted> (implicit int "
       "LValueToRValue b))) (implicit long IntegralCast <omitted>) (implicit long "
       "LValueToRValue c))",
       "long",
       2},
      {"", "int i", "i ? i ?: 1 : 2", "(?: " I " (?: " I " <omitted> 1) 2)", "int", 1},
      {"int g(void); int h(void);",
       "void",
       "g() ?: h()",
       "(?: (call (implicit int (*)(void) FunctionToPointerDecay g)) <omitted> (call "
       "(implicit int (*)(void) FunctionToPointerDecay h)))",
       "int",
       1},
      {"", "int i", "i++ ?: 1", "(?: (post++ i) <omitted> 1)", "int", 1},
      {"", "int i", "!i ?: 2", "(?: (! " I ") <omitted> 2)", "int", 1},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    TreeRow row = rows[i];
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "%s void f(%s) { %s; }", row.decls, row.params, row.expr);
    printf("  row: %s\n", src.data);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    Parser_setBodyObserver(&f.parser, checkTree, &row);
    ParserFixture_parse(&f);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Of operands with an error, the operator has no type, its second operand no conversion; two
/// structures are an error, and make no conditional operator.
static void testErrors(void) {
  ParserFixture f;
  Expr *e = ParserFixture_parseExprIn(
      &f, "x86_64-linux-gnu", "1 ?: bad", 0, "error 1:6 use of undeclared identifier 'bad'");
  TEST_ASSERT(e && Expr_isUnchecked(e), "not checked");
  ParserFixture_expectTree(e, true, "(?: 1 <omitted> (recovery))");
  TEST_ASSERT(checkOmitted(e) == 1, "the value of the condition");
  TEST_ASSERT(!(e->u.conditional.lhs->flags & EXPR_ERROR_MARKS), "which has no error");
  ParserFixture_done(&f);

  e = ParserFixture_parseExprIn(
      &f, "x86_64-linux-gnu", "bad ?: 1", 0, "error 1:1 use of undeclared identifier 'bad'");
  TEST_ASSERT(e && checkOmitted(e) == 1, "the value of the condition");
  TEST_ASSERT(Expr_isUnchecked(e->u.conditional.lhs), "with its error");
  ParserFixture_done(&f);

  ParserFixture_init(&f, "x86_64-linux-gnu", "struct S { int m; } s; int x = sizeof(s ?: s);");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f, "error 1:41 used type 'struct S' where arithmetic or pointer type is required");
  ParserFixture_done(&f);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The value

/// A constant expression that is a conditional operator, maybe in parentheses or converted.
typedef struct ValueRow {
  /// The expression.
  const char *src;
  /// What it is as the value of an enumeration constant.
  ConstStatus status;
  /// The value, if it has one.
  int64_t value;
  /// The value of its second operand by itself.
  int64_t second;
  /// The diagnostics.
  const char *diags;
} ValueRow;

/// The warning about a constant that is no integer constant expression, at the start.
#define FOLDED                                                                                   \
  "warning 1:1 expression is not an integer constant expression; folding it to a constant is a " \
  "GNU extension"

/// The value of the condition is the value if it is not zero, converted once; an overflow in the
/// condition is reported once. The second operand by itself has that value too, also if the
/// condition does not select it.
static void testValues(void) {
  static const ValueRow rows[] = {
      {"1 ?: 2", CONST_STATUS_ICE, 1, 1, ""},
      {"0 ?: 2", CONST_STATUS_ICE, 2, 0, ""},
      {"-1 ?: 1u", CONST_STATUS_ICE, 4294967295, 4294967295, ""},
      {"(int)(1 ?: 2.0)", CONST_STATUS_FOLDED, 1, 1, FOLDED},
      {"(int)(0 ?: 2.0)", CONST_STATUS_FOLDED, 2, 0, FOLDED},
      {"1 ?: 1 / 0", CONST_STATUS_ICE, 1, 1, ""},
      {"0 ?: 1 / 0",
       CONST_STATUS_NOT_CONSTANT,
       0,
       0,
       "error 1:1 expression is not an integer constant expression / note 1:8 division by zero"},
      {"1 ?: (1, 2)", CONST_STATUS_ICE, 1, 1, ""},
      {"0 ?: (1, 2)", CONST_STATUS_FOLDED, 2, 0, FOLDED},
      {"1 ?: 2 ?: 3", CONST_STATUS_ICE, 1, 1, ""},
      {"0 ?: 0 ?: 3L", CONST_STATUS_ICE, 3, 0, ""},
      {"(0 ?: 2) ?: 3L", CONST_STATUS_ICE, 2, 2, ""},
      {"(0 ?: 0) ?: 3L", CONST_STATUS_ICE, 3, 0, ""},
      {"2147483647 + 1 ?: 3L",
       CONST_STATUS_ICE,
       -2147483648,
       -2147483648,
       "warning 1:12 overflow in expression; result is -2147483648 with type 'int'"},
      {"(2147483647 + 1 ?: 3) ?: 3L",
       CONST_STATUS_ICE,
       -2147483648,
       -2147483648,
       "warning 1:13 overflow in expression; result is -2147483648 with type 'int'"},
      // As the conversion of an operand that is written.
      {"(int)(long)(3 ?: (int *)0)",
       CONST_STATUS_FOLDED,
       3,
       3,
       FOLDED " / note 1:6 this conversion is not allowed in a constant expression"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const ValueRow *row = &rows[i];
    printf("  row: %s\n", row->src);
    ParserFixture f;
    ParserFixture_initWith(&f, "x86_64-linux-gnu", row->src, PARSER_FIXTURE_PEDANTIC);
    Expr *e = ParserFixture_parseExpr(&f);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ConstValue v;
    ConstStatus status = Sema_checkConstant(&f.sema, e, CONST_ENUMERATOR, &v);
    ParserFixture_expectDiags(&f, row->diags);
    TEST_ASSERT(status == row->status, "the status is Clang's");
    if (status != CONST_STATUS_NOT_CONSTANT)
      TEST_ASSERT(
          Int128_scmp(ConstValue_int(&v), Int128_fromS64(row->value)) == 0, "the value is Clang's");
    const Expr *cond = e;
    while (cond->kind != EXPR_CONDITIONAL)
      cond = cond->kind == EXPR_CAST ? cond->u.cast.operand : Expr_ignoreParenImpCasts(cond);
    // Made an integer, as the evaluation of an integer is asked for.
    QualType wide = Sema_builtinType(&f.sema, TY_LLONG);
    Expr *second = Sema_actOnCast(&f.sema, e->range.start, wide, cond->u.conditional.lhs);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    TEST_ASSERT(Sema_foldWrapped(&f.sema, second, &v), "the second operand has a value");
    TEST_ASSERT(
        Int128_scmp(ConstValue_int(&v), Int128_fromS64(row->second)) == 0, "of the condition");
    ParserFixture_expectDiags(&f, "");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Once

/// \param s The state of sema.
/// \param e An expression.
/// \return whether evaluating it may have side effects.
static bool mayHaveEffects(Sema *s, const Expr *e) {
  return Sema_hasSideEffects(s, (TreeRef){.sort = TREE_EXPR, .node = e}, SIDE_EFFECTS_POSSIBLE);
}

/// What the condition does and what is said of it is there once.
static void testOnce(void) {
  static const struct {
    /// The source.
    const char *src;
    /// The diagnostics.
    const char *diags;
  } rows[] = {
      {"static int g(void); int f(void) { return g() ?: g(); }",
       "warning 1:12 function 'g' has internal linkage but is not defined / note 1:42 used here"},
      {"int f(void) { return g() ?: 1; }",
       "error 1:22 call to undeclared function 'g'; ISO C99 and later do not support implicit "
       "function declarations"},
      {"int f(int i) { return i++ ?: 1; }", ""},
      {"int f(int i) { return sizeof(i++ ?: 1); }",
       "warning 1:29 expression with side effects has no effect in an unevaluated context"},
      {"char f(void) { return 300 ?: 1; }",
       "warning 1:23 implicit conversion from 'int' to 'char' changes value from 300 to 44"},
      {"char f(int i) { return (i ? 300 : 1) ?: 2; }",
       "warning 1:29 implicit conversion from 'int' to 'char' changes value from 300 to 44"},
      {"_Bool f(void) { return 2 ?: 3; }", ""},
      {"int f(int a, int b, int c) { return !(!a ?: !b) == c; }",
       "warning 1:37 logical not is only applied to the left hand side of this comparison / "
       "note 1:37 add parentheses after the '!' to evaluate the comparison first / "
       "note 1:37 add parentheses around left hand side expression to silence this warning"},
      {"float f(void) { return 16777217 ?: 1.0f; }",
       "warning 1:24 implicit conversion from 'int' to 'float' changes value from 16777217 to "
       "16777216"},
      {"int i; void f(void) { i = 2147483647 + 1 ?: 1L; }",
       "warning 1:38 overflow in expression; result is -2147483648 with type 'int'"},
      {"_Static_assert(2147483647 + 1 ?: 1L, \"\");",
       "warning 1:27 overflow in expression; result is -2147483648 with type 'int'"},
      {"int f(void) { return (1 / 0) ?: 1; }", "warning 1:25 division by zero is undefined"},
      {"int a[3]; int f(void) { return a[5] ?: 1L; }", ""},
      {"int g(void); int f(void) { return (g() ?: 2, 3); }",
       "warning 1:43 left operand of comma operator has no effect"},
      {"int g(void); int f(void) { return (1 ?: g(), 3); }", ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, rows[i].diags);
    ParserFixture_done(&f);
  }

  // The second operand has no effects of its own.
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "g() ?: 1L");
  Expr *e = ParserFixture_parseExpr(&f);
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  TEST_ASSERT(mayHaveEffects(&f.sema, e), "the call");
  TEST_ASSERT(!mayHaveEffects(&f.sema, e->u.conditional.lhs), "is the condition's");
  ParserFixture_done(&f);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Chains

/// Check that a chain of \p levels operators is evaluated and looked at in a time linear in its
/// length, and that it has the value \p value.
///
/// \param f The fixture.
/// \param e The chain.
/// \param levels Its length.
/// \param value Its value.
static void checkChain(ParserFixture *f, const Expr *e, size_t levels, int64_t value) {
  // At most a conversion, the operator, a literal and the two nodes of the second operand.
  const size_t limit = 6 * levels + 10;
  ConstValue v;
  f->sema.evaluatedNodes = 0;
  TEST_ASSERT(Sema_foldConstant(&f->sema, e, &v), "it has a value");
  printf("  %zu levels: %zu nodes evaluated", levels, f->sema.evaluatedNodes);
  TEST_ASSERT(Int128_scmp(ConstValue_int(&v), Int128_fromS64(value)) == 0, "its value");
  TEST_ASSERT(f->sema.evaluatedNodes <= limit, "each once");
  const Expr *cond = Expr_ignoreParenImpCasts(e);
  f->sema.evaluatedNodes = 0;
  TEST_ASSERT(Sema_foldConstant(&f->sema, cond->u.conditional.lhs, &v), "the second operand too");
  printf(", %zu for the second operand\n", f->sema.evaluatedNodes);
  TEST_ASSERT(f->sema.evaluatedNodes <= limit, "its source once");
  Sema_checkCompletedExpr(&f->sema, e, NULL);
  Sema_checkIntOverflow(&f->sema, e);
  TEST_ASSERT(!mayHaveEffects(&f->sema, e), "no effect");
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(e, &f->types, false, &text);
  TEST_ASSERT(text.length < 10 * levels + 10, "each condition is written once");
  StringBuffer_done(&text);
  ParserFixture_expectDiags(f, "");
}

/// Chains in the third operand and in the condition, short ones first: a chain whose conditions
/// were evaluated twice each would not end.
static void testChains(void) {
  static const size_t lengths[] = {5, 15, 10000};
  for (size_t k = 0; k < sizeof(lengths) / sizeof(lengths[0]); ++k) {
    size_t levels = lengths[k];
    StringBuffer src;
    StringBuffer_init(&src);
    for (size_t i = 0; i < levels; ++i)
      StringBuffer_append(&src, "0 ?: ");
    StringBuffer_append(&src, "7L");
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    checkChain(&f, ParserFixture_parseExpr(&f), levels, 7);
    ParserFixture_done(&f);
    StringBuffer_done(&src);

    // Made here, as the parser has a limit for the parentheses.
    for (int64_t first = 0; first < 2; ++first) {
      ParserFixture_init(&f, "x86_64-linux-gnu", first ? "1" : "0");
      Sema *s = &f.sema;
      Expr *e = ParserFixture_parseExpr(&f);
      SMLoc loc = e->range.start;
      QualType intType = e->type, longType = Sema_builtinType(s, TY_LONG);
      Expr *third = Sema_implicitCast(s, e, longType, CAST_INTEGRAL);
      for (size_t i = 0; i < levels; ++i) {
        e = Sema_actOnGnuConditional(s, e, loc, loc, third);
        e = Sema_implicitCast(s, e, intType, CAST_INTEGRAL);
      }
      checkChain(&f, e, levels, first);
      ParserFixture_done(&f);
    }
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The text

/// The condition is written once; the second operand by itself is written as the condition.
static void testText(void) {
  ParserFixture f;
  Expr *e = ParserFixture_parseExprIn(&f, "x86_64-linux-gnu", "1 + 2 ?: 2.0", 0, "");
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(e, &f.types, false, &text);
  TEST_ASSERT(!strcmp(text.data, "1 + 2 ?: 2."), "the operator");
  StringBuffer_clear(&text);
  Expr_print(e->u.conditional.lhs, &f.types, false, &text);
  TEST_ASSERT(!strcmp(text.data, "1 + 2"), "its second operand");
  ParserFixture_done(&f);

  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "double d = 3 ?: 2.0; int i; __typeof__(i ?: 2.0) t;\n"
      "_Static_assert((0 ?: 2.0) == 1, \"m\");");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 2:16 static assertion failed due to requirement '(0 ?: 2.) == 1': m / "
      "note 2:27 expression evaluates to '2 == 1'");
  ParserFixture_expectType(&f, "t", "typeof (i ?: 2.)");
  StringBuffer_clear(&text);
  DeclDump_print(&f.sema, NULL, &text);
  bool dumped = strstr(text.data, "  init 3 ?: 2.\n") != NULL;
  if (!dumped)
    printf("%s", text.data);
  TEST_ASSERT(dumped, "the dump of an initializer");
  ParserFixture_done(&f);
  StringBuffer_done(&text);
  TEST_PASS();
}

int test_sema_gnu_conditional_main(void) {
  testTrees();
  testErrors();
  testValues();
  testOnce();
  testChains();
  testText();
  return 0;
}
