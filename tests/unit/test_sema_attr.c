/// \file test_sema_attr.c
/// Unit tests of what attributes and uses leave on declarations and statements (SemaAttr.c,
/// SemaAttrEntity.c, SemaAttrCall.c, SemaAttrTag.c, SemaUse.c). The diagnostics are those of the
/// FileCheck tests `attr-*` and `functions-used-undefined`.

#include "BodyReader.h"
#include "ParserFixture.h"
#include "SemaAttr.h"
#include "StringBuffer.h"
#include "test_common.h"

#include <string.h>
#include <time.h>

/// Parse a source and forget the diagnostics.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param target The target.
/// \param src The source.
static void parse(ParserFixture *f, const char *target, const char *src) {
  ParserFixture_init(f, target, src);
  ParserFixture_parse(f);
  TestSourceMgr_clearDiagnostics(&f->pp.tsm);
}

/// The marks of functions and of pointers to them, which a later declaration inherits, so that it
/// may have both `pure` and `const`, and one after the definition does not give.
static void testFunctionMarks(void) {
  static const struct {
    const char *src;
    bool isPure;
    bool isConst;
    bool warnUnusedResult;
  } kCases[] = {
      {"int f(void);", false, false, false},
      {"int f(void) __attribute__((pure));", true, false, false},
      {"int f(void) __attribute__((const));", false, true, false},
      {"int f(void) __attribute__((pure, const));", false, true, false},
      {"int f(void) __attribute__((pure)); int f(void) __attribute__((const));", true, true, false},
      {"int f(void) __attribute__((const)); int f(void) __attribute__((pure));", true, true, false},
      {"int f(void) __attribute__((pure)); int f(void); int f(void);", true, false, false},
      {"void f(void) __attribute__((pure));", false, false, false},
      {"void f(void) __attribute__((const, warn_unused_result));", false, false, false},
      {"int f(void) __attribute__((warn_unused_result));", false, false, true},
      {"int f(void) __attribute__((warn_unused_result)); int f(void) { return 0; }",
       false,
       false,
       true},
      {"int f(void) { return 0; } int f(void) __attribute__((pure, warn_unused_result));",
       false,
       false,
       false},
      {"int f(void) { return 0; } int f(void) __attribute__((const));", false, false, false},
      {"int (*f)(void) __attribute__((warn_unused_result));", false, false, true},
      {"typedef int f __attribute__((warn_unused_result));", false, false, true},
      // Those of an object are said of the calls through it.
      {"int (*f)(void) __attribute__((pure));", true, false, false},
      {"int (*f)(void) __attribute__((const));", false, true, false},
      {"extern int (*f)(void) __attribute__((const)); int (*f)(void);", false, true, false},
      {"extern int (*f)(void) __attribute__((const)); int (*f)(void) __attribute__((pure));",
       true,
       true,
       false},
      {"int (*f)(void) = 0; extern int (*f)(void) __attribute__((const));", false, false, false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, "f");
    TEST_ASSERT(d->isPure == kCases[i].isPure, kCases[i].src);
    TEST_ASSERT(d->isConst == kCases[i].isConst, kCases[i].src);
    TEST_ASSERT(d->warnUnusedResult == kCases[i].warnUnusedResult, kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// Append the attributes `nonnull` of a declaration, from the last to the first, each as the
/// indexes of its arguments, or `*` for all.
///
/// \param out Receives the text.
/// \param d The declaration.
static void appendNonNull(StringBuffer *out, const Decl *d) {
  for (const NonNullAttr *a = Decl_extra(d)->nonNull; a; a = a->before) {
    StringBuffer_append(out, a->count ? "(" : "*");
    for (size_t i = 0; i < a->count; ++i)
      StringBuffer_appendSprintf(out, i ? ",%u" : "%u", a->params[i]);
    if (a->count)
      StringBuffer_append(out, ")");
  }
}

/// What a declaration has of `nonnull`, `sentinel` and `returns_nonnull`, its own and that of the
/// earlier ones, as numbers: no expression of an argument can be reached.
static void testCallAttrs(void) {
  static const struct {
    const char *src;
    const char *expected;
  } kCases[] = {
      {"void f(int *p, int *q) __attribute__((nonnull(2, 1 + 0)));", "(1,0)"},
      {"void f(int *p, int *q) __attribute__((nonnull(1), nonnull(2), nonnull));", "*(1)(0)"},
      {"void f(int *p) __attribute__((nonnull(1, n))), g(void);", ""},
      {"void f(int *p, int q) __attribute__((nonnull(2)));", "*"},
      {"void f(int *p, ...) __attribute__((nonnull(1, -1)));", "(0,4294967294)"},
      {"void f(int *, int *) __attribute__((nonnull(1)));\n"
       "void f(int *, int *) __attribute__((nonnull(2), nonnull(1)));\n"
       "void f(int *, int *);\n"
       "void f(int *, int *) __attribute__((nonnull));",
       "*(0)(1)(0)"},
      {"void f(int *p) {} void f(int *) __attribute__((nonnull));", ""},
      {"void f(int *) __attribute__((nonnull)); void f(int *p) {}\n"
       "void f(int *) __attribute__((nonnull(1)));",
       "(0)*"},
      {"void f(int *p, int *q __attribute__((nonnull)));", " params -+"},
      {"void f(int *, int * __attribute__((nonnull)));\n"
       "void f(int * __attribute__((nonnull)), int *); void f(int *, int *);",
       " params ++"},
      {"void f(int * __attribute__((nonnull))); void f(); void f(p) int *p; {}", " params +"},
      {"void f(p) int *p __attribute__((nonnull)); {}", " params +"},
      {"void f(int *p) {} void f(int * __attribute__((nonnull)));", " params +"},
      {"void f(int n, ...) __attribute__((sentinel));", " sentinel 0"},
      {"void f(int n, ...) __attribute__((sentinel(1 + 1, 1), sentinel(7)));", " sentinel 2+"},
      {"void f(int n, ...) __attribute__((sentinel(5)));\n"
       "void f(int n, ...); void f(int n, ...) __attribute__((sentinel(6)));\n"
       "void f(int n, ...);",
       " sentinel 6"},
      {"void f(int n, ...) {} void f(int n, ...) __attribute__((sentinel(6)));", ""},
      {"extern void (*f)(int, ...) __attribute__((sentinel(3))); void (*f)(int, ...);",
       " sentinel 3"},
      {"int *f(void) __attribute__((returns_nonnull)); int *f(void);", " returns"},
      {"int *f(void) { return &n; } int *f(void) __attribute__((returns_nonnull));", ""},
      {"int f(void) __attribute__((returns_nonnull));", ""},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    StringBuffer src, text;
    StringBuffer_init(&src);
    StringBuffer_init(&text);
    StringBuffer_appendSprintf(&src, "int n;\n%s", kCases[i].src);
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", src.data);
    const Decl *d = ParserFixture_lookup(&f, "f");
    const DeclExtra *extra = Decl_extra(d);
    appendNonNull(&text, d);
    if (extra->nonNullParams) {
      StringBuffer_append(&text, " params ");
      for (size_t j = 0; j < extra->nonNullParams->count; ++j)
        StringBuffer_append(&text, extra->nonNullParams->locs[j] ? "+" : "-");
    }
    if (extra->sentinel) {
      StringBuffer_appendSprintf(&text, " sentinel %u", extra->sentinel->after);
      StringBuffer_append(&text, extra->sentinel->mayBeParam ? "+" : "");
    }
    StringBuffer_append(&text, extra->returnsNonNullLoc ? " returns" : "");
    printf("  %s: '%s'\n", kCases[i].src, text.data);
    TEST_ASSERT(strcmp(text.data, kCases[i].expected) == 0, kCases[i].expected);
    for (size_t j = 0; j < extra->attrCount + extra->inheritedCount; ++j) {
      const Attr *a =
          j < extra->attrCount ? extra->attrs[j] : extra->inherited[j - extra->attrCount];
      for (unsigned k = 0; k < a->argCount; ++k)
        TEST_ASSERT(!a->args[k].expr, "no expression is left");
    }
    ParserFixture_done(&f);
    StringBuffer_done(&text);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// The mark of a structure, union or enumeration is on its first declaration, which the type of a
/// function's result leads to.
static void testTagMark(void) {
  static const struct {
    const char *src;
    bool marked;
  } kCases[] = {
      {"struct s { int m; }; struct s f(void);", false},
      {"struct s { int m; } __attribute__((warn_unused_result)); struct s f(void);", true},
      {"struct s; struct __attribute__((warn_unused_result)) s { int m; }; struct s f(void);",
       true},
      {"union __attribute__((warn_unused_result)) s { int m; }; union s f(void);", true},
      {"enum __attribute__((warn_unused_result)) s { A }; enum s f(void);", true},
      {"enum s { A } __attribute__((warn_unused_result)); enum s f(void);", true},
      {"struct s { int m; }; struct __attribute__((warn_unused_result)) s; struct s f(void);",
       false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, "f");
    const Decl *tag = TagType_decl(FunctionType_return(d->type));
    TEST_ASSERT(tag->warnUnusedResult == kCases[i].marked, kCases[i].src);
    TEST_ASSERT(!d->warnUnusedResult, "the function has none of its own");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The builtins that depend on nothing but their arguments: `sqrt` only where it sets no `errno`.
static void testBuiltinMarks(void) {
  static const char kSrc[] =
      "double sqrt(double); double fabs(double); double fma(double, "
      "double, double); int abs(int); unsigned long strlen(const char *);";
  static const struct {
    const char *target;
    bool sqrtConst;
  } kTargets[] = {{"x86_64-linux-gnu", false}, {"arm64-apple-macos", true}};
  for (size_t i = 0; i < 2; ++i) {
    ParserFixture f;
    parse(&f, kTargets[i].target, kSrc);
    TEST_ASSERT(ParserFixture_lookup(&f, "fabs")->isConst, "fabs");
    TEST_ASSERT(ParserFixture_lookup(&f, "abs")->isConst, "abs");
    TEST_ASSERT(ParserFixture_lookup(&f, "fma")->isConst, "fma");
    TEST_ASSERT(!ParserFixture_lookup(&f, "strlen")->isConst, "strlen reads memory");
    TEST_ASSERT(ParserFixture_lookup(&f, "sqrt")->isConst == kTargets[i].sqrtConst, "sqrt");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The marks of builtins that no declaration declares, once one is used.
static void testUndeclaredBuiltinMarks(void) {
  ParserFixture f;
  parse(
      &f,
      "x86_64-linux-gnu",
      "int f(void) { return __builtin_abs(1) + __builtin_ffs(1); } void g(void) { exit(1); }");
  TEST_ASSERT(ParserFixture_lookup(&f, "__builtin_abs")->isConst, "__builtin_abs");
  TEST_ASSERT(!Type_isNoReturn(ParserFixture_lookup(&f, "__builtin_abs")->type.type), "it returns");
  TEST_ASSERT(!ParserFixture_lookup(&f, "exit")->isConst, "exit");
  TEST_ASSERT(Type_isNoReturn(ParserFixture_lookup(&f, "exit")->type.type), "it does not return");
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Which declarations of a function have `noreturn` in its type: those with the name of a builtin
/// that has it, as in Clang even with another type, but not a `static` one.
static void testNoreturnTypes(void) {
  static const struct {
    const char *src;
    const char *name;
    bool noreturn;
  } kCases[] = {
      {"void exit(int);", "exit", true},
      {"void abort(void);", "abort", true},
      {"void abort();", "abort", true},
      {"void _Exit(int); void _Exit(int);", "_Exit", true},
      {"void exit(int x) { }", "exit", true},
      {"void f(void) { exit(1); } void exit(int);", "exit", true},
      {"void puts(void); void exit(int); int f(void) { void exit(int); return 0; }", "exit", true},
      {"static void exit(int);", "exit", false},
      {"void exit(long);", "exit", true},
      {"int abort(void);", "abort", true},
      {"unsigned long strlen(const char *);", "strlen", false},
      {"void f(void) __attribute__((noreturn)); void f(void);", "f", true},
      {"void f(short) __attribute__((noreturn)); void f(a) short a; { }", "f", true},
      {"void f(void);", "f", false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, kCases[i].name);
    TEST_ASSERT(Type_isNoReturn(d->type.type) == kCases[i].noreturn, kCases[i].src);
    TEST_ASSERT(!d->noreturn, "no `_Noreturn`");
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// A BodyReader::read: write each declared name with the function of its `cleanup`, and each
/// statement with attributes with their names.
static void readBody(BodyReader *r, Stmt *body) {
  for (size_t i = 0; i < body->u.compound.count; ++i) {
    const Stmt *item = body->u.compound.items[i];
    if (item->kind == STMT_DECL) {
      for (size_t k = 0; k < item->u.decl.count; ++k) {
        const Decl *cleanup = Decl_extra(item->u.decl.decls[k])->cleanup;
        StringBuffer_appendSprintf(
            &r->text,
            "%s=%s ",
            Decl_name(item->u.decl.decls[k]),
            cleanup ? Decl_name(cleanup) : "none");
      }
    } else if (item->kind == STMT_ATTRIBUTED) {
      for (const Attr *a = item->u.attributed.attrs; a; a = a->next)
        StringBuffer_appendSprintf(&r->text, "%s ", a->info->name);
      const Stmt *body = item->u.attributed.body;
      TEST_ASSERT(body && body->range.end == item->range.end, "the statement under it");
      TEST_ASSERT(body->hasError == item->hasError, "its error");
      StringBuffer_append(&r->text, item->hasError ? "error " : "");
    }
  }
}

/// `cleanup` on the objects of a block: the function it names, but on one that is not automatic
/// or with a bad argument; of several, that of the first without an error.
static void testCleanup(void) {
  static const char kSrc[] =
      "void done(int *); int object; void other(int *);\n"
      "void f(void) {\n"
      "  int a __attribute__((cleanup(done))), b;\n"
      "  int __attribute__((cleanup(done))) c, d;\n"
      "  static int e __attribute__((cleanup(done)));\n"
      "  int g __attribute__((cleanup(object))), h __attribute__((cleanup(missing)));\n"
      "  char *i __attribute__((cleanup(done)));\n"
      "  int j __attribute__((cleanup(done), cleanup(other)));\n"
      "  int k __attribute__((cleanup(object), cleanup(other), cleanup(done)));\n"
      "  __attribute__((nomerge)) done(&a);\n"
      "  __attribute__((unknown)) done(&b);\n"
      "  __attribute__((nomerge)) done(missing);\n"
      "  __attribute__((nomerge, noinline, nomerge)) ++a;\n"
      "  __attribute__((nomerge, opencl_unroll_hint(1.5))) while (a) done(&a);\n"
      "  __attribute__((nomerge, musttail)) return done(&a);\n"
      "}\n";
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, kSrc, &r, readBody);
  static const char kExpected[] =
      "a=done b=none c=done d=done e=none g=none h=none i=none j=done k=other "
      "nomerge nomerge error nomerge nomerge ";
  if (strcmp(r.text.data, kExpected) != 0)
    printf("  got: %s\n", r.text.data);
  TEST_ASSERT(strcmp(r.text.data, kExpected) == 0, "the functions");
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  TEST_ASSERT(ParserFixture_lookup(&f, "done")->first->used, "`done` is used");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Whether a function counts as used, and where its first use is if it needs a definition then.
static void testUsed(void) {
  static const struct {
    const char *src;
    bool used;
    size_t col;
  } kCases[] = {
      {"static int g(void);", false, 0},
      {"static int g(void); int f(void) { return g(); }", true, 42},
      {"static int g(void); int f(void) { return sizeof(g()); }", false, 0},
      {"static int g(void); int f(void) { return sizeof(int[g()]); }", true, 53},
      {"static int g(void); int f(int n, int (*p)[n]) { return sizeof(p[g()]); }", true, 65},
      {"static int g(void); int f(int n, int (*p)[2]) { return sizeof(p[g()]); }", false, 0},
      {"static int g(void); int f(void) { return g() + g(); }", true, 42},
      {"static int g(void); int (*p)(void) = g;", true, 38},
      {"static int g(void); int n[sizeof(g())];", false, 0},
      {"int g(void); int f(void) { return g(); }", true, 0},
      {"static int g(void) { return 1; } int f(void) { return g(); }", true, 0},
      {"inline int g(void); int f(void) { return g(); }", true, 42},
      {"int f(void) { extern int g(void); return g(); } int g(void);", true, 0},
      {"int g(void); extern int h(void) __attribute__((alias(\"g\")));", true, 0},
      {"int g; extern int h __attribute__((alias(\"g\")));", true, 0},
      {"typedef int g; extern int h __attribute__((alias(\"g\")));", false, 0},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *first = ParserFixture_lookup(&f, "g")->first;
    TEST_ASSERT(first->used == kCases[i].used, kCases[i].src);
    SMLoc loc = Decl_extra(first)->usedLoc;
    TEST_ASSERT((loc != NULL) == (kCases[i].col != 0), kCases[i].src);
    if (loc) {
      SourceBufferLineInfo info;
      TEST_ASSERT(SourceMgr_getLineInfo(&f.pp.tsm.sm, loc, &info), "a place in the source");
      size_t col = 1 + (size_t)(loc - info.lineContents.data);
      if (col != kCases[i].col)
        printf("  %s: %zu\n", kCases[i].src, col);
      TEST_ASSERT(col == kCases[i].col, "where the first use is");
    }
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The linkage of an entity is that of its latest declaration, and its definition is one with that
/// linkage: not a GNU89 inline definition before a `static` declaration.
static void testEntityDefinition(void) {
#define GNU_INLINE "extern inline __attribute__((gnu_inline)) "
  static const struct {
    const char *src;
    Linkage linkage;
    /// The number of declarations after the definition; -1 for no definition.
    int later;
  } kCases[] = {
      {"int f(void);", LINKAGE_EXTERNAL, -1},
      {"static int f(void); int f(void) { return 1; }", LINKAGE_INTERNAL, 0},
      {"int f(void) { return 1; } int f(void);", LINKAGE_EXTERNAL, 1},
      {GNU_INLINE "int f(void) { return 1; }", LINKAGE_EXTERNAL, 0},
      {GNU_INLINE "int f(void) { return 1; } int f(void);", LINKAGE_EXTERNAL, 1},
      {GNU_INLINE "int f(void); static int f(void);", LINKAGE_INTERNAL, -1},
      {GNU_INLINE "int f(void) { return 1; } static int f(void);", LINKAGE_INTERNAL, -1},
      {GNU_INLINE "int f(void) { return 1; } static int f(void); int f(void);",
       LINKAGE_INTERNAL,
       -1},
      {GNU_INLINE "int f(void) { return 1; } static int f(void) { return 2; } int f(void);",
       LINKAGE_INTERNAL,
       1},
  };
#undef GNU_INLINE
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, "f");
    const Decl *definition = NULL;
    if (kCases[i].later >= 0) {
      definition = d;
      for (int n = kCases[i].later; n; --n)
        definition = definition->prev;
    }
    TEST_ASSERT(Decl_entityLinkage(d) == kCases[i].linkage, kCases[i].src);
    TEST_ASSERT(Decl_entityLinkage(d->first) == kCases[i].linkage, kCases[i].src);
    TEST_ASSERT_PTR_EQ(definition, Decl_entityDefinition(d), kCases[i].src);
    TEST_ASSERT_PTR_EQ(definition, Decl_entityDefinition(d->first), kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// An `alias` or `weakref("target")` makes a declaration a definition, but not after an error.
static void testAliasDefinition(void) {
  static const struct {
    const char *src;
    DefKind definition;
    bool invalid;
  } kCases[] = {
      {"static int f(void) __attribute__((alias(\"g\")));", DEF_FULL, false},
      {"static int f(void) __attribute__((weakref(\"g\")));", DEF_FULL, false},
      {"static int f(void) __attribute__((weakref));", DEF_NONE, false},
      {"int f(void) __attribute__((weakref(\"g\")));", DEF_NONE, false},
      {"int f(void) __attribute__((weakref(\"g\"))); int f(void) { return 0; }", DEF_FULL, false},
      {"__attribute__((alias(\"g\"))) int f(void) { return 0; }", DEF_FULL, true},
      {"int f(void) __attribute__((alias(\"g\"), ifunc(\"h\")));", DEF_FULL, false},
      {"__attribute__((weakref(\"g\"))) static int f(void) { return 0; }", DEF_FULL, true},
      {"extern int f __attribute__((weakref(\"g\")));", DEF_NONE, false},
      // The first one stays in force.
      {"int f; extern int f __attribute__((alias(\"g\")));", DEF_TENTATIVE, false},
      {"int f = 1; extern int f __attribute__((alias(\"g\")));", DEF_FULL, false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, "f");
    if (d->definition != kCases[i].definition || d->invalid != kCases[i].invalid)
      printf("  definition %d, invalid %d\n", (int)d->definition, d->invalid);
    TEST_ASSERT(d->definition == kCases[i].definition, kCases[i].src);
    TEST_ASSERT(d->invalid == kCases[i].invalid, kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// Which attributes a declaration has in the end: one in error is not kept.
static void testKeptAttrs(void) {
  static const struct {
    const char *src;
    AttrKind kind;
    bool kept;
  } kCases[] = {
      {"int f(void) __attribute__((pure));", ATTR_PURE, true},
      {"int f(void) __attribute__((const));", ATTR_CONST, true},
      {"int f(void) __attribute__((pure, const));", ATTR_PURE, false},
      {"int f(void) __attribute__((pure, const));", ATTR_CONST, true},
      {"void f(void) __attribute__((pure));", ATTR_PURE, false},
      {"void f(void) __attribute__((const));", ATTR_CONST, false},
      {"int f(void) __attribute__((pure)); int f(void);", ATTR_PURE, true},
      {"int f(void) { return 0; } int f(void) __attribute__((pure));", ATTR_PURE, false},
      {"int f = 1; extern int f __attribute__((weak));", ATTR_WEAK, false},
      {"static int f __attribute__((weak));", ATTR_WEAK, false},
      {"static int f(void) __attribute__((weakref(\"g\")));", ATTR_WEAKREF, true},
      {"static int f(void) __attribute__((weakref));", ATTR_WEAKREF, false},
      {"static int f(void) __attribute__((weakref, pure));", ATTR_PURE, true},
      {"int f(void) __attribute__((weakref(\"g\")));", ATTR_WEAKREF, false},
      {"int f(void) __attribute__((alias(\"g\"), weakref));", ATTR_ALIAS, false},
      {"int f(void) __attribute__((alias(\"g\")));", ATTR_ALIAS, true},
      {"int f(void) __attribute__((alias(\"g\"))); int f(void);", ATTR_ALIAS, false},
      {"__attribute__((alias(\"g\"))) int f(void) { return 0; }", ATTR_ALIAS, false},
      {"int f __attribute__((alias(\"g\"))) = 1;", ATTR_ALIAS, false},
      // Those only Clang acts on are kept where it is known to keep them.
      {"int f(void) __attribute__((cold));", ATTR_OTHER, true},
      {"int f(void) __attribute__((mig_server_routine));", ATTR_OTHER, false},
      {"int f __attribute__((loader_uninitialized));", ATTR_OTHER, false},
      {"static int f = 1; extern int f __attribute__((weak, unused));", ATTR_WEAK, false},
      {"extern int f __attribute__((weak_import));", ATTR_WEAK_IMPORT, true},
      {"int f __attribute__((weak_import));", ATTR_WEAK_IMPORT, false},
      {"_Thread_local int f __attribute__((tls_model(\"local-exec\")));", ATTR_TLS_MODEL, true},
      {"_Thread_local int f __attribute__((tls_model(\"none\")));", ATTR_TLS_MODEL, false},
      {"int f __attribute__((nomerge));", ATTR_NOMERGE, false},
      {"int *f __attribute__((nomerge));", ATTR_NOMERGE, false},
      {"int (*f)(void) __attribute__((nomerge));", ATTR_NOMERGE, true},
      {"void f(void) __attribute__((warn_unused_result));", ATTR_WARN_UNUSED_RESULT, false},
      {"int f(void) __attribute__((malloc));", ATTR_POINTER_RESULT, false},
      {"int *f(void) __attribute__((malloc));", ATTR_POINTER_RESULT, true},
      {"int (^f)(void) __attribute__((assume_aligned(8)));", ATTR_POINTER_RESULT, false},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    const Decl *d = ParserFixture_lookup(&f, "f");
    TEST_ASSERT((Decl_findAttr(d, kCases[i].kind) != NULL) == kCases[i].kept, kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// A declaration with an attribute subc rejects is invalid.
static void testRejected(void) {
  static const struct {
    const char *src;
    bool invalid;
  } kCases[] = {
      {"int f __attribute__((vector_size(16)));", true},
      {"int f(void) __attribute__((unknown_name));", false},
      {"int f(void) __attribute__((musttail));", false},
      {"__attribute__((naked)) void f(void) { }", true},
      {"__attribute__((naked)) void f(void) { undeclared; }", true},
      {"__attribute__((naked)) void f(void) { return; }", true},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, "x86_64-linux-gnu", kCases[i].src);
    TEST_ASSERT(ParserFixture_lookup(&f, "f")->invalid == kCases[i].invalid, kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The name of the section a declaration is in: the first one of a list, not the others.
static void testKeptSection(void) {
  static const struct {
    const char *target;
    const char *src;
    const char *section;
  } kCases[] = {
      {"x86_64-linux-gnu", "int f __attribute__((section(\"a\"), section(\"b\")));", "a"},
      {"x86_64-linux-gnu", "int f __attribute__((section(\"a\"))); int f;", "a"},
      {"arm64-apple-macos14", "int f __attribute__((section(\"__DATA,a\")));", "__DATA,a"},
      {"arm64-apple-macos14", "int f __attribute__((section(\"a\")));", NULL},
  };
  for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
    ParserFixture f;
    parse(&f, kCases[i].target, kCases[i].src);
    const Attr *a = Decl_findAttr(ParserFixture_lookup(&f, "f"), ATTR_SECTION);
    TEST_ASSERT((a != NULL) == (kCases[i].section != NULL), kCases[i].src);
    if (a)
      TEST_ASSERT(
          StringRef_equals(Attr_firstArg(a)->string, StringRef_fromCString(kCases[i].section)),
          kCases[i].src);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// Parse a source made of many lines, in time linear enough.
///
/// \param what What it is.
/// \param before What comes first.
/// \param line Repeated, each `#` in it the number of the line.
/// \param after What comes last.
static void checkMany(const char *what, const char *before, const char *line, const char *after) {
  enum { COUNT = 20000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, before);
  for (int i = 0; i < COUNT; ++i) {
    for (const char *p = line; *p; ++p) {
      if (*p == '#')
        StringBuffer_appendSprintf(&src, "%d", i);
      else
        StringBuffer_appendSprintf(&src, "%c", *p);
    }
  }
  StringBuffer_append(&src, after);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  clock_t start = clock();
  ParserFixture_parse(&f);
  double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
  TestSourceMgr_clearDiagnostics(&f.pp.tsm);
  printf("  20,000 %s: %.2f s\n", what, seconds);
  TEST_ASSERT(seconds < TEST_MAX_SECONDS(5), "not much more than linear");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Every attribute of the table, with arguments of each shape, on a parameter without a name: sema
/// goes on to the next declaration, whatever it says.
static void testUnnamedParameters(void) {
  static const char *const kNames[] = {
#define ATTR(name, kind, action, flags, subjects, min, max, strings) #name,
#include "attrs.def"
  };
  static const char *const kArgs[] = {
      "", "(\"g\")", "(1)", "(g)", "(int)", "(1, 2)", "(printf, 1, 2)", "(\"g\"), alias(\"g\")"};
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void g(int *);\n");
  size_t count = sizeof(kNames) / sizeof(kNames[0]);
  size_t shapes = sizeof(kArgs) / sizeof(kArgs[0]);
  for (size_t i = 0; i < count * shapes; ++i) {
    StringBuffer_appendSprintf(
        &src,
        "void f%zu(int __attribute__((%s%s)), int (*)(int) __attribute__((%s%s)));\n",
        i,
        kNames[i / shapes],
        kArgs[i % shapes],
        kNames[i / shapes],
        kArgs[i % shapes]);
  }
  ParserFixture f;
  parse(&f, "x86_64-linux-gnu", src.data);
  size_t declared = 0;
  for (size_t i = 0; i < count * shapes; ++i) {
    char name[32];
    snprintf(name, sizeof(name), "f%zu", i);
    const Decl *d = ParserFixture_lookup(&f, name);
    declared += d && d->kind == DECL_FUNCTION && d->u.function.paramCount == 2;
  }
  TEST_ASSERT_INT_EQ(count * shapes, declared, "each function has its two parameters");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

static void testMany(void) {
  checkMany("functions used and not defined", "", "static int f#(void); int g# = f#();\n", "");
  checkMany(
      "uses of one", "static int f(void); void g(void) {\n", "(void)sizeof(int[f()]);\n", "}\n");
  checkMany(
      "redeclarations of one that is used",
      "static int f(void); int (*p)(void) = f;\n",
      "static inline int f(void);\n",
      "");
  checkMany(
      "wrong names of another function", "", "int f(void) __attribute__((weakref(\"g\")));\n", "");
  checkMany(
      "names of another function",
      "",
      "static int f#(void) __attribute__((weakref(\"g\"), section(\"s\")));\n",
      "");
  checkMany(
      "redeclarations with `nonnull`",
      "",
      "void f(int * __attribute__((nonnull)), ...) __attribute__((nonnull(1, 1#)));\n",
      "");
  checkMany(
      "objects with attributes",
      "void done(int *); void f(void) {\n",
      "int a# __attribute__((cleanup(done), unused, aligned(8)));\n",
      "}\n");
  TEST_PASS();
}

int test_sema_attr_main(void) {
  testFunctionMarks();
  testCallAttrs();
  testTagMark();
  testBuiltinMarks();
  testUndeclaredBuiltinMarks();
  testNoreturnTypes();
  testCleanup();
  testUsed();
  testEntityDefinition();
  testAliasDefinition();
  testKeptAttrs();
  testKeptSection();
  testRejected();
  testUnnamedParameters();
  testMany();
  return 0;
}
