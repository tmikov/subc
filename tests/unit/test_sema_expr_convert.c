/// \file test_sema_expr_convert.c
/// Unit tests of which implicit conversions the trees have, on x86_64-linux-gnu: none between
/// equal types but those that read an lvalue or decay, one where two of a kind would follow each
/// other, those of the arguments of the builtin functions that check them themselves, of the
/// controlling expression of `_Generic` and of the condition of `_Static_assert`; whether `*` of
/// a pointer to `void` is an lvalue; and the qualifiers of the types of nested initializer lists.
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
  /// The source; its last definition ends with an expression statement.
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
  TEST_ASSERT(s->kind == STMT_EXPR, "an expression statement");
  const Expr *e = s->u.expr.expr;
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
#define VA_START                                                         \
  BUILTIN("__builtin_va_start", "void", "(struct __va_list_tag *, ...)") \
  "(implicit struct __va_list_tag * ArrayToPointerDecay l) "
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
       BUILTIN(
           "__builtin_stdarg_start",
           "void",
           "(struct __va_list_tag *, ...)") "(implicit struct __va_list_tag * ArrayToPointerDecay l) n)",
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
  testGenericControl();
  testGenericNotEvaluated();
  testAssertedConditions();
  testListTypes();
  return 0;
}
