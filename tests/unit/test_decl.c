/// \file test_decl.c
/// Unit tests for declarations at file scope: the linkage rules of C11 6.2.2, composite types
/// through redeclarations, the chain of declarations of one entity, definitions and tentative
/// definitions, the kinds of symbol, enumeration constants and typedef names redeclared, and
/// conflicting and invalid declarations as Clang 18 keeps them. Each row gives the source the
/// declarations stand for; the tests build the declarations with their types, as the parser
/// will, and compare the diagnostics with Clang's, column for column.

#include "Sema.h"

#include "SemaFixture.h"
#include "test_common.h"

#include <string.h>

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType builtin(SemaFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param f The fixture.
/// \param elem The element type.
/// \param size The number of elements.
/// \return the array type `elem[size]`.
static QualType arrayOf(SemaFixture *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The fixture.
/// \param elem The element type.
/// \return the array type `elem[]`.
static QualType arrayUnknown(SemaFixture *f, QualType elem) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_UNKNOWN, 0, NULL);
}

/// \param f The fixture.
/// \param pointee The pointee.
/// \return the pointer type `pointee *`.
static QualType ptr(SemaFixture *f, QualType pointee) {
  return TypeTable_pointer(&f->tt, pointee);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param params The parameter types; may be NULL if \p count is 0.
/// \param count The number of parameters.
/// \param variadic Whether the parameters end in `...`.
/// \return the prototyped function type.
static QualType
proto(SemaFixture *f, QualType ret, const QualType *params, size_t count, bool variadic) {
  return TypeTable_function(&f->tt, ret, params, count, variadic, true);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param param The type of the one parameter.
/// \return the function type `ret (param)`.
static QualType proto1(SemaFixture *f, QualType ret, QualType param) {
  return proto(f, ret, &param, 1, false);
}

/// \param f The fixture.
/// \param ret The return type.
/// \return the unprototyped function type `ret ()`.
static QualType noProto(SemaFixture *f, QualType ret) {
  return TypeTable_function(&f->tt, ret, NULL, 0, false, false);
}

/// \param f The fixture.
/// \param name The name.
/// \param line The line of the name.
/// \param col The column of the name.
/// \param type The type.
/// \param storage The storage-class specifiers written (SC_*).
/// \return a declared object, without initializer.
static Decl *declVar(
    SemaFixture *f,
    const char *name,
    unsigned line,
    unsigned col,
    QualType type,
    unsigned storage) {
  return SemaFixture_declare(f, DECL_VAR, name, line, col, type, storage, DEF_NONE);
}

/// \param f The fixture.
/// \param name The name.
/// \param line The line of the name.
/// \param col The column of the name.
/// \param type A function type.
/// \return a declared function, without storage class and without body.
static Decl *declFn(SemaFixture *f, const char *name, unsigned line, unsigned col, QualType type) {
  return SemaFixture_declare(f, DECL_FUNCTION, name, line, col, type, SC_NONE, DEF_NONE);
}

// ---------------------------------------------------------------------------------------------
// Linkage

/// Two declarations of one name at file scope, and what the second becomes.
typedef struct LinkageRow {
  /// The first declaration, a line of source: an object `x` of type `int` or a function `f` of
  /// type `void (void)` (with a `(`), with its storage-class specifiers.
  const char *first;
  /// The second declaration.
  const char *second;
  /// Whether the second is linked to the first.
  bool linked;
  /// The linkage of the second.
  Linkage linkage;
  /// The error on the second, or NULL.
  const char *error;
  /// The note on the first, if there is an error.
  const char *note;
} LinkageRow;

/// The rows of C11 6.2.2 at file scope, with Clang's diagnostics.
static const LinkageRow kLinkageRows[] = {
    {"int x;", "int x;", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"int x;", "extern int x;", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"extern int x;", "int x;", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"extern int x;", "extern int x;", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"static int x;", "static int x;", true, LINKAGE_INTERNAL, NULL, NULL},
    {"static int x;", "extern int x;", true, LINKAGE_INTERNAL, NULL, NULL},
    {"static int x;",
     "int x;",
     false,
     LINKAGE_EXTERNAL,
     "non-static declaration of 'x' follows static declaration",
     "previous definition is here"},
    {"int x;",
     "static int x;",
     false,
     LINKAGE_INTERNAL,
     "static declaration of 'x' follows non-static declaration",
     "previous definition is here"},
    {"extern int x;",
     "static int x;",
     false,
     LINKAGE_INTERNAL,
     "static declaration of 'x' follows non-static declaration",
     "previous declaration is here"},
    {"_Thread_local int x;",
     "int x;",
     true,
     LINKAGE_EXTERNAL,
     "non-thread-local declaration of 'x' follows thread-local declaration",
     "previous definition is here"},
    {"int x;",
     "_Thread_local int x;",
     true,
     LINKAGE_EXTERNAL,
     "thread-local declaration of 'x' follows non-thread-local declaration",
     "previous definition is here"},
    {"static _Thread_local int x;",
     "extern _Thread_local int x;",
     true,
     LINKAGE_INTERNAL,
     NULL,
     NULL},
    {"void f(void);", "void f(void);", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"void f(void);", "extern void f(void);", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"extern void f(void);", "void f(void);", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"extern void f(void);", "extern void f(void);", true, LINKAGE_EXTERNAL, NULL, NULL},
    {"static void f(void);", "void f(void);", true, LINKAGE_INTERNAL, NULL, NULL},
    {"static void f(void);", "extern void f(void);", true, LINKAGE_INTERNAL, NULL, NULL},
    {"static void f(void);", "static void f(void);", true, LINKAGE_INTERNAL, NULL, NULL},
    {"void f(void);",
     "static void f(void);",
     false,
     LINKAGE_INTERNAL,
     "static declaration of 'f' follows non-static declaration",
     "previous declaration is here"},
    {"extern void f(void);",
     "static void f(void);",
     false,
     LINKAGE_INTERNAL,
     "static declaration of 'f' follows non-static declaration",
     "previous declaration is here"},
};

/// \param line A line of source declaring `x` or `f`.
/// \return the storage-class specifiers written on it.
static unsigned storageOf(const char *line) {
  unsigned sc = SC_NONE;
  if (strstr(line, "static "))
    sc |= SC_STATIC;
  if (strstr(line, "extern "))
    sc |= SC_EXTERN;
  if (strstr(line, "_Thread_local "))
    sc |= SC_THREAD_LOCAL;
  return sc;
}

/// Declare the name of \p line, on line \p lineNo of the fixture's source.
///
/// \param f The fixture.
/// \param line A line of source declaring `x` or `f`.
/// \param lineNo Its line number.
/// \return the declaration.
static Decl *declareLine(SemaFixture *f, const char *line, unsigned lineNo) {
  bool isFn = strchr(line, '(') != NULL;
  const char *name = isFn ? "f" : "x";
  const char *p = strstr(line, isFn ? " f(" : " x;");
  unsigned col = (unsigned)(p - line) + 2;
  if (isFn)
    return SemaFixture_declare(
        f,
        DECL_FUNCTION,
        name,
        lineNo,
        col,
        proto(f, builtin(f, TY_VOID), NULL, 0, false),
        storageOf(line),
        DEF_NONE);
  return declVar(f, name, lineNo, col, builtin(f, TY_INT), storageOf(line));
}

/// \param line A line of source declaring `x` or `f`.
/// \return the column of the name.
static unsigned nameColumn(const char *line) {
  const char *p = strstr(line, strchr(line, '(') ? " f(" : " x;");
  return (unsigned)(p - line) + 2;
}

/// Each row of kLinkageRows.
static void testLinkage(void) {
  for (size_t i = 0; i < sizeof(kLinkageRows) / sizeof(kLinkageRows[0]); ++i) {
    const LinkageRow *row = &kLinkageRows[i];
    char source[128];
    snprintf(source, sizeof(source), "%s\n%s\n", row->first, row->second);
    SemaFixture f;
    SemaFixture_init(&f, "x86_64-linux-gnu", source);
    Decl *first = declareLine(&f, row->first, 1);
    SemaFixture_expectNoDiags(&f);
    Linkage firstLinkage = storageOf(row->first) & SC_STATIC ? LINKAGE_INTERNAL : LINKAGE_EXTERNAL;
    ROW_ASSERT(source, first->linkage == firstLinkage, "the first declaration's linkage");
    ROW_ASSERT(
        source, first->prev == NULL && first->first == first, "the first declaration is first");
    Decl *second = declareLine(&f, row->second, 2);
    if (row->error) {
      ExpectedDiag diags[2] = {
          {DIAG_KIND_ERROR, 2, nameColumn(row->second), row->error},
          {DIAG_KIND_NOTE, 1, nameColumn(row->first), row->note},
      };
      SemaFixture_expectDiags(&f, diags, 2);
    } else {
      SemaFixture_expectNoDiags(&f);
    }
    ROW_ASSERT(source, second->linkage == row->linkage, "the second declaration's linkage");
    ROW_ASSERT(source, second->prev == (row->linked ? first : NULL), "linked as expected");
    ROW_ASSERT(source, second->first == (row->linked ? first : second), "the first of its entity");
    ROW_ASSERT(source, second->invalid == !row->linked, "a declaration not linked is invalid");
    ROW_ASSERT(
        source,
        SemaFixture_lookup(&f, second->ident->name->data) == (row->linked ? second : first),
        "the earlier declaration stays in force when the later one conflicts");
    ROW_ASSERT(source, SemaFixture_inFileScope(&f, second), "both are file declarations");
    SemaFixture_done(&f);
  }
}

/// Three declarations: `extern` keeps the internal linkage of a first `static`, after which a
/// declaration without either is the error, reported against the latest declaration.
static void testLinkageThroughExtern(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "static int c;\nextern int c;\nint c;\n");
  QualType intT = builtin(&f, TY_INT);
  Decl *c1 = declVar(&f, "c", 1, 12, intT, SC_STATIC);
  Decl *c2 = declVar(&f, "c", 2, 12, intT, SC_EXTERN);
  TEST_ASSERT(c2->linkage == LINKAGE_INTERNAL && c2->prev == c1, "extern after static");
  Decl *c3 = declVar(&f, "c", 3, 5, intT, SC_NONE);
  ExpectedDiag diags[2] = {
      {DIAG_KIND_ERROR, 3, 5, "non-static declaration of 'c' follows static declaration"},
      {DIAG_KIND_NOTE, 2, 12, "previous declaration is here"},
  };
  SemaFixture_expectDiags(&f, diags, 2);
  TEST_ASSERT(c3->invalid && c3->prev == NULL, "not linked");
  TEST_ASSERT(SemaFixture_lookup(&f, "c") == c2, "the extern declaration stays in force");
  SemaFixture_done(&f);
}

/// Typedef names and enumeration constants have no linkage, nor does a declaration's tentative
/// status apply to them.
static void testNoLinkage(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "typedef int T;\nenum { E };\n");
  Decl *t = SemaFixture_declareTypedef(&f, "T", 1, 13, builtin(&f, TY_INT), 0);
  Decl *e =
      SemaFixture_declare(&f, DECL_ENUM_CONST, "E", 2, 8, builtin(&f, TY_INT), SC_NONE, DEF_NONE);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(t->linkage == LINKAGE_NONE && t->definition == DEF_NONE, "a typedef name");
  TEST_ASSERT(e->linkage == LINKAGE_NONE && e->definition == DEF_NONE, "an enumeration constant");
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Composite types and conflicting types

/// Arrays completed by a later declaration, and conflicting bounds.
static void testArrayComposite(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "extern int a[];\n"
      "int a[3];\n"
      "extern int b[3];\n"
      "int b[4];\n"
      "int c[];\n"
      "int c[5];\n"
      "extern int (*d)[];\n"
      "extern int (*d)[3];\n");
  QualType intT = builtin(&f, TY_INT);
  Decl *a1 = declVar(&f, "a", 1, 12, arrayUnknown(&f, intT), SC_EXTERN);
  Decl *a2 = declVar(&f, "a", 2, 5, arrayOf(&f, intT, 3), SC_NONE);
  Decl *b1 = declVar(&f, "b", 3, 12, arrayOf(&f, intT, 3), SC_EXTERN);
  Decl *b2 = declVar(&f, "b", 4, 5, arrayOf(&f, intT, 4), SC_NONE);
  ExpectedDiag diags[2] = {
      {DIAG_KIND_ERROR, 4, 5, "redefinition of 'b' with a different type: 'int[4]' vs 'int[3]'"},
      {DIAG_KIND_NOTE, 3, 12, "previous declaration is here"},
  };
  SemaFixture_expectDiags(&f, diags, 2);
  Decl *c1 = declVar(&f, "c", 5, 5, arrayUnknown(&f, intT), SC_NONE);
  Decl *c2 = declVar(&f, "c", 6, 5, arrayOf(&f, intT, 5), SC_NONE);
  Decl *d1 = declVar(&f, "d", 7, 14, ptr(&f, arrayUnknown(&f, intT)), SC_EXTERN);
  Decl *d2 = declVar(&f, "d", 8, 14, ptr(&f, arrayOf(&f, intT, 3)), SC_EXTERN);
  SemaFixture_expectNoDiags(&f);

  TEST_ASSERT(a2->prev == a1 && SemaFixture_spelled(a2->type, "int[3]"), "a is completed");
  TEST_ASSERT(SemaFixture_spelled(a1->type, "int[]"), "the first a keeps its type");
  TEST_ASSERT(a1->definition == DEF_NONE && a2->definition == DEF_TENTATIVE, "a's definitions");
  TEST_ASSERT(
      b2->prev == NULL && b2->invalid && SemaFixture_spelled(b2->type, "int[4]"), "b conflicts");
  TEST_ASSERT(
      SemaFixture_lookup(&f, "b") == b1 && SemaFixture_inFileScope(&f, b2),
      "the first b stays in force");
  TEST_ASSERT(c2->prev == c1 && SemaFixture_spelled(c2->type, "int[5]"), "c is completed");
  TEST_ASSERT(
      d2->prev == d1 && SemaFixture_spelled(d2->type, "int (*)[3]"), "d's pointee is completed");
  // The composite type of an object prefers the later declaration's (Clang's order): an
  // unknown bound after a known one gives the known one.
  Decl *a3 = declVar(&f, "a", 1, 12, arrayUnknown(&f, intT), SC_EXTERN);
  TEST_ASSERT(a3->prev == a2 && SemaFixture_spelled(a3->type, "int[3]"), "a stays complete");
  SemaFixture_done(&f);
}

/// The order of the composite type, which decides the alignment an `aligned` typedef gives:
/// after `typedef int T1 __attribute__((aligned(1)));`, `extern int y; extern T1 y;` gives `y`
/// the alignment 1 (the later type), and `void f(T1 *); void f(int *);` the parameter `T1 *`
/// (the earlier type), as in Clang.
static void testCompositeOrder(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "typedef int T1 __attribute__((aligned(1)));\n"
      "extern int y;\n"
      "extern T1 y;\n"
      "void f(T1 *);\n"
      "void f(int *);\n"
      "extern T1 z;\n"
      "extern int z;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType voidT = builtin(&f, TY_VOID);
  QualType t1 = SemaFixture_declareTypedef(&f, "T1", 1, 13, intT, 1)->type;
  declVar(&f, "y", 2, 12, intT, SC_EXTERN);
  Decl *y2 = declVar(&f, "y", 3, 11, t1, SC_EXTERN);
  declFn(&f, "f", 4, 6, proto1(&f, voidT, ptr(&f, t1)));
  Decl *f2 = declFn(&f, "f", 5, 6, proto1(&f, voidT, ptr(&f, intT)));
  declVar(&f, "z", 6, 11, t1, SC_EXTERN);
  Decl *z2 = declVar(&f, "z", 7, 12, intT, SC_EXTERN);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(QualType_alignOf(y2->type) == 1, "y takes the later type: T1");
  TEST_ASSERT(QualType_alignOf(z2->type) == 4, "z takes the later type: int");
  QualType param = FunctionType_param(f2->type, 0);
  TEST_ASSERT(QualType_alignOf(PointerType_pointee(param)) == 1, "f takes the earlier type");
  SemaFixture_done(&f);
}

/// Conflicting types of objects and functions, and what the conflicting declarations become.
static void testConflictingTypes(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int a;\n"
      "long a;\n"
      "int f(int);\n"
      "int f(long);\n"
      "int g(int);\n"
      "long g(int);\n"
      "extern int *p;\n"
      "extern const int *p;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType longT = builtin(&f, TY_LONG);
  Decl *a1 = declVar(&f, "a", 1, 5, intT, SC_NONE);
  Decl *a2 = declVar(&f, "a", 2, 6, longT, SC_NONE);
  Decl *f1 = declFn(&f, "f", 3, 5, proto1(&f, intT, intT));
  Decl *f2 = declFn(&f, "f", 4, 5, proto1(&f, intT, longT));
  Decl *g1 = declFn(&f, "g", 5, 5, proto1(&f, intT, intT));
  Decl *g2 = declFn(&f, "g", 6, 6, proto1(&f, longT, intT));
  Decl *p1 = declVar(&f, "p", 7, 13, ptr(&f, intT), SC_EXTERN);
  Decl *p2 = declVar(&f, "p", 8, 19, ptr(&f, QualType_withQuals(intT, QUAL_CONST)), SC_EXTERN);
  ExpectedDiag diags[8] = {
      {DIAG_KIND_ERROR, 2, 6, "redefinition of 'a' with a different type: 'long' vs 'int'"},
      {DIAG_KIND_NOTE, 1, 5, "previous definition is here"},
      {DIAG_KIND_ERROR, 4, 5, "conflicting types for 'f'"},
      {DIAG_KIND_NOTE, 3, 5, "previous declaration is here"},
      {DIAG_KIND_ERROR, 6, 6, "conflicting types for 'g'"},
      {DIAG_KIND_NOTE, 5, 5, "previous declaration is here"},
      {DIAG_KIND_ERROR,
       8,
       19,
       "redeclaration of 'p' with a different type: 'const int *' vs 'int *'"},
      {DIAG_KIND_NOTE, 7, 13, "previous declaration is here"},
  };
  SemaFixture_expectDiags(&f, diags, 8);
  // Clang keeps each conflicting declaration, invalid, with its own type, and not linked.
  TEST_ASSERT(
      a2->invalid && !a2->prev && SemaFixture_spelled(a2->type, "long"), "a: 'long', invalid");
  TEST_ASSERT(
      f2->invalid && !f2->prev && SemaFixture_spelled(f2->type, "int (long)"), "f: invalid");
  TEST_ASSERT(
      g2->invalid && !g2->prev && SemaFixture_spelled(g2->type, "long (int)"), "g: invalid");
  TEST_ASSERT(
      p2->invalid && !p2->prev && SemaFixture_spelled(p2->type, "const int *"), "p: invalid");
  TEST_ASSERT(!a1->invalid && !f1->invalid && !g1->invalid && !p1->invalid, "firsts valid");
  TEST_ASSERT(
      SemaFixture_lookup(&f, "a") == a1 && SemaFixture_lookup(&f, "f") == f1 &&
          SemaFixture_lookup(&f, "g") == g1 && SemaFixture_lookup(&f, "p") == p1,
      "the first declarations stay in force");
  TEST_ASSERT(Scope_fileDeclCount(&f.sema.scopes) == 3 + 8, "every declaration is kept");
  SemaFixture_done(&f);
}

/// The warning text of a function declared without a prototype against one with parameters.
#define NON_PROTOTYPE_WARNING                                                                     \
  "a function declaration without a prototype is deprecated in all versions of C and is treated " \
  "as a zero-parameter prototype in C23, conflicting with a "

/// The warning text of a function declared without a prototype whose type inherited one with
/// parameters, against a later declaration with a prototype.
#define NON_PROTOTYPE_UNSUPPORTED                                                             \
  "a function declaration without a prototype is deprecated in all versions of C and is not " \
  "supported in C23"

/// A prototype after an unprototyped declaration and the reverse; `float` and `char` parameters,
/// which the default argument promotions change, and `...` against an unprototyped declaration;
/// the warning's forms with definitions and with a prototype inherited by the declaration
/// without one.
static void testPrototypeComposite(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int f();\n"
      "int f(int);\n"
      "int g(int);\n"
      "int g();\n"
      "int h();\n"
      "int h(float);\n"
      "int k(float);\n"
      "int k();\n"
      "int m();\n"
      "int m(char);\n"
      "int n();\n"
      "int n(int, ...);\n"
      "int v();\n"
      "int v(void);\n"
      "int j(int x) { return x; }\n"
      "int j();\n"
      "int i() { return 0; }\n"
      "int i(int);\n"
      "int b(int);\n"
      "int b();\n"
      "int b(int);\n"
      "int c(int);\n"
      "int c();\n"
      "int c(int x) { return x; }\n"
      "int d(void);\n"
      "int d();\n"
      "int d(int);\n"
      "int e();\n"
      "int e(int x) { return x; }\n");
  QualType intT = builtin(&f, TY_INT);
  QualType variadic = proto(&f, intT, &intT, 1, true);
  Decl *f1 = declFn(&f, "f", 1, 5, noProto(&f, intT));
  Decl *f2 = declFn(&f, "f", 2, 5, proto1(&f, intT, intT));
  Decl *g1 = declFn(&f, "g", 3, 5, proto1(&f, intT, intT));
  Decl *g2 = declFn(&f, "g", 4, 5, noProto(&f, intT));
  declFn(&f, "h", 5, 5, noProto(&f, intT));
  Decl *h2 = declFn(&f, "h", 6, 5, proto1(&f, intT, builtin(&f, TY_FLOAT)));
  declFn(&f, "k", 7, 5, proto1(&f, intT, builtin(&f, TY_FLOAT)));
  Decl *k2 = declFn(&f, "k", 8, 5, noProto(&f, intT));
  declFn(&f, "m", 9, 5, noProto(&f, intT));
  Decl *m2 = declFn(&f, "m", 10, 5, proto1(&f, intT, builtin(&f, TY_CHAR)));
  declFn(&f, "n", 11, 5, noProto(&f, intT));
  Decl *n2 = declFn(&f, "n", 12, 5, variadic);
  Decl *v1 = declFn(&f, "v", 13, 5, noProto(&f, intT));
  Decl *v2 = declFn(&f, "v", 14, 5, proto(&f, intT, NULL, 0, false));
  QualType oneInt = proto1(&f, intT, intT);
  SemaFixture_declare(&f, DECL_FUNCTION, "j", 15, 5, oneInt, SC_NONE, DEF_FULL);
  declFn(&f, "j", 16, 5, noProto(&f, intT));
  SemaFixture_declare(&f, DECL_FUNCTION, "i", 17, 5, noProto(&f, intT), SC_NONE, DEF_FULL);
  declFn(&f, "i", 18, 5, oneInt);
  declFn(&f, "b", 19, 5, oneInt);
  declFn(&f, "b", 20, 5, noProto(&f, intT));
  declFn(&f, "b", 21, 5, oneInt);
  declFn(&f, "c", 22, 5, oneInt);
  declFn(&f, "c", 23, 5, noProto(&f, intT));
  SemaFixture_declare(&f, DECL_FUNCTION, "c", 24, 5, oneInt, SC_NONE, DEF_FULL);
  declFn(&f, "d", 25, 5, proto(&f, intT, NULL, 0, false));
  declFn(&f, "d", 26, 5, noProto(&f, intT));
  Decl *d3 = declFn(&f, "d", 27, 5, oneInt);
  declFn(&f, "e", 28, 5, noProto(&f, intT));
  SemaFixture_declare(&f, DECL_FUNCTION, "e", 29, 5, oneInt, SC_NONE, DEF_FULL);
  ExpectedDiag diags[] = {
      {DIAG_KIND_WARNING, 1, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 2, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 4, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 3, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 5, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 6, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 6, 5, "conflicting types for 'h'"},
      {DIAG_KIND_NOTE, 5, 5, "previous declaration is here"},
      {DIAG_KIND_WARNING, 8, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 7, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 8, 5, "conflicting types for 'k'"},
      {DIAG_KIND_NOTE, 7, 5, "previous declaration is here"},
      {DIAG_KIND_WARNING, 9, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 10, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 10, 5, "conflicting types for 'm'"},
      {DIAG_KIND_NOTE, 9, 5, "previous declaration is here"},
      {DIAG_KIND_WARNING, 11, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 12, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 12, 5, "conflicting types for 'n'"},
      {DIAG_KIND_NOTE, 11, 5, "previous declaration is here"},
      // Only the new declaration is called a definition.
      {DIAG_KIND_WARNING, 16, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 15, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 17, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 18, 5, "conflicting prototype is here"},
      // The second `b` and `c` inherited a prototype with a parameter.
      {DIAG_KIND_WARNING, 20, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 19, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 20, 5, NON_PROTOTYPE_UNSUPPORTED},
      {DIAG_KIND_NOTE, 21, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 23, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 22, 5, "conflicting prototype is here"},
      {DIAG_KIND_WARNING, 23, 5, NON_PROTOTYPE_UNSUPPORTED},
      {DIAG_KIND_NOTE, 24, 5, "conflicting prototype is here"},
      // The second `d` inherited `(void)`, which has no parameter.
      {DIAG_KIND_WARNING, 26, 5, NON_PROTOTYPE_WARNING "subsequent declaration"},
      {DIAG_KIND_NOTE, 27, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 27, 5, "conflicting types for 'd'"},
      {DIAG_KIND_NOTE, 26, 5, "previous declaration is here"},
      {DIAG_KIND_WARNING, 28, 5, NON_PROTOTYPE_WARNING "subsequent definition"},
      {DIAG_KIND_NOTE, 29, 5, "conflicting prototype is here"},
  };
  SemaFixture_expectDiags(&f, diags, sizeof(diags) / sizeof(diags[0]));
  TEST_ASSERT(d3->invalid && !d3->prev, "d conflicts");
  TEST_ASSERT(
      f2->prev == f1 && SemaFixture_spelled(f2->type, "int (int)"), "f takes the prototype");
  TEST_ASSERT(
      g2->prev == g1 && SemaFixture_spelled(g2->type, "int (int)"), "g keeps the prototype");
  TEST_ASSERT(!g2->u.function.hasPrototype, "the second g was written without one");
  TEST_ASSERT(
      h2->invalid && !h2->prev && SemaFixture_spelled(h2->type, "int (float)"), "h conflicts");
  TEST_ASSERT(k2->invalid && !k2->prev && SemaFixture_spelled(k2->type, "int ()"), "k conflicts");
  TEST_ASSERT(
      m2->invalid && !m2->prev && SemaFixture_spelled(m2->type, "int (char)"), "m conflicts");
  TEST_ASSERT(
      n2->invalid && !n2->prev && SemaFixture_spelled(n2->type, "int (int, ...)"), "n conflicts");
  TEST_ASSERT(
      v2->prev == v1 && SemaFixture_spelled(v2->type, "int (void)"), "(void) after (): silent");
  SemaFixture_done(&f);
}

/// A definition without a parameter type list after a prototype with parameters is an error
/// without the warning; its note is at the declaration with the written prototype when the
/// earlier one only inherited it.
static void testUnprototypedDefinition(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int q(int);\n"
      "int q() { return 0; }\n"
      "int r(void);\n"
      "int r() { return 0; }\n"
      "int s(int);\n"
      "int s();\n"
      "int s() { return 0; }\n");
  QualType intT = builtin(&f, TY_INT);
  declFn(&f, "q", 1, 5, proto1(&f, intT, intT));
  Decl *q2 =
      SemaFixture_declare(&f, DECL_FUNCTION, "q", 2, 5, noProto(&f, intT), SC_NONE, DEF_FULL);
  ExpectedDiag qDiags[2] = {
      {DIAG_KIND_ERROR, 2, 5, "conflicting types for 'q'"},
      {DIAG_KIND_NOTE, 1, 5, "previous declaration is here"},
  };
  SemaFixture_expectDiags(&f, qDiags, 2);
  TEST_ASSERT(q2->invalid && !q2->prev, "q conflicts");
  Decl *r1 = declFn(&f, "r", 3, 5, proto(&f, intT, NULL, 0, false));
  Decl *r2 =
      SemaFixture_declare(&f, DECL_FUNCTION, "r", 4, 5, noProto(&f, intT), SC_NONE, DEF_FULL);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(r2->prev == r1 && SemaFixture_spelled(r2->type, "int (void)"), "r is defined");
  declFn(&f, "s", 5, 5, proto1(&f, intT, intT));
  declFn(&f, "s", 6, 5, noProto(&f, intT));
  SemaFixture_declare(&f, DECL_FUNCTION, "s", 7, 5, noProto(&f, intT), SC_NONE, DEF_FULL);
  ExpectedDiag sDiags[4] = {
      {DIAG_KIND_WARNING, 6, 5, NON_PROTOTYPE_WARNING "previous declaration"},
      {DIAG_KIND_NOTE, 5, 5, "conflicting prototype is here"},
      {DIAG_KIND_ERROR, 7, 5, "conflicting types for 's'"},
      {DIAG_KIND_NOTE, 5, 5, "previous declaration is here"},
  };
  SemaFixture_expectDiags(&f, sDiags, 4);
  SemaFixture_done(&f);
}

/// Each declaration links to the latest one, and all to the first.
static void testChain(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "extern int x;\nint x;\nextern int x;\n");
  QualType intT = builtin(&f, TY_INT);
  Decl *x1 = declVar(&f, "x", 1, 12, intT, SC_EXTERN);
  Decl *x2 = declVar(&f, "x", 2, 5, intT, SC_NONE);
  Decl *x3 = declVar(&f, "x", 3, 12, intT, SC_EXTERN);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(x1->prev == NULL && x1->first == x1, "x1 is first");
  TEST_ASSERT(x2->prev == x1 && x2->first == x1, "x2 follows x1");
  TEST_ASSERT(x3->prev == x2 && x3->first == x1, "x3 follows x2");
  TEST_ASSERT(SemaFixture_lookup(&f, "x") == x3, "the latest is visible");
  TEST_ASSERT(x3->shadowed == x2 && x2->shadowed == x1, "each hides the one before");
  TEST_ASSERT(x3->linkage == LINKAGE_EXTERNAL, "external");
  TEST_ASSERT(Scope_fileDeclCount(&f.sema.scopes) == 3 + 3, "listed in order");
  TEST_ASSERT(Scope_fileDecl(&f.sema.scopes, 3) == x1, "x1 after the built-in typedefs");
  TEST_ASSERT(Scope_fileDecl(&f.sema.scopes, 5) == x3, "x3 last");
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Definitions

/// Definitions and tentative definitions: two definitions of an object or a function are an
/// error, tentative definitions before a definition are not.
static void testDefinitions(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int a = 1;\n"
      "int a = 2;\n"
      "int b;\n"
      "int b;\n"
      "int b = 3;\n"
      "int f(void) { return 0; }\n"
      "int f(void) { return 1; }\n"
      "extern int e;\n"
      "static int s;\n"
      "int c = 1;\n"
      "extern int c = 2;\n"
      "_Thread_local int t;\n"
      "int h(void) { return 0; }\n"
      "int h(void);\n"
      "int h(void) { return 1; }\n"
      "int a = 3;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType fnT = proto(&f, intT, NULL, 0, false);
  Decl *a1 = SemaFixture_declare(&f, DECL_VAR, "a", 1, 5, intT, SC_NONE, DEF_FULL);
  Decl *a2 = SemaFixture_declare(&f, DECL_VAR, "a", 2, 5, intT, SC_NONE, DEF_FULL);
  ExpectedDiag aDiags[2] = {
      {DIAG_KIND_ERROR, 2, 5, "redefinition of 'a'"},
      {DIAG_KIND_NOTE, 1, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, aDiags, 2);
  TEST_ASSERT(a2->prev == a1 && a2->invalid, "a redefinition is linked, but invalid");
  TEST_ASSERT(SemaFixture_lookup(&f, "a") == a2, "and visible");

  Decl *b1 = declVar(&f, "b", 3, 5, intT, SC_NONE);
  Decl *b2 = declVar(&f, "b", 4, 5, intT, SC_NONE);
  Decl *b3 = SemaFixture_declare(&f, DECL_VAR, "b", 5, 5, intT, SC_NONE, DEF_FULL);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(b1->definition == DEF_TENTATIVE && b2->definition == DEF_TENTATIVE, "tentative");
  TEST_ASSERT(b3->definition == DEF_FULL && b3->prev == b2 && !b3->invalid, "then defined");

  Decl *f1 = SemaFixture_declare(&f, DECL_FUNCTION, "f", 6, 5, fnT, SC_NONE, DEF_FULL);
  Decl *f2 = SemaFixture_declare(&f, DECL_FUNCTION, "f", 7, 5, fnT, SC_NONE, DEF_FULL);
  ExpectedDiag fDiags[2] = {
      {DIAG_KIND_ERROR, 7, 5, "redefinition of 'f'"},
      {DIAG_KIND_NOTE, 6, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, fDiags, 2);
  TEST_ASSERT(f2->prev == f1 && f2->invalid, "a function redefinition is linked, but invalid");

  Decl *e = declVar(&f, "e", 8, 12, intT, SC_EXTERN);
  Decl *s = declVar(&f, "s", 9, 12, intT, SC_STATIC);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(e->definition == DEF_NONE, "extern without initializer: a declaration");
  TEST_ASSERT(s->definition == DEF_TENTATIVE, "static without initializer: tentative");

  SemaFixture_declare(&f, DECL_VAR, "c", 10, 5, intT, SC_NONE, DEF_FULL);
  Decl *c2 = SemaFixture_declare(&f, DECL_VAR, "c", 11, 12, intT, SC_EXTERN, DEF_FULL);
  ExpectedDiag cDiags[2] = {
      {DIAG_KIND_ERROR, 11, 12, "redefinition of 'c'"},
      {DIAG_KIND_NOTE, 10, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, cDiags, 2);
  TEST_ASSERT(c2->definition == DEF_FULL && c2->invalid, "extern with initializer defines");

  Decl *t = declVar(&f, "t", 12, 19, intT, SC_THREAD_LOCAL);
  TEST_ASSERT(t->definition == DEF_TENTATIVE, "_Thread_local without initializer: tentative");

  SemaFixture_declare(&f, DECL_FUNCTION, "h", 13, 5, fnT, SC_NONE, DEF_FULL);
  Decl *h2 = declFn(&f, "h", 14, 5, fnT);
  TEST_ASSERT(h2->definition == DEF_NONE, "a function without body is not a definition");
  SemaFixture_declare(&f, DECL_FUNCTION, "h", 15, 5, fnT, SC_NONE, DEF_FULL);
  ExpectedDiag hDiags[2] = {
      {DIAG_KIND_ERROR, 15, 5, "redefinition of 'h'"},
      {DIAG_KIND_NOTE, 13, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, hDiags, 2);

  // The note skips the invalid second definition.
  SemaFixture_declare(&f, DECL_VAR, "a", 16, 5, intT, SC_NONE, DEF_FULL);
  ExpectedDiag a3Diags[2] = {
      {DIAG_KIND_ERROR, 16, 5, "redefinition of 'a'"},
      {DIAG_KIND_NOTE, 1, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, a3Diags, 2);
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Kinds, enumeration constants, typedef names

/// A name redeclared as another kind of symbol.
static void testDifferentKind(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int f(void);\n"
      "int f;\n"
      "int x;\n"
      "int x(void);\n"
      "typedef int T;\n"
      "int T;\n"
      "enum { E };\n"
      "int E;\n"
      "int y;\n"
      "typedef int y;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType fnT = proto(&f, intT, NULL, 0, false);
  Decl *f1 = declFn(&f, "f", 1, 5, fnT);
  Decl *f2 = declVar(&f, "f", 2, 5, intT, SC_NONE);
  Decl *x1 = declVar(&f, "x", 3, 5, intT, SC_NONE);
  Decl *x2 = declFn(&f, "x", 4, 5, fnT);
  Decl *t1 = SemaFixture_declareTypedef(&f, "T", 5, 13, intT, 0);
  Decl *t2 = declVar(&f, "T", 6, 5, intT, SC_NONE);
  Decl *e1 = SemaFixture_declare(&f, DECL_ENUM_CONST, "E", 7, 8, intT, SC_NONE, DEF_NONE);
  Decl *e2 = declVar(&f, "E", 8, 5, intT, SC_NONE);
  Decl *y1 = declVar(&f, "y", 9, 5, intT, SC_NONE);
  Decl *y2 = SemaFixture_declareTypedef(&f, "y", 10, 13, intT, 0);
  ExpectedDiag diags[10] = {
      {DIAG_KIND_ERROR, 2, 5, "redefinition of 'f' as different kind of symbol"},
      {DIAG_KIND_NOTE, 1, 5, "previous definition is here"},
      {DIAG_KIND_ERROR, 4, 5, "redefinition of 'x' as different kind of symbol"},
      {DIAG_KIND_NOTE, 3, 5, "previous definition is here"},
      {DIAG_KIND_ERROR, 6, 5, "redefinition of 'T' as different kind of symbol"},
      {DIAG_KIND_NOTE, 5, 13, "previous definition is here"},
      {DIAG_KIND_ERROR, 8, 5, "redefinition of 'E' as different kind of symbol"},
      {DIAG_KIND_NOTE, 7, 8, "previous definition is here"},
      {DIAG_KIND_ERROR, 10, 13, "redefinition of 'y' as different kind of symbol"},
      {DIAG_KIND_NOTE, 9, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, diags, 10);
  TEST_ASSERT(f2->invalid && x2->invalid && t2->invalid && e2->invalid && y2->invalid, "invalid");
  TEST_ASSERT(!f2->prev && !x2->prev && !t2->prev && !e2->prev && !y2->prev, "none linked");
  TEST_ASSERT(
      SemaFixture_spelled(f2->type, "int") && SemaFixture_spelled(x2->type, "int (void)"),
      "their own types");
  TEST_ASSERT(
      SemaFixture_lookup(&f, "f") == f1 && SemaFixture_lookup(&f, "x") == x1 &&
          SemaFixture_lookup(&f, "T") == t1 && SemaFixture_lookup(&f, "E") == e1 &&
          SemaFixture_lookup(&f, "y") == y1,
      "the first declarations stay in force");
  TEST_ASSERT(
      SemaFixture_inFileScope(&f, t2) && SemaFixture_inFileScope(&f, y2),
      "the invalid ones are kept");
  SemaFixture_done(&f);
}

/// An enumeration constant that redefines a name is reported and dropped.
static void testEnumeratorRedefinition(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "enum E1 { A, B };\n"
      "enum E2 { B, C };\n"
      "enum E3 { D, D };\n"
      "int C;\n"
      "int z;\n"
      "enum { z };\n");
  QualType intT = builtin(&f, TY_INT);
  SemaFixture_declare(&f, DECL_ENUM_CONST, "A", 1, 11, intT, SC_NONE, DEF_NONE);
  Decl *b1 = SemaFixture_declare(&f, DECL_ENUM_CONST, "B", 1, 14, intT, SC_NONE, DEF_NONE);
  Decl *b2 = SemaFixture_make(&f, DECL_ENUM_CONST, "B", 2, 11, intT, SC_NONE);
  TEST_ASSERT(!Sema_declare(&f.sema, b2), "the second B is dropped");
  Decl *c = SemaFixture_declare(&f, DECL_ENUM_CONST, "C", 2, 14, intT, SC_NONE, DEF_NONE);
  Decl *d1 = SemaFixture_declare(&f, DECL_ENUM_CONST, "D", 3, 11, intT, SC_NONE, DEF_NONE);
  Decl *d2 = SemaFixture_make(&f, DECL_ENUM_CONST, "D", 3, 14, intT, SC_NONE);
  TEST_ASSERT(!Sema_declare(&f.sema, d2), "the second D is dropped");
  declVar(&f, "C", 4, 5, intT, SC_NONE);
  declVar(&f, "z", 5, 5, intT, SC_NONE);
  Decl *z2 = SemaFixture_make(&f, DECL_ENUM_CONST, "z", 6, 8, intT, SC_NONE);
  TEST_ASSERT(!Sema_declare(&f.sema, z2), "the enumerator z is dropped");
  ExpectedDiag diags[8] = {
      {DIAG_KIND_ERROR, 2, 11, "redefinition of enumerator 'B'"},
      {DIAG_KIND_NOTE, 1, 14, "previous definition is here"},
      {DIAG_KIND_ERROR, 3, 14, "redefinition of enumerator 'D'"},
      {DIAG_KIND_NOTE, 3, 11, "previous definition is here"},
      {DIAG_KIND_ERROR, 4, 5, "redefinition of 'C' as different kind of symbol"},
      {DIAG_KIND_NOTE, 2, 14, "previous definition is here"},
      {DIAG_KIND_ERROR, 6, 8, "redefinition of 'z'"},
      {DIAG_KIND_NOTE, 5, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, diags, 8);
  TEST_ASSERT(b2->invalid && d2->invalid && z2->invalid, "the dropped ones are invalid");
  TEST_ASSERT(!SemaFixture_inFileScope(&f, b2) && !SemaFixture_inFileScope(&f, z2), "and not kept");
  TEST_ASSERT(
      SemaFixture_lookup(&f, "B") == b1 && SemaFixture_lookup(&f, "C") == c &&
          SemaFixture_lookup(&f, "D") == d1,
      "firsts");
  SemaFixture_done(&f);
}

/// A typedef name redefined with the same type (allowed by C11, silently), with a different one,
/// and with the same type but another alignment.
static void testTypedefRedefinition(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "typedef int T;\n"
      "typedef int T;\n"
      "typedef long T;\n"
      "typedef const int CT;\n"
      "typedef int CT;\n"
      "typedef int Y;\n"
      "typedef int Y __attribute__((aligned(8)));\n"
      "typedef long L;\n"
      "typedef L L2;\n"
      "typedef long L2;\n"
      "typedef int T1 __attribute__((aligned(1)));\n"
      "typedef T1 X;\n"
      "typedef int X;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType longT = builtin(&f, TY_LONG);
  Decl *t1 = SemaFixture_declareTypedef(&f, "T", 1, 13, intT, 0);
  Decl *t2 = SemaFixture_declareTypedef(&f, "T", 2, 13, intT, 0);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(t2->prev == t1 && !t2->invalid, "the same type: linked");
  Decl *t3 = SemaFixture_declareTypedef(&f, "T", 3, 14, longT, 0);
  Decl *ct1 = SemaFixture_declareTypedef(&f, "CT", 4, 19, QualType_withQuals(intT, QUAL_CONST), 0);
  Decl *ct2 = SemaFixture_declareTypedef(&f, "CT", 5, 13, intT, 0);
  ExpectedDiag diags[4] = {
      {DIAG_KIND_ERROR, 3, 14, "typedef redefinition with different types ('long' vs 'int')"},
      {DIAG_KIND_NOTE, 2, 13, "previous definition is here"},
      {DIAG_KIND_ERROR, 5, 13, "typedef redefinition with different types ('int' vs 'const int')"},
      {DIAG_KIND_NOTE, 4, 19, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, diags, 4);
  TEST_ASSERT(t3->invalid && !t3->prev && SemaFixture_lookup(&f, "T") == t2, "T stays 'int'");
  TEST_ASSERT(ct2->invalid && SemaFixture_lookup(&f, "CT") == ct1, "CT stays 'const int'");
  Decl *y1 = SemaFixture_declareTypedef(&f, "Y", 6, 13, intT, 0);
  Decl *y2 = SemaFixture_declareTypedef(&f, "Y", 7, 13, intT, 8);
  Decl *l = SemaFixture_declareTypedef(&f, "L", 8, 14, longT, 0);
  Decl *l21 = SemaFixture_declareTypedef(&f, "L2", 9, 11, l->type, 0);
  Decl *l22 = SemaFixture_declareTypedef(&f, "L2", 10, 14, longT, 0);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(
      y2->prev == y1 && QualType_alignOf(SemaFixture_lookup(&f, "Y")->type) == 8, "Y aligned to 8");
  TEST_ASSERT(l22->prev == l21, "a typedef of a typedef of long is long");
  // An aligned typedef is the same type as its underlying type for Clang.
  QualType alignedInt = SemaFixture_declareTypedef(&f, "T1", 11, 13, intT, 1)->type;
  Decl *x1 = SemaFixture_declareTypedef(&f, "X", 12, 12, alignedInt, 0);
  Decl *x2 = SemaFixture_declareTypedef(&f, "X", 13, 13, intT, 0);
  SemaFixture_expectNoDiags(&f);
  TEST_ASSERT(x2->prev == x1 && !x2->invalid, "X redefined as int");
  SemaFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Invalid declarations

/// A declaration already invalid is not checked; it is visible only if nothing else is. After an
/// invalid object Clang links a valid redeclaration without comparing the types; after an
/// invalid typedef a typedef is invalid.
static void testInvalidDeclarations(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int u;\n"
      "unknown_t u;\n"
      "unknown_t w;\n"
      "unknown_t q;\n"
      "long q;\n"
      "typedef unknown_t V;\n"
      "typedef long V;\n");
  QualType intT = builtin(&f, TY_INT);
  QualType longT = builtin(&f, TY_LONG);
  Decl *u1 = declVar(&f, "u", 1, 5, intT, SC_NONE);
  Decl *u2 = SemaFixture_make(&f, DECL_VAR, "u", 2, 11, intT, SC_NONE);
  u2->invalid = true;
  TEST_ASSERT(Sema_declare(&f.sema, u2), "kept");
  TEST_ASSERT(
      !u2->prev && SemaFixture_lookup(&f, "u") == u1 && SemaFixture_inFileScope(&f, u2),
      "u1 stays in force");
  Decl *w = SemaFixture_make(&f, DECL_VAR, "w", 3, 11, intT, SC_NONE);
  w->invalid = true;
  TEST_ASSERT(Sema_declare(&f.sema, w), "kept");
  TEST_ASSERT(SemaFixture_lookup(&f, "w") == w, "an invalid declaration alone is visible");
  Decl *q1 = SemaFixture_make(&f, DECL_VAR, "q", 4, 11, intT, SC_NONE);
  q1->invalid = true;
  Sema_declare(&f.sema, q1);
  Decl *q2 = declVar(&f, "q", 5, 6, longT, SC_NONE);
  TEST_ASSERT(
      q2->prev == q1 && !q2->invalid && SemaFixture_spelled(q2->type, "long"), "q2 is linked");
  Decl *v1 = SemaFixture_make(
      &f, DECL_TYPEDEF, "V", 6, 19, SemaFixture_typedef(&f, "V", intT, 0), SC_TYPEDEF);
  v1->invalid = true;
  Sema_declare(&f.sema, v1);
  Decl *v2 = SemaFixture_declareTypedef(&f, "V", 7, 14, longT, 0);
  TEST_ASSERT(v2->invalid && !v2->prev && SemaFixture_lookup(&f, "V") == v1, "v2 is invalid");
  SemaFixture_expectNoDiags(&f);
  SemaFixture_done(&f);
}

/// After an invalid function, whether it came invalid or is a redefinition, Clang checks nothing:
/// each later declaration of the name is invalid and not linked, without a diagnostic.
static void testInvalidFunctions(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "unknown_t g(void);\n"
      "double g(void);\n"
      "int g(void) { return 0; }\n"
      "int g(void) { return 1; }\n"
      "int f(void) { return 0; }\n"
      "int f(void) { return 1; }\n"
      "double f(void);\n"
      "static int f(void);\n"
      "int f(void) { return 2; }\n"
      "int f(int);\n"
      "int f();\n");
  QualType intT = builtin(&f, TY_INT);
  QualType fnT = proto(&f, intT, NULL, 0, false);
  QualType doubleFnT = proto(&f, builtin(&f, TY_DOUBLE), NULL, 0, false);
  Decl *g1 = SemaFixture_make(&f, DECL_FUNCTION, "g", 1, 11, fnT, SC_NONE);
  g1->invalid = true;
  Sema_declare(&f.sema, g1);
  Decl *later[8];
  later[0] = declFn(&f, "g", 2, 8, doubleFnT);
  later[1] = SemaFixture_declare(&f, DECL_FUNCTION, "g", 3, 5, fnT, SC_NONE, DEF_FULL);
  later[2] = SemaFixture_declare(&f, DECL_FUNCTION, "g", 4, 5, fnT, SC_NONE, DEF_FULL);
  SemaFixture_expectNoDiags(&f);
  SemaFixture_declare(&f, DECL_FUNCTION, "f", 5, 5, fnT, SC_NONE, DEF_FULL);
  Decl *f2 = SemaFixture_declare(&f, DECL_FUNCTION, "f", 6, 5, fnT, SC_NONE, DEF_FULL);
  ExpectedDiag fDiags[2] = {
      {DIAG_KIND_ERROR, 6, 5, "redefinition of 'f'"},
      {DIAG_KIND_NOTE, 5, 5, "previous definition is here"},
  };
  SemaFixture_expectDiags(&f, fDiags, 2);
  later[3] = declFn(&f, "f", 7, 8, doubleFnT);
  later[4] = SemaFixture_declare(&f, DECL_FUNCTION, "f", 8, 12, fnT, SC_STATIC, DEF_NONE);
  later[5] = SemaFixture_declare(&f, DECL_FUNCTION, "f", 9, 5, fnT, SC_NONE, DEF_FULL);
  later[6] = declFn(&f, "f", 10, 5, proto1(&f, intT, intT));
  later[7] = declFn(&f, "f", 11, 5, noProto(&f, intT));
  SemaFixture_expectNoDiags(&f);
  for (size_t i = 0; i < 8; ++i) {
    TEST_ASSERT(later[i]->invalid && !later[i]->prev, "a later declaration is invalid, unlinked");
  }
  TEST_ASSERT(SemaFixture_lookup(&f, "g") == g1, "g: the invalid first stays in force");
  TEST_ASSERT(SemaFixture_lookup(&f, "f") == f2, "f: the redefinition stays in force");
  SemaFixture_done(&f);
}

int test_decl_main(void) {
  testLinkage();
  testLinkageThroughExtern();
  testNoLinkage();
  testArrayComposite();
  testCompositeOrder();
  testConflictingTypes();
  testPrototypeComposite();
  testUnprototypedDefinition();
  testChain();
  testDefinitions();
  testDifferentKind();
  testEnumeratorRedefinition();
  testTypedefRedefinition();
  testInvalidDeclarations();
  testInvalidFunctions();
  return 0;
}
