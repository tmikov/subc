/// \file test_sema_block_decl.c
/// Unit tests of the declarations of blocks as sema links them: the entity each belongs to
/// (Decl::first, Decl::prev, Ident::linked), what a closed block leaves of a type, how long each
/// object lives, functions one after another, and lists of any size; the state of a body at its
/// start.
///
/// The expectations are Clang 18's.

#include "ParserFixture.h"

#include "Scope.h"
#include "SemaFixture.h"
#include "SemaStmt.h"
#include "Stmt.h"
#include "test_common.h"

#include <string.h>
#include <time.h>

/// The most declarations a Seen keeps.
#define SEEN_MAX 32

/// The declarations of the blocks of a translation unit, in order, with the types they had when
/// their function ended.
typedef struct Seen {
  /// The fixture the source is parsed with.
  ParserFixture f;
  /// The declarations.
  Decl *decls[SEEN_MAX];
  /// Their number.
  size_t count;
  /// The number of functions seen.
  size_t functions;
} Seen;

/// A ParserBodyObserver: keep the declarations; \p context is the Seen.
static void observe(void *context, const Decl *fn) {
  Seen *seen = context;
  ++seen->functions;
  TEST_ASSERT(Scope_currentKind(&seen->f.sema.scopes) == SCOPE_FILE, "the blocks are closed");
  StmtWalk w;
  StmtWalk_init(&w, fn->u.function.body);
  Stmt *s;
  bool entering;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering || s->kind != STMT_DECL)
      continue;
    for (size_t i = 0; i < s->u.decl.count && seen->count < SEEN_MAX; ++i)
      seen->decls[seen->count++] = s->u.decl.decls[i];
  }
  StmtWalk_done(&w);
}

/// Parse a source and keep the declarations of its blocks.
///
/// \param seen Receives them; the caller frees its fixture.
/// \param src The source.
/// \param diags The expected diagnostics.
static void parse(Seen *seen, const char *src, const char *diags) {
  printf("  %s\n", src);
  seen->count = 0;
  seen->functions = 0;
  ParserFixture_init(&seen->f, "x86_64-linux-gnu", src);
  Parser_setBodyObserver(&seen->f.parser, observe, seen);
  ParserFixture_parse(&seen->f);
  ParserFixture_expectDiags(&seen->f, diags);
}

/// \param seen The declarations.
/// \param i An index among the declarations of the file scope that sema did not make itself.
/// \return the declaration.
static Decl *fileDecl(Seen *seen, size_t i) {
  const Scopes *scopes = &seen->f.sema.scopes;
  for (size_t k = 0; k < Scope_fileDeclCount(scopes); ++k) {
    Decl *d = Scope_fileDecl(scopes, k);
    if (!d->implicit && !i--)
      return d;
  }
  TEST_ASSERT(false, "there is such a declaration");
  return NULL;
}

/// The declarations of one entity are linked in the order they are written, wherever they are, and
/// lookup finds the latest of the file scope.
static void testChains(void) {
  Seen seen;
  parse(
      &seen,
      "extern int x; void f(void) { extern int x; { extern int x; } } "
      "void g(void) { extern int x; } extern int x; void h(void) { extern int x; }",
      "");
  Decl *first = fileDecl(&seen, 0), *later = fileDecl(&seen, 3);
  TEST_ASSERT(seen.count == 4, "four declarations in blocks");
  Decl *order[] = {first, seen.decls[0], seen.decls[1], seen.decls[2], later, seen.decls[3]};
  for (size_t i = 0; i < 6; ++i) {
    TEST_ASSERT(order[i]->first == first, "one entity");
    TEST_ASSERT(order[i]->prev == (i ? order[i - 1] : NULL), "in the order they are written");
    TEST_ASSERT(order[i]->linkage == LINKAGE_EXTERNAL, "with its linkage");
    TEST_ASSERT(order[i]->inBlock == (i != 0 && i != 4), "where it is");
  }
  TEST_ASSERT(Decl_defs(first)->latest == later, "a block's is not the latest");
  TEST_ASSERT(Decl_defs(first)->newest == seen.decls[3], "but it is the newest");
  TEST_ASSERT(ParserFixture_lookup(&seen.f, "x") == later, "nor is it visible");
  TEST_ASSERT(!first->ident->linked, "the file scope has the name");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// An entity first declared in a block is found again by the later declarations, not by lookup.
static void testLinked(void) {
  Seen seen;
  parse(
      &seen,
      "void f(void) { extern int x; int n(int); int o; } "
      "void g(void) { extern int x; int n(int); }",
      "");
  TEST_ASSERT(seen.count == 5, "five declarations");
  for (size_t i = 0; i < 2; ++i) {
    TEST_ASSERT(seen.decls[i]->ident->linked == seen.decls[i], "the first is remembered");
    TEST_ASSERT(seen.decls[i + 3]->first == seen.decls[i], "and found");
    TEST_ASSERT(seen.decls[i + 3]->prev == seen.decls[i], "as the previous one");
    TEST_ASSERT(!Scope_lookup(seen.decls[i]->ident, NS_ORDINARY), "it is not visible");
  }
  TEST_ASSERT(!seen.decls[2]->ident->linked, "an object without linkage is not remembered");
  ParserFixture_done(&seen.f);

  parse(&seen, "void f(void) { extern int x; } extern int x; void g(void) { float y = x; }", "");
  Decl *d = fileDecl(&seen, 1);
  TEST_ASSERT(d->first == seen.decls[0] && d->prev == d->first, "at file scope too");
  TEST_ASSERT(ParserFixture_lookup(&seen.f, "x") == d, "that one is visible");
  TEST_ASSERT(Decl_defs(d)->latest == d, "and the latest");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// The type a declaration of a block completes stays in the block.
static void testCompositeTypes(void) {
  Seen seen;
  parse(&seen, "extern int a[]; void f(void) { extern int a[3]; { extern int a[]; } }", "");
  ParserFixture_expectType(&seen.f, "a", "int[]");
  ParserFixture_expectTypeSpelled(seen.decls[0]->type, "int[3]");
  ParserFixture_expectTypeSpelled(seen.decls[1]->type, "int[3]");
  ParserFixture_done(&seen.f);

  parse(
      &seen,
      "void f(void) { extern int a[3]; } void g(void) { extern int a[]; } "
      "void h(void) { extern int a[4]; } extern int a[];",
      "error 1:94 redeclaration of 'a' with a different type: 'int[4]' vs 'int[3]' / "
      "note 1:27 previous declaration is here");
  ParserFixture_expectTypeSpelled(seen.decls[1]->type, "int[]");
  ParserFixture_expectType(&seen.f, "a", "int[]");
  ParserFixture_done(&seen.f);

#define NO_PROTOTYPE                                                                               \
  "warning 1:5 a function declaration without a prototype is deprecated in all versions of C and " \
  "is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration / "
  parse(
      &seen,
      "int m(); void f(void) { int m(int); } void g(void) { int m(char *); }",
      NO_PROTOTYPE "note 1:29 conflicting prototype is here / " NO_PROTOTYPE
                   "note 1:58 conflicting prototype is here");
  ParserFixture_expectType(&seen.f, "m", "int ()");
  ParserFixture_expectTypeSpelled(seen.decls[0]->type, "int (int)");
  ParserFixture_expectTypeSpelled(seen.decls[1]->type, "int (char *)");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// What a storage class makes of an object or a function of a block.
typedef struct Storage {
  /// The declaration, of `x`.
  const char *src;
  /// How long it lives.
  StorageDuration duration;
  /// Its linkage.
  Linkage linkage;
  /// Whether it is a definition.
  DefKind definition;
} Storage;

static const Storage kStorage[] = {
    {"int x;", STORAGE_AUTOMATIC, LINKAGE_NONE, DEF_FULL},
    {"int x = 1;", STORAGE_AUTOMATIC, LINKAGE_NONE, DEF_FULL},
    {"auto int x;", STORAGE_AUTOMATIC, LINKAGE_NONE, DEF_FULL},
    {"register int x;", STORAGE_AUTOMATIC, LINKAGE_NONE, DEF_FULL},
    {"static int x;", STORAGE_STATIC, LINKAGE_NONE, DEF_FULL},
    {"static int x = 1;", STORAGE_STATIC, LINKAGE_NONE, DEF_FULL},
    {"extern int x;", STORAGE_STATIC, LINKAGE_EXTERNAL, DEF_NONE},
    {"static _Thread_local int x;", STORAGE_THREAD, LINKAGE_NONE, DEF_FULL},
    {"extern _Thread_local int x;", STORAGE_THREAD, LINKAGE_EXTERNAL, DEF_NONE},
    {"int x(void);", STORAGE_NONE, LINKAGE_EXTERNAL, DEF_NONE},
    {"extern int x(void);", STORAGE_NONE, LINKAGE_EXTERNAL, DEF_NONE},
    {"typedef int x;", STORAGE_NONE, LINKAGE_NONE, DEF_NONE},
};

static void testStorage(void) {
  for (size_t i = 0; i < sizeof(kStorage) / sizeof(kStorage[0]); ++i) {
    const Storage *row = &kStorage[i];
    char src[128];
    snprintf(src, sizeof(src), "void f(void) { %s }", row->src);
    Seen seen;
    parse(&seen, src, "");
    TEST_ASSERT(seen.count == 1, "one declaration");
    const Decl *d = seen.decls[0];
    TEST_ASSERT(d->duration == row->duration, "its duration");
    TEST_ASSERT(d->linkage == row->linkage, "its linkage");
    TEST_ASSERT(d->definition == row->definition, "whether it is a definition");
    TEST_ASSERT(d->inBlock, "in a block");
    ParserFixture_done(&seen.f);
  }
  // At file scope, for comparison, and a parameter.
  Seen seen;
  parse(&seen, "int x; extern int y; _Thread_local int z; void f(int p) { p = 1; }", "");
  TEST_ASSERT(fileDecl(&seen, 0)->duration == STORAGE_STATIC, "an object of the file scope");
  TEST_ASSERT(fileDecl(&seen, 1)->duration == STORAGE_STATIC, "an extern one");
  TEST_ASSERT(fileDecl(&seen, 2)->duration == STORAGE_THREAD, "a thread's");
  const Decl *f = fileDecl(&seen, 3);
  TEST_ASSERT(f->u.function.params[0]->duration == STORAGE_AUTOMATIC, "a parameter");
  TEST_ASSERT(!f->inBlock && f->duration == STORAGE_NONE, "a function");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// A function begins without anything of the one before it.
static void testFunctionsApart(void) {
  Seen seen;
  parse(
      &seen,
      "void f(int a) { int x = a; static int y; typedef int T; struct S { int s; } t; } "
      "void g(void) { float x = 1; float y; float T; struct S { char c; } t; "
      "_Static_assert(sizeof(struct S) == 1, \"\"); x = y = T; } "
      "int x(void); char y; long T; int h(void) { return x() + y + (T != 0); }",
      "");
  TEST_ASSERT(seen.functions == 3, "three functions");
  TEST_ASSERT(!seen.f.sema.function, "none is current");
  Decl *d = ParserFixture_lookup(&seen.f, "x");
  TEST_ASSERT(d && d->kind == DECL_FUNCTION && !d->prev, "the file scope's own");
  TEST_ASSERT(!ParserFixture_lookup(&seen.f, "a"), "the parameters are gone");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// An initializer in the arena of the body goes with it; one that an object with static storage
/// duration or of a constant type has stays, as what reads it may outlive the body.
static void testReleasedInitializers(void) {
  Seen seen;
  parse(
      &seen,
      "void f(int a) { int x = a; static int y = 1; const int z = 2; { int w[] = {a, a}; } }",
      "");
  TEST_ASSERT(seen.count == 4, "four declarations");
  TEST_ASSERT(!seen.decls[0]->u.var.init, "an automatic object");
  TEST_ASSERT(seen.decls[1]->u.var.init, "a static one");
  TEST_ASSERT(seen.decls[2]->u.var.init, "a constant one");
  TEST_ASSERT(!seen.decls[3]->u.var.init, "an array in a block inside");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// Where a function is declared implicitly.
static void testImplicitFunctions(void) {
  Seen seen;
  parse(
      &seen,
      "void f(void) { if (1) { undeclared(1); } (void)__builtin_abs(1); }",
      "error 1:25 call to undeclared function 'undeclared'; ISO C99 and later do not support "
      "implicit function declarations");
  TEST_ASSERT(!ParserFixture_lookup(&seen.f, "undeclared"), "in its block");
  Decl *d = ParserFixture_lookup(&seen.f, "__builtin_abs");
  TEST_ASSERT(d && d->implicit && d->scopeDepth_ == 1, "a builtin in the file scope");
  ParserFixture_done(&seen.f);
  TEST_PASS();
}

/// The declarations of a list in testManyDeclarations().
#define MANY 100000

/// Declarations whose number costs no more than their size: each is written MANY times, `%d` its
/// number.
static const char *const kMany[] = {
    "extern int x;",
    "int g(int);",
    "int a%d;",
    "typedef int T;",
    "struct S;",
    "{ extern int x; }",
    "{ g(1); }",
    "{ int g(int); }",
    "static int s%d = %d;",
    "for (int i = 0; ; ) break;",
};

static void testManyDeclarations(void) {
  for (size_t i = 0; i < sizeof(kMany) / sizeof(kMany[0]); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, "void before(void) { extern int x; int g(int); } void f(void) { ");
    for (int k = 0; k < MANY; ++k) {
      if (strchr(kMany[i], '%'))
        StringBuffer_appendSprintf(&src, kMany[i], k, k);
      else
        StringBuffer_append(&src, kMany[i]);
      StringBuffer_pushBack(&src, '\n');
    }
    StringBuffer_append(&src, "}");
    Seen seen = {.count = SEEN_MAX};
    ParserFixture_init(&seen.f, "x86_64-linux-gnu", src.data);
    clock_t start = clock();
    ParserFixture_parse(&seen.f);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("  %s: %.3f s\n", kMany[i], seconds);
    // A comparison with each declaration before it would take longer in any build.
    TEST_ASSERT(seconds < TEST_MAX_SECONDS(6), "the time is linear in the number of declarations");
    ParserFixture_done(&seen.f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// The typedef names of the chain in testTypedefChain().
#define CHAIN 80000

/// Typedef names each of the one before, with an object of each: what is asked of the type of an
/// object is not looked for through all the names.
static void testTypedefChain(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(void) { typedef int T0;\n");
  for (int k = 1; k <= CHAIN; ++k)
    StringBuffer_appendSprintf(&src, "typedef T%d T%d; T%d o%d;\n", k - 1, k, k, k);
  StringBuffer_append(&src, "}");
  Seen seen = {.count = SEEN_MAX};
  ParserFixture_init(&seen.f, "x86_64-linux-gnu", src.data);
  clock_t start = clock();
  ParserFixture_parse(&seen.f);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  printf("  %d typedef names: %.3f s\n", CHAIN, seconds);
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(6), "the time is linear in the number of names");
  ParserFixture_expectDiags(&seen.f, "");
  ParserFixture_done(&seen.f);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// The state of a function body does not depend on what the memory for it held.
static void testFunctionState(void) {
  static const struct {
    const char *name;
    unsigned storage;
    bool isInline;
    bool isExternalInline;
    bool isInlineDefinition;
    bool hasStorageClass;
  } kCases[] = {
      {"f", SC_NONE, false, false, false, false},
      {"g", SC_NONE, true, true, true, false},
      {"h", SC_EXTERN, true, true, false, true},
      {"i", SC_STATIC, true, false, false, false},
  };
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "f\ng\nh\ni\n");
  QualType intType = TypeTable_builtin(&f.tt, TY_INT);
  QualType type = TypeTable_function(&f.tt, intType, NULL, 0, false, true);
  for (unsigned i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    Decl *fn =
        SemaFixture_make(&f, DECL_FUNCTION, kCases[i].name, i + 1, 1, type, kCases[i].storage);
    fn->isInline = kCases[i].isInline;
    fn->definition = DEF_FULL;
    Sema_declare(&f.sema, fn);
    EvalContext around = f.sema.context;
    FunctionState state;
    memset(&state, 0xA5, sizeof(state));
    Sema_startFunctionBody(&f.sema, &state, fn);
    TEST_ASSERT_PTR_EQ(&state, f.sema.function, "the current function");
    TEST_ASSERT_PTR_EQ(fn, state.fn, "its declaration");
    TEST_ASSERT(QualType_isSame(state.resultType, intType), "its result");
    TEST_ASSERT(!state.hasError, "no error yet");
    TEST_ASSERT_INT_EQ(kCases[i].isInlineDefinition, state.isInlineDefinition, kCases[i].name);
    TEST_ASSERT_INT_EQ(kCases[i].isExternalInline, state.isExternalInline, kCases[i].name);
    TEST_ASSERT_INT_EQ(kCases[i].hasStorageClass, state.hasStorageClass, kCases[i].name);
    TEST_ASSERT_INT_EQ(i + 1, state.number, "bodies are numbered from 1");
    TEST_ASSERT_INT_EQ(0u, state.callCount, "no call yet");
    TEST_ASSERT(
        state.around_.kind == around.kind && state.around_.again == around.again &&
            state.around_.waits == around.waits,
        "the context around the body");
    Sema_finishFunctionBody(&f.sema, NULL);
    TEST_ASSERT(state.hasError, "nothing is left of the body");
    Sema_releaseBody(&f.sema);
  }
  SemaFixture_done(&f);
  TEST_PASS();
}

int test_sema_block_decl_main(void) {
  testFunctionState();
  testChains();
  testLinked();
  testCompositeTypes();
  testStorage();
  testFunctionsApart();
  testReleasedInitializers();
  testImplicitFunctions();
  testManyDeclarations();
  testTypedefChain();
  return 0;
}
