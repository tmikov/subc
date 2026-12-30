/// \file test_sema_decl.c
/// Unit tests for what file-scope declarations become after their checks, through the parser:
/// the specifiers each kind drops or keeps, whether a declaration is invalid, a definition, linked
/// to an earlier one, the `_Alignas` it inherits, the parameters a redefinition leaves unnamed,
/// the effect of an initializer, and `_Static_assert` recorded. The expected
/// states are those of Clang 18's AST (`-Xclang -ast-dump`), and the diagnostics Clang's.

#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// \param f The fixture, parsed.
/// \param name An identifier.
/// \return the last declaration of \p name at file scope, visible or not; NULL if there is none.
static Decl *lastDecl(ParserFixture *f, const char *name) {
  const Scopes *scopes = &f->sema.scopes;
  for (size_t i = Scope_fileDeclCount(scopes); i-- > 0;) {
    Decl *d = Scope_fileDecl(scopes, i);
    if (d->ident && strcmp(Decl_name(d), name) == 0)
      return d;
  }
  return NULL;
}

/// A declaration and the state of the last declaration of a name it declares.
typedef struct StateRow {
  /// The source.
  const char *src;
  /// The name.
  const char *name;
  /// The type of its last declaration, as QualType_print() spells it.
  const char *type;
  /// Whether it is invalid.
  bool invalid;
  /// Whether it is a definition (DEF_*).
  DefKind definition;
  /// Its storage class bits (SC_*).
  unsigned storage;
  /// Whether it is `inline`.
  bool isInline;
  /// Whether it is `_Noreturn`.
  bool noreturn;
  /// Whether it is linked to an earlier declaration.
  bool linked;
  /// The diagnostics, as ParserFixture_expectDiags() describes them.
  const char *diags;
} StateRow;

/// The specifiers each kind of declaration keeps or drops, invalid declarations, definitions and
/// initializers.
static void testStates(void) {
  static const StateRow rows[] = {
      {"auto int a;",
       "a",
       "int",
       true,
       DEF_TENTATIVE,
       SC_AUTO,
       false,
       false,
       false,
       "error 1:10 illegal storage class on file-scoped variable"},
      {"register int g(void);",
       "g",
       "int (void)",
       true,
       DEF_NONE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 illegal storage class on function"},
      {"inline int a;",
       "a",
       "int",
       false,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 'inline' can only appear on functions"},
      {"_Noreturn int b;",
       "b",
       "int",
       false,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 '_Noreturn' can only appear on functions"},
      {"typedef inline int T;",
       "T",
       "T",
       false,
       DEF_NONE,
       SC_TYPEDEF,
       false,
       false,
       false,
       "error 1:9 'inline' can only appear on functions"},
      {"_Thread_local void k(void);",
       "k",
       "void (void)",
       false,
       DEF_NONE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 '_Thread_local' is only allowed on variable declarations"},
      {"void f(void) _Noreturn;",
       "f",
       "void (void)",
       false,
       DEF_NONE,
       SC_NONE,
       false,
       true,
       false,
       "error 1:14 '_Noreturn' keyword must precede function declarator"},
      {"inline _Noreturn int main(void) { return 0; }",
       "main",
       "int (void)",
       false,
       DEF_FULL,
       SC_NONE,
       true,
       true,
       false,
       "error 1:1 'main' is not allowed to be declared inline / warning 1:8 'main' is not allowed "
       "to be declared _Noreturn / note 1:8 remove '_Noreturn' / "
       "warning 1:35 function 'main' declared 'noreturn' should not return"},
      {"void a;",
       "a",
       "void",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:6 variable has incomplete type 'void'"},
      {"extern void b;", "b", "void", false, DEF_NONE, SC_EXTERN, false, false, false, ""},
      {"int x; void x;",
       "x",
       "void",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:13 variable has incomplete type 'void'"},
      {"int a = 1; int a = 2;",
       "a",
       "int",
       true,
       DEF_NONE,
       SC_NONE,
       false,
       false,
       true,
       "error 1:16 redefinition of 'a' / note 1:5 previous definition is here"},
      {"int x; int x = 1;", "x", "int", false, DEF_FULL, SC_NONE, false, false, true, ""},
      {"extern int e = 1;",
       "e",
       "int",
       false,
       DEF_FULL,
       SC_EXTERN,
       false,
       false,
       false,
       "warning 1:12 'extern' variable has an initializer"},
      {"unknown_t x = 1;",
       "x",
       "int",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 unknown type name 'unknown_t'"},
      {"typedef int T = 1;",
       "T",
       "T",
       true,
       DEF_NONE,
       SC_TYPEDEF,
       false,
       false,
       false,
       "error 1:13 illegal initializer (only variables can be initialized)"},
      {"restrict int n;",
       "n",
       "int",
       false,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:1 restrict requires a pointer or reference ('int' is invalid)"},
      {"typedef void F(void); const F f;",
       "f",
       "F",
       false,
       DEF_NONE,
       SC_NONE,
       false,
       false,
       false,
       "warning 1:23 'const' qualifier on function type 'F' (aka 'void (void)') has unspecified "
       "behavior"},
      {"int (* restrict p)[3];",
       "p",
       "int (*restrict)[3]",
       false,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       ""},
      {"void (* restrict p)(void);",
       "p",
       "void (*)(void)",
       false,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:7 pointer to function type 'void (void)' may not be 'restrict' qualified"},
      {"int a[static 3];",
       "a",
       "int[3]",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:6 'static' used in array declarator outside of function prototype"},
      {"int a[*];",
       "a",
       "int[]",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:6 star modifier used outside of function prototype"},
      {"char a[1ULL << 61];",
       "a",
       "int",
       true,
       DEF_TENTATIVE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:8 array is too large (2305843009213693952 elements)"},
      {"void f(void x);",
       "f",
       "void (int)",
       false,
       DEF_NONE,
       SC_NONE,
       false,
       false,
       false,
       "error 1:13 argument may not have 'void' type"},
      {"static int s; extern int s;",
       "s",
       "int",
       false,
       DEF_NONE,
       SC_EXTERN,
       false,
       false,
       true,
       ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const StateRow *row = &rows[i];
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", row->src);
    ParserFixture_parse(&f);
    printf("  row: %s\n", row->src);
    ParserFixture_expectDiags(&f, row->diags);
    const Decl *d = lastDecl(&f, row->name);
    TEST_ASSERT(d, "the name is declared");
    ParserFixture_expectTypeSpelled(d->type, row->type);
    TEST_ASSERT(d->invalid == row->invalid, "invalid as in Clang");
    TEST_ASSERT(d->definition == row->definition, "a definition as in Clang");
    TEST_ASSERT(d->storage == row->storage, "the storage class Clang keeps");
    TEST_ASSERT(d->isInline == row->isInline, "inline as in Clang");
    TEST_ASSERT(d->noreturn == row->noreturn, "_Noreturn as in Clang");
    TEST_ASSERT((d->prev != NULL) == row->linked, "linked as in Clang");
    ParserFixture_done(&f);
  }
}

/// A parameter named twice is left unnamed and invalid, and so is its function; `_Alignas` is
/// inherited by a redeclaration without one; a `_Static_assert` is recorded.
static void testOther(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "void f(int a, int a);\n"
      "_Alignas(8) extern int g; extern int g;\n"
      "_Static_assert(1, \"m\");\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f, "error 1:19 redefinition of parameter 'a' / note 1:12 previous declaration is here");
  const Decl *fn = lastDecl(&f, "f");
  TEST_ASSERT(fn->invalid && fn->u.function.paramCount == 2, "f is invalid, with two parameters");
  const Decl *second = fn->u.function.params[1];
  TEST_ASSERT(!second->ident && second->invalid, "the second is unnamed and invalid");
  TEST_ASSERT(fn->u.function.params[0]->ident && !fn->u.function.params[0]->invalid, "a is kept");
  const Decl *g = lastDecl(&f, "g");
  TEST_ASSERT(g->prev && g->hasAlignAs && !g->ownAlignAs && g->alignAs == 8, "g inherits 8");
  const Scopes *scopes = &f.sema.scopes;
  const Decl *last = Scope_fileDecl(scopes, Scope_fileDeclCount(scopes) - 1);
  TEST_ASSERT(last->kind == DECL_STATIC_ASSERT && !last->invalid, "the assertion is recorded");
  ParserFixture_done(&f);
}

/// \param f The fixture, parsed.
/// \param name A tag.
/// \return the visible declaration of the tag \p name.
static Decl *lookupTag(ParserFixture *f, const char *name) {
  const UniqString *s = StringTable_getString(&f->pp.idents, StringRef_fromCString(name));
  return Scope_lookup(IdentTable_get(&f->idents, s), NS_TAG);
}

/// \param d A declaration.
/// \param kind The kind it must have.
/// \param name Its name, or NULL for an unnamed one.
/// \return whether \p d is of \p kind and named \p name.
static bool isDecl(const Decl *d, DeclKind kind, const char *name) {
  if (d->kind != kind)
    return false;
  return name ? d->ident && strcmp(Decl_name(d), name) == 0 : !d->ident;
}

/// The children of a tag's definition, in order, as in Clang 18's AST: a record's members
/// (anonymous ones and invalid ones included), the tags declared in them, its `_Static_assert`s;
/// an enumeration's constants, one declared in a prototype included, a dropped one left out.
static void testTagChildren(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "struct A {\n"
      "  int a;\n"
      "  struct B { int b; } bb;\n"
      "  _Static_assert(1, \"m\");\n"
      "  struct { int c; };\n"
      "  enum E { X, Y, X } e;\n"
      "  struct Inc i;\n"
      "};\n"
      "void f(enum P { Q, R } p);\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 6:18 redefinition of enumerator 'X' / note 6:12 previous definition is here / "
      "error 7:14 field has incomplete type 'struct Inc' / note 7:10 forward declaration of "
      "'struct Inc' / "
      "warning 9:13 declaration of 'enum P' will not be visible outside of this function");
  const Decl *a = lookupTag(&f, "A");
  TEST_ASSERT(a->definition == DEF_FULL && a->u.tag.childCount == 10, "A has 10 children");
  Decl *const *c = a->u.tag.children;
  TEST_ASSERT(isDecl(c[0], DECL_FIELD, "a"), "a");
  TEST_ASSERT(isDecl(c[1], DECL_TAG, "B") && c[1] == lookupTag(&f, "B"), "the tag B");
  TEST_ASSERT(isDecl(c[2], DECL_FIELD, "bb"), "bb");
  TEST_ASSERT(isDecl(c[3], DECL_STATIC_ASSERT, NULL), "the assertion");
  TEST_ASSERT(isDecl(c[4], DECL_TAG, NULL) && isDecl(c[5], DECL_FIELD, NULL), "anonymous");
  TEST_ASSERT(isDecl(c[6], DECL_TAG, "E") && isDecl(c[7], DECL_FIELD, "e"), "E and e");
  TEST_ASSERT(isDecl(c[8], DECL_TAG, "Inc"), "the tag Inc, declared there");
  TEST_ASSERT(isDecl(c[9], DECL_FIELD, "i") && c[9]->invalid, "the invalid member");
  const Decl *b = c[1];
  TEST_ASSERT(b->u.tag.childCount == 1 && isDecl(b->u.tag.children[0], DECL_FIELD, "b"), "b");
  const Decl *anon = c[4];
  TEST_ASSERT(anon->u.tag.childCount == 1, "the anonymous structure's member");
  const Decl *e = c[6];
  TEST_ASSERT(e->u.tag.childCount == 2, "the dropped constant left out");
  TEST_ASSERT(
      isDecl(e->u.tag.children[0], DECL_ENUM_CONST, "X") &&
          isDecl(e->u.tag.children[1], DECL_ENUM_CONST, "Y"),
      "X and Y");
  // Declared in a prototype, closed since: reachable through the function's parameter.
  const Decl *fn = lastDecl(&f, "f");
  const Decl *p = TagType_decl(fn->u.function.params[0]->type);
  TEST_ASSERT(p && p->u.tag.childCount == 2, "the constants of P");
  TEST_ASSERT(isDecl(p->u.tag.children[1], DECL_ENUM_CONST, "R"), "R");
  ParserFixture_done(&f);
}

/// The definitions of an entity, kept on its first declaration: the latest, the latest valid
/// one (a redefinition is linked but invalid), the latest tentative one.
static void testDefinitions(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "void f(void);\n"
      "void f(void) {}\n"
      "void f(void) {}\n"
      "int x;\n"
      "extern int x;\n"
      "int x;\n"
      "extern int x;\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f, "error 3:6 redefinition of 'f' / note 2:6 previous definition is here");
  Decl *f3 = lastDecl(&f, "f");
  Decl *f2 = f3->prev;
  const DeclDefs *fd = Decl_defs(f3);
  TEST_ASSERT(f3->invalid && fd->last == f3 && fd->lastValid == f2, "f: the redefinition last");
  Decl *x4 = lastDecl(&f, "x");
  TEST_ASSERT(x4->prev && x4->prev->prev, "x linked");
  const DeclDefs *xd = Decl_defs(x4);
  TEST_ASSERT(!xd->last && xd->lastTentative == x4->prev, "x: the second tentative definition");
  ParserFixture_done(&f);
}

/// A definition made invalid once declared (an incomplete result type) is no longer the latest
/// valid definition of its function.
static void testLateInvalidDefinition(void) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "struct S;\nstruct S f(void) {}\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 2:10 incomplete result type 'struct S' in function definition / "
      "note 1:8 forward declaration of 'struct S'");
  Decl *fn = lastDecl(&f, "f");
  TEST_ASSERT(fn->invalid && Decl_defs(fn)->last == fn, "f is invalid, the last definition");
  TEST_ASSERT(Decl_defs(fn)->lastValid == NULL, "no valid definition");
  ParserFixture_done(&f);
}

/// Sema's state does not depend on what was in its memory: no object owns the compound literals of
/// a declaration before the first initializer.
static void testNoInitOwner(void) {
  ParserFixture f;
  memset(&f, 0xA5, sizeof(f));
  ParserFixture_init(&f, "x86_64-linux-gnu", "enum { A = sizeof((int[]){1, 2}) };\n");
  TEST_ASSERT(!f.sema.initOwner, "no object is initialized");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(!f.sema.initOwner, "still none");
  ParserFixture_done(&f);
}

int test_sema_decl_main(void) {
  testStates();
  testOther();
  testTagChildren();
  testDefinitions();
  testLateInvalidDefinition();
  testNoInitOwner();
  return 0;
}
