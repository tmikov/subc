/// \file test_scope.c
/// Unit tests for the scopes: declaring, shadowing in a block and in a prototype scope, popping,
/// the name spaces kept apart, lookups, and the file scope's list of declarations.

#include "Scope.h"

#include "test_common.h"

/// Identifiers and a scope stack.
typedef struct ScopeFixture {
  /// Holds the strings, the records and the declarations.
  BumpAlloc alloc;
  /// The identifiers' strings.
  StringTable strings;
  /// The identifiers' records.
  IdentTable idents;
  /// The stack under test.
  Scopes scopes;
} ScopeFixture;

/// Start a fixture with the file scope open.
///
/// \param f The fixture to initialize.
static void ScopeFixture_init(ScopeFixture *f) {
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  IdentTable_init(&f->idents, &f->strings, &f->alloc);
  Scopes_init(&f->scopes);
  Scope_push(&f->scopes, SCOPE_FILE);
}

/// Free a fixture.
///
/// \param f The fixture.
static void ScopeFixture_done(ScopeFixture *f) {
  Scopes_done(&f->scopes);
  IdentTable_done(&f->idents);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The fixture.
/// \param text A NUL-terminated identifier.
/// \return its record.
static Ident *ident(ScopeFixture *f, const char *text) {
  return IdentTable_get(
      &f->idents, StringTable_getString(&f->strings, StringRef_fromCString(text)));
}

/// \param f The fixture.
/// \param kind The kind.
/// \param text The name, or NULL.
/// \return a new declaration without type or location.
static Decl *decl(ScopeFixture *f, DeclKind kind, const char *text) {
  SMRange none = {NULL, NULL};
  QualType noType = {NULL, 0};
  return Decl_create(&f->alloc, kind, text ? ident(f, text) : NULL, none, none, noType);
}

/// A declaration at file scope is found by both lookups and listed.
static void testDeclare(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x");
  TEST_ASSERT(Scope_currentKind(&f.scopes) == SCOPE_FILE, "the file scope is open");
  Decl *d = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, d, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == d, "x is visible");
  TEST_ASSERT(x->ordinary == d, "x heads its identifier's ordinary chain");
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == d, "x is in the current scope");
  TEST_ASSERT(d->shadowed == NULL, "x hides nothing");
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 1, "one declaration at file scope");
  TEST_ASSERT(Scope_fileDecl(&f.scopes, 0) == d, "x is listed");
  ScopeFixture_done(&f);
}

/// A name nobody declared is found by neither lookup, in any name space.
static void testUndeclared(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *y = ident(&f, "y");
  TEST_ASSERT(Scope_lookup(y, NS_ORDINARY) == NULL, "y is not declared");
  TEST_ASSERT(Scope_lookup(y, NS_TAG) == NULL, "no tag y");
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, y, NS_ORDINARY) == NULL, "not in the current scope");
  Scope_push(&f.scopes, SCOPE_BLOCK);
  TEST_ASSERT(Scope_lookup(y, NS_ORDINARY) == NULL, "y is not declared in a block");
  Scope_pop(&f.scopes);
  ScopeFixture_done(&f);
}

/// A declaration in a block hides the outer one until the block ends; the outer one is visible
/// but not current in the block.
static void testBlockShadowing(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x");
  Decl *outer = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, outer, NS_ORDINARY);

  Scope_push(&f.scopes, SCOPE_BLOCK);
  TEST_ASSERT(Scope_currentKind(&f.scopes) == SCOPE_BLOCK, "a block is open");
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == outer, "the outer x is visible in the block");
  TEST_ASSERT(
      Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == NULL,
      "the outer x is not in the block's scope");
  Decl *inner = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, inner, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == inner, "the inner x hides the outer one");
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == inner, "the inner x is current");
  TEST_ASSERT(inner->shadowed == outer, "the inner x shadows the outer one");

  // A nested block that declares nothing.
  Scope_push(&f.scopes, SCOPE_BLOCK);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == inner, "the inner x is visible deeper");
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == NULL, "but not current");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == inner, "current again");

  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_currentKind(&f.scopes) == SCOPE_FILE, "back at file scope");
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == outer, "popping restores the outer x");
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == outer, "current at file scope");
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 1, "the block's x is not a file declaration");

  // A block that declares a name nobody declared outside: gone after the block.
  Ident *y = ident(&f, "y");
  Scope_push(&f.scopes, SCOPE_BLOCK);
  Scope_declare(&f.scopes, decl(&f, DECL_VAR, "y"), NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(y, NS_ORDINARY) != NULL, "y is visible in its block");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(y, NS_ORDINARY) == NULL, "y is gone after its block");
  ScopeFixture_done(&f);
}

/// A declaration made visible in a scope around the current ones goes with that scope: it is under
/// what the scopes inside have of its name, and theirs go first.
static void testDeclareAround(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x"), *y = ident(&f, "y"), *z = ident(&f, "z");
  Decl *file = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, file, NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_BLOCK);
  Decl *before = decl(&f, DECL_VAR, "y");
  Scope_declare(&f.scopes, before, NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_CONTROL);
  Decl *control = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, control, NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_PROTOTYPE);
  TEST_ASSERT(Scope_firstVisible(&f.scopes) == 3, "three declarations in the scopes around");
  Decl *param = decl(&f, DECL_PARAM, "y");
  Scope_declare(&f.scopes, param, NS_ORDINARY);

  Decl *hidden = decl(&f, DECL_FUNCTION, "x"), *seen = decl(&f, DECL_FUNCTION, "z");
  Scope_declareAround(&f.scopes, hidden, NS_ORDINARY, SCOPE_BLOCK);
  Scope_declareAround(&f.scopes, seen, NS_ORDINARY, SCOPE_BLOCK);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == control, "the inner x hides it");
  TEST_ASSERT(control->shadowed == hidden && hidden->shadowed == file, "between the two others");
  TEST_ASSERT(!Scope_shadowedInScope(control), "x is of another scope");
  TEST_ASSERT(Scope_lookup(z, NS_ORDINARY) == seen, "the one nothing hides is visible");
  TEST_ASSERT(!Scope_lookupCurrent(&f.scopes, z, NS_ORDINARY), "not as the prototype's");
  TEST_ASSERT(Scope_lookupFile(x, NS_ORDINARY) == file, "the one of the file scope, under both");
  TEST_ASSERT(!Scope_lookupFile(z, NS_ORDINARY), "the file scope has none");
  TEST_ASSERT(Scope_firstVisible(&f.scopes) == 5, "the prototype's own begin later");
  TEST_ASSERT(Scope_visible(&f.scopes, 5) == param, "with its parameter");
  Decl *builtin = decl(&f, DECL_FUNCTION, "builtin");
  Scope_declareAround(&f.scopes, builtin, NS_ORDINARY, SCOPE_FILE);
  TEST_ASSERT(Scope_fileDecl(&f.scopes, 1) == builtin, "a declaration of the file scope");
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 2, "and the only new one");

  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(y, NS_ORDINARY) == before, "the parameter is gone");
  TEST_ASSERT(Scope_lookup(z, NS_ORDINARY) == seen, "the function is not");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == hidden, "it is the block's");
  Decl *again = decl(&f, DECL_FUNCTION, "x");
  Scope_declareAround(&f.scopes, again, NS_ORDINARY, SCOPE_BLOCK);
  TEST_ASSERT(Scope_shadowedInScope(again) == hidden, "in the current scope as Scope_declare()");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == file, "both are gone with the block");
  TEST_ASSERT(!Scope_lookup(z, NS_ORDINARY), "and the other one");
  TEST_ASSERT(Scope_lookup(ident(&f, "builtin"), NS_ORDINARY) == builtin, "the builtin stays");
  ScopeFixture_done(&f);
}

/// The tags of a declaration list are recorded apart from the declarations of the file scope, each
/// with the number of those before it, visible and hidden ones, and so are those in the parameters
/// of a type; not those of a declared function, nor any in a block.
static void testListedTags(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  size_t count;
  Scope_listedTags(&f.scopes, &count);
  TEST_ASSERT(count == 0, "no list yet");
  Scope_declare(&f.scopes, decl(&f, DECL_VAR, "v"), NS_ORDINARY);
  Scope_listTag(&f.scopes, decl(&f, DECL_TAG, "A"));
  Decl *visible = decl(&f, DECL_TAG, "S"), *hidden = decl(&f, DECL_TAG, "T");
  Decl *inType = decl(&f, DECL_TAG, "U"), *deep = decl(&f, DECL_TAG, "V");
  Scope_push(&f.scopes, SCOPE_DECLARATION_LIST);
  Scope_declare(&f.scopes, visible, NS_TAG);
  Scope_listTag(&f.scopes, visible);
  Scope_declare(&f.scopes, decl(&f, DECL_PARAM, "a"), NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_TYPE_PROTOTYPE);
  Scope_declare(&f.scopes, inType, NS_TAG);
  Scope_listTag(&f.scopes, inType);
  Scope_pop(&f.scopes);
  Scope_recordHidden(&f.scopes, hidden);
  Scope_listTag(&f.scopes, hidden);
  Scope_pop(&f.scopes);
  Scope_declare(&f.scopes, decl(&f, DECL_FUNCTION, "f"), NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_PROTOTYPE);
  Decl *inFunction = decl(&f, DECL_TAG, "W");
  Scope_listTag(&f.scopes, inFunction);
  Scope_push(&f.scopes, SCOPE_TYPE_PROTOTYPE);
  Scope_listTag(&f.scopes, deep);
  Scope_pop(&f.scopes);
  Scope_pop(&f.scopes);
  Scope_push(&f.scopes, SCOPE_BLOCK);
  Scope_declareAgain(&f.scopes, visible);
  Scope_push(&f.scopes, SCOPE_CONTROL);
  Scope_push(&f.scopes, SCOPE_TYPE_PROTOTYPE);
  Scope_listTag(&f.scopes, decl(&f, DECL_TAG, "X"));
  Scope_pop(&f.scopes);
  Scope_pop(&f.scopes);
  Scope_pop(&f.scopes);
  const ListedTag *listed = Scope_listedTags(&f.scopes, &count);
  TEST_ASSERT(count == 5, "those of the list and of the parameters at file scope");
  TEST_ASSERT(listed[0].decl == visible && listed[1].decl == inType, "in their order");
  TEST_ASSERT(listed[2].decl == hidden && listed[3].decl == inFunction, "a hidden one too");
  TEST_ASSERT(listed[4].decl == deep, "to the last");
  TEST_ASSERT(listed[0].fileDeclsBefore == 1 && listed[2].fileDeclsBefore == 1, "after v");
  TEST_ASSERT(listed[3].fileDeclsBefore == 2, "after f");
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 2, "v and f alone at file scope");
  ScopeFixture_done(&f);
}

/// A parameter in a prototype scope hides a typedef of the same name (`typedef int T; void
/// f(int T);`), until the prototype ends.
static void testPrototypeShadowing(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *t = ident(&f, "T");
  Decl *typedefT = decl(&f, DECL_TYPEDEF, "T");
  Scope_declare(&f.scopes, typedefT, NS_ORDINARY);
  Scope_push(&f.scopes, SCOPE_PROTOTYPE);
  TEST_ASSERT(Scope_currentKind(&f.scopes) == SCOPE_PROTOTYPE, "a prototype scope is open");
  Decl *param = decl(&f, DECL_PARAM, "T");
  Scope_declare(&f.scopes, param, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(t, NS_ORDINARY) == param, "the parameter hides the typedef");
  TEST_ASSERT(param->shadowed == typedefT, "it shadows the typedef");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(t, NS_ORDINARY) == typedefT, "the typedef is visible again");
  ScopeFixture_done(&f);
}

/// Tags and ordinary identifiers are apart: `struct S` and `S` do not hide each other, and
/// popping restores each chain.
static void testNameSpacesApart(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *s = ident(&f, "S");
  Decl *tag = decl(&f, DECL_TAG, "S");
  Scope_declare(&f.scopes, tag, NS_TAG);
  TEST_ASSERT(Scope_lookup(s, NS_TAG) == tag, "the tag S is visible");
  TEST_ASSERT(Scope_lookup(s, NS_ORDINARY) == NULL, "no ordinary S");
  Decl *var = decl(&f, DECL_VAR, "S");
  Scope_declare(&f.scopes, var, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(s, NS_TAG) == tag, "the variable S does not hide the tag");
  TEST_ASSERT(Scope_lookup(s, NS_ORDINARY) == var, "the variable S is visible");
  TEST_ASSERT(var->shadowed == NULL && tag->shadowed == NULL, "neither hides the other");

  Scope_push(&f.scopes, SCOPE_BLOCK);
  Decl *innerTag = decl(&f, DECL_TAG, "S");
  Scope_declare(&f.scopes, innerTag, NS_TAG);
  TEST_ASSERT(Scope_lookup(s, NS_TAG) == innerTag, "the inner tag hides the outer one");
  TEST_ASSERT(Scope_lookup(s, NS_ORDINARY) == var, "the variable is still visible");
  TEST_ASSERT(
      Scope_lookupCurrent(&f.scopes, s, NS_ORDINARY) == NULL, "the variable is not current");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(s, NS_TAG) == tag, "popping restores the outer tag");
  TEST_ASSERT(Scope_lookup(s, NS_ORDINARY) == var, "and leaves the variable");

  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 2, "the tag and the variable at file scope");
  ScopeFixture_done(&f);
}

/// A second declaration of a name in the same scope: lookupCurrent finds the first, which the
/// second then hides; popping a block with both restores the outer one.
static void testRedeclarationInScope(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x");
  Decl *first = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, first, NS_ORDINARY);
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == first, "the redeclaration finds x");
  Decl *second = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, second, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == second, "the second one is visible");
  TEST_ASSERT(second->shadowed == first, "it hides the first one");

  Scope_push(&f.scopes, SCOPE_BLOCK);
  Decl *a = decl(&f, DECL_VAR, "x");
  Decl *b = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, a, NS_ORDINARY);
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, x, NS_ORDINARY) == a, "the block's first x");
  Scope_declare(&f.scopes, b, NS_ORDINARY);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == b, "the block's second x");
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == second, "popping both restores the file's x");
  ScopeFixture_done(&f);
}

/// A hidden declaration is listed at file scope in order but never found; elsewhere it is not
/// recorded.
static void testRecordHidden(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x");
  Decl *visible = decl(&f, DECL_VAR, "x");
  Decl *assertion = decl(&f, DECL_STATIC_ASSERT, NULL);
  Decl *hidden = decl(&f, DECL_VAR, "x");
  Scope_declare(&f.scopes, visible, NS_ORDINARY);
  Scope_recordHidden(&f.scopes, assertion);
  Scope_recordHidden(&f.scopes, hidden);
  TEST_ASSERT(Scope_lookup(x, NS_ORDINARY) == visible, "the hidden x is not found");
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 3, "three file declarations");
  TEST_ASSERT(Scope_fileDecl(&f.scopes, 0) == visible, "in order: the visible x");
  TEST_ASSERT(Scope_fileDecl(&f.scopes, 1) == assertion, "the _Static_assert");
  TEST_ASSERT(Scope_fileDecl(&f.scopes, 2) == hidden, "the hidden x");

  Scope_push(&f.scopes, SCOPE_BLOCK);
  Scope_recordHidden(&f.scopes, decl(&f, DECL_STATIC_ASSERT, NULL));
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_fileDeclCount(&f.scopes) == 3, "a block's hidden declaration is not listed");
  ScopeFixture_done(&f);
}

/// Scopes_done() closes the open scopes, so that no identifier leads to a declaration.
static void testDoneClearsChains(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *x = ident(&f, "x");
  Ident *s = ident(&f, "S");
  Scope_declare(&f.scopes, decl(&f, DECL_VAR, "x"), NS_ORDINARY);
  Scope_declare(&f.scopes, decl(&f, DECL_TAG, "S"), NS_TAG);
  Scope_push(&f.scopes, SCOPE_BLOCK);
  Scope_declare(&f.scopes, decl(&f, DECL_VAR, "x"), NS_ORDINARY);
  Scopes_done(&f.scopes);
  TEST_ASSERT(x->ordinary == NULL, "x leads nowhere");
  TEST_ASSERT(s->tag == NULL, "S leads nowhere");
  // ScopeFixture_done() calls Scopes_done() again on an empty stack, after a new init.
  Scopes_init(&f.scopes);
  ScopeFixture_done(&f);
}

/// A declaration made visible in a scope that is closed since can be made visible again: the
/// parameters of a definition, declared in its prototype, then in the scope of its body.
static void testRedeclareAfterPop(void) {
  ScopeFixture f;
  ScopeFixture_init(&f);
  Ident *a = ident(&f, "a");
  Decl *p = decl(&f, DECL_PARAM, "a");
  Scope_push(&f.scopes, SCOPE_PROTOTYPE);
  Scope_declare(&f.scopes, p, NS_ORDINARY);
  Scope_pop(&f.scopes);
  TEST_ASSERT(Scope_lookup(a, NS_ORDINARY) == NULL, "a has left with its scope");
  Scope_push(&f.scopes, SCOPE_BLOCK);
  Scope_declare(&f.scopes, p, NS_ORDINARY);
  TEST_ASSERT(Scope_lookupCurrent(&f.scopes, a, NS_ORDINARY) == p, "a is visible in the block");
  Scope_pop(&f.scopes);
  ScopeFixture_done(&f);
}

int test_scope_main(void) {
  testDeclare();
  testUndeclared();
  testBlockShadowing();
  testDeclareAround();
  testListedTags();
  testPrototypeShadowing();
  testNameSpacesApart();
  testRedeclarationInScope();
  testRecordHidden();
  testDoneClearsChains();
  testRedeclareAfterPop();
  return 0;
}
