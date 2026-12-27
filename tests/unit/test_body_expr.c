/// \file test_body_expr.c
/// Unit tests of the expressions of function bodies: the warnings that wait for the closing brace
/// (a queue empty after each body, however it ends, reported under the limits and the warning
/// states of that time, of any length), where a reference is a use, the objects of compound
/// literals, and the expressions of variably modified types, which outlive the body.
///
/// The expectations are Clang 18's.

#include "ConstAddress.h"
#include "ParserFixture.h"
#include "SemaExprInternal.h"
#include "Stmt.h"

#include "test_common.h"

#include <string.h>

/// What a test sees of the bodies of a source.
typedef struct Bodies {
  /// The state of sema.
  Sema *sema;
  /// The number of functions whose body was parsed.
  size_t count;
  /// Called with the value assigned by the last statement of each body, its conversions left out;
  /// NULL for none.
  void (*read)(const Decl *fn, const Expr *value);
} Bodies;

/// A ParserBodyObserver: nothing waits any more once a body has ended.
static void observeBody(void *context, const Decl *fn) {
  Bodies *b = context;
  ++b->count;
  TEST_ASSERT(!b->sema->function, "the function is not current any more");
  TEST_ASSERT(!b->sema->waiting_.used, "no warning waits");
  TEST_ASSERT(!b->sema->lastWaiting_, "no note can follow one");
  if (!b->read)
    return;
  const Stmt *body = fn->u.function.body;
  const Stmt *last = body->u.compound.items[body->u.compound.count - 1];
  TEST_ASSERT(last->kind == STMT_EXPR, "an expression statement");
  const Expr *e = last->u.expr.expr;
  TEST_ASSERT(e->kind == EXPR_ASSIGN, "an assignment");
  e = e->u.binary.rhs;
  while (e->kind == EXPR_CAST || e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  b->read(fn, e);
}

/// Start a fixture that parses the bodies of functions.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param b What it sees, to initialize.
/// \param src The source.
/// \param read See Bodies::read; may be NULL.
static void start(
    ParserFixture *f,
    Bodies *b,
    const char *src,
    void (*read)(const Decl *fn, const Expr *value)) {
  ParserFixture_init(f, "x86_64-linux-gnu", src);
  *b = (Bodies){.sema = &f->sema, .read = read};
  Parser_setParseBodies(&f->parser, true);
  Parser_setBodyObserver(&f->parser, observeBody, b);
}

// ---------------------------------------------------------------------------------------------
// The warnings that wait

/// A source, and what is reported about it.
typedef struct WaitingRow {
  /// The source.
  const char *src;
  /// The number of bodies.
  size_t bodies;
  /// The diagnostics.
  const char *diags;
} WaitingRow;

static const WaitingRow kWaiting[] = {
    // The end of the file ends the body too.
    {"int i;\nint f(void) { i = i / 0; i = i << 40;\n",
     1,
     "error 2:38 expected '}' / note 2:13 to match this '{' / warning 2:21 division by zero is "
     "undefined / warning 2:32 shift count >= width of type"},
    // A fatal error ends the file, and nothing is reported after it.
    {"int i;\nvoid f(void) { i = i / 0;\n#include \"none.h\"\ni = i / 0; }\n"
     "void g(void) { i = i / 0; }\nint after = \"\" * 1;\n",
     1,
     "fatal 3:10 'none.h' file not found"},
    // A body's warnings come before the diagnostics of what follows it.
    {"int i;\nvoid f(void) { i = i / 0; }}\nvoid g(void) { i = i % 0; i = \"\" * 1; }\n"
     "int a[1 / 0];\n",
     2,
     "warning 2:22 division by zero is undefined / error 2:28 extraneous closing brace ('}') / "
     "error 3:34 invalid operands to binary expression ('char[1]' and 'int') / warning 3:22 "
     "remainder by zero is undefined / error 4:5 variable length array declaration not allowed "
     "at file scope"},
};

/// How a body ends with warnings that wait.
static void testWaiting(void) {
  for (size_t k = 0; k < sizeof(kWaiting) / sizeof(kWaiting[0]); ++k) {
    ParserFixture f;
    Bodies b;
    start(&f, &b, kWaiting[k].src, NULL);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, kWaiting[k].diags);
    TEST_ASSERT(b.count == kWaiting[k].bodies, "each body ends");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The warnings that waited are errors with -Werror, count against the error limit, and stop at
/// it.
static void testErrorLimit(void) {
  ParserFixture f;
  Bodies b;
  start(
      &f,
      &b,
      "int i;\nvoid f(void) { i = i / 0; i = i / 0; i = i / 0; }\nvoid g(void) { i = i / 0; }\n",
      NULL);
  SourceMgr_setWarningState(&f.pp.tsm.sm, WARN_DIVISION_BY_ZERO, WARN_STATE_ERROR);
  SourceMgr_setErrorLimit(&f.pp.tsm.sm, 2);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 2:22 division by zero is undefined / error 2:33 division by zero is undefined / "
      "fatal ? too many errors emitted, stopping now");
  TEST_ASSERT(b.count == 2, "both bodies end");
  ParserFixture_done(&f);
  TEST_PASS();
}

/// 20,000 warnings wait, each with a text of its own and a note.
static void testMany(void) {
  enum { COUNT = 20000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i, a[7];\nvoid f(void) {\n");
  for (int k = 0; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "i = a[%d];\n", 10 + k);
  StringBuffer_append(&src, "}\n");
  ParserFixture f;
  Bodies b;
  start(&f, &b, src.data, NULL);
  ParserFixture_parse(&f);
  TestSourceMgr *tsm = &f.pp.tsm;
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == 2 * COUNT, "a warning and a note for each");
  for (unsigned k = 0; k < COUNT; ++k) {
    char text[100];
    snprintf(
        text,
        sizeof(text),
        "array index %u is past the end of the array (that has type 'int[7]')",
        10 + k);
    const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(tsm, 2 * k);
    TEST_ASSERT(d->kind == DIAG_KIND_WARNING && !strcmp(d->message, text), "in order");
    d = TestSourceMgr_getDiagnostic(tsm, 2 * k + 1);
    TEST_ASSERT(
        d->kind == DIAG_KIND_NOTE && !strcmp(d->message, "array 'a' declared here"), "its note");
  }
  TestSourceMgr_clearDiagnostics(tsm);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// 20,000 typedef names, each of an array of variable length of the one before: whether a bound
/// in them has an error is looked for once in each type, not at each declaration in all below it.
static void testManyVariable(void) {
  enum { COUNT = 20000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int n) {\ntypedef int T0[n];\n");
  for (int k = 1; k < COUNT; ++k)
    StringBuffer_appendSprintf(&src, "typedef T%d T%d[n];\n", k - 1, k);
  StringBuffer_append(&src, "}\n");
  ParserFixture f;
  Bodies b;
  start(&f, &b, src.data, NULL);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TypeTable *tt = f.sema.types;
  QualType row = TypeTable_array(tt, TypeTable_builtin(tt, TY_INT), ARRAY_BOUND_VARIABLE, 0, NULL);
  TEST_ASSERT(!QualType_boundsChecked(row), "a new type");
  TEST_ASSERT(!Sema_writtenTypeHasError(row) && QualType_boundsChecked(row), "looked at");
  QualType above = TypeTable_pointer(tt, row);
  TEST_ASSERT(!QualType_boundsChecked(above), "not what is made of it");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// A warning about the value of a GNU range waits for each element, as Clang gives it.
static void testRange(void) {
  enum { COUNT = 100 };
  ParserFixture f;
  Bodies b;
  start(&f, &b, "int *p;\nvoid f(void) { p = (int[]){[0 ... 99] = 5000000000}; }\n", NULL);
  ParserFixture_parse(&f);
  TestSourceMgr *tsm = &f.pp.tsm;
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(tsm) == COUNT, "a warning for each");
  for (unsigned k = 0; k < COUNT; ++k) {
    TEST_ASSERT(
        !strcmp(
            TestSourceMgr_getDiagnostic(tsm, k)->message,
            "implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704"),
        "the same");
  }
  TestSourceMgr_clearDiagnostics(tsm);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Bounds of `sizeof` in each other: as in Clang, the warning about a comma in one is given when it
/// is written, and again for its own type and each type around it.
static void testNestedBounds(void) {
  enum { LEVELS = 100 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int i;\nvoid f(void) { (void)");
  for (int k = 0; k < LEVELS; ++k)
    StringBuffer_append(&src, "sizeof(int[(i, ");
  StringBuffer_append(&src, "i");
  for (int k = 0; k < LEVELS; ++k)
    StringBuffer_append(&src, ")])");
  StringBuffer_append(&src, "; }\n");
  ParserFixture f;
  Bodies b;
  start(&f, &b, src.data, NULL);
  ParserFixture_parse(&f);
  TestSourceMgr *tsm = &f.pp.tsm;
  TEST_ASSERT(
      TestSourceMgr_getDiagnosticCount(tsm) == LEVELS * (LEVELS + 3) / 2,
      "each comma for each type it is in");
  TestSourceMgr_clearDiagnostics(tsm);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Uses

/// What observeUse() needs.
typedef struct UseReader {
  /// The state of sema.
  Sema *sema;
  /// For each diagnostic, `u` if a reference where it is reported is a use, `-` if not.
  StringBuffer text;
} UseReader;

/// A DiagnosticObserver.
static void observeUse(const DiagnosticInfo *info, void *context) {
  UseReader *reader = context;
  if (info->kind == DIAG_KIND_ERROR)
    StringBuffer_append(&reader->text, Sema_isUse(reader->sema) ? "u" : "-");
}

/// `i.m`, an error where it is parsed, in each operand, and whether a reference there is a use:
/// Clang marks as used, or not, a static function named there (`-Wunused-function`).
static void testUses(void) {
  static const struct {
    const char *expr;
    const char *uses;
  } kRows[] = {
      {"i.m;", "u"},
      {"i ? i.m : i.m;", "uu"},
      {"(void)i.m;", "u"},
      {"sizeof(i.m);", "-"},
      {"sizeof i.m;", "-"},
      {"_Alignof(int[i.m]);", "u"},
      {"sizeof(int[i.m]);", "u"},
      {"sizeof(sizeof(int[i.m]));", "u"},
      {"sizeof(int[sizeof(i.m)]);", "-"},
      {"_Generic(i.m, default: 1);", "-"},
      {"_Generic(i, int: i.m, default: i.m);", "uu"},
      {"__builtin_choose_expr(1, i.m, i.m);", "uu"},
      {"(__typeof__(i.m) *)0;", "-"},
      {"(int (*)[i.m])0;", "u"},
      {"(int[]){i.m};", "u"},
      {"sizeof((int[]){i.m});", "-"},
      {"sizeof(i.m), i.m;", "-u"},
      {"if (i.m) ; while (i.m) ; for (i.m; i.m; i.m) ; return i.m;", "uuuuuu"},
  };
  for (size_t k = 0; k < sizeof(kRows) / sizeof(kRows[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "int i;\nint f(void) { %s }\n", kRows[k].expr);
    ParserFixture f;
    Bodies b;
    start(&f, &b, src.data, NULL);
    UseReader reader = {.sema = &f.sema};
    StringBuffer_init(&reader.text);
    SourceMgr_setDiagnosticObserver(&f.pp.tsm.sm, observeUse, &reader);
    ParserFixture_parse(&f);
    SourceMgr_setDiagnosticObserver(&f.pp.tsm.sm, NULL, NULL);
    TestSourceMgr_clearDiagnostics(&f.pp.tsm);
    printf("  %s: %s\n", kRows[k].expr, reader.text.data);
    TEST_ASSERT(!strcmp(kRows[k].uses, reader.text.data), "the uses");
    TEST_ASSERT(b.count == 1, "one body");
    StringBuffer_done(&reader.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Compound literals

/// Check the object of `&(T){...}`: an automatic one of the function.
///
/// \param fn The function.
/// \param value The value assigned.
/// \return where the first expression is that is not constant in the initializer, or NULL.
static SMLoc checkObject(const Decl *fn, const Expr *value) {
  TEST_ASSERT(value->kind == EXPR_UNARY && value->u.unary.op == EXPR_OP_ADDR, "an address");
  const Expr *literal = value->u.unary.operand;
  TEST_ASSERT(literal->kind == EXPR_COMPOUND_LITERAL, "of a compound literal");
  const ConstCompoundLiteral *object = literal->u.compound.object;
  TEST_ASSERT(object->expr == literal, "the object is that of the expression");
  TEST_ASSERT(!object->isStatic, "it is automatic");
  TEST_ASSERT(object->owner == fn, "whose it is");
  return object->problem ? object->problem->loc : NULL;
}

/// A Bodies::read: an automatic object, its initializer constant.
static void readConstant(const Decl *fn, const Expr *value) {
  TEST_ASSERT(!checkObject(fn, value), "its initializer is constant");
}

/// A Bodies::read: an automatic object, `{7, i, i}` its initializer.
static void readVariable(const Decl *fn, const Expr *value) {
  SMLoc loc = checkObject(fn, value);
  TEST_ASSERT(loc && loc[-1] == ' ' && loc[-2] == ',' && loc[-3] == '7', "the first `i`");
}

/// The objects of the compound literals of a body: automatic ones of the function, and whether
/// their initializers are constant.
static void testCompoundLiterals(void) {
  static const struct {
    const char *src;
    void (*read)(const Decl *fn, const Expr *value);
  } kRows[] = {
      {"void *p;\nvoid f(void) { p = &(int[3]){7, 8, 9}; }\n", readConstant},
      {"int i; void *p;\nvoid f(void) { p = &(int[3]){7, i, i}; }\n", readVariable},
      {"void *p;\nvoid f(void) { p = &(void *[1]){&(int){7}}; }\n", readConstant},
  };
  for (size_t k = 0; k < sizeof(kRows) / sizeof(kRows[0]); ++k) {
    ParserFixture f;
    Bodies b;
    start(&f, &b, kRows[k].src, kRows[k].read);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    TEST_ASSERT(b.count == 1, "one body");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Types that outlive a body

/// The types of the first declaration of each declaration statement of a body.
typedef struct KeptTypes {
  /// The types.
  QualType types[8];
  /// The number of \c types.
  size_t count;
} KeptTypes;

/// A ParserBodyObserver that fills a KeptTypes.
static void keepTypes(void *context, const Decl *fn) {
  KeptTypes *kept = context;
  const Stmt *body = fn->u.function.body;
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *item = body->u.compound.items[i];
    if (item->kind != STMT_DECL)
      continue;
    TEST_ASSERT(kept->count < sizeof(kept->types) / sizeof(kept->types[0]), "it fits");
    kept->types[kept->count++] = item->u.decl.decls[0]->type;
  }
}

/// \param tt The types.
/// \param e An expression.
/// \param text The expected text.
static void expectExpr(TypeTable *tt, const Expr *e, const char *text) {
  TEST_ASSERT(e, "there is an expression");
  StringBuffer out;
  StringBuffer_init(&out);
  Expr_print(e, tt, false, &out);
  printf("  %s\n", out.data);
  TEST_ASSERT(!strcmp(out.data, text), "the expression");
  StringBuffer_done(&out);
}

/// What a variably modified type evaluates is there when the body and its expressions are gone:
/// the operand of a `__typeof__` (none if it is not evaluated), the bounds, and those of the
/// parameters.
static void testKeptTypes(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int f(int n, int a[n + 1], int b[static 3], int (*c)[n - 1]) {\n"
      "  int i = 0; int (*q)[n] = 0;\n"
      "  __typeof__(*(i++, q)) x; __typeof__(i++) y; __typeof__(int[n * 2]) z;\n"
      "  return 0;\n}\n"
      // Expressions in the place of those of the body.
      "int g(int i, int j) { return i + j * i - j / i + (i ? j : i) + (i & j) + (i | j); }\n");
  Parser_setParseBodies(&f.parser, true);
  KeptTypes kept = {.count = 0};
  Parser_setBodyObserver(&f.parser, keepTypes, &kept);
  ParserFixture_parse(&f);
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  TypeTable *tt = f.sema.types;
  TEST_ASSERT(kept.count == 5, "five declarations");
  expectExpr(tt, ArrayType_sizeExpr(PointerType_pointee(kept.types[1])), "n");
  QualType x = kept.types[2], y = kept.types[3], z = kept.types[4];
  TEST_ASSERT(QualType_typeKind(x) == TY_TYPEOF, "the sugar is there");
  expectExpr(tt, Type_typeofOperand(x.type), "(*(i++ , q))");
  expectExpr(tt, ArrayType_sizeExpr(x), "n");
  TEST_ASSERT(QualType_typeKind(y) == TY_TYPEOF, "the sugar is there");
  TEST_ASSERT(!Type_typeofOperand(y.type), "an operand that is not evaluated");
  TEST_ASSERT(QualType_typeKind(z) == TY_TYPEOF, "the sugar is there");
  TEST_ASSERT(!Type_typeofOperand(z.type), "of a type name");
  TEST_ASSERT(!Type_typeofOperand(kept.types[0].type), "no `__typeof__`");
  expectExpr(tt, ArrayType_sizeExpr(TypeofType_underlying(z)), "n * 2");

  const Decl *fn = Scope_fileDecl(&f.sema.scopes, Scope_fileDeclCount(&f.sema.scopes) - 2);
  TEST_ASSERT(fn->kind == DECL_FUNCTION && fn->u.function.paramCount == 4, "the function");
  Decl *const *params = fn->u.function.params;
  TEST_ASSERT(!params[0]->u.param.bound, "not an array");
  expectExpr(tt, params[1]->u.param.bound, "n + 1");
  TEST_ASSERT(QualType_isVariableArray(params[1]->u.param.writtenType), "as written");
  expectExpr(tt, ArrayType_sizeExpr(params[1]->u.param.writtenType), "n + 1");
  expectExpr(tt, params[2]->u.param.bound, "3");
  TEST_ASSERT(!params[3]->u.param.bound, "a pointer to an array");
  expectExpr(tt, ArrayType_sizeExpr(PointerType_pointee(params[3]->type)), "n - 1");
  ParserFixture_done(&f);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Casts between pointers

/// The kinds of the conversions of the right operands of the assignments of a body.
typedef struct CastKinds {
  /// The kinds.
  CastKind kinds[8];
  /// The number of \c kinds.
  size_t count;
} CastKinds;

/// A ParserBodyObserver that fills a CastKinds.
static void keepCastKinds(void *context, const Decl *fn) {
  CastKinds *kept = context;
  const Stmt *body = fn->u.function.body;
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *item = body->u.compound.items[i];
    if (item->kind != STMT_EXPR)
      continue;
    const Expr *e = item->u.expr.expr;
    TEST_ASSERT(e->kind == EXPR_ASSIGN, "an assignment");
    TEST_ASSERT(e->u.assign.rhs->kind == EXPR_IMPLICIT_CAST, "whose value is converted");
    TEST_ASSERT(kept->count < sizeof(kept->kinds) / sizeof(kept->kinds[0]), "it fits");
    kept->kinds[kept->count++] = e->u.assign.rhs->u.cast.castKind;
  }
}

/// Of pointers to arrays that differ in the qualifiers of their elements alone, the conversion
/// does nothing, but if the arrays are of variable length, as in Clang.
static void testCastKinds(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "void f(int n, int (*c)[2][3], int (*v)[n], int (*w)[2][n]) {\n"
      "  const int (*cc)[2][3], (*cv)[n], (*cw)[2][n];\n"
      "  cc = c; cv = v; cw = w;\n}\n");
  Parser_setParseBodies(&f.parser, true);
  CastKinds kept = {.count = 0};
  Parser_setBodyObserver(&f.parser, keepCastKinds, &kept);
  ParserFixture_parse(&f);
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  TEST_ASSERT(kept.count == 3, "three assignments");
  TEST_ASSERT(kept.kinds[0] == CAST_NOOP, "of constant length");
  TEST_ASSERT(kept.kinds[1] == CAST_BITCAST, "of variable length");
  TEST_ASSERT(kept.kinds[2] == CAST_BITCAST, "of two of variable length");
  ParserFixture_done(&f);
  TEST_PASS();
}

int test_body_expr_main(void) {
  testWaiting();
  testErrorLimit();
  testMany();
  testManyVariable();
  testRange();
  testNestedBounds();
  testUses();
  testCompoundLiterals();
  testKeptTypes();
  testCastKinds();
  return 0;
}
