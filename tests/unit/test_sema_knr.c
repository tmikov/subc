/// \file test_sema_knr.c
/// Unit tests of function definitions with an identifier list (ParseDeclarationList.c,
/// SemaDecl.c, SemaFunction.c) and of the calls of the functions they define: what the declarations
/// and the nodes hold. The diagnostics are those of the FileCheck tests `knr-*`.

#include "BodyReader.h"
#include "CompilerSupport.h"
#include "ParserFixture.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <string.h>
#include <time.h>

/// A BodyReader::read: write the type of each called expression of the body and of each argument,
/// with the conversion that gave it, a call to a line.
static void readCalls(BodyReader *r, Stmt *body) {
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *item = body->u.compound.items[i];
    if (item->kind != STMT_EXPR)
      continue;
    const Expr *e = item->u.expr.expr;
    TEST_ASSERT(e->kind == EXPR_CALL, "a call");
    QualType_print(e->u.call.callee->type, &r->text);
    for (unsigned k = 0; k < e->u.call.argCount; ++k) {
      const Expr *arg = e->u.call.args[k];
      StringBuffer_append(&r->text, k ? ", " : ": ");
      QualType_print(arg->type, &r->text);
      if (arg->kind == EXPR_IMPLICIT_CAST)
        StringBuffer_appendSprintf(&r->text, " <%s>", CastKind_name(arg->u.cast.castKind));
    }
    StringBuffer_append(&r->text, "\n");
  }
}

/// The called expression has no prototype; an argument is converted to the promoted type of its
/// parameter if the definition is what the call sees, and else promoted, as is one too many.
static void testCalls(void) {
  static const char kSrc[] =
      "int ff(a, b) float a; char b; { return 1; }\n"
      "int fn() { return 1; }\n"
      "int fp(float); int fp(a) float a; { return 1; }\n"
      "int fd(a) float a; { return 1; } int fd();\n"
      "void g(char c, float x, int *p) {\n"
      "  ff(1, 2L); ff(c, c); ff(x, x, x, c); ff(c);\n"
      "  fn(x, c, p);\n"
      "  fp(1);\n"
      "  fd(1);\n"
      "  (*ff)(x, 2L);\n"
      "}\n"
      "int fs(a, b) float a; int *b; { fs(1, 0, a); return 1; }\n";
  static const char kExpected[] =
      "int (*)(): double <IntegralToFloating>, int <IntegralCast>\n"
      "int (*)(): double <IntegralToFloating>, int <IntegralCast>\n"
      "int (*)(): double <FloatingCast>, int <FloatingToIntegral>, double <FloatingCast>, int "
      "<IntegralCast>\n"
      "int (*)(): double <IntegralToFloating>\n"
      "int (*)(): double <FloatingCast>, int <IntegralCast>, int * <LValueToRValue>\n"
      "int (*)(float): float <IntegralToFloating>\n"
      "int (*)(): double <IntegralToFloating>\n"
      "int (*)(): double <FloatingCast>, long\n"
      "int (*)(): double <IntegralToFloating>, int * <NullToPointer>, double <FloatingCast>\n";
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, kSrc, &r, readCalls);
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  if (strcmp(r.text.data, kExpected) != 0)
    printf("  got:\n%s  expected:\n%s", r.text.data, kExpected);
  TEST_ASSERT(strcmp(r.text.data, kExpected) == 0, "the conversions");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// What the declaration of a definition holds, with its body parsed and skipped.
static void testDeclaration(void) {
  static const char kSrc[] =
      "int f(a, b, c) register char *c; float b; { return 1; }\n"
      "int g() { return 1; }\n";
  for (int bodies = 0; bodies < 2; ++bodies) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", kSrc);
    Parser_setParseBodies(&f.parser, bodies != 0);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(
        &f,
        "error 1:7 parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not "
        "support implicit int / warning 1:5 a function definition without a prototype is "
        "deprecated in all versions of C and is not supported in C23");
    const Decl *fn = ParserFixture_lookup(&f, "f");
    TEST_ASSERT(Decl_hasIdentifierList(fn), "f has an identifier list");
    TEST_ASSERT(!fn->u.function.hasPrototype, "and no parameter type list");
    TEST_ASSERT(FunctionType_isPrototyped(fn->type), "and its type has the parameters");
    TEST_ASSERT(fn->u.function.bodyParsed == (bodies != 0), "its body is parsed with the option");
    TEST_ASSERT(!fn->invalid && fn->definition == DEF_FULL, "a valid definition");
    TEST_ASSERT(fn->u.function.paramCount == 3, "three parameters");
    Decl *const *params = fn->u.function.params;
    TEST_ASSERT(strcmp(Decl_name(params[0]), "a") == 0, "in the order of the list: a");
    TEST_ASSERT(strcmp(Decl_name(params[1]), "b") == 0, "b");
    TEST_ASSERT(strcmp(Decl_name(params[2]), "c") == 0, "c");
    TEST_ASSERT(QualType_kind(params[0]->type) == TY_INT, "a is an int");
    TEST_ASSERT(QualType_kind(params[1]->type) == TY_FLOAT, "b has its own type");
    TEST_ASSERT(params[2]->storage == SC_REGISTER, "c is a register");
    TEST_ASSERT(params[2]->duration == STORAGE_AUTOMATIC, "that lives as the call does");
    const Decl *g = ParserFixture_lookup(&f, "g");
    TEST_ASSERT(!Decl_hasIdentifierList(g), "g has none");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The type of the last declaration of a function, which has the types that calls pass, and whether
/// the identifier list of its definition alone gives it its parameters.
static void testPrototypeOrigin(void) {
  static const struct {
    const char *src;
    const char *type;
    bool unprototyped;
  } kCases[] = {
      {"int f(a, b) float a; char b; { return 1; }", "int (double, int)", true},
      {"int f(a, b) float a; char b; { return 1; } int f(); int f();", "int (double, int)", true},
      {"int f(float, char); int f(a, b) float a; char b; { return 1; }",
       "int (float, char)",
       false},
      {"int f(int); int f(a) int a; { return 1; } int f();", "int (int)", false},
      {"int f(int); int f(); int f(a) int a; { return 1; }", "int (int)", false},
      {"int f(a) int a; { return 1; } int f(int); int f();", "int (int)", false},
      {"int f(int *); int f(a) const int *a; { return 1; }", "int (const int *)", true},
      {"void g(void) { int f(int); } int f(a) int a; { return 1; }", "int (int)", true},
      {"int f(); int f(a) int a; { return 1; }", "int (int)", true},
      {"int f() { return 1; } int f();", "int ()", false},
      {"double cos();", "double (double)", false},
      {"int f(int); int f();", "int (int)", false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", kCases[i].src);
    Parser_setParseBodies(&f.parser, true);
    ParserFixture_parse(&f);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    const Decl *fn = ParserFixture_lookup(&f, strstr(kCases[i].src, "cos") ? "cos" : "f");
    StringBuffer type;
    StringBuffer_init(&type);
    QualType_print(fn->type, &type);
    if (strcmp(type.data, kCases[i].type) != 0)
      printf("  %s: %s\n", kCases[i].src, type.data);
    TEST_ASSERT(strcmp(type.data, kCases[i].type) == 0, "the type of the declaration");
    TEST_ASSERT(Decl_isUnprototyped(fn) == kCases[i].unprototyped, kCases[i].src);
    StringBuffer_done(&type);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// Parse a definition of 10,000 parameters, declared one by one, in time linear enough.
///
/// \param what What the declarations are.
/// \param prefix The start of the names they declare.
/// \param backwards Whether the last one is declared first.
static void checkMany(const char *what, const char *prefix, bool backwards) {
  enum { COUNT = 10000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(a0");
  for (int i = 1; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, ", a%d", i);
  StringBuffer_append(&src, ")\n");
  for (int i = 0; i < COUNT; ++i)
    StringBuffer_appendSprintf(&src, "int %s%d;\n", prefix, backwards ? COUNT - 1 - i : i);
  StringBuffer_append(&src, "{ }\n");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  Parser_setParseBodies(&f.parser, true);
  clock_t start = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  printf("  10,000 parameters %s: %.2f s\n", what, seconds);
  TEST_ASSERT(seconds < (COMPILER_ADDRESS_SANITIZER ? 20.0 : 5.0), "not much more than linear");
  const Decl *fn = ParserFixture_lookup(&f, "f");
  TEST_ASSERT(fn->u.function.paramCount == COUNT, "each one");
  TEST_ASSERT(strcmp(Decl_name(fn->u.function.params[COUNT - 1]), "a9999") == 0, "in its place");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

static void testMany(void) {
  checkMany("in order", "a", false);
  checkMany("backwards", "a", true);
  checkMany("not in the list", "b", false);
  TEST_PASS();
}

int test_sema_knr_main(void) {
  testCalls();
  testDeclaration();
  testPrototypeOrigin();
  testMany();
  return 0;
}
