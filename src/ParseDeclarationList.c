/// \file ParseDeclarationList.c
/// The parser of the declaration list of a function definition with an identifier list (C11
/// 6.9.1p6), `int f(a, b) int a; char *b; { ... }`. The identifier list is ParseDeclarator.c's, the
/// definition ParseExternal.c's.

#include "ParserInternal.h"

#include <assert.h>

/// Drop the storage classes of a declaration of the list that a parameter cannot have (C11
/// 6.9.1p6), with one error for all of them.
///
/// \param p The parser.
/// \param ds The specifiers.
static void checkStorageClass(Parser *p, DeclSpec *ds) {
  bool wrongClass = ds->storageClass != SC_NONE && ds->storageClass != SC_REGISTER;
  if (!wrongClass && !ds->threadLocal)
    return;
  SourceMgr_reportError(
      p->sm_,
      wrongClass ? ds->storageLoc : ds->threadLoc,
      "invalid storage class specifier in function declarator");
  ds->storageClass = SC_NONE;
  ds->threadLocal = false;
}

/// Parse the declarators of a declaration of the list, each with its attributes, and declare the
/// parameters. As in Clang the parameters after an invalid declarator are invalid too.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param c The function derivation.
/// \param next See Sema_actOnListedParam().
static void parseListedDeclarators(Parser *p, const DeclSpec *ds, DeclChunk *c, size_t *next) {
  bool spoiled = false;
  do {
    Declarator d;
    size_t base = Parser_parseDeclarator(p, &d, DECLARATOR_LISTED_PARAM);
    d.invalid = d.invalid || spoiled;
    Parser_parseDeclaratorAttributes(p, &d);
    Parser_finishDeclarator(p, &d, base);
    Sema_actOnListedParam(p->sema_, ds, &d, c, next);
    spoiled = d.invalid;
    Parser_popChunks(p, base);
  } while (Parser_tryConsume(p, TOK_COMMA));
}

/// Parse one declaration of the list, the current token being its first specifier.
///
/// \param p The parser.
/// \param c The function derivation.
/// \param next See Sema_actOnListedParam().
/// \return false if the list ends there: at the body, after an error.
static bool parseListedDeclaration(Parser *p, DeclChunk *c, size_t *next) {
  DeclSpec ds;
  DeclSpec_init(&ds, Parser_tokLoc(p));
  Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_LISTED_PARAM);
  Sema_finishDeclSpec(p->sema_, &ds);
  if (Parser_tryConsume(p, TOK_SEMI)) {
    SourceMgr_reportError(
        p->sm_, ds.range.start, "declaration does not declare a parameter");
    return true;
  }
  checkStorageClass(p, &ds);
  parseListedDeclarators(p, &ds, c, next);
  if (Parser_expectSemi(p, "expected ';' at end of declaration"))
    return true;
  Parser_skipUntil(p, TOK_LBRACE, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  return Parser_tryConsume(p, TOK_SEMI);
}

void Parser_parseDeclarationList(Parser *p, DeclChunk *c) {
  assert(c->u.function.identList && "an identifier list");
  Sema_startListedParams(p->sema_, c);
  Sema_pushScope(p->sema_, SCOPE_PROTOTYPE);
  ++p->prototypeDepth_;
  size_t next = 0;
  bool more = true;
  while (more && Parser_isDeclarationSpecifier(p, Parser_tok(p)))
    more = parseListedDeclaration(p, c, &next);
  Sema_finishListedParams(p->sema_, c);
  --p->prototypeDepth_;
  Parser_keepVisible(p, c);
  Sema_popScope(p->sema_);
}
