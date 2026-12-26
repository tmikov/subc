/// \file test_parse_expr_forms.c
/// Unit tests for the expression forms beyond the operators: references to objects, functions,
/// enumeration constants and overload sets, string literals, subscripts, calls, member access
/// through anonymous members, `&`, `*`, `++`, `--`, assignments, `_Generic`, the builtins, the
/// predefined identifiers; their trees, value categories and types, the implicit conversions of
/// their operands, the kinds of casts, the precedence and associativity of the assignments and
/// of postfix chains, the values the builtins fold to, the spelling of `__typeof__` of an
/// expression, and the stack each new recursion costs.
///
/// The expected trees, categories, types and cast kinds are Clang 18's (`-Xclang
/// -ast-dump=json`, read back into the form of ParserFixture_describeExpr()).

#include "../../src/SemaExprInternal.h"
#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// An expression in the scope of some declarations, its tree, value category and type.
typedef struct FormRow {
  /// The expression.
  const char *src;
  /// Its tree, as ParserFixture_describeExpr() describes it.
  const char *tree;
  /// Its value category: "lvalue", "rvalue" or "function".
  const char *category;
  /// Its type, as QualType_print() spells it.
  const char *type;
} FormRow;

/// \param c A value category.
/// \return its name in the rows.
static const char *categoryName(ValueCategory c) {
  switch (c) {
  case VALUE_LVALUE:
    return "lvalue";
  case VALUE_FUNCTION:
    return "function";
  default:
    return "rvalue";
  }
}

/// Parse \p decls and then `int probe_ = sizeof (EXPR);` as a translation unit, check that no
/// error was reported, and give the operand of `sizeof` without its parentheses: \p expr as
/// built, not evaluated, in the scope of the declarations.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param target The target.
/// \param decls The declarations.
/// \param expr The expression.
/// \return the expression.
static Expr *parseProbe(ParserFixture *f, const char *target, const char *decls, const char *expr) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "%s\nint probe_ = sizeof (%s);\n", decls, expr);
  ParserFixture_init(f, target, src.data);
  StringBuffer_done(&src);
  ParserFixture_parse(f);
  StringBuffer diags;
  StringBuffer_init(&diags);
  PPFixture_describeDiags(&f->pp, false, &diags);
  bool errors = strstr(diags.data, "error") != NULL;
  if (errors)
    printf("  %s: %s\n", expr, diags.data);
  StringBuffer_done(&diags);
  TEST_ASSERT(!errors, "no error");
  Decl *probe = ParserFixture_lookup(f, "probe_");
  TEST_ASSERT(
      probe && probe->u.var.init && probe->u.var.init->kind == INIT_EXPR,
      "the probe is initialized");
  const Expr *init = Expr_ignoreParenImpCasts(probe->u.var.init->u.expr);
  TEST_ASSERT(init->kind == EXPR_SIZEOF && !init->u.trait.isType, "sizeof of an expression");
  const Expr *e = init->u.trait.argExpr;
  TEST_ASSERT(e->kind == EXPR_PAREN, "in its parentheses");
  return e->u.paren.sub;
}

/// Check each row's tree, category and type in the scope of \p decls on x86_64-linux-gnu.
///
/// \param decls The declarations.
/// \param rows The rows.
/// \param count Their number.
/// \param implicit Whether the trees show the implicit conversions.
static void checkForms(const char *decls, const FormRow *rows, size_t count, bool implicit) {
  for (size_t i = 0; i < count; ++i) {
    ParserFixture f;
    printf("  row: %s\n", rows[i].src);
    Expr *e = parseProbe(&f, "x86_64-linux-gnu", decls, rows[i].src);
    ParserFixture_expectTree(e, implicit, rows[i].tree);
    const char *category = categoryName(e->category);
    if (strcmp(category, rows[i].category) != 0)
      printf("  category %s, expected %s\n", category, rows[i].category);
    TEST_ASSERT(strcmp(category, rows[i].category) == 0, "the value category is Clang's");
    ParserFixture_expectTypeSpelled(e->type, rows[i].type);
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Trees, value categories and types

/// The declarations the forms refer to.
static const char kDecls[] =
    "int i, *p, a[3], m[2][3]; char c; double d; float fl; _Bool b; const int ci; volatile int "
    "vi; enum E { X } e; struct S { int m; const int c; int arr[3]; struct { int x; }; union { "
    "int y; float z; }; } s, *ps; const struct S cs; struct S g(void); int f0(void); int f2(int, "
    "double); void fv(int, ...); int fk(); int (*fp)(int); int (*pa)[3]; void *v; const int *cp;";

/// References, subscripts, member access, calls, `&`, `*`, `++`, `--`, assignments, the comma and
/// the conditional operator with pointers: their trees, value categories and types.
static void testForms(void) {
  static const FormRow rows[] = {
      {"i", "i", "lvalue", "int"},
      {"f0", "f0", "function", "int (void)"},
      {"X", "X", "rvalue", "int"},
      {"\"ab\"", "\"ab\"", "lvalue", "char[3]"},
      {"\"a\" \"b\"", "\"a\" \"b\"", "lvalue", "char[3]"},
      {"a[1]", "([] a 1)", "lvalue", "int"},
      {"1[a]", "([] 1 a)", "lvalue", "int"},
      {"p[i]", "([] p i)", "lvalue", "int"},
      {"m[1][2]", "([] ([] m 1) 2)", "lvalue", "int"},
      {"s.m", "(. s m)", "lvalue", "int"},
      {"s.c", "(. s c)", "lvalue", "const int"},
      {"cs.m", "(. cs m)", "lvalue", "const int"},
      {"cs.arr", "(. cs arr)", "lvalue", "const int[3]"},
      {"ps->arr", "(-> ps arr)", "lvalue", "int[3]"},
      {"s.x", "(. (. s <anonymous>) x)", "lvalue", "int"},
      {"ps->x", "(. (-> ps <anonymous>) x)", "lvalue", "int"},
      {"s.z", "(. (. s <anonymous>) z)", "lvalue", "float"},
      {"g().m", "(. (call g) m)", "rvalue", "int"},
      {"g().arr", "(. (call g) arr)", "rvalue", "int[3]"},
      {"f0()", "(call f0)", "rvalue", "int"},
      {"f2(c, i)", "(call f2 c i)", "rvalue", "int"},
      {"fp(1)", "(call fp 1)", "rvalue", "int"},
      {"(*fp)(1)", "(call paren((* fp)) 1)", "rvalue", "int"},
      {"(**fp)(1)", "(call paren((* (* fp))) 1)", "rvalue", "int"},
      {"&a", "(& a)", "rvalue", "int (*)[3]"},
      {"&a[0]", "(& ([] a 0))", "rvalue", "int *"},
      {"*pa", "(* pa)", "lvalue", "int[3]"},
      {"&f0", "(& f0)", "rvalue", "int (*)(void)"},
      {"*f0", "(* f0)", "function", "int (void)"},
      {"**f0", "(* (* f0))", "function", "int (void)"},
      {"&*v", "(& (* v))", "rvalue", "void *"},
      {"&*p", "(& (* p))", "rvalue", "int *"},
      {"&ci", "(& ci)", "rvalue", "const int *"},
      {"&s.arr", "(& (. s arr))", "rvalue", "int (*)[3]"},
      {"&\"ab\"", "(& \"ab\")", "rvalue", "char (*)[3]"},
      {"*\"ab\"", "(* \"ab\")", "lvalue", "char"},
      {"c++", "(post++ c)", "rvalue", "char"},
      {"++c", "(++ c)", "rvalue", "char"},
      {"b++", "(post++ b)", "rvalue", "_Bool"},
      {"e--", "(post-- e)", "rvalue", "enum E"},
      {"p++", "(post++ p)", "rvalue", "int *"},
      {"*p++", "(* (post++ p))", "lvalue", "int"},
      {"-a[1]", "(- ([] a 1))", "rvalue", "int"},
      {"&a[1]", "(& ([] a 1))", "rvalue", "int *"},
      {"++*p", "(++ (* p))", "rvalue", "int"},
      {"i = d", "(= i d)", "rvalue", "int"},
      {"c += 1", "(+= c 1)", "rvalue", "char"},
      {"p += 1", "(+= p 1)", "rvalue", "int *"},
      {"p -= 2", "(-= p 2)", "rvalue", "int *"},
      {"i <<= c", "(<<= i c)", "rvalue", "int"},
      {"ps->m = 1", "(= (-> ps m) 1)", "rvalue", "int"},
      {"s.arr[0]++", "(post++ ([] (. s arr) 0))", "rvalue", "int"},
      {"(i, a)", "paren((, i a))", "rvalue", "int *"},
      {"(0, s)", "paren((, 0 s))", "rvalue", "struct S"},
      {"(i, 1.0f)", "paren((, i 1.0f))", "rvalue", "float"},
      {"i ? p : 0", "(?: i p 0)", "rvalue", "int *"},
      {"i ? p : (void *)0", "(?: i p (cast void * 0))", "rvalue", "int *"},
      {"i ? p : cp", "(?: i p cp)", "rvalue", "const int *"},
      {"i ? p : v", "(?: i p v)", "rvalue", "void *"},
      {"i ? s : s", "(?: i s s)", "rvalue", "struct S"},
      {"i ? (void)0 : (void)1", "(?: i (cast void 0) (cast void 1))", "rvalue", "void"},
      {"vi", "vi", "lvalue", "volatile int"},
      {"(i)", "paren(i)", "lvalue", "int"},
      {"(f0)", "paren(f0)", "function", "int (void)"},
      {"&(f0)", "(& paren(f0))", "rvalue", "int (*)(void)"},
  };
  checkForms(kDecls, rows, sizeof(rows) / sizeof(rows[0]), false);
}

/// The implicit conversions of the operands: lvalue conversion, array and function decay, the
/// conversion of an argument to its parameter, the default argument promotions, the null pointer
/// constant and the pointers of a comparison or a conditional operator, the arguments of builtins
/// whose arguments are checked apart.
static void testImplicitConversions(void) {
  static const char decls[] =
      "int i, *p, a[3]; char c; double d; float fl; _Bool b; struct S { int m; struct { int x; "
      "}; } s, *ps; int f2(int, double); void fv(int, ...); int fk(); void *v; const int *cp; "
      "long l;";
  static const FormRow rows[] = {
      {"a[1]", "([] (implicit int * ArrayToPointerDecay a) 1)", "lvalue", "int"},
      {"p[i]",
       "([] (implicit int * LValueToRValue p) (implicit int LValueToRValue i))",
       "lvalue",
       "int"},
      {"a[c]",
       "([] (implicit int * ArrayToPointerDecay a) (implicit char LValueToRValue c))",
       "lvalue",
       "int"},
      {"ps->x", "(. (-> (implicit struct S * LValueToRValue ps) <anonymous>) x)", "lvalue", "int"},
      {"f2(c, i)",
       "(call (implicit int (*)(int, double) FunctionToPointerDecay f2) (implicit int "
       "IntegralCast (implicit char LValueToRValue c)) (implicit double IntegralToFloating "
       "(implicit int LValueToRValue i)))",
       "rvalue",
       "int"},
      {"fv(1, fl, b)",
       "(call (implicit void (*)(int, ...) FunctionToPointerDecay fv) 1 (implicit double "
       "FloatingCast (implicit float LValueToRValue fl)) (implicit int IntegralCast (implicit "
       "_Bool LValueToRValue b)))",
       "rvalue",
       "void"},
      {"fk(c, fl)",
       "(call (implicit int (*)() FunctionToPointerDecay fk) (implicit int IntegralCast "
       "(implicit char LValueToRValue c)) (implicit double FloatingCast (implicit float "
       "LValueToRValue fl)))",
       "rvalue",
       "int"},
      {"*p", "(* (implicit int * LValueToRValue p))", "lvalue", "int"},
      {"i = d",
       "(= i (implicit int FloatingToIntegral (implicit double LValueToRValue d)))",
       "rvalue",
       "int"},
      {"c += 1", "(+= c 1)", "rvalue", "char"},
      {"d *= i",
       "(*= d (implicit double IntegralToFloating (implicit int LValueToRValue i)))",
       "rvalue",
       "double"},
      {"c << l",
       "(<< (implicit int IntegralCast (implicit char LValueToRValue c)) (implicit long "
       "LValueToRValue l))",
       "rvalue",
       "int"},
      {"i ? p : 0",
       "(?: (implicit int LValueToRValue i) (implicit int * LValueToRValue p) (implicit int * "
       "NullToPointer 0))",
       "rvalue",
       "int *"},
      {"p == 0",
       "(== (implicit int * LValueToRValue p) (implicit int * NullToPointer 0))",
       "rvalue",
       "int"},
      {"p == cp",
       "(== (implicit int * LValueToRValue p) (implicit int * BitCast (implicit const int * "
       "LValueToRValue cp)))",
       "rvalue",
       "int"},
      {"p == v",
       "(== (implicit int * LValueToRValue p) (implicit int * BitCast (implicit void * "
       "LValueToRValue v)))",
       "rvalue",
       "int"},
      {"p && i",
       "(&& (implicit int * LValueToRValue p) (implicit int LValueToRValue i))",
       "rvalue",
       "int"},
      {"p + c",
       "(+ (implicit int * LValueToRValue p) (implicit int IntegralCast (implicit char "
       "LValueToRValue c)))",
       "rvalue",
       "int *"},
      {"p - p",
       "(- (implicit int * LValueToRValue p) (implicit int * LValueToRValue p))",
       "rvalue",
       "long"},
      {"!p", "(! (implicit int * LValueToRValue p))", "rvalue", "int"},
      {"(i, a)",
       "paren((, (implicit int LValueToRValue i) (implicit int * ArrayToPointerDecay a)))",
       "rvalue",
       "int *"},
      {"i ? p : cp",
       "(?: (implicit int LValueToRValue i) (implicit const int * BitCast (implicit int * "
       "LValueToRValue p)) (implicit const int * LValueToRValue cp))",
       "rvalue",
       "const int *"},
      {"i ? p : v",
       "(?: (implicit int LValueToRValue i) (implicit void * BitCast (implicit int * "
       "LValueToRValue p)) (implicit void * LValueToRValue v))",
       "rvalue",
       "void *"},
      {"(void)s", "(cast void (implicit struct S LValueToRValue s))", "rvalue", "void"},
      {"__builtin_expect(c, 1)",
       "(call (implicit long (*)(long, long) BuiltinFnToFnPtr __builtin_expect) (implicit long "
       "IntegralCast (implicit char LValueToRValue c)) (implicit long IntegralCast 1))",
       "rvalue",
       "long"},
      {"__builtin_constant_p(a)",
       "(call (implicit int (*)() BuiltinFnToFnPtr __builtin_constant_p) (implicit int * "
       "ArrayToPointerDecay a))",
       "rvalue",
       "int"},
      {"__builtin_classify_type(b)",
       "(call (implicit int (*)() BuiltinFnToFnPtr __builtin_classify_type) b)",
       "rvalue",
       "int"},
      {"-c", "(- (implicit int IntegralCast (implicit char LValueToRValue c)))", "rvalue", "int"},
      {"~c", "(~ (implicit int IntegralCast (implicit char LValueToRValue c)))", "rvalue", "int"},
      {"+fl", "(+ (implicit float LValueToRValue fl))", "rvalue", "float"},
  };
  checkForms(decls, rows, sizeof(rows) / sizeof(rows[0]), true);
}

/// The trees of the assignment conversion, as Clang 18's AST has them: a `(void *)0` assigned to
/// another pointer is NullToPointer, the `void *` operand of `?:` with an object pointer only
/// gains the other's qualifiers (NoOp), and an argument of a transparent union initializes the
/// first member that takes it (`0` the `long` member before the pointer, by an integral
/// conversion).
static void testAssignmentConversions(void) {
  static const char decls[] =
      "typedef union { long n; int *ptr; } U __attribute__((transparent_union)); int tu(U); "
      "void *v; int *p; const int *cp; int i;";
  static const FormRow rows[] = {
      {"p = (void *)0", "(= p (implicit int * NullToPointer (cast void * 0)))", "rvalue", "int *"},
      {"1 ? v : cp",
       "(?: 1 (implicit const void * NoOp (implicit void * LValueToRValue v)) (implicit const "
       "void * BitCast (implicit const int * LValueToRValue cp)))",
       "rvalue",
       "const void *"},
      {"tu(0)",
       "(call (implicit int (*)(U) FunctionToPointerDecay tu) (union U #0 (implicit long "
       "IntegralCast 0)))",
       "rvalue",
       "int"},
      {"tu(v)",
       "(call (implicit int (*)(U) FunctionToPointerDecay tu) (union U #1 (implicit int * "
       "BitCast (implicit void * LValueToRValue v))))",
       "rvalue",
       "int"},
      {"tu(p)",
       "(call (implicit int (*)(U) FunctionToPointerDecay tu) (union U #1 (implicit int * "
       "LValueToRValue p)))",
       "rvalue",
       "int"},
      {"tu(i)",
       "(call (implicit int (*)(U) FunctionToPointerDecay tu) (union U #0 (implicit long "
       "IntegralCast (implicit int LValueToRValue i))))",
       "rvalue",
       "int"},
  };
  checkForms(decls, rows, sizeof(rows) / sizeof(rows[0]), true);
}

/// The real operand of a complex operator: made complex, but for a floating one whose other operand
/// is complex floating; both results of `?:` are made complex.
static void testRealOperandsOfComplexOperators(void) {
  static const char decls[] =
      "int i; long l; unsigned u; double d; _Complex double cd; _Complex int ci;";
  static const FormRow rows[] = {
      {"ci + 1",
       "(+ (implicit _Complex int LValueToRValue ci) (implicit _Complex int "
       "IntegralRealToComplex 1))",
       "rvalue",
       "_Complex int"},
      {"i * ci",
       "(* (implicit _Complex int IntegralRealToComplex (implicit int LValueToRValue i)) "
       "(implicit _Complex int LValueToRValue ci))",
       "rvalue",
       "_Complex int"},
      {"ci == l",
       "(== (implicit _Complex long IntegralComplexCast (implicit _Complex int "
       "LValueToRValue ci)) (implicit _Complex long IntegralRealToComplex (implicit long "
       "LValueToRValue l)))",
       "rvalue",
       "int"},
      {"ci - u",
       "(- (implicit _Complex unsigned int IntegralComplexCast (implicit _Complex int "
       "LValueToRValue ci)) (implicit _Complex unsigned int IntegralRealToComplex "
       "(implicit unsigned int LValueToRValue u)))",
       "rvalue",
       "_Complex unsigned int"},
      {"cd - i",
       "(- (implicit _Complex double LValueToRValue cd) (implicit _Complex double "
       "FloatingRealToComplex (implicit double IntegralToFloating (implicit int "
       "LValueToRValue i))))",
       "rvalue",
       "_Complex double"},
      {"i / cd",
       "(/ (implicit _Complex double FloatingRealToComplex (implicit double "
       "IntegralToFloating (implicit int LValueToRValue i))) (implicit _Complex double "
       "LValueToRValue cd))",
       "rvalue",
       "_Complex double"},
      {"cd * d",
       "(* (implicit _Complex double LValueToRValue cd) (implicit double LValueToRValue "
       "d))",
       "rvalue",
       "_Complex double"},
      {"1.0f + cd",
       "(+ (implicit double FloatingCast 1.0f) (implicit _Complex double LValueToRValue "
       "cd))",
       "rvalue",
       "_Complex double"},
      {"ci + d",
       "(+ (implicit _Complex double IntegralComplexToFloatingComplex (implicit _Complex "
       "int LValueToRValue ci)) (implicit _Complex double FloatingRealToComplex (implicit "
       "double LValueToRValue d)))",
       "rvalue",
       "_Complex double"},
      {"i ? cd : d",
       "(?: (implicit int LValueToRValue i) (implicit _Complex double LValueToRValue cd) "
       "(implicit _Complex double FloatingRealToComplex (implicit double LValueToRValue "
       "d)))",
       "rvalue",
       "_Complex double"},
      {"i ? 1 : ci",
       "(?: (implicit int LValueToRValue i) (implicit _Complex int IntegralRealToComplex "
       "1) (implicit _Complex int LValueToRValue ci))",
       "rvalue",
       "_Complex int"},
      {"ci += i",
       "(+= ci (implicit _Complex int IntegralRealToComplex (implicit int LValueToRValue "
       "i)))",
       "rvalue",
       "_Complex int"},
      {"cd *= d", "(*= cd (implicit double LValueToRValue d))", "rvalue", "_Complex double"},
  };
  checkForms(decls, rows, sizeof(rows) / sizeof(rows[0]), true);
}

/// The kind of every cast: to and from pointers, integers, floating and complex types, `_Bool`,
/// `void`, a union (GNU) and the same structure; with the conversion Clang makes before it.
static void testCastKinds(void) {
  static const char decls[] =
      "int g, i, *p; double d; struct S { int m; } s; union U { int i; float f; } u; _Complex "
      "double cd; _Complex int ci; void (*fp)(void); enum E { A } e;";
  static const struct {
    /// The cast.
    const char *src;
    /// Its kind.
    const char *kind;
    /// Its tree, the implicit conversions shown.
    const char *tree;
  } rows[] = {
      {"(long)&g", "PointerToIntegral", "(cast long (& g))"},
      {"(int *)4", "IntegralToPointer", "(cast int * 4)"},
      {"(double)3", "IntegralToFloating", "(cast double 3)"},
      {"(int)2.5", "FloatingToIntegral", "(cast int 2.5)"},
      {"(float)2.5", "FloatingCast", "(cast float 2.5)"},
      {"(_Bool)&g", "PointerToBoolean", "(cast _Bool (& g))"},
      {"(void *)&g", "BitCast", "(cast void * (& g))"},
      {"(const int *)&g", "NoOp", "(cast const int * (& g))"},
      {"(void)s", "ToVoid", "(cast void (implicit struct S LValueToRValue s))"},
      {"(int *)0", "NullToPointer", "(cast int * 0)"},
      {"(void *)0", "NullToPointer", "(cast void * 0)"},
      {"(union U)i", "ToUnion", "(cast union U (implicit int LValueToRValue i))"},
      {"(struct S)s", "NoOp", "(cast struct S (implicit struct S LValueToRValue s))"},
      {"(int)i", "NoOp", "(cast int (implicit int LValueToRValue i))"},
      {"(_Bool)1.5", "FloatingToBoolean", "(cast _Bool 1.5)"},
      {"(_Complex double)1",
       "FloatingRealToComplex",
       "(cast _Complex double (implicit double IntegralToFloating 1))"},
      {"(int)cd",
       "FloatingToIntegral",
       "(cast int (implicit double FloatingComplexToReal (implicit _Complex double "
       "LValueToRValue cd)))"},
      {"(double)cd",
       "FloatingComplexToReal",
       "(cast double (implicit _Complex double LValueToRValue cd))"},
      {"(_Complex int)d",
       "IntegralRealToComplex",
       "(cast _Complex int (implicit int FloatingToIntegral (implicit double LValueToRValue "
       "d)))"},
      {"(_Complex float)cd",
       "FloatingComplexCast",
       "(cast _Complex float (implicit _Complex double LValueToRValue cd))"},
      {"(_Bool)cd",
       "FloatingComplexToBoolean",
       "(cast _Bool (implicit _Complex double LValueToRValue cd))"},
      {"(_Complex double)ci",
       "IntegralComplexToFloatingComplex",
       "(cast _Complex double (implicit _Complex int LValueToRValue ci))"},
      {"(char)e", "IntegralCast", "(cast char (implicit enum E LValueToRValue e))"},
      {"(enum E)1", "IntegralCast", "(cast enum E 1)"},
      {"(void (*)(int))fp",
       "BitCast",
       "(cast void (*)(int) (implicit void (*)(void) LValueToRValue fp))"},
      {"(long)fp", "PointerToIntegral", "(cast long (implicit void (*)(void) LValueToRValue fp))"},
      {"(int *)(long)p",
       "IntegralToPointer",
       "(cast int * (cast long (implicit int * LValueToRValue p)))"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: %s\n", rows[i].src);
    Expr *e = parseProbe(&f, "x86_64-linux-gnu", decls, rows[i].src);
    TEST_ASSERT(e->kind == EXPR_CAST, "a cast");
    const char *kind = CastKind_name(e->u.cast.castKind);
    if (strcmp(kind, rows[i].kind) != 0)
      printf("  kind %s, expected %s\n", kind, rows[i].kind);
    TEST_ASSERT(strcmp(kind, rows[i].kind) == 0, "the cast kind is Clang's");
    ParserFixture_expectTree(e, true, rows[i].tree);
    ParserFixture_done(&f);
  }
}

/// The assignments are right-associative, of the lowest precedence but the comma, and take as
/// their left operand what has a higher precedence before them; a conditional operator before
/// one is its left operand, one in its second operand is part of it; the postfix operators bind
/// tighter than the prefix ones.
static void testPrecedence(void) {
  static const FormRow rows[] = {
      {"i = c = d", "(= i (= c d))", "rvalue", "int"},
      {"i += c *= 2", "(+= i (*= c 2))", "rvalue", "int"},
      {"i = c ? 1 : 2", "(= i (?: c 1 2))", "rvalue", "int"},
      {"i ? c = 1 : 2", "(?: i (= c 1) 2)", "rvalue", "int"},
      {"(i, c = 1)", "paren((, i (= c 1)))", "rvalue", "char"},
      {"(i = 1, c)", "paren((, (= i 1) c))", "rvalue", "char"},
      {"i = c || d", "(= i (|| c d))", "rvalue", "int"},
      {"i = c ?: d", "(= i (?: c <omitted> d))", "rvalue", "int"},
      {"*ps->arr", "(* (-> ps arr))", "lvalue", "int"},
      {"&ps->arr[1]", "(& ([] (-> ps arr) 1))", "rvalue", "int *"},
      {"-s.arr[1]++", "(- (post++ ([] (. s arr) 1)))", "rvalue", "int"},
      {"sizeof a[0]", "(sizeof ([] a 0))", "rvalue", "unsigned long"},
      {"(int)a[0]", "(cast int ([] a 0))", "rvalue", "int"},
      {"!fp(1)", "(! (call fp 1))", "rvalue", "int"},
      {"g().arr[1]", "([] (. (call g) arr) 1)", "lvalue", "int"},
  };
  checkForms(kDecls, rows, sizeof(rows) / sizeof(rows[0]), false);
}

// ---------------------------------------------------------------------------------------------
// _Generic, builtins, predefined identifiers

/// `_Generic`: the association compatible with the controlling expression after its lvalue
/// conversion (qualifiers dropped, arrays and functions decayed), `default` otherwise, wherever
/// it is; a type name as the controlling operand, not converted (with Clang's extension under
/// `-pedantic`); the category of the selected expression.
static void testGeneric(void) {
  static const FormRow rows[] = {
      {"_Generic(i, int: 1, default: 2)", "(_Generic i #0 1)", "rvalue", "int"},
      {"_Generic(ci, int: 1, const int: 2, default: 3)", "(_Generic ci #0 1)", "rvalue", "int"},
      {"_Generic(a, int *: 1, default: 2)", "(_Generic a #0 1)", "rvalue", "int"},
      {"_Generic(f0, int (*)(void): 1, default: 2)", "(_Generic f0 #0 1)", "rvalue", "int"},
      {"_Generic('a', char: 1, int: 2)", "(_Generic 'a' #1 2)", "rvalue", "int"},
      {"_Generic(1, default: 1.0, int: 2L)", "(_Generic 1 #1 2L)", "rvalue", "long"},
      {"_Generic(1.0f, default: 'c', double: 2)", "(_Generic 1.0f #0 'c')", "rvalue", "int"},
      {"_Generic(i, int: i, default: 0)", "(_Generic i #0 i)", "lvalue", "int"},
      {"_Generic(i, int: f0, default: 0)", "(_Generic i #0 f0)", "function", "int (void)"},
      {"_Generic(const int, const int: 1, int: 2)", "(_Generic const int #0 1)", "rvalue", "int"},
      {"_Generic(int[3], int *: 1, int[3]: s)", "(_Generic int[3] #1 s)", "lvalue", "struct S"},
  };
  checkForms(kDecls, rows, sizeof(rows) / sizeof(rows[0]), false);

  ParserFixture f;
  ParserFixture_initWith(
      &f,
      "x86_64-linux-gnu",
      "int x[_Generic(const int, int: 1, default: 2)];",
      PARSER_FIXTURE_PEDANTIC);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "warning 1:22 passing a type argument as the first operand to '_Generic' is a Clang "
      "extension");
  ParserFixture_expectType(&f, "x", "int[2]");
  ParserFixture_done(&f);
}

/// An expression that folds to an integer, and its value.
typedef struct ValueRow {
  /// The expression.
  const char *src;
  /// Its value.
  int64_t value;
} ValueRow;

/// Check that each row folds to its value in the scope of \p decls on \p target.
///
/// \param target The target.
/// \param decls The declarations.
/// \param rows The rows.
/// \param count Their number.
static void checkValues(const char *target, const char *decls, const ValueRow *rows, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    ParserFixture f;
    printf("  row: %s\n", rows[i].src);
    Expr *e = parseProbe(&f, target, decls, rows[i].src);
    ConstValue v;
    bool ice = Sema_isIntegerConstantExpr(&f.sema, e, &v);
    TEST_ASSERT(ice, "an integer constant expression");
    int64_t got = (int64_t)ConstValue_int(&v).lo;
    if (got != rows[i].value)
      printf("  value %lld, expected %lld\n", (long long)got, (long long)rows[i].value);
    TEST_ASSERT(got == rows[i].value, "the value is Clang's");
    ParserFixture_done(&f);
  }
}

/// The builtins that fold to integer constants: `__builtin_offsetof` (members, anonymous members,
/// nested members, indexes past the end and negative, a flexible array member, a union),
/// `__builtin_types_compatible_p`, `__builtin_choose_expr`, `__builtin_constant_p`,
/// `__builtin_expect`, `__builtin_classify_type`, `__builtin_strlen`, `__builtin_align_up`,
/// `__builtin_align_down` and `__builtin_is_aligned` of an integer (in its type's width).
static void testBuiltinValues(void) {
  static const char decls[] =
      "struct S { int a; int b[4]; struct { int x; } in; struct { int y; }; char c; int fam[]; "
      "}; union U { char c; double d; }; enum E { A } e; enum F { B = -1 } f; int i; int *p; "
      "struct T { int m; } t; double d; _Complex double cd; int a[2]; void fn(void); union V { "
      "int x; } u; _Bool b; char c;";
  static const ValueRow rows[] = {
      {"__builtin_offsetof(struct S, b)", 4},
      {"__builtin_offsetof(struct S, b[2])", 12},
      {"__builtin_offsetof(struct S, in.x)", 20},
      {"__builtin_offsetof(struct S, y)", 24},
      {"__builtin_offsetof(struct S, c)", 28},
      {"__builtin_offsetof(struct S, fam[3])", 44},
      {"__builtin_offsetof(union U, d)", 0},
      {"__builtin_offsetof(struct S, b[-1])", 0},
      {"__builtin_offsetof(struct S, b[10])", 44},
      {"__builtin_types_compatible_p(int, signed)", 1},
      {"__builtin_types_compatible_p(int, const int)", 1},
      {"__builtin_types_compatible_p(int[], int[3])", 1},
      {"__builtin_types_compatible_p(char, signed char)", 0},
      {"__builtin_types_compatible_p(long, long long)", 0},
      {"__builtin_types_compatible_p(enum E, unsigned)", 1},
      {"__builtin_types_compatible_p(enum F, int)", 1},
      {"__builtin_types_compatible_p(int *, const int *)", 0},
      {"__builtin_types_compatible_p(int (*)(), int (*)(int))", 1},
      {"__builtin_types_compatible_p(void, void)", 1},
      {"__builtin_choose_expr(1, 2, 3.0)", 2},
      {"__builtin_choose_expr(0, 3.0, 4)", 4},
      {"__builtin_constant_p(1)", 1},
      {"__builtin_constant_p(i)", 0},
      {"__builtin_constant_p(\"abc\")", 1},
      {"__builtin_constant_p(1 + 2 * 3)", 1},
      {"__builtin_expect(4, 0)", 4},
      {"__builtin_classify_type(0)", 1},
      {"__builtin_classify_type(c)", 1},
      {"__builtin_classify_type(e)", 1},
      {"__builtin_classify_type(b)", 4},
      {"__builtin_classify_type(p)", 5},
      {"__builtin_classify_type(d)", 8},
      {"__builtin_classify_type(cd)", 9},
      {"__builtin_classify_type(t)", 12},
      {"__builtin_classify_type(u)", 13},
      {"__builtin_classify_type(a)", 5},
      {"__builtin_classify_type(fn)", 5},
      {"__builtin_classify_type(\"x\")", 5},
      {"__builtin_classify_type((void)0)", 0},
      {"__builtin_strlen(\"abc\")", 3},
      {"__builtin_strlen(\"a\\0bc\")", 1},
      {"__builtin_strlen(\"\")", 0},
      {"__builtin_align_up(5, 4)", 8},
      {"__builtin_align_up(8, 8)", 8},
      {"__builtin_align_down(15u, 4)", 12},
      {"__builtin_align_down(-5, 4)", -8},
      {"__builtin_align_up((signed char)127, 2)", -128},
      {"__builtin_is_aligned(16, 8)", 1},
      {"__builtin_is_aligned(12, 8)", 0},
  };
  checkValues("x86_64-linux-gnu", decls, rows, sizeof(rows) / sizeof(rows[0]));
}

/// The floating constants the builtins give: the infinities of the three types, and the NaNs
/// with the payload their string gives (a signaling one with a bit of its payload set), on the
/// targets whose `long double` this host folds.
static void testBuiltinFloats(void) {
  static const struct {
    /// The call.
    const char *src;
    /// The class of its value.
    ConstFloatClass cls;
    /// The payload of a NaN.
    uint64_t payload;
    /// Whether a NaN is quiet.
    bool quiet;
    /// Its type.
    const char *type;
  } rows[] = {
      {"__builtin_huge_val()", CONST_FLOAT_INF, 0, false, "double"},
      {"__builtin_huge_valf()", CONST_FLOAT_INF, 0, false, "float"},
      {"__builtin_inf()", CONST_FLOAT_INF, 0, false, "double"},
      {"__builtin_inff()", CONST_FLOAT_INF, 0, false, "float"},
      {"__builtin_nan(\"\")", CONST_FLOAT_NAN, 0, true, "double"},
      {"__builtin_nan(\"0x1\")", CONST_FLOAT_NAN, 1, true, "double"},
      {"__builtin_nanf(\"7\")", CONST_FLOAT_NAN, 7, true, "float"},
      {"__builtin_nan(\"010\")", CONST_FLOAT_NAN, 8, true, "double"},
      {"__builtin_nans(\"\")", CONST_FLOAT_NAN, UINT64_C(1) << 50, false, "double"},
      {"__builtin_nansf(\"3\")", CONST_FLOAT_NAN, 3, false, "float"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: %s\n", rows[i].src);
    Expr *e = parseProbe(&f, "x86_64-linux-gnu", "", rows[i].src);
    ParserFixture_expectTypeSpelled(e->type, rows[i].type);
    ConstValue v;
    TEST_ASSERT(Sema_evaluateConstant(&f.sema, e, &v), "a constant");
    const ConstFloat *fl = ConstValue_float(&v);
    TEST_ASSERT(fl->cls == rows[i].cls, "the class");
    if (fl->cls == CONST_FLOAT_NAN) {
      TEST_ASSERT(fl->payload.lo == rows[i].payload && !fl->payload.hi, "the payload");
      TEST_ASSERT(fl->quiet == rows[i].quiet, "quiet or signaling");
    }
    ParserFixture_done(&f);
  }
  // A payload that is not a number gives no constant.
  ParserFixture f;
  Expr *e = parseProbe(&f, "x86_64-linux-gnu", "", "__builtin_nan(\"abc\")");
  ConstValue v;
  TEST_ASSERT(!Sema_evaluateConstant(&f.sema, e, &v), "not a constant");
  ParserFixture_done(&f);
  // `long double` where this host folds its format.
  e = parseProbe(&f, "x86_64-linux-gnu", "", "__builtin_infl()");
  ParserFixture_expectTypeSpelled(e->type, "long double");
  if (Sema_evaluateConstant(&f.sema, e, &v))
    TEST_ASSERT(ConstValue_float(&v)->cls == CONST_FLOAT_INF, "an infinity");
  ParserFixture_done(&f);
}

/// The string literals and character constants per target: the element type of each encoding,
/// the target's `wchar_t` (`unsigned int` on AArch64 Linux).
static void testStringTypes(void) {
  static const struct {
    /// The target.
    const char *target;
    /// The literal.
    const char *src;
    /// Its type.
    const char *type;
  } rows[] = {
      {"x86_64-linux-gnu", "\"ab\"", "char[3]"},
      {"x86_64-linux-gnu", "u8\"ab\"", "char[3]"},
      {"x86_64-linux-gnu", "L\"ab\"", "int[3]"},
      {"x86_64-linux-gnu", "u\"ab\"", "unsigned short[3]"},
      {"x86_64-linux-gnu", "U\"ab\"", "unsigned int[3]"},
      {"x86_64-linux-gnu", "\"a\" \"b\" \"\"", "char[3]"},
      {"x86_64-linux-gnu", "L\"a\" \"b\"", "int[3]"},
      {"x86_64-linux-gnu", "\"\\0\"", "char[2]"},
      {"aarch64-linux-gnu", "L\"ab\"", "unsigned int[3]"},
      {"aarch64-linux-gnu", "u\"ab\"", "unsigned short[3]"},
      {"arm64-apple-macos", "L\"ab\"", "int[3]"},
      {"x86_64-apple-macos", "L\"ab\"", "int[3]"},
      {"x86_64-apple-macos", "U\"\\U0001F600\"", "unsigned int[2]"},
      {"x86_64-apple-macos", "u\"\\U0001F600\"", "unsigned short[3]"},
      {"x86_64-linux-gnu", "u8\"\\u00e9\"", "char[3]"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: %s on %s\n", rows[i].src, rows[i].target);
    Expr *e = parseProbe(&f, rows[i].target, "", rows[i].src);
    TEST_ASSERT(e->kind == EXPR_STRING_LITERAL && e->category == VALUE_LVALUE, "a string");
    ParserFixture_expectTypeSpelled(e->type, rows[i].type);
    ParserFixture_done(&f);
  }
}

/// `__typeof__` of an expression: the expression's type, qualifiers, arrays and functions kept,
/// spelled as Clang prints the expression.
static void testTypeofSpelling(void) {
  static const struct {
    /// The operand of `__typeof__`, with its parentheses.
    const char *src;
    /// The spelling of the typeof type.
    const char *spelled;
    /// The type it stands for.
    const char *type;
  } rows[] = {
      {"(i)", "typeof (i)", "int"},
      {"(ci)", "typeof (ci)", "const int"},
      {"(a)", "typeof (a)", "int[3]"},
      {"(f0)", "typeof (f0)", "int (void)"},
      {"(&f0)", "typeof (&f0)", "int (*)(void)"},
      {"(i + 1.0)", "typeof (i + 1.)", "double"},
      {"((void)0)", "typeof ((void)0)", "void"},
      {"(a[0])", "typeof (a[0])", "int"},
      {"(ci + 0)", "typeof (ci + 0)", "int"},
      {"(  i  *  2-3/4 )", "typeof (i * 2 - 3 / 4)", "int"},
      {"(1u + 1l + 1ul + 1ll + 1ull)", "typeof (1U + 1L + 1UL + 1LL + 1ULL)", "unsigned long long"},
      {"(0.1f + 1e10 + 0x1p3 + 1.5e-7)",
       "typeof (0.100000001F + 1.0E+10 + 8. + 1.4999999999999999E-7)",
       "double"},
      {"('a' + L'b' + u'c' + '\\n' + '\\'' + '\\0' + '\\x7f')",
       "typeof ('a' + L'b' + u'c' + '\\n' + '\\'' + '\\x00' + '\\x7f')",
       "int"},
      {"(-i + +i + ~i + !i + - -i)", "typeof (-i + +i + ~i + !i + - -i)", "int"},
      {"(i++ + ++i)", "typeof (i++ + ++i)", "int"},
      {"(s.m + ps->m + ps->arr[1] + s.x)", "typeof (s.m + ps->m + ps->arr[1] + s.x)", "int"},
      {"(f2(1, 2) + (f0(), 2))", "typeof (f2(1, 2) + (f0() , 2))", "int"},
      {"((char)i)", "typeof ((char)i)", "char"},
      {"((const int)i)", "typeof ((const int)i)", "int"},
      {"(sizeof(int) + sizeof i + sizeof(i) + _Alignof(int) + __alignof__(i))",
       "typeof (sizeof(int) + sizeof i + sizeof (i) + _Alignof(int) + __alignof (i))",
       "unsigned long"},
      {"(i ? 1 : 2)", "typeof (i ? 1 : 2)", "int"},
      {"(i ?: 2)", "typeof (i ?: 2)", "int"},
      {"(i = 1)", "typeof (i = 1)", "int"},
      {"(i <<= 1)", "typeof (i <<= 1)", "int"},
      {"(_Generic(i, int: 1, default: 2))", "typeof (_Generic(i, int: 1, default: 2))", "int"},
      {"(_Generic(int, int: 1))", "typeof (_Generic(int, int: 1))", "int"},
      {"(\"a\\n\\t\\x01\\\"\\\\\" \"b\")", "typeof (\"a\\n\\t\\001\\\"\\\\b\")", "char[8]"},
      {"(__builtin_offsetof(struct S, arr[1]))",
       "typeof (__builtin_offsetof(struct S, arr[1]))",
       "unsigned long"},
      {"(__builtin_offsetof(struct S, x))",
       "typeof (__builtin_offsetof(struct S, x))",
       "unsigned long"},
      {"(__extension__ 1)", "typeof (__extension__ 1)", "int"},
      {"((((i))))", "typeof ((((i))))", "int"},
      {"(4294967296)", "typeof (4294967296L)", "long"},
      {"(__builtin_types_compatible_p(int, long))",
       "typeof (__builtin_types_compatible_p(int, long))",
       "int"},
      {"(__builtin_choose_expr(1, 2, 3.0))", "typeof (__builtin_choose_expr(1, 2, 3.))", "int"},
      {"(__builtin_va_arg(*(__builtin_va_list *)0, int))",
       "typeof (__builtin_va_arg(*(__builtin_va_list *)0, int))",
       "int"},
      {"(__builtin_huge_val() + __builtin_nan(\"1\"))",
       "typeof (__builtin_huge_val() + __builtin_nan(\"1\"))",
       "double"},
      {"(L\"x\\u00e9\\x100a\")", "typeof (L\"x\\351\\x100A\")", "int[4]"},
      {"(L\"\\x100\" \"a\")", "typeof (L\"\\x100\"\"a\")", "int[3]"},
      {"(U\"\\xd800z\")", "typeof (U\"\\xD800z\")", "unsigned int[3]"},
      {"(\"\\xff\\x80\")", "typeof (\"\\377\\200\")", "char[3]"},
      {"(u8\"\\u00e9\")", "typeof (u8\"\\303\\251\")", "char[3]"},
      {"(u\"\\U0001F600\")", "typeof (u\"\\U0001F600\")", "unsigned short[3]"},
      {"(&*p)", "typeof (&*p)", "int *"},
      {"(cs.arr)", "typeof (cs.arr)", "const int[2]"},
  };
  static const char decls[] =
      "int i, *p, a[3]; const int ci; struct S { int m; int arr[2]; struct { int x; }; } s, *ps; "
      "const struct S cs; int f0(void); int f2(int, double);";
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: __typeof__%s\n", rows[i].src);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "%s\ntypedef __typeof__%s T;\n", decls, rows[i].src);
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    StringBuffer_done(&src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    Decl *t = ParserFixture_lookup(&f, "T");
    TEST_ASSERT(t && t->kind == DECL_TYPEDEF, "T is a typedef");
    QualType u = TypedefType_underlying(t->type);
    ParserFixture_expectTypeSpelled(u, rows[i].spelled);
    ParserFixture_expectTypeSpelled(QualType_canonical(u), rows[i].type);
    ParserFixture_done(&f);
  }
}

/// The builtins whose types Clang checks apart: the type of each call, spelled as Clang prints
/// it (a `__sync_*` call made to the builtin of its value's size); any other whose type string
/// gives no type is not supported yet, once, and gives no expression: no type, no constant.
static void testTypecheckedBuiltins(void) {
  static const struct {
    /// The operand of `__typeof__`, with its parentheses.
    const char *src;
    /// The spelling of the typeof type.
    const char *spelled;
    /// The type it stands for.
    const char *type;
  } rows[] = {
      {"(__atomic_load_n(cip, 0))", "typeof (__atomic_load_n(cip, 0))", "int"},
      {"(__atomic_load_n(pp, 0))", "typeof (__atomic_load_n(pp, 0))", "int *"},
      {"(__atomic_load(ip, ip, 0))", "typeof (__atomic_load(ip, ip, 0))", "void"},
      {"(__atomic_compare_exchange_n(ip, ip, 1, 0, 0, 0))",
       "typeof (__atomic_compare_exchange_n(ip, ip, 1, 0, 0, 0))",
       "_Bool"},
      {"(__atomic_fetch_add(fp, 1, 0))", "typeof (__atomic_fetch_add(fp, 1, 0))", "float"},
      {"(__sync_fetch_and_add(vip, 1))", "typeof (__sync_fetch_and_add_4(vip, 1))", "int"},
      {"(__sync_fetch_and_add_4(lp, 1))", "typeof (__sync_fetch_and_add_8(lp, 1))", "long"},
      {"(__sync_bool_compare_and_swap(cp, 1, 2))",
       "typeof (__sync_bool_compare_and_swap_1(cp, 1, 2))",
       "_Bool"},
      {"(__sync_lock_release(ip))", "typeof (__sync_lock_release_4(ip))", "void"},
      {"(__builtin_launder(cip))", "typeof (__builtin_launder(cip))", "const int *"},
      {"(__builtin_align_up(ci, 8))", "typeof (__builtin_align_up(ci, 8))", "const int"},
      {"(__builtin_align_down(a, 8))", "typeof (__builtin_align_down(a, 8))", "int *"},
      {"(__builtin_is_aligned(ip, 8))", "typeof (__builtin_is_aligned(ip, 8))", "_Bool"},
  };
  static const char decls[] =
      "int *ip, **pp, a[3]; const int ci, *cip; volatile int *vip; long *lp; float *fp; char *cp;";
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    printf("  row: __typeof__%s\n", rows[i].src);
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "%s\ntypedef __typeof__%s T;\n", decls, rows[i].src);
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    StringBuffer_done(&src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    Decl *t = ParserFixture_lookup(&f, "T");
    TEST_ASSERT(t && t->kind == DECL_TYPEDEF, "T is a typedef");
    QualType u = TypedefType_underlying(t->type);
    ParserFixture_expectTypeSpelled(u, rows[i].spelled);
    ParserFixture_expectTypeSpelled(QualType_canonical(u), rows[i].type);
    ParserFixture_done(&f);
  }
  static const char *const seams[] = {
      "__builtin_reduce_add(1)",
      "__builtin_elementwise_abs(1) + 2",
      "__scoped_atomic_load_n((int *)0, 0, 0)",
      "__builtin_shufflevector(1, 2)",
  };
  for (size_t i = 0; i < sizeof(seams) / sizeof(seams[0]); ++i) {
    ParserFixture f;
    Expr *e = ParserFixture_parseExprIn(
        &f,
        "x86_64-linux-gnu",
        seams[i],
        0,
        "error 1:1 expressions of this kind are not supported yet");
    TEST_ASSERT(Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR), "a node with an error");
    ParserFixture_done(&f);
  }
  // A declaration whose type needs it is invalid, one whose bound does is not; nothing else is
  // reported.
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int n[sizeof(__builtin_reduce_add(1))]; __typeof__(__builtin_reduce_add(1)) t;\n"
      "_Static_assert(__builtin_reduce_max(1), \"\"); enum { E = __builtin_reduce_min(1) };");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 1:14 expressions of this kind are not supported yet / error 1:52 expressions of "
      "this kind are not supported yet / error 2:16 expressions of this kind are not supported "
      "yet / error 2:57 expressions of this kind are not supported yet");
  TEST_ASSERT(!ParserFixture_lookup(&f, "n")->invalid, "n is valid");
  TEST_ASSERT(QualType_hasBoundError(ParserFixture_lookup(&f, "n")->type), "its bound is unknown");
  TEST_ASSERT(ParserFixture_lookup(&f, "t")->invalid, "t is invalid");
  ParserFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// The cost

/// The conversions of integers to pointers ask whether the operand is a null pointer constant;
/// an operand that holds a conversion of a pointer is known not to be one without evaluating it
/// again: chains of such casts cost a number of evaluated nodes linear in their length.
static void testEvaluationCost(void) {
  static const char *const pairs[] = {"(char *)(long)", "(char)(char *)", "(int *)(_Bool)"};
  for (size_t k = 0; k < sizeof(pairs) / sizeof(pairs[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, "int x = sizeof(");
    for (unsigned i = 0; i < 2000; ++i)
      StringBuffer_append(&src, pairs[k]);
    StringBuffer_append(&src, "0);\n");
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    StringBuffer_done(&src);
    ParserFixture_parse(&f);
    // Each cast of the second chain between `char` and `char *` draws Clang's warning about the
    // sizes, but the innermost, of the null pointer constant; the others are quiet.
    if (k != 1) {
      ParserFixture_expectDiags(&f, "");
    } else {
      TestSourceMgr *tsm = &f.pp.tsm;
      TEST_ASSERT(TestSourceMgr_hasExactlyNWarnings(tsm, 2 * 2000 - 1), "one warning per cast");
      TEST_ASSERT(!TestSourceMgr_hasErrors(tsm), "no error");
      TEST_ASSERT(
          TestSourceMgr_hasWarningContaining(
              tsm, "cast to smaller integer type 'char' from 'char *'") &&
              TestSourceMgr_hasWarningContaining(
                  tsm, "cast to 'char *' from smaller integer type 'char'"),
          "the warnings about the sizes");
    }
    printf("  %s x 2000: %zu nodes evaluated\n", pairs[k], f.sema.evaluatedNodes);
    TEST_ASSERT(f.sema.evaluatedNodes < 10 * 4000, "linear in the length of the chain");
    ParserFixture_done(&f);
  }
}

/// The associations of `_Generic` are compared for compatibility only with the later ones whose
/// types may be compatible with theirs: thousands of incompatible types cost a number of
/// comparisons linear in their number, whether they differ in a structure, in the parameters of
/// a function or in the size of an array; a type compatible with types of all sizes or
/// parameters (here a function without a prototype, compatible with none of them as `char` is
/// promoted) adds one comparison per association.
static void testGenericAssociationCost(void) {
  enum { COUNT = 4000 };
  static const char *const forms[] = {
      ", struct s%u *: 0",
      ", void (*)(struct s%u *): 0",
      ", int (*)[%u + 1]: 0",
      ", void (*)(char, struct s%u *): 0",
  };
  for (size_t k = 0; k < sizeof(forms) / sizeof(forms[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    for (unsigned i = 0; i < COUNT; ++i)
      StringBuffer_appendSprintf(&src, "struct s%u;\n", i);
    StringBuffer_append(&src, "int x = _Generic(0");
    for (unsigned i = 0; i < COUNT; ++i)
      StringBuffer_appendSprintf(&src, forms[k], i);
    StringBuffer_append(&src, k == 3 ? ", void (*)(): 0, int: 1);\n" : ", int: 1);\n");
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    StringBuffer_done(&src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    printf("  form %zu x %u: %zu pairs compared\n", k, COUNT, f.sema.genericPairsCompared);
    TEST_ASSERT(f.sema.genericPairsCompared < 10 * COUNT, "linear in the number of associations");
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// The stack

/// Append \p text \p count times.
///
/// \param sb The buffer.
/// \param text The text.
/// \param count The number of times.
static void appendRepeated(StringBuffer *sb, const char *text, unsigned count) {
  for (unsigned i = 0; i < count; ++i)
    StringBuffer_append(sb, text);
}

/// The stack each new recursion of the parser costs per level, measured at the bracket limit:
/// the arguments of a call, a subscript, the controlling expression of `_Generic`, an operand of
/// `__builtin_choose_expr`, the index of `__builtin_offsetof`, and the operand of `__typeof__`.
static void testStackPerLevel(void) {
  StringBuffer src;
  StringBuffer_init(&src);

  StringBuffer_append(&src, "int f(int); int x[sizeof(");
  appendRepeated(&src, "f(", 256);
  StringBuffer_append(&src, "1");
  appendRepeated(&src, ")", 256);
  StringBuffer_append(&src, ")];\n");
  ParserFixture_checkStackPerLevel("call arguments", src.data, true, 256);

  // Each level opens a `[`, the `(` of sizeof the first one.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "int a[1]; int x = sizeof(");
  appendRepeated(&src, "a[", 257);
  StringBuffer_append(&src, "0");
  appendRepeated(&src, "]", 257);
  StringBuffer_append(&src, ");\n");
  ParserFixture_checkStackPerLevel("subscripts", src.data, true, 256);

  StringBuffer_clear(&src);
  appendRepeated(&src, "_Generic(", 257);
  StringBuffer_append(&src, "1");
  appendRepeated(&src, ", int: 1)", 257);
  ParserFixture_checkStackPerLevel("controlling expressions of _Generic", src.data, false, 256);

  StringBuffer_clear(&src);
  appendRepeated(&src, "__builtin_choose_expr(1, ", 257);
  StringBuffer_append(&src, "1");
  appendRepeated(&src, ", 2)", 257);
  ParserFixture_checkStackPerLevel("operands of __builtin_choose_expr", src.data, false, 256);

  // Each level opens a `(` and a `[`.
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "struct S { int a[2]; };\nint x = ");
  appendRepeated(&src, "__builtin_offsetof(struct S, a[", 257);
  StringBuffer_append(&src, "0");
  appendRepeated(&src, "])", 257);
  StringBuffer_append(&src, ";\n");
  ParserFixture_checkStackPerLevel("indexes of __builtin_offsetof", src.data, true, 256);

  StringBuffer_clear(&src);
  appendRepeated(&src, "__typeof__(", 257);
  StringBuffer_append(&src, "1");
  appendRepeated(&src, ")", 257);
  StringBuffer_append(&src, " x;\n");
  ParserFixture_checkStackPerLevel("typeof of an expression", src.data, true, 256);

  StringBuffer_done(&src);
}

int test_parse_expr_forms_main(void) {
  testForms();
  testImplicitConversions();
  testRealOperandsOfComplexOperators();
  testCastKinds();
  testPrecedence();
  testGeneric();
  testBuiltinValues();
  testBuiltinFloats();
  testStringTypes();
  testTypeofSpelling();
  testTypecheckedBuiltins();
  testAssignmentConversions();
  testEvaluationCost();
  testGenericAssociationCost();
  testStackPerLevel();
  return 0;
}
