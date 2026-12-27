/// \file test_sema_recovery.c
/// Unit tests for the expressions with an error in them, on x86_64-linux-gnu: over the use of an
/// invalid declaration, of which nothing more is reported, the kind and the type of each operator's
/// node and its marks, EXPR_FLAG_UNCHECKED, EXPR_FLAG_VALUE_UNKNOWN and EXPR_FLAG_HAS_ERROR, which
/// are what Clang 18 calls type-dependent, value-dependent and containing errors; the marks after
/// the implicit conversions of an initializer; how the nodes are printed; what of them has a
/// value; and what each kind of error leaves of an expression.

#include "Expr.h"
#include "Init.h"
#include "ParserFixture.h"
#include "SemaConstInternal.h"
#include "SemaExprInternal.h"
#include "test_common.h"

#include <string.h>

/// The declarations before each expression; the error is that of `bad`.
#define PRELUDE                                                                      \
  "struct S { int a; int b[3]; } s; int i, x2, arr[3]; int f1(int); int bad[nope]; " \
  "__builtin_va_list ap; char c; double d; int *p; struct S *ps; _Atomic int ai; "   \
  "extern const int ci; "

/// The diagnostic of the prelude.
#define PRELUDE_DIAGS "error 1:74 use of undeclared identifier 'nope'"

/// All three marks: the type of the expression is not known.
#define UNCHECKED (EXPR_FLAG_UNCHECKED | EXPR_FLAG_VALUE_UNKNOWN | EXPR_FLAG_HAS_ERROR)

/// The marks of an expression whose type is known but not its value.
#define NO_VALUE (EXPR_FLAG_VALUE_UNKNOWN | EXPR_FLAG_HAS_ERROR)

/// An expression and the node sema makes of it.
typedef struct NodeRow {
  /// The expression.
  const char *src;
  /// The kind of its node.
  ExprKind kind;
  /// The spelling of its type; NULL for TY_UNKNOWN.
  const char *type;
  /// Its marks.
  unsigned marks;
  /// Its text, as Clang prints it.
  const char *text;
} NodeRow;

/// Start \p f over the prelude and declarations, and parse them.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param decl The declarations, one of an object `x` among them.
/// \return the expression that initializes `x`, with its implicit conversions.
static Expr *parseDeclarations(ParserFixture *f, const char *decl) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, PRELUDE "%s;", decl);
  printf("  row: %s\n", decl);
  ParserFixture_init(f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(f);
  StringBuffer_done(&src);
  Decl *x = ParserFixture_lookup(f, "x");
  TEST_ASSERT(x && !x->invalid, "x is declared");
  Init *init = x->u.var.init;
  TEST_ASSERT(init && init->kind == INIT_EXPR, "x is initialized by an expression");
  return init->u.expr;
}

/// parseDeclarations(), with the prelude's error as the only diagnostic.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param decl The declaration, of an object `x`.
/// \return the expression that initializes `x`, with its implicit conversions.
static Expr *parseInitializer(ParserFixture *f, const char *decl) {
  Expr *e = parseDeclarations(f, decl);
  ParserFixture_expectDiags(f, PRELUDE_DIAGS);
  return e;
}

/// \param e An expression.
/// \return its marks.
static unsigned marksOf(const Expr *e) {
  return e->flags & EXPR_ERROR_MARKS;
}

/// The node of each operator and construct over an expression with an error.
static void testNodes(void) {
  static const NodeRow rows[] = {
      {"bad", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>()"},
      {"(bad)", EXPR_PAREN, NULL, UNCHECKED, "(<recovery-expr>())"},
      // The type of an operator over it is not known, but where it is the same for any operands.
      {"bad + 1", EXPR_BINARY, NULL, UNCHECKED, "<recovery-expr>() + 1"},
      {"s - bad", EXPR_BINARY, NULL, UNCHECKED, "s - <recovery-expr>()"},
      {"-bad", EXPR_UNARY, NULL, UNCHECKED, "-<recovery-expr>()"},
      {"&bad", EXPR_UNARY, NULL, UNCHECKED, "&<recovery-expr>()"},
      {"*bad", EXPR_UNARY, NULL, UNCHECKED, "*<recovery-expr>()"},
      {"++bad", EXPR_UNARY, NULL, UNCHECKED, "++<recovery-expr>()"},
      {"bad--", EXPR_UNARY, NULL, UNCHECKED, "<recovery-expr>()--"},
      {"__extension__ bad", EXPR_UNARY, NULL, UNCHECKED, "__extension__ <recovery-expr>()"},
      {"!bad", EXPR_UNARY, NULL, UNCHECKED, "!<recovery-expr>()"},
      {"bad ? 1 : 2", EXPR_CONDITIONAL, NULL, UNCHECKED, "<recovery-expr>() ? 1 : 2"},
      {"i ? bad : 2", EXPR_CONDITIONAL, NULL, UNCHECKED, "i ? <recovery-expr>() : 2"},
      {"i ? 1 : bad", EXPR_CONDITIONAL, NULL, UNCHECKED, "i ? 1 : <recovery-expr>()"},
      {"bad ?: 2", EXPR_CONDITIONAL, NULL, UNCHECKED, "<recovery-expr>() ?: 2"},
      {"i ?: bad", EXPR_CONDITIONAL, NULL, UNCHECKED, "i ?: <recovery-expr>()"},
      {"bad && 1", EXPR_BINARY, "int", UNCHECKED, "<recovery-expr>() && 1"},
      {"s || bad", EXPR_BINARY, "int", UNCHECKED, "s || <recovery-expr>()"},
      {"bad < 1", EXPR_BINARY, "int", UNCHECKED, "<recovery-expr>() < 1"},
      {"s == bad", EXPR_BINARY, "int", UNCHECKED, "s == <recovery-expr>()"},
      {"x2 = bad", EXPR_ASSIGN, "int", UNCHECKED, "x2 = <recovery-expr>()"},
      {"x2 += bad", EXPR_ASSIGN, "int", UNCHECKED, "x2 += <recovery-expr>()"},
      {"bad = 1", EXPR_ASSIGN, NULL, UNCHECKED, "<recovery-expr>() = 1"},
      {"(1, bad)", EXPR_PAREN, NULL, UNCHECKED, "(1 , <recovery-expr>())"},
      {"(bad, 1)", EXPR_PAREN, "int", UNCHECKED, "(<recovery-expr>() , 1)"},
      {"f1(bad)", EXPR_CALL, NULL, UNCHECKED, "f1(<recovery-expr>())"},
      {"f1(bad, 1)", EXPR_CALL, NULL, UNCHECKED, "f1(<recovery-expr>(), 1)"},
      {"bad(s)", EXPR_CALL, NULL, UNCHECKED, "<recovery-expr>()(s)"},
      {"bad.a", EXPR_MEMBER, NULL, UNCHECKED, "<recovery-expr>().a"},
      {"bad->a", EXPR_MEMBER, NULL, UNCHECKED, "<recovery-expr>()->a"},
      {"bad[1]", EXPR_SUBSCRIPT, NULL, UNCHECKED, "<recovery-expr>()[1]"},
      {"i[bad]", EXPR_SUBSCRIPT, NULL, UNCHECKED, "i[<recovery-expr>()]"},
      // An operator that is not checked marks the next one, whatever type it shows.
      {"(bad && 1) + 1", EXPR_BINARY, NULL, UNCHECKED, "(<recovery-expr>() && 1) + 1"},
      {"f1(x2 = bad)", EXPR_CALL, NULL, UNCHECKED, "f1(x2 = <recovery-expr>())"},
      // The operators that go by the type an operand shows give the type they give any other.
      {"-(i = bad)", EXPR_UNARY, "int", UNCHECKED, "-(i = <recovery-expr>())"},
      {"~(bad && 1)", EXPR_UNARY, "int", UNCHECKED, "~(<recovery-expr>() && 1)"},
      {"!(d = bad)", EXPR_UNARY, "int", UNCHECKED, "!(d = <recovery-expr>())"},
      {"!!bad", EXPR_UNARY, NULL, UNCHECKED, "!!<recovery-expr>()"},
      {"(ai = bad)", EXPR_PAREN, "_Atomic(int)", UNCHECKED, "(ai = <recovery-expr>())"},
      {"(ps = bad)->a", EXPR_MEMBER, "int", UNCHECKED, "(ps = <recovery-expr>())->a"},
      {"(s = bad).b", EXPR_MEMBER, "int[3]", UNCHECKED, "(s = <recovery-expr>()).b"},
      {"(int[]){bad}.a", EXPR_MEMBER, NULL, UNCHECKED, "(int[]){<recovery-expr>()}.a"},
      {"(i = bad)[arr]", EXPR_SUBSCRIPT, "int", UNCHECKED, "(i = <recovery-expr>())[arr]"},
      {"arr[(d = bad)]", EXPR_SUBSCRIPT, "int", UNCHECKED, "arr[(d = <recovery-expr>())]"},
      {"(p = bad)[bad]",
       EXPR_SUBSCRIPT,
       NULL,
       UNCHECKED,
       "(p = <recovery-expr>())[<recovery-expr>()]"},
      {"i[bad][1]", EXPR_SUBSCRIPT, NULL, UNCHECKED, "i[<recovery-expr>()][1]"},
      {"(bad, (int[]){bad})->a",
       EXPR_MEMBER,
       NULL,
       UNCHECKED,
       "(<recovery-expr>() , (int[]){<recovery-expr>()})->a"},
      {"-bad[1]", EXPR_UNARY, NULL, UNCHECKED, "-<recovery-expr>()[1]"},
      {"__extension__ i[bad]", EXPR_UNARY, NULL, UNCHECKED, "__extension__ i[<recovery-expr>()]"},
      {"-(bad, ci)", EXPR_UNARY, "const int", UNCHECKED, "-(<recovery-expr>() , ci)"},
      {"*(c = bad)", EXPR_UNARY, NULL, UNCHECKED, "*(c = <recovery-expr>())"},
      {"&(ps = bad)->a", EXPR_UNARY, NULL, UNCHECKED, "&(ps = <recovery-expr>())->a"},
      {"*(p = bad)", EXPR_UNARY, NULL, UNCHECKED, "*(p = <recovery-expr>())"},
      {"_Generic((i = bad), double: 1)",
       EXPR_GENERIC,
       NULL,
       UNCHECKED,
       "_Generic((i = <recovery-expr>()), double: 1)"},
      {"(i = bad) ?: 1", EXPR_CONDITIONAL, NULL, UNCHECKED, "(i = <recovery-expr>()) ?: 1"},
      // Where they convert the operand first, the type it is converted to is known: checked.
      {"-(c = bad)", EXPR_UNARY, "int", NO_VALUE, "-(c = <recovery-expr>())"},
      {"-(ps = bad)->a", EXPR_UNARY, "int", NO_VALUE, "-(ps = <recovery-expr>())->a"},
      {"!(bad, arr)", EXPR_UNARY, "int", NO_VALUE, "!(<recovery-expr>() , arr)"},
      {"!(bad, f1)", EXPR_UNARY, "int", NO_VALUE, "!(<recovery-expr>() , f1)"},
      {"*(bad, arr)", EXPR_UNARY, "int", NO_VALUE, "*(<recovery-expr>() , arr)"},
      {"*(int[]){bad}", EXPR_UNARY, "int", NO_VALUE, "*(int[]){<recovery-expr>()}"},
      {"(ps = bad)->b[1]", EXPR_SUBSCRIPT, "int", NO_VALUE, "(ps = <recovery-expr>())->b[1]"},
      {"(bad, arr)[1]", EXPR_SUBSCRIPT, "int", NO_VALUE, "(<recovery-expr>() , arr)[1]"},
      {"(bad, arr)[(d = bad)]",
       EXPR_SUBSCRIPT,
       "int",
       UNCHECKED,
       "(<recovery-expr>() , arr)[(d = <recovery-expr>())]"},
      {"(c = bad) ?: 1", EXPR_CONDITIONAL, "int", NO_VALUE, "(c = <recovery-expr>()) ?: 1"},
      {"_Generic((bad, arr), int *: 1)",
       EXPR_GENERIC,
       "int",
       EXPR_FLAG_HAS_ERROR,
       "_Generic((<recovery-expr>() , arr), int *: 1)"},
      {"_Generic((bad, f1), int: s, default: 1)",
       EXPR_GENERIC,
       "int",
       EXPR_FLAG_HAS_ERROR,
       "_Generic((<recovery-expr>() , f1), int: s, default: 1)"},
      // A type as written, or of the operator's own: checked, without a value.
      {"(int)bad", EXPR_CAST, "int", NO_VALUE, "(int)<recovery-expr>()"},
      {"(int)bad + 1", EXPR_BINARY, "int", NO_VALUE, "(int)<recovery-expr>() + 1"},
      {"1 || (int)bad", EXPR_BINARY, "int", NO_VALUE, "1 || (int)<recovery-expr>()"},
      {"f1((int)bad)", EXPR_CALL, "int", NO_VALUE, "f1((int)<recovery-expr>())"},
      {"((struct S)bad).a", EXPR_MEMBER, "int", NO_VALUE, "((struct S)<recovery-expr>()).a"},
      {"arr[(int)bad]", EXPR_SUBSCRIPT, "int", NO_VALUE, "arr[(int)<recovery-expr>()]"},
      {"sizeof bad", EXPR_SIZEOF, "unsigned long", NO_VALUE, "sizeof <recovery-expr>()"},
      {"__alignof__(bad)",
       EXPR_ALIGNOF,
       "unsigned long",
       NO_VALUE,
       "__alignof (<recovery-expr>())"},
      {"__builtin_va_arg(bad, int)",
       EXPR_VA_ARG,
       "int",
       NO_VALUE,
       "__builtin_va_arg(<recovery-expr>(), int)"},
      {"__builtin_offsetof(struct S, b[bad])",
       EXPR_OFFSETOF,
       "unsigned long",
       NO_VALUE,
       "__builtin_offsetof(struct S, b[<recovery-expr>()])"},
      {"((struct S){bad}).a", EXPR_MEMBER, "int", NO_VALUE, "((struct S){<recovery-expr>()}).a"},
      {"((struct S){1, {bad}}).a",
       EXPR_MEMBER,
       "int",
       NO_VALUE,
       "((struct S){1, {<recovery-expr>()}}).a"},
      {"(int[]){bad, 1} + s", EXPR_BINARY, NULL, UNCHECKED, "(int[]){<recovery-expr>(), 1} + s"},
      {"*(int[]){(int)bad, 1}",
       EXPR_UNARY,
       "int",
       NO_VALUE,
       "*(int[2]){(int)<recovery-expr>(), 1}"},
      {"*(int[2]){[(int)bad] = 1}",
       EXPR_UNARY,
       "int",
       NO_VALUE,
       "*(int[2]){[(int)<recovery-expr>()] = 1}"},
      // The size of an operand of a known type is known.
      {"sizeof((int)bad)",
       EXPR_SIZEOF,
       "unsigned long",
       EXPR_FLAG_HAS_ERROR,
       "sizeof ((int)<recovery-expr>())"},
      // What selects is not known, or the selected expression is it, or another one.
      {"_Generic(bad, int: 1)",
       EXPR_GENERIC,
       NULL,
       UNCHECKED,
       "_Generic(<recovery-expr>(), int: 1)"},
      {"_Generic(1, int: bad)",
       EXPR_GENERIC,
       NULL,
       UNCHECKED,
       "_Generic(1, int: <recovery-expr>())"},
      {"_Generic(1, int: 7, default: bad)",
       EXPR_GENERIC,
       "int",
       EXPR_FLAG_HAS_ERROR,
       "_Generic(1, int: 7, default: <recovery-expr>())"},
      {"_Generic((int)bad, int: 7)",
       EXPR_GENERIC,
       "int",
       EXPR_FLAG_HAS_ERROR,
       "_Generic((int)<recovery-expr>(), int: 7)"},
      {"__builtin_choose_expr(1, 7, bad)",
       EXPR_CHOOSE,
       "int",
       EXPR_FLAG_HAS_ERROR,
       "__builtin_choose_expr(1, 7, <recovery-expr>())"},
      {"__builtin_choose_expr(0, 7, bad)",
       EXPR_CHOOSE,
       NULL,
       UNCHECKED,
       "__builtin_choose_expr(0, 7, <recovery-expr>())"},
      {"__builtin_choose_expr(bad, 1, 2)",
       EXPR_CHOOSE,
       NULL,
       UNCHECKED,
       "__builtin_choose_expr(<recovery-expr>(), 1, 2)"},
      {"__builtin_choose_expr((int)bad, 1, 2)",
       EXPR_CHOOSE,
       NULL,
       UNCHECKED,
       "__builtin_choose_expr((int)<recovery-expr>(), 1, 2)"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const NodeRow *row = &rows[i];
    ParserFixture f;
    StringBuffer decl;
    StringBuffer_init(&decl);
    StringBuffer_appendSprintf(&decl, "int x = %s", row->src);
    const Expr *e = parseInitializer(&f, decl.data);
    StringBuffer_done(&decl);
    TEST_ASSERT(marksOf(e) == row->marks, "the marks of the initializer");
    while (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    TEST_ASSERT(e->kind == row->kind, "the kind of the node");
    TEST_ASSERT(marksOf(e) == row->marks, "the marks");
    if (row->type)
      ParserFixture_expectTypeSpelled(e->type, row->type);
    else
      TEST_ASSERT(QualType_kind(e->type) == TY_UNKNOWN, "no type is known");
    StringBuffer text;
    StringBuffer_init(&text);
    Expr_print(e, &f.types, false, &text);
    if (strcmp(text.data, row->text) != 0)
      printf("  text '%s', expected '%s'\n", text.data, row->text);
    TEST_ASSERT(strcmp(text.data, row->text) == 0, "the text");
    StringBuffer_done(&text);
    ParserFixture_done(&f);
  }
}

/// What each kind of error leaves of the expression that initializes an object: a node over the
/// operands, what was meant, or nothing. In these rows `src` is the whole declaration, and a text
/// of NULL means that nothing is left.
static void testErrors(void) {
  static const NodeRow rows[] = {
      // Over the operands as written, without conversions.
      {"int x = -s", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s)"},
      {"int x = s++", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s)"},
      {"int x = c + s", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(c, s)"},
      {"int x = 1 = 2", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(1, 2)"},
      {"int x = i += s", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(i, s)"},
      {"int x = s ? 1 : 2", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s, 1, 2)"},
      {"int x = s ?: 1", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s, 1)"},
      {"int x = f1(1, 2)", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(f1, 1, 2)"},
      {"int x = i(1)", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(i, 1)"},
      {"int x = s.zz", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s)"},
      {"int x = __builtin_bswap16(s)",
       EXPR_RECOVERY,
       NULL,
       UNCHECKED,
       "<recovery-expr>(__builtin_bswap16, s)"},
      {"int x = s", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s)"},
      {"int x = {s}", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(s)"},
      {"int x = -s + 1", EXPR_BINARY, NULL, UNCHECKED, "<recovery-expr>(s) + 1"},
      // Without operands.
      {"int x = nope", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>()"},
      {"int x = nope + 1", EXPR_BINARY, NULL, UNCHECKED, "<recovery-expr>() + 1"},
      {"int x = T", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>()"},
      {"int x = ^{ return 1; }", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>()"},
      // Over the list in the parentheses after a cast, of which no expression can be made.
      {"int x = (int)(i++, ov)(1)", EXPR_CAST, "int", NO_VALUE, "(int)<recovery-expr>(i++, ov)(1)"},
      {"int x = (int)(i, 1 = 2)", EXPR_CAST, "int", NO_VALUE, "(int)(i , <recovery-expr>(1, 2))"},
      // The functions that could be called return the same type.
      {"int x = ov(s)", EXPR_RECOVERY, "int", NO_VALUE, "<recovery-expr>(ov, s)"},
      {"int x = ow(s)", EXPR_RECOVERY, NULL, UNCHECKED, "<recovery-expr>(ow, s)"},
      // What was meant.
      {"int x = f1(p)", EXPR_CALL, "int", 0, "f1(p)"},
      {"int x = nofunction(1)", EXPR_CALL, "int", 0, "nofunction(1)"},
      // Nothing.
      {"int x = 1 +", 0, NULL, 0, NULL},
      {"int x = ()", 0, NULL, 0, NULL},
      {"int x = i[1]", 0, NULL, 0, NULL},
      {"int x = (int)s", 0, NULL, 0, NULL},
      {"int x = sizeof(struct I)", 0, NULL, 0, NULL},
      {"int x = _Alignof(struct I)", 0, NULL, 0, NULL},
      {"int x = _Generic(1, double: 1)", 0, NULL, 0, NULL},
      {"int x = __builtin_choose_expr(i, 1, 2)", 0, NULL, 0, NULL},
      {"int x = __builtin_offsetof(struct S, zz)", 0, NULL, 0, NULL},
      {"int x = __builtin_va_arg(i, int)", 0, NULL, 0, NULL},
      {"int x = __builtin_types_compatible_p(int, struct)", 0, NULL, 0, NULL},
      {"int x = (int){s}", 0, NULL, 0, NULL},
      {"int x = 09", 0, NULL, 0, NULL},
      {"int x = (nope)", 0, NULL, 0, NULL},
      {"int x = {nope}", 0, NULL, 0, NULL},
      // Nor of what is around it.
      {"int x = 1 + i[1]", 0, NULL, 0, NULL},
      {"int x = s.zz + i[1]", 0, NULL, 0, NULL},
      {"int x = f1(i[1])", 0, NULL, 0, NULL},
      {"int x = (int)i[1]", 0, NULL, 0, NULL},
      {"int x = (int)(i, 1 = 2, i[1])", 0, NULL, 0, NULL},
      {"int x = (int)(i++, ov)", 0, NULL, 0, NULL},
      {"int x = (int)(i++, nope)", 0, NULL, 0, NULL},
      {"int x = {i[1]}", 0, NULL, 0, NULL},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const NodeRow *row = &rows[i];
    printf("  row: %s\n", row->src);
    StringBuffer buf;
    StringBuffer_init(&buf);
    StringBuffer_appendSprintf(
        &buf,
        PRELUDE
        "typedef int T; struct I; __attribute__((overloadable)) int ov(int);"
        "__attribute__((overloadable)) int ov(int *);"
        "__attribute__((overloadable)) int ow(int);"
        "__attribute__((overloadable)) double ow(double *);\n%s;",
        row->src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", buf.data);
    ParserFixture_parse(&f);
    TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) > 1, "the error is reported");
    const Decl *x = ParserFixture_lookup(&f, "x");
    TEST_ASSERT(x && !x->invalid, "x is declared");
    const Init *init = x->u.var.init;
    TEST_ASSERT((init != NULL) == (row->text != NULL), "an expression or nothing");
    if (init) {
      TEST_ASSERT(init->kind == INIT_EXPR, "x is initialized by an expression");
      const Expr *e = init->u.expr;
      TEST_ASSERT(e->kind == row->kind && marksOf(e) == row->marks, "the kind and the marks");
      if (row->type)
        ParserFixture_expectTypeSpelled(e->type, row->type);
      else
        TEST_ASSERT(QualType_kind(e->type) == TY_UNKNOWN, "no type is known");
      StringBuffer_clear(&buf);
      Expr_print(e, &f.types, false, &buf);
      if (strcmp(buf.data, row->text) != 0)
        printf("  text '%s', expected '%s'\n", buf.data, row->text);
      TEST_ASSERT(strcmp(buf.data, row->text) == 0, "the text");
    }
    StringBuffer_done(&buf);
    ParserFixture_done(&f);
  }
}

/// What is left of the use of an invalid declaration: an lvalue without operands.
static void testRecoveryNode(void) {
  ParserFixture f;
  Expr *e = parseInitializer(&f, "int x = bad");
  TEST_ASSERT(e->kind == EXPR_RECOVERY && e->category == VALUE_LVALUE, "an lvalue");
  TEST_ASSERT(e->u.recovery.count == 0 && !e->u.recovery.subs, "without operands");
  // One over operands keeps them in order, in an array of its own.
  Expr *subs[2] = {e, Sema_recoveryExpr(&f.sema, e->range, e->loc, NULL, 0)};
  Expr *both = Sema_recoveryExpr(&f.sema, e->range, e->loc, subs, 2);
  TEST_ASSERT(both->u.recovery.count == 2 && both->u.recovery.subs != subs, "copied");
  TEST_ASSERT(both->u.recovery.subs[0] == e && both->u.recovery.subs[1] == subs[1], "in order");
  TEST_ASSERT(marksOf(both) == UNCHECKED && both->category == VALUE_LVALUE, "all the marks");
  TEST_ASSERT(QualType_kind(both->type) == TY_UNKNOWN, "no type is known");
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(both, &f.types, false, &text);
  TEST_ASSERT(
      strcmp(text.data, "<recovery-expr>(<recovery-expr>(), <recovery-expr>())") == 0, "the text");
  StringBuffer_done(&text);
  // Its type has no size, and is compatible with itself alone.
  QualType unknown = TypeTable_unknown(&f.types);
  TEST_ASSERT(QualType_equals(both->type, unknown), "one type");
  TEST_ASSERT(!QualType_isComplete(unknown), "not complete");
  QualType intType = TypeTable_builtin(&f.types, TY_INT);
  TEST_ASSERT(QualType_compatible(unknown, unknown), "compatible with itself");
  TEST_ASSERT(!QualType_compatible(unknown, intType), "not with another type");
  // The assignment conversion takes it for any type, and leaves it as it is.
  AssignSite site = {ASSIGN_INITIALIZING, both->loc, NULL, NULL};
  TEST_ASSERT(Sema_checkAssignment(&f.sema, intType, both, &site) == both, "not converted");
  TEST_ASSERT(Sema_convertToBool(&f.sema, both) == both, "nor to _Bool");
  ParserFixture_expectDiags(&f, "");
  ParserFixture_done(&f);
}

/// What an operator over an operand that is not checked gives is an lvalue, a function or a value
/// by the operator and the type it shows.
static void testCategories(void) {
  static const struct {
    /// The declaration.
    const char *decl;
    /// The category of its initializer.
    ValueCategory category;
  } rows[] = {
      {"int x = *(p = bad)", VALUE_LVALUE},
      {"int x = &bad", VALUE_RVALUE},
      {"int x = (p = bad)[1]", VALUE_LVALUE},
      {"int x = bad.zz", VALUE_LVALUE},
      {"int x = (bad, f1)", VALUE_FUNCTION},
      {"int x = (f1 = bad)", VALUE_FUNCTION},
      {"int x = (bad, i)", VALUE_RVALUE},
      {"int x = (i = bad)", VALUE_RVALUE},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    const Expr *e = parseInitializer(&f, rows[i].decl);
    TEST_ASSERT(marksOf(e) == UNCHECKED, "not checked");
    TEST_ASSERT(e->category == rows[i].category, "the category");
    ParserFixture_done(&f);
  }
}

/// The marks stay through the conversions C performs, whatever they convert.
static void testConversions(void) {
  static const struct {
    /// The declaration.
    const char *decl;
    /// The marks of its initializer, converted.
    unsigned marks;
    /// Whether the initializer is converted.
    bool converted;
  } rows[] = {
      {"long x = (int)bad", NO_VALUE, true},
      {"double x = (int)bad", NO_VALUE, true},
      {"long x = sizeof((int)bad) + bad", UNCHECKED, false},
      {"long x = _Generic(1, int: 7, default: bad)", EXPR_FLAG_HAS_ERROR, true},
      {"_Bool x = _Generic(1, int: 7, default: bad)", EXPR_FLAG_HAS_ERROR, true},
      {"_Bool x = (int)bad", NO_VALUE, true},
      // One that is not checked is left as it is.
      {"_Bool x = bad && 1", UNCHECKED, false},
      {"struct S x = bad && 1", UNCHECKED, false},
      {"_Atomic int x = (int)bad", NO_VALUE, true},
      // An array or a function decays.
      {"int *x = _Generic(1, int: arr, default: bad)", EXPR_FLAG_HAS_ERROR, true},
      {"int *x = (int[3])bad", NO_VALUE, true},
      {"int *x = ((struct S *)bad)->b", NO_VALUE, true},
      {"int (*x)(int) = _Generic(1, int: f1, default: bad)", EXPR_FLAG_HAS_ERROR, true},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    const Expr *e = parseInitializer(&f, rows[i].decl);
    TEST_ASSERT(marksOf(e) == rows[i].marks, "the marks");
    TEST_ASSERT((e->kind == EXPR_IMPLICIT_CAST) == rows[i].converted, "converted or not");
    ParserFixture_done(&f);
  }
  // Reading an object is reported in an initializer, but not in an operand that is not evaluated.
  ParserFixture f;
  const Expr *e = parseInitializer(&f, "int x = sizeof(-_Generic(1, int: i, default: bad))");
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  e = Expr_ignoreParens(e->u.trait.argExpr)->u.unary.operand;
  TEST_ASSERT(e->kind == EXPR_IMPLICIT_CAST && marksOf(e) == EXPR_FLAG_HAS_ERROR, "the value read");
  ParserFixture_done(&f);
}

/// An expression whose error is in what is not selected has its value; the others have none, and
/// asking for it reports nothing.
static void testValues(void) {
  static const struct {
    /// The expression.
    const char *src;
    /// Whether it has a value.
    bool known;
    /// The value.
    int value;
  } rows[] = {
      {"_Generic(1, int: 7, default: bad)", true, 7},
      {"__builtin_choose_expr(1, 7, bad)", true, 7},
      {"_Generic(1, int: 7, default: bad) * 6", true, 42},
      {"_Generic((int)bad, int: 7)", true, 7},
      {"sizeof((int)bad)", true, 4},
      {"bad", false, 0},
      {"bad && 1", false, 0},
      {"(int)bad", false, 0},
      {"1 || (int)bad", false, 0},
      {"0 && (int)bad", false, 0},
      {"0 * (int)bad", false, 0},
      {"sizeof bad", false, 0},
      {"__builtin_offsetof(struct S, b[(int)bad])", false, 0},
      {"__builtin_constant_p((int)bad)", false, 0},
      {"_Generic(1, int: (int)bad, default: 7)", false, 0},
      {"(1, bad)", false, 0},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    StringBuffer decl;
    StringBuffer_init(&decl);
    StringBuffer_appendSprintf(&decl, "int x = %s", rows[i].src);
    Expr *e = parseInitializer(&f, decl.data);
    StringBuffer_done(&decl);
    ConstValue v;
    TEST_ASSERT(Sema_foldConstant(&f.sema, e, &v) == rows[i].known, "whether it folds");
    if (rows[i].known)
      TEST_ASSERT(Int128_scmp(ConstValue_int(&v), Int128_fromS64(rows[i].value)) == 0, "the value");
    TEST_ASSERT(Sema_evaluateConstant(&f.sema, e, &v) == rows[i].known, "whether it has a value");
    TEST_ASSERT(
        Sema_isIntegerConstantExpr(&f.sema, e, &v) == rows[i].known,
        "whether it is an integer constant expression");
    TEST_ASSERT(!Sema_foldsToFalse(&f.sema, e), "not known to be false");
    ConstStatus status = Sema_checkConstant(&f.sema, e, CONST_STATIC_ASSERT, &v);
    TEST_ASSERT((status == CONST_STATUS_ICE) == rows[i].known, "its status");
    ParserFixture_expectDiags(&f, "");
    ParserFixture_done(&f);
  }
}

/// What is asked of a node by its type or its operands, when they depend on an error.
static void testQuestions(void) {
  ParserFixture f;
  // An operand is converted by the type it shows, and no longer depends on the error for it.
  Expr *e = parseInitializer(&f, "int x = c = bad");
  Expr *converted = Sema_usualUnaryConversion(&f.sema, e);
  TEST_ASSERT(converted != e && marksOf(converted) == NO_VALUE, "promoted");
  ParserFixture_expectTypeSpelled(converted->type, "int");
  ParserFixture_done(&f);
  // A value that needs no conversion stays as it is, also an atomic one.
  e = parseInitializer(&f, "int x = i = bad");
  TEST_ASSERT(Sema_usualUnaryConversion(&f.sema, e) == e, "not converted");
  ParserFixture_done(&f);
  e = parseInitializer(&f, "int x = ai = bad");
  TEST_ASSERT(Sema_usualUnaryConversion(&f.sema, e) == e, "not converted from atomic");
  ParserFixture_done(&f);
  // A member that is not known.
  e = parseInitializer(&f, "int x = bad.a");
  TEST_ASSERT(!Expr_refersToBitField(e), "not known to be a bit-field");
  ParserFixture_done(&f);
  // An index whose value `||` would give without its second operand.
  e = parseInitializer(&f, "int *x = &arr[1 || (int)bad]");
  ConstAddress a;
  TEST_ASSERT(!SemaConst_objectAddress(&f.sema, e->u.unary.operand, &a), "no address");
  ParserFixture_done(&f);
  // A constant object without a value because of an error is not one without a constant value.
  e = parseInitializer(&f, "const int x = (int)bad");
  TEST_ASSERT(
      ParserFixture_lookup(&f, "x")->u.var.constStatus == VAR_CONST_UNKNOWN, "no value is kept");
  ParserFixture_done(&f);
}

/// What the declarations a reference names give it.
static void testReferences(void) {
  static const struct {
    /// The declarations before `x`, then `x`.
    const char *decls;
    /// The marks of the initializer of `x`.
    unsigned marks;
    /// Its text.
    const char *text;
  } rows[] = {
      // An object whose initializer has an error, whatever the error leaves of it.
      {"int k = (int)bad; int x = k", EXPR_FLAG_HAS_ERROR, "k"},
      {"int k = bad; int x = k + 1", EXPR_FLAG_HAS_ERROR, "k + 1"},
      {"int k = _Generic(1, int: 7, default: bad); int x = k", EXPR_FLAG_HAS_ERROR, "k"},
      {"int k[] = {(int)bad, 1}; int x = k[1]", EXPR_FLAG_HAS_ERROR, "k[1]"},
      {"int k[2] = {[(int)bad] = 1}; int x = k[1]", EXPR_FLAG_HAS_ERROR, "k[1]"},
      {"int k[] = {[_Generic(1, int: 0, default: bad)] = 1}; int x = k[0]", 0, "k[0]"},
      {"extern int k; int k = bad; extern int k; int x = k", EXPR_FLAG_HAS_ERROR, "k"},
      {"int k = 1; int x = k", 0, "k"},
      // An array whose bound has an error, or is not known because of one.
      {"int k[] = {bad}; int x = k[0]", NO_VALUE, "k[0]"},
      {"extern int k[bad]; int x = k[0]", NO_VALUE, "k[0]"},
      {"extern int k[bad]; int x = *k", NO_VALUE, "*k"},
      {"extern int k[bad]; int x = (int)sizeof k", NO_VALUE, "(int)sizeof k"},
      {"extern int k[bad]; int x = (int)_Alignof(k)", NO_VALUE, "(int)_Alignof (k)"},
      {"extern int (*k)[bad]; int x = !k", UNCHECKED, "!k"},
      {"int k(int a[bad]); int x = k(0)", UNCHECKED, "k(0)"},
      {"int k(int a[bad]); extern int k(int *); int x = k(0)", UNCHECKED, "k(0)"},
      {"int x = (int)sizeof(int[bad])", NO_VALUE, "(int)sizeof(int[<recovery-expr>()])"},
      {"int x = __builtin_types_compatible_p(int[bad], int)",
       NO_VALUE,
       "__builtin_types_compatible_p(int[<recovery-expr>()], int)"},
      // An alignment with an error counts only for `_Alignof`.
      {"_Alignas((int)bad) int k; int x = (int)_Alignof(k)", NO_VALUE, "(int)_Alignof (k)"},
      {"_Alignas(_Generic(1, int: 8, default: bad)) int k; int x = (int)_Alignof(k)",
       EXPR_FLAG_HAS_ERROR,
       "(int)_Alignof (k)"},
      {"_Alignas((int)bad) int k; int x = k + (int)sizeof k", 0, "k + (int)sizeof k"},
      // A constant with an error, but inside its enumeration.
      {"enum { K = bad, L }; int x = K + L", 0, "K + L"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    const Expr *e = Expr_ignoreParenImpCasts(parseDeclarations(&f, rows[i].decls));
    StringBuffer text;
    StringBuffer_init(&text);
    Expr_print(e, f.sema.types, false, &text);
    if (strcmp(text.data, rows[i].text) != 0 || marksOf(e) != rows[i].marks)
      printf("  '%s' marks %x, expected %x\n", text.data, marksOf(e), rows[i].marks);
    TEST_ASSERT(strcmp(text.data, rows[i].text) == 0, "the text");
    TEST_ASSERT(marksOf(e) == rows[i].marks, "the marks");
    StringBuffer_done(&text);
    ParserFixture_done(&f);
  }
}

/// The initializer of an object that sema does not check, or that has no value.
static void testInitializers(void) {
  static const struct {
    /// The declaration.
    const char *decl;
    /// The type of `x`.
    const char *type;
    /// The tree of the initializer (see ParserFixture_describeInit()).
    const char *tree;
  } rows[] = {
      {"int x[] = {bad, 1}", "int[]", "(recovery (recovery) 1)"},
      {"int x[2] = {1, bad, 3}", "int[2]", "(recovery 1 (recovery) 3)"},
      {"struct S x = {1, {bad, 2}, 3}", "struct S", "(recovery 1 (recovery) 2 3)"},
      {"struct S x = {.zz = 1, .a = bad}", "struct S", "(recovery 1 (recovery))"},
      {"int x[2] = {[(int)bad] = 1}", "int[2]", "(recovery 1)"},
      {"int x[2] = {[1 ... (int)bad] = 1}", "int[2]", "(recovery 1)"},
      {"int x = {bad}", "int", "(recovery (recovery))"},
      {"int x[] = bad", "int[]", "(recovery)"},
      {"struct S x = bad", "struct S", "(recovery)"},
      // Checked, and an array completed.
      {"int x[] = {(int)bad, 1}", "int[2]", "{(cast int (recovery)), 1}"},
      {"int x[] = {_Generic(1, int: 7, default: bad), 8}", "int[2]", "{(_Generic 1 #0 7), 8}"},
      {"int x[] = {[_Generic(1, int: 2, default: bad)] = 8}", "int[3]", "{_, _, 8}"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: %s\n", rows[i].decl);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, PRELUDE "%s;", rows[i].decl);
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, PRELUDE_DIAGS);
    ParserFixture_expectType(&f, "x", rows[i].type);
    StringBuffer_clear(&src);
    ParserFixture_describeInit(ParserFixture_lookup(&f, "x")->u.var.init, &src);
    if (strcmp(src.data, rows[i].tree) != 0)
      printf("  tree '%s', expected '%s'\n", src.data, rows[i].tree);
    TEST_ASSERT(strcmp(src.data, rows[i].tree) == 0, "the tree");
    StringBuffer_done(&src);
    ParserFixture_done(&f);
  }
}

int test_sema_recovery_main(void) {
  testRecoveryNode();
  testNodes();
  testErrors();
  testCategories();
  testConversions();
  testValues();
  testQuestions();
  testReferences();
  testInitializers();
  return 0;
}
