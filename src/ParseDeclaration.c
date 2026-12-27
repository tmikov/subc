/// \file ParseDeclaration.c
/// The parser of a declaration (C11 6.7): its specifiers, then each of its declarators with its
/// asm label, attributes and initializer (an assignment-expression or a brace-enclosed list, see
/// ParseInit.c), and Clang 18's recovery after a declarator (its ParseDeclGroup()).

#include "ParserInternal.h"

#include "SemaTag.h"

// ---------------------------------------------------------------------------------------------
// After a declarator

/// \param tok A token.
/// \return whether \p tok after a function declarator makes it a declaration rather than a
///   definition (Clang's isDeclarationAfterDeclarator()): `=`, `,`, `;`, an asm label or GNU
///   attributes.
static bool isDeclarationAfterDeclarator(const CToken *tok) {
  if (tok->kind == CTOK_KEYWORD) {
    Keyword kw = tok->u.ident->canonical;
    return kw == KW___asm__ || kw == KW___attribute__;
  }
  return tok->kind == TOK_EQ || tok->kind == TOK_COMMA || tok->kind == TOK_SEMI;
}

/// \param p The parser.
/// \return whether the current token, after a comma, might start a declarator at file scope
///   (Clang's MightBeDeclarator()): `*`, `(`, `^`, `...`, `__attribute__`, or an identifier
///   followed by a token that can follow the name of a declarator.
static bool mightBeDeclarator(Parser *p) {
  switch (Parser_kind(p)) {
  case TOK_STAR:
  case TOK_LPAREN:
  case TOK_CARET:
  case TOK_DOTDOTDOT:
    return true;
  case CTOK_KEYWORD:
    return Parser_keyword(p) == KW___attribute__;
  case TOK_IDENT: {
    const CToken *next = Parser_peekNext(p);
    switch (next->kind) {
    case TOK_COMMA:
    case TOK_EQ:
    case TOK_EQEQ:
    case TOK_LBRACE:
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LT:
    case TOK_RBRACE:
    case TOK_RPAREN:
    case TOK_RBRACKET:
    case TOK_SEMI:
      return true;
    case CTOK_KEYWORD:
      return next->u.ident->canonical == KW___asm__ || next->u.ident->canonical == KW___attribute__;
    default:
      return false;
    }
  }
  default:
    return false;
  }
}

bool Parser_expectSemi(Parser *p, const char *message) {
  if (Parser_tryConsume(p, TOK_SEMI))
    return true;
  int kind = Parser_kind(p);
  if ((kind == TOK_RPAREN || kind == TOK_RBRACKET) && Parser_peekNext(p)->kind == TOK_SEMI) {
    SourceMgr_reportError(
        p->sm_, Parser_tokLoc(p), "extraneous '%c' before ';'", kind == TOK_RPAREN ? ')' : ']');
    Parser_consume(p);
    Parser_consume(p);
    return true;
  }
  if (kind == TOK_COLON || kind == TOK_COMMA) {
    SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "%s", message);
    Parser_consume(p);
    return true;
  }
  SourceMgr_reportError(p->sm_, p->prevEnd_, "%s", message);
  return false;
}

/// Parse what may follow a declarator that is not a function definition, an asm label then GNU
/// attributes (Clang's ParseAsmAttributesAfterDeclarator()); declare it, and parse its
/// initializer if it has one (Clang's ParseDeclarationAfterDeclaratorAndAttributes()): after an
/// error in it, or a form not supported yet, the tokens up to the next `,` or `;` are skipped.
/// After an error in the asm label, nothing is declared (see Parser_parseAsmLabel()).
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator, named.
/// \return false after an error in the asm label.
static bool parseDeclarationAfterDeclarator(Parser *p, const DeclSpec *ds, Declarator *d) {
  if (Parser_keyword(p) == KW___asm__ && !Parser_parseAsmLabel(p, d))
    return false;
  Parser_parseDeclaratorAttributes(p, d);
  d->hasInitializer = Parser_kind(p) == TOK_EQ;
  Decl *decl = Sema_actOnDeclarator(p->sema_, ds, d, DEF_NONE, NULL);
  if (Parser_tryConsume(p, TOK_EQ)) {
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    // An initializer is evaluated, unlike the constant expressions of declarations; the compound
    // literals in it belong to the object.
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_INITIALIZER);
    Decl *owner = Sema_setInitOwner(p->sema_, decl);
    // Every object at file scope has static storage duration: its initializer, and the values
    // sema computes from it, are kept.
    BumpAlloc *saved = Sema_setArena(p->sema_, p->sema_->alloc);
    Expr *init = NULL;
    InitList *list = NULL;
    if (Parser_kind(p) == TOK_LBRACE)
      list = Parser_parseBraceInitializer(p);
    else
      init = Parser_parseAssignmentExpression(p);
    // An initializer with an undeclared identifier is kept.
    Sema_closeUndeclared(p->sema_, open, NULL);
    if (init || list)
      Sema_actOnInitializer(p->sema_, decl, init, list);
    Sema_setArena(p->sema_, saved);
    Sema_setInitOwner(p->sema_, owner);
    Sema_leaveContext(p->sema_, around);
    if (!init && !list) {
      // As Clang: the rest of the initializer, up to the `,` or `;` after it.
      Parser_skipUntil(p, TOK_COMMA, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
      Sema_actOnInitializerError(p->sema_, decl);
    }
  } else {
    Sema_actOnUninitializedDecl(p->sema_, decl);
  }
  return true;
}

/// After the declarator of a function, `_Noreturn` written there: Clang's error `'_Noreturn'
/// keyword must precede function declarator`, after which the function is `_Noreturn` all the
/// same. GNU attributes after it are the declarator's, parsed before the error is reported.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator.
static void misplacedNoreturn(Parser *p, DeclSpec *ds, Declarator *d) {
  SMLoc loc = Parser_consume(p).start;
  if (!ds->isNoreturn) {
    ds->isNoreturn = true;
    ds->noreturnLoc = loc;
  }
  Parser_parseDeclaratorAttributes(p, d);
  SourceMgr_reportError(p->sm_, loc, "'_Noreturn' keyword must precede function declarator");
}

/// After the specifiers of a declaration that defines a structure, union or enumeration, the
/// tokens that cannot be its declarator, as Clang's DiagnoseMissingSemiAfterTagDefinition()
/// finds them: an identifier followed by an identifier or a `*` (`struct S {...}` then `foo
/// y;`). That is `expected ';' after struct` (union, enum) at the end of its `}`, and the type
/// specifier is forgotten, so that the tokens are parsed as the specifiers of the declaration.
///
/// \param p The parser.
/// \param ds The specifiers, with a tag definition.
/// \return whether the specifiers must be parsed on.
static bool missingSemiAfterTagDefinition(Parser *p, DeclSpec *ds) {
  if (Parser_kind(p) != TOK_IDENT)
    return false;
  int next = Parser_peekNext(p)->kind;
  if (next != TOK_IDENT && next != TOK_STAR && next != TOK_AMP && next != TOK_AMPAMP)
    return false;
  SourceMgr_reportError(p->sm_, ds->tagEnd, "expected ';' after %s", TypeSpecType_name(ds->type));
  DeclSpec_clearTypeSpec(ds);
  return true;
}

void Parser_parseDeclaration(Parser *p, AttrList *leading, SMRange leadingRange) {
  DeclSpec ds;
  DeclSpec_init(&ds, Parser_tokLoc(p));
  if (leading->first)
    DeclSpec_addAttributes(&ds, leading, leadingRange);
  Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_FILE);
  if (ds.tagDefinition && missingSemiAfterTagDefinition(p, &ds))
    Parser_parseDeclarationSpecifiers(p, &ds, DECLARATOR_FILE);
  Sema_finishDeclSpec(p->sema_, &ds);
  if (Parser_kind(p) == TOK_SEMI) {
    Parser_consume(p);
    Sema_actOnNoDeclarators(p->sema_, &ds);
    return;
  }
  Declarator d;
  size_t base = Parser_parseDeclarator(p, &d, DECLARATOR_FILE);
  Parser_finishDeclarator(p, &d, base);
  if (!d.ident) {
    Parser_popChunks(p, base);
    Parser_skipMalformedDecl(p);
    return;
  }
  if (d.chunkCount && d.chunks[0].kind == CHUNK_FUNCTION) {
    Parser_parseDeclaratorAttributes(p, &d);
    if (Parser_keyword(p) == KW__Noreturn)
      misplacedNoreturn(p, &ds, &d);
    const CToken *tok = Parser_tok(p);
    if (!isDeclarationAfterDeclarator(tok)) {
      if (tok->kind == TOK_LBRACE ||
          (d.chunks[0].u.function.identList && Parser_isDeclarationSpecifier(p, tok))) {
        Parser_parseFunctionDefinition(p, &ds, &d);
        Parser_popChunks(p, base);
        return;
      }
      // A declaration specifier is a missing `;`, reported below.
      if (!Parser_isDeclarationSpecifier(p, tok)) {
        Parser_errorExpected(p, "function body after function declarator");
        Parser_popChunks(p, base);
        Parser_skipUntil(p, TOK_SEMI, 0, 0);
        return;
      }
    }
  }
  bool declared = parseDeclarationAfterDeclarator(p, &ds, &d);
  Parser_popChunks(p, base);
  // After an error in its asm label, Clang gives up the declaration where it stands: the `;`
  // is left for the next one.
  if (!declared)
    return;
  bool spoiled = d.invalid || ds.type == TST_ERROR;
  bool semiExpected = true;
  while (Parser_kind(p) == TOK_COMMA) {
    SMLoc commaLoc = Parser_consume(p).start;
    if ((Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START) && !mightBeDeclarator(p)) {
      SourceMgr_reportError(p->sm_, commaLoc, "expected ';' at end of declaration");
      semiExpected = false;
      break;
    }
    // Attributes before a later declarator are its own.
    AttrList attrs;
    AttrList_init(&attrs);
    Parser_parseAttributes(p, &attrs, 0);
    base = Parser_parseDeclarator(p, &d, DECLARATOR_FILE);
    Parser_finishDeclarator(p, &d, base);
    d.attrs = attrs;
    d.attrBatches = d.leadingAttrs = attrs.first != NULL;
    if (!spoiled && !d.invalid && d.ident)
      parseDeclarationAfterDeclarator(p, &ds, &d);
    spoiled = spoiled || d.invalid;
    Parser_popChunks(p, base);
  }
  if (semiExpected && !Parser_expectSemi(p, "expected ';' after top level declarator") &&
      !Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
    Parser_skipMalformedDecl(p);
  }
}
