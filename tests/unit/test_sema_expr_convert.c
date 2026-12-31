/// \file test_sema_expr_convert.c
/// Unit tests of which implicit conversions the trees have, on x86_64-linux-gnu: none between
/// equal types but those that read an lvalue or decay, one where two of a kind would follow each
/// other, those of the arguments of the builtin functions that check them themselves, of the
/// controlling expression of `_Generic` and of the condition of `_Static_assert`; which of those of
/// a stored value are to the qualified type of the object; whether `*` of a pointer to `void` is an
/// lvalue; and the qualifiers of the types of nested initializer lists.
///
/// The expectations are the trees of Clang 18's `-ast-dump`.

#include "Init.h"
#include "ParserFixture.h"
#include "Scope.h"
#include "Stmt.h"

#include "test_common.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// The conversions of operands

/// A function definition and the tree of an expression of it.
typedef struct ConvertRow {
  /// The source; its last definition ends with an expression statement or a `return` of a value.
  const char *src;
  /// The tree of that expression, as ParserFixture_describeExpr() describes it, with the implicit
  /// conversions.
  const char *tree;
  /// The type of the expression.
  const char *type;
  /// Its value category.
  ValueCategory category;
} ConvertRow;

/// What observeLast() keeps of a body.
typedef struct LastExpr {
  /// The tree of the expression of the last statement.
  StringBuffer tree;
  /// Its type.
  StringBuffer type;
  /// Its category.
  ValueCategory category;
} LastExpr;

/// A ParserBodyObserver that fills a LastExpr.
///
/// \param context The LastExpr, its texts initialized.
/// \param fn The definition.
static void observeLast(void *context, const Decl *fn) {
  LastExpr *last = context;
  const Stmt *body = fn->u.function.body;
  const Stmt *s = body->u.compound.items[body->u.compound.count - 1];
  TEST_ASSERT(s->kind == STMT_EXPR || s->kind == STMT_RETURN, "a statement with an expression");
  const Expr *e = s->kind == STMT_EXPR ? s->u.expr.expr : s->u.ret.value;
  StringBuffer_clear(&last->tree);
  StringBuffer_clear(&last->type);
  ParserFixture_describeExpr(e, true, &last->tree);
  QualType_print(e->type, &last->type);
  last->category = e->category;
}

/// Check \p rows.
///
/// \param rows The rows.
/// \param count Their number.
static void checkRows(const ConvertRow *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    LastExpr last;
    StringBuffer_init(&last.tree);
    StringBuffer_init(&last.type);
    Parser_setBodyObserver(&f.parser, observeLast, &last);
    ParserFixture_parse(&f);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    bool same = strcmp(last.tree.data, rows[i].tree) == 0;
    if (!same)
      printf("    got:      %s\n    expected: %s\n", last.tree.data, rows[i].tree);
    TEST_ASSERT(same, "the tree is Clang's");
    TEST_ASSERT(strcmp(last.type.data, rows[i].type) == 0, "the type is Clang's");
    TEST_ASSERT(last.category == rows[i].category, "the category is Clang's");
    StringBuffer_done(&last.tree);
    StringBuffer_done(&last.type);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The value of an int variable `N`, read.
#define INT(N) "(implicit int LValueToRValue " N ")"

/// Between equal types there is no conversion, but one that reads an lvalue.
static void testSameType(void) {
  static const ConvertRow rows[] = {
      {"void v(void); void f(int k) { k ? v() : (void)0; }",
       "(?: " INT("k") " (call (implicit void (*)(void) FunctionToPointerDecay v)) (cast void 0))",
       "void",
       VALUE_RVALUE},
      {"void v(void); void f(int k) { k ? v() : 1; }",
       "(?: " INT("k") " (call (implicit void (*)(void) FunctionToPointerDecay v)) (implicit void "
                       "ToVoid 1))",
       "void",
       VALUE_RVALUE},
      {"void f(void *p) { p = (void *)0; }", "(= p (cast void * 0))", "void *", VALUE_RVALUE},
      {"void f(void *p) { p == (void *)0; }",
       "(== (implicit void * LValueToRValue p) (cast void * 0))",
       "int",
       VALUE_RVALUE},
      {"void f(void *p, int k) { k ? p : (void *)0; }",
       "(?: " INT("k") " (implicit void * LValueToRValue p) (cast void * 0))",
       "void *",
       VALUE_RVALUE},
      {"void g(void *); void f(void) { g((void *)0); }",
       "(call (implicit void (*)(void *) FunctionToPointerDecay g) (cast void * 0))",
       "void",
       VALUE_RVALUE},
      // Another pointer type than `void *` still takes the conversion.
      {"void f(int *p) { p = (void *)0; }",
       "(= p (implicit int * NullToPointer (cast void * 0)))",
       "int *",
       VALUE_RVALUE},
      {"void f(void *p) { p = 0; }",
       "(= p (implicit void * NullToPointer 0))",
       "void *",
       VALUE_RVALUE},
      {"void f(int x) { x; }", INT("x"), "int", VALUE_RVALUE},
  };
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The value of an unsigned char variable `c`, read.
#define UCHAR_C "(implicit unsigned char LValueToRValue c)"

/// Two conversions of a kind that follow each other are one; two of different kinds stay, and
/// so does one after a cast that is written.
static void testOneOfAKind(void) {
  static const ConvertRow rows[] = {
      {"void f(unsigned u, unsigned char c) { u + c; }",
       "(+ (implicit unsigned int LValueToRValue u) (implicit unsigned int IntegralCast " UCHAR_C
       "))",
       "unsigned int",
       VALUE_RVALUE},
      {"void f(unsigned u, unsigned char c) { c == u; }",
       "(== (implicit unsigned int IntegralCast " UCHAR_C
       ") (implicit unsigned int LValueToRValue u))",
       "int",
       VALUE_RVALUE},
      {"void f(unsigned u, unsigned char c) { u += c; }",
       "(+= u (implicit unsigned int IntegralCast " UCHAR_C "))",
       "unsigned int",
       VALUE_RVALUE},
      {"void f(long l, short s, int k) { k ? l : s; }",
       "(?: " INT("k") " (implicit long LValueToRValue l) (implicit long IntegralCast (implicit "
                       "short LValueToRValue s)))",
       "long",
       VALUE_RVALUE},
      {"struct S { unsigned b : 3; }; void f(struct S s, unsigned long l) { l + s.b; }",
       "(+ (implicit unsigned long LValueToRValue l) (implicit unsigned long IntegralCast "
       "(implicit unsigned int LValueToRValue (. s b))))",
       "unsigned long",
       VALUE_RVALUE},
      {"void f(double d, unsigned char c) { d + c; }",
       "(+ (implicit double LValueToRValue d) (implicit double IntegralToFloating (implicit int "
       "IntegralCast " UCHAR_C ")))",
       "double",
       VALUE_RVALUE},
      {"void f(unsigned u, unsigned char c) { u + (int)c; }",
       "(+ (implicit unsigned int LValueToRValue u) (implicit unsigned int IntegralCast (cast int "
       "" UCHAR_C ")))",
       "unsigned int",
       VALUE_RVALUE},
      {"void f(unsigned u, unsigned char c) { u + (c); }",
       "(+ (implicit unsigned int LValueToRValue u) (implicit unsigned int IntegralCast (implicit "
       "unsigned char LValueToRValue paren(c))))",
       "unsigned int",
       VALUE_RVALUE},
  };
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The pointer variable `p`, read, of the type `T`.
#define POINTER_P(T) "(implicit " T " LValueToRValue p)"

/// `*` and a subscript of a `void *` are values, of a pointer to a qualified `void` lvalues; `&`
/// takes both.
static void testVoidObjects(void) {
  static const ConvertRow rows[] = {
      {"void f(void *p) { *p; }", "(* " POINTER_P("void *") ")", "void", VALUE_RVALUE},
      {"void f(void *p) { (*p); }", "paren((* " POINTER_P("void *") "))", "void", VALUE_RVALUE},
      {"typedef void V; void f(V *p) { *p; }", "(* " POINTER_P("V *") ")", "V", VALUE_RVALUE},
      {"void f(const void *p) { *p; }",
       "(* " POINTER_P("const void *") ")",
       "const void",
       VALUE_LVALUE},
      {"void f(void *p) { p[1]; }", "([] " POINTER_P("void *") " 1)", "void", VALUE_RVALUE},
      {"void f(const void *p) { p[1]; }",
       "([] " POINTER_P("const void *") " 1)",
       "const void",
       VALUE_LVALUE},
      {"void f(void *p) { &*p; }", "(& (* " POINTER_P("void *") "))", "void *", VALUE_RVALUE},
      {"void f(void *p) { &(*p); }",
       "(& paren((* " POINTER_P("void *") ")))",
       "void *",
       VALUE_RVALUE},
      {"void f(void *p) { (void)*p; }",
       "(cast void (* " POINTER_P("void *") "))",
       "void",
       VALUE_RVALUE},
      {"void f(int *p) { &*p; }", "(& (* " POINTER_P("int *") "))", "int *", VALUE_RVALUE},
  };
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

// ---------------------------------------------------------------------------------------------
// The arguments of the builtin functions, _Generic, _Static_assert

/// The call of the builtin `N`, of the function type `R` and the parameters `P`, up to its
/// arguments.
#define BUILTIN(N, R, P) "(call (implicit " R " (*)" P " BuiltinFnToFnPtr " N ") "

/// The value of a float variable `x`, read.
#define FLOAT_X "(implicit float LValueToRValue x)"

/// The second argument of `__builtin_va_start` is taken as it is written; a `float` that is
/// classified is not promoted, as one passed to `...` is.
static void testBuiltinArguments(void) {
#define VA_PARAMS "(struct __va_list_tag *, ...)"
#define VA_LIST_L "(implicit struct __va_list_tag * ArrayToPointerDecay l) "
#define VA_START BUILTIN("__builtin_va_start", "void", VA_PARAMS) VA_LIST_L
  static const ConvertRow rows[] = {
      {"void f(int n, ...) { __builtin_va_list l; __builtin_va_start(l, n); }",
       VA_START "n)",
       "void",
       VALUE_RVALUE},
      {"void f(int n, ...) { __builtin_va_list l; __builtin_va_start(l, (n)); }",
       VA_START "paren(n))",
       "void",
       VALUE_RVALUE},
      {"void f(char n, ...) { __builtin_va_list l; __builtin_va_start(l, n); }",
       VA_START "n)",
       "void",
       VALUE_RVALUE},
      {"void f(int n, ...) { __builtin_va_list l; __builtin_stdarg_start(l, n); }",
       BUILTIN("__builtin_stdarg_start", "void", VA_PARAMS) VA_LIST_L "n)",
       "void",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isnan(x); }",
       BUILTIN("__builtin_isnan", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isinf(x); }",
       BUILTIN("__builtin_isinf", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isinf_sign(x); }",
       BUILTIN("__builtin_isinf_sign", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isfinite(x); }",
       BUILTIN("__builtin_isfinite", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isnormal(x); }",
       BUILTIN("__builtin_isnormal", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_issubnormal(x); }",
       BUILTIN("__builtin_issubnormal", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_iszero(x); }",
       BUILTIN("__builtin_iszero", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_issignaling(x); }",
       BUILTIN("__builtin_issignaling", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_signbit(x); }",
       BUILTIN("__builtin_signbit", "int", "()") FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isfpclass(x, 3); }",
       BUILTIN("__builtin_isfpclass", "int", "()") FLOAT_X " 3)",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isfpclass(x, (char)3); }",
       BUILTIN("__builtin_isfpclass", "int", "()") FLOAT_X " (cast char 3))",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_fpclassify(0, 1, 2, 3, 4, x); }",
       BUILTIN("__builtin_fpclassify", "int", "(int, int, int, int, int, ...)") "0 1 2 3 4 " FLOAT_X
                                                                                ")",
       "int",
       VALUE_RVALUE},
      {"void f(_Atomic float x) { __builtin_isnan(x); }",
       BUILTIN(
           "__builtin_isnan",
           "int",
           "()") "(implicit float AtomicToNonAtomic (implicit _Atomic(float) LValueToRValue x)))",
       "int",
       VALUE_RVALUE},
      {"void g(int, ...); void f(float x) { g(1, x); }",
       "(call (implicit void (*)(int, ...) FunctionToPointerDecay g) 1 (implicit double "
       "FloatingCast " FLOAT_X "))",
       "void",
       VALUE_RVALUE},
  };
#undef VA_START
#undef VA_LIST_L
#undef VA_PARAMS
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The arguments of the comparisons of floating values are converted to their common type, not
/// promoted; the operands of the arithmetic with a check for overflow keep their own types.
static void testBuiltinOperands(void) {
#define COMPARE(N) BUILTIN("__builtin_" N, "int", "()")
#define OVERFLOW(N) BUILTIN("__builtin_" N "_overflow", "_Bool", "()")
#define DOUBLE_D "(implicit double LValueToRValue d)"
  static const ConvertRow rows[] = {
      {"void f(float x) { __builtin_isgreater(x, x); }",
       COMPARE("isgreater") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isgreaterequal(x, x); }",
       COMPARE("isgreaterequal") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isless(x, x); }",
       COMPARE("isless") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_islessequal(x, x); }",
       COMPARE("islessequal") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_islessgreater(x, x); }",
       COMPARE("islessgreater") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x) { __builtin_isunordered(x, x); }",
       COMPARE("isunordered") FLOAT_X " " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x, double d) { __builtin_isless(x, d); }",
       COMPARE("isless") "(implicit double FloatingCast " FLOAT_X ") " DOUBLE_D ")",
       "int",
       VALUE_RVALUE},
      {"void f(float x, unsigned char c) { __builtin_isless(c, x); }",
       COMPARE("isless") "(implicit float IntegralToFloating (implicit int IntegralCast " UCHAR_C
                         ")) " FLOAT_X ")",
       "int",
       VALUE_RVALUE},
      {"void f(_Atomic float x, int k) { __builtin_isless(x, k); }",
       COMPARE("isless") "(implicit float AtomicToNonAtomic (implicit _Atomic(float) "
                         "LValueToRValue x)) (implicit float IntegralToFloating " INT("k") "))",
       "int",
       VALUE_RVALUE},
      {"void f(unsigned char c, int k) { __builtin_add_overflow(c, c, &k); }",
       OVERFLOW("add") UCHAR_C " " UCHAR_C " (& k))",
       "_Bool",
       VALUE_RVALUE},
      {"void f(unsigned char c, int k) { __builtin_sub_overflow(c, k, &k); }",
       OVERFLOW("sub") UCHAR_C " " INT("k") " (& k))",
       "_Bool",
       VALUE_RVALUE},
      {"void f(unsigned char c, _Bool b) { _Bool r[1]; __builtin_mul_overflow(b, c, r); }",
       OVERFLOW("mul") "(implicit _Bool LValueToRValue b) " UCHAR_C
                       " (implicit _Bool * ArrayToPointerDecay r))",
       "_Bool",
       VALUE_RVALUE},
  };
#undef COMPARE
#undef OVERFLOW
#undef DOUBLE_D
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The controlling expression has the conversions its type is matched after.
static void testGenericControl(void) {
  static const ConvertRow rows[] = {
      {"void f(void) { int a[2]; _Generic(a, int *: 1); }",
       "(_Generic (implicit int * ArrayToPointerDecay a) #0 1)",
       "int",
       VALUE_RVALUE},
      {"void f(const int c) { _Generic(c, default: 1, int: 2); }",
       "(_Generic (implicit int LValueToRValue c) #1 2)",
       "int",
       VALUE_RVALUE},
      {"void f(_Atomic int c) { _Generic(c, int: 1); }",
       "(_Generic (implicit int AtomicToNonAtomic (implicit _Atomic(int) LValueToRValue c)) #0 1)",
       "int",
       VALUE_RVALUE},
      {"void g(void); void f(void) { _Generic(g, void (*)(void): 1); }",
       "(_Generic (implicit void (*)(void) FunctionToPointerDecay g) #0 1)",
       "int",
       VALUE_RVALUE},
      {"void f(int n) { _Generic(n + 1, int: 1); }",
       "(_Generic (+ " INT("n") " 1) #0 1)",
       "int",
       VALUE_RVALUE},
      {"void f(void) { _Generic(int, int: 1); }", "(_Generic int #0 1)", "int", VALUE_RVALUE},
  };
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// The controlling expression is not evaluated, its conversion neither: it has no part in the
/// value of a constant, nor in the side effects of the whole.
static void testGenericNotEvaluated(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "volatile int v; extern int a[]; int g(void);\n"
      "enum { A = _Generic(v, int: 1), B = _Generic(a, int *: 2), C = _Generic(g(), int: 3) };\n"
      "_Static_assert(_Generic(v, int: 1) == 1, \"\");\n"
      "int x = _Generic(1 / 0, int: 4);\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  static const char *const names[] = {"A", "B", "C"};
  for (unsigned i = 0; i < 3; ++i) {
    const Decl *d = ParserFixture_lookup(&f, names[i]);
    TEST_ASSERT(d && d->u.enumConst.value.lo == i + 1, "the value of the association");
  }
  ParserFixture_done(&f);
  TEST_PASS();
}

/// The condition of `_Static_assert` is converted to `_Bool`, one that is a `_Bool` is not.
static void testAssertedConditions(void) {
  static const struct {
    /// The condition.
    const char *src;
    /// The tree that the declaration keeps.
    const char *tree;
  } rows[] = {
      {"1", "(implicit _Bool IntegralToBoolean 1)"},
      {"1L == 1", "(implicit _Bool IntegralToBoolean (== 1L (implicit long IntegralCast 1)))"},
      {"(1)", "(implicit _Bool IntegralToBoolean paren(1))"},
      {"(_Bool)1", "(cast _Bool 1)"},
      {"1.0", "(implicit _Bool FloatingToBoolean 1.0)"},
      {"\"a\"", "(implicit _Bool PointerToBoolean (implicit char * ArrayToPointerDecay \"a\"))"},
      {"&g", "(implicit _Bool PointerToBoolean (& g))"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "void g(void); _Static_assert(%s, \"\");", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    const Decl *d = Scope_fileDecl(&f.sema.scopes, Scope_fileDeclCount(&f.sema.scopes) - 1);
    TEST_ASSERT(d->kind == DECL_STATIC_ASSERT, "the assertion is recorded");
    ParserFixture_expectTree(d->u.staticAssert.cond, true, rows[i].tree);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The types of what is stored

/// A null pointer constant is converted to the type of the object with its qualifiers, as far as
/// Clang knows them: those of a parameter where the call names no function with a prototype.
static void testNullPointerStored(void) {
#define CALL(T, F) "(call (implicit " T " " F ") "
  static const ConvertRow rows[] = {
      {"void *volatile p; void f(void) { p = (void *)0; }",
       "(= p (implicit void *volatile NullToPointer (cast void * 0)))",
       "void *",
       VALUE_RVALUE},
      {"int *volatile p; void f(void) { p = 0; }",
       "(= p (implicit int *volatile NullToPointer 0))",
       "int *",
       VALUE_RVALUE},
      {"volatile _Atomic(int *) p; void f(void) { p = 0; }",
       "(= p (implicit volatile _Atomic(int *) NullToPointer 0))",
       "int *",
       VALUE_RVALUE},
      {"int *volatile p; void f(void) { p == 0; }",
       "(== (implicit int * LValueToRValue p) (implicit int * NullToPointer 0))",
       "int",
       VALUE_RVALUE},
      {"void g(int *const p); void f(void) { g(0); }",
       CALL("void (*)(int *const)", "FunctionToPointerDecay g") "(implicit int * NullToPointer 0))",
       "void",
       VALUE_RVALUE},
      {"void g(void *const p); void f(void) { g((void *)0); }",
       CALL("void (*)(void *const)", "FunctionToPointerDecay g") "(cast void * 0))",
       "void",
       VALUE_RVALUE},
      {"void (*g)(int *const); void f(void) { g(0); }",
       CALL("void (*)(int *const)", "LValueToRValue g") "(implicit int *const NullToPointer 0))",
       "void",
       VALUE_RVALUE},
      {"void g(p) int *const p; { p; } void f(void) { g(0); }",
       CALL("void (*)()", "FunctionToPointerDecay g") "(implicit int *const NullToPointer 0))",
       "void",
       VALUE_RVALUE},
      {"int *const f(void) { return 0; }",
       "(implicit int *const NullToPointer 0)",
       "int *const",
       VALUE_RVALUE},
      {"typedef void *const V; V f(void) { return (void *)0; }",
       "(implicit V NullToPointer (cast void * 0))",
       "V",
       VALUE_RVALUE},
      // The other conversions are to the unqualified type.
      {"volatile double d; void f(void) { d = 1; }",
       "(= d (implicit double IntegralToFloating 1))",
       "double",
       VALUE_RVALUE},
      {"void *volatile p; void f(int *q) { p = q; }",
       "(= p (implicit void * BitCast (implicit int * LValueToRValue q)))",
       "void *",
       VALUE_RVALUE},
      {"const double f(void) { return 1; }",
       "(implicit double IntegralToFloating 1)",
       "double",
       VALUE_RVALUE},
#define UNION "union __attribute__((transparent_union)) U { int *const i; }; void g(union U); "
      // The member of a transparent union has its qualifiers in any conversion.
      {UNION "void f(void) { g(0); }",
       CALL(
           "void (*)(union U)",
           "FunctionToPointerDecay g") "(union union U #0 (implicit int *const "
                                       "NullToPointer 0)))",
       "void",
       VALUE_RVALUE},
      {UNION "void f(int *p) { g(p); }",
       CALL(
           "void (*)(union U)",
           "FunctionToPointerDecay g") "(union union U #0 (implicit int *const NoOp "
                                       "(implicit int * LValueToRValue p))))",
       "void",
       VALUE_RVALUE},
#undef UNION
  };
#undef CALL
  checkRows(rows, sizeof(rows) / sizeof(rows[0]));
}

/// Append the leaves of an initializer, described with their implicit conversions, one after
/// another with `; ` between them.
///
/// \param init The initializer, or NULL for a hole, which is `_`.
/// \param out Receives the text.
static void describeLeaves(const Init *init, StringBuffer *out) {
  if (init && init->kind == INIT_LIST) {
    for (uint64_t i = 0; i < Init_entryCount(init); ++i) {
      StringBuffer_append(out, i ? "; " : "");
      describeLeaves(Init_entry(init, i, NULL, NULL), out);
    }
    return;
  }
  if (init && init->kind == INIT_EXPR)
    ParserFixture_describeExpr(init->u.expr, true, out);
  else
    StringBuffer_append(out, "_");
}

/// The conversions of initializers: a null pointer constant has the type of the object with its
/// qualifiers, any other value its unqualified type.
static void testInitializerConversions(void) {
  static const struct {
    /// The source, which declares `x` last.
    const char *src;
    /// The leaves of its initializer.
    const char *leaves;
  } rows[] = {
      {"void *const x = (void *)0;", "(implicit void *const NullToPointer (cast void * 0))"},
      {"void *x = (void *)0;", "(cast void * 0)"},
      {"int *const x = 0;", "(implicit int *const NullToPointer 0)"},
      {"int *restrict x = 0;", "(implicit int *restrict NullToPointer 0)"},
      {"int *const x = {0};", "(implicit int *const NullToPointer 0)"},
      {"typedef int *const P; P x = 0;", "(implicit P NullToPointer 0)"},
      {"const _Atomic(int *) x = 0;", "(implicit const _Atomic(int *) NullToPointer 0)"},
      {"struct { void *const m; void *volatile v; int n; } x = {(void *)0, (void *)0, 1};",
       "(implicit void *const NullToPointer (cast void * 0)); (implicit void *volatile "
       "NullToPointer (cast void * 0)); 1"},
      {"void *const x[2] = {(void *)0, 0};",
       "(implicit void *const NullToPointer (cast void * 0)); (implicit void *const NullToPointer "
       "0)"},
      {"int *const x[] = {[0 ... 1] = 0};",
       "(implicit int *const NullToPointer 0); (implicit int *const NullToPointer 0)"},
      {"const double x = 1;", "(implicit double IntegralToFloating 1)"},
      {"const _Bool x = 5;", "(implicit _Bool IntegralToBoolean 5)"},
      {"const long x[1] = {2};", "(implicit long IntegralCast 2)"},
      {"int i; void *const x = &i;", "(implicit void * BitCast (& i))"},
      {"int i; const int *const x = &i;", "(implicit const int * NoOp (& i))"},
      {"const _Atomic int x = 1L;",
       "(implicit _Atomic(int) NonAtomicToAtomic (implicit int IntegralCast 1L))"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    ParserFixture_parse(&f);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    const Decl *x = ParserFixture_lookup(&f, "x");
    TEST_ASSERT(x && x->u.var.init, "x is initialized");
    StringBuffer sb;
    StringBuffer_init(&sb);
    describeLeaves(x->u.var.init, &sb);
    bool same = strcmp(sb.data, rows[i].leaves) == 0;
    if (!same)
      printf("    got:      %s\n    expected: %s\n", sb.data, rows[i].leaves);
    TEST_ASSERT(same, "the conversions are Clang's");
    StringBuffer_done(&sb);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The types of lists

/// Append the types of the lists of an initializer: `T{A, B}` for a list of the type T, `update
/// T(A, B)` for an update, `_` for a leaf or a hole.
///
/// \param init The initializer, or NULL.
/// \param out Receives the text.
static void describeTypes(const Init *init, StringBuffer *out) {
  if (init && init->kind == INIT_UPDATE) {
    StringBuffer_append(out, "update ");
    QualType_print(init->type, out);
    StringBuffer_append(out, "(");
    describeTypes(init->u.update.base, out);
    StringBuffer_append(out, ", ");
    describeTypes(init->u.update.updater, out);
    StringBuffer_append(out, ")");
    return;
  }
  if (!init || init->kind != INIT_LIST) {
    StringBuffer_append(out, "_");
    return;
  }
  QualType_print(init->type, out);
  StringBuffer_append(out, "{");
  for (uint64_t i = 0; i < Init_entryCount(init); ++i) {
    StringBuffer_append(out, i ? ", " : "");
    describeTypes(Init_entry(init, i, NULL, NULL), out);
  }
  StringBuffer_append(out, "}");
}

/// A list in braces, and one that designators make, has the unqualified type of its subobject,
/// but for an array, whose element is qualified; one whose braces are elided has the type as it
/// is.
static void testListTypes(void) {
  static const struct {
    /// The source, which declares `x` last.
    const char *src;
    /// The types.
    const char *types;
  } rows[] = {
#define M "struct M { int a, b; }; "
      {M "const struct M x = {1, 2};", "struct M{_, _}"},
      {M "const struct M x[2] = {{1}, {2}};", "const struct M[2]{struct M{_, _}, struct M{_, _}}"},
      {M "const struct M x[2] = {1, 2, 3};",
       "const struct M[2]{const struct M{_, _}, const struct M{_, _}}"},
      {M "typedef const struct M C; C x[2] = {{1}, 2};", "C[2]{struct M{_, _}, C{_, _}}"},
      {M "const struct M x[1][1] = {{{1}}};",
       "const struct M[1][1]{const struct M[1]{struct M{_, _}}}"},
      {"typedef int A[2]; const A x = {1, 2};", "const A{_, _}"},
      {"typedef const int A[1]; typedef const A B; B x[1] = {{1}};", "B[1]{B{_}}"},
      {M "struct { const struct M m; } x = {.m.b = 1};", "{struct M{_, _}}"},
      {M "struct { const struct M m; } x = {.m = {1}, .m.b = 2};", "{struct M{_, _}}"},
      {M "struct { const struct M m; } x = {1, .m.b = 2};", "{const struct M{_, _}}"},
      {"union U { int i; float f; }; struct { volatile union U u; } x = {{1}};", "{union U{_, _}}"},
      {"struct { const int k; } x = {{1}};", "{int{_}}"},
      {M "struct { int n; const struct M a[]; } x = {1, {{1}}};",
       "{_, const struct M[1]{struct M{_, _}}}"},
      {M "struct { const struct M m; } x = {.m = {1}, .m = 3};", "{const struct M{_, _}}"},
      {M "const struct M x[] = {[0 ... 1] = {1}, [1].b = 2};",
       "const struct M[2]{struct M{_, _}, struct M{_, _}}"},
      {M "struct { const struct M m; } x = {(struct M){1, 2}, .m.a = 4};",
       "{update struct M(_, struct M{_, _})}"},
      // Clang has the list of the changes alone.
      {M "struct { const struct M m; } x = {.m = (struct M){1, 2}, .m = 4};",
       "{update const struct M(_, const struct M{_, _})}"},
#undef M
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    ParserFixture_parse(&f);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "no error");
    const Decl *x = ParserFixture_lookup(&f, "x");
    TEST_ASSERT(x && x->u.var.init, "x is initialized");
    StringBuffer sb;
    StringBuffer_init(&sb);
    describeTypes(x->u.var.init, &sb);
    // An unnamed structure is spelled with its place.
    const char *got = sb.data;
    if (rows[i].types[0] == '{')
      got = strchr(got, '{');
    bool same = strcmp(got, rows[i].types) == 0;
    if (!same)
      printf("    got:      %s\n    expected: %s\n", got, rows[i].types);
    TEST_ASSERT(same, "the types are Clang's");
    StringBuffer_done(&sb);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

int test_sema_expr_convert_main(void) {
  testSameType();
  testOneOfAKind();
  testVoidObjects();
  testBuiltinArguments();
  testBuiltinOperands();
  testGenericControl();
  testGenericNotEvaluated();
  testAssertedConditions();
  testNullPointerStored();
  testInitializerConversions();
  testListTypes();
  return 0;
}
