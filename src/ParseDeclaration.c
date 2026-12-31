/// \file ParseDeclaration.c
/// The parser of a declaration (C11 6.7): its specifiers, then each of its declarators with its
/// asm label, attributes and initializer (an assignment-expression or a brace-enclosed list, see
/// ParseInit.c), and Clang 18's recovery after a declarator (its ParseDeclGroup()).

#include "ParserInternal.h"

#include "SemaTag.h"

#include <assert.h>
#include <string.h>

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
/// \return whether the current token, after a comma, might start a declarator (Clang's
/// MightBeDeclarator()): `*`, `(`, `^`, `...`, `__attribute__`, or an identifier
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

void Parser_parseExtraSemi(Parser *p, const char *place) {
  SMLoc loc = Parser_consume(p).start;
  while (Parser_kind(p) == TOK_SEMI && !(Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START))
    Parser_consume(p);
  SourceMgr_reportWarning(p->sm_, loc, WARN_EXTRA_SEMI, "extra ';' %s", place);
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
/// \return the declaration, or NULL after an error in the asm label.
static Decl *parseDeclarationAfterDeclarator(Parser *p, const DeclSpec *ds, Declarator *d) {
  if (Parser_keyword(p) == KW___asm__ && !Parser_parseAsmLabel(p, d))
    return NULL;
  Parser_parseDeclaratorAttributes(p, d, false);
  d->hasInitializer = Parser_kind(p) == TOK_EQ;
  Decl *decl = Sema_actOnDeclarator(p->sema_, ds, d, DEF_NONE);
  if (Parser_tryConsume(p, TOK_EQ)) {
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    // An initializer is evaluated, unlike the constant expressions of declarations; the compound
    // literals in it belong to the object.
    EvalContext around = Sema_enterContext(p->sema_, EVAL_PLACE_INITIALIZER);
    Decl *owner = Sema_setInitOwner(p->sema_, decl);
    // The initializer of an object that outlives the function, and the values sema computes from
    // it, are kept; those of a constant one too, which others may be made of.
    bool kept =
        decl->duration != STORAGE_AUTOMATIC || QualType_hasElementQual(decl->type, QUAL_CONST);
    BumpAlloc *saved = Sema_setArena(p->sema_, kept ? p->sema_->alloc : p->sema_->cur);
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
      // As Clang: the rest of the initializer, up to the `,` or `;` after it, or the `)` of a
      // `for`.
      Parser_skipUntil(
          p,
          TOK_COMMA,
          d->context == DECLARATOR_FOR ? TOK_RPAREN : 0,
          PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
      Sema_actOnInitializerError(p->sema_, decl);
    }
  } else {
    Sema_actOnUninitializedDecl(p->sema_, decl);
  }
  Sema_finishObject(p->sema_, decl);
  return decl;
}

/// Declare and parse what follows a declarator (see parseDeclarationAfterDeclarator()), and add the
/// declaration to those of its group.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator, named.
/// \param group Whether the group is kept.
/// \param uses What the declaration uses.
/// \return false after an error in the asm label.
static bool
parseGroupMember(Parser *p, const DeclSpec *ds, Declarator *d, bool group, DeclUses *uses) {
  Decl *decl = parseDeclarationAfterDeclarator(p, ds, d);
  Sema_giveDeclUses(p->sema_, uses, decl);
  if (decl && group)
    ParserStack_push(&p->groupDecls_, &decl, sizeof(decl));
  return decl != NULL;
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
  Parser_parseDeclaratorAttributes(p, d, true);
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

/// Parse a function definition, or report what follows the declarator of a function that neither
/// ends it nor starts a definition (see Parser_parseDeclaration()).
///
/// \param p The parser.
/// \param context Where the declaration is.
/// \param ds The specifiers.
/// \param d The declarator, of a function.
/// \param uses What the declaration uses.
/// \return whether the declaration ends there; if not, it goes on as one without a body.
static bool parseFunctionRest(
    Parser *p,
    DeclaratorContext context,
    DeclSpec *ds,
    Declarator *d,
    DeclUses *uses) {
  Parser_parseDeclaratorAttributes(p, d, true);
  if (Parser_keyword(p) == KW__Noreturn)
    misplacedNoreturn(p, ds, d);
  const CToken *tok = Parser_tok(p);
  if (isDeclarationAfterDeclarator(tok))
    return false;
  if (context != DECLARATOR_FILE) {
    if (tok->kind != TOK_LBRACE)
      return false;
    SourceMgr_reportError(p->sm_, tok->range.start, "function definition is not allowed here");
    Parser_skipMalformedDecl(p);
    return true;
  }
  // As in Clang a `:` starts a definition, where C++ has the initializers of a constructor; not
  // after an identifier list.
  bool isSpecifier = Parser_isDeclarationSpecifier(p, tok);
  Parser_useTypeName(p, tok);
  bool startsRest = d->chunks[0].u.function.identList ? isSpecifier : tok->kind == TOK_COLON;
  if (tok->kind == TOK_LBRACE || startsRest) {
    Parser_parseFunctionDefinition(p, ds, d, uses);
    return true;
  }
  // A declaration specifier is a missing `;`, reported below.
  if (isSpecifier)
    return false;
  Parser_errorExpected(p, "function body after function declarator");
  Parser_skipUntil(p, TOK_SEMI, 0, 0);
  return true;
}

/// Parse the declarators of a declaration, to its `;` (see Parser_parseDeclaration()).
///
/// \param p The parser.
/// \param context Where the declaration is.
/// \param ds The specifiers.
/// \param uses What the declaration uses.
static void parseDeclarators(Parser *p, DeclaratorContext context, DeclSpec *ds, DeclUses *uses) {
  Declarator d;
  Sema_startDeclaratorUses(p->sema_, uses);
  size_t base = Parser_parseDeclarator(p, ds, &d, context);
  Parser_finishDeclarator(p, &d, base);
  if (!d.ident) {
    Parser_popChunks(p, base);
    Parser_skipMalformedDecl(p);
    return;
  }
  if (d.chunkCount && d.chunks[0].kind == CHUNK_FUNCTION &&
      parseFunctionRest(p, context, ds, &d, uses)) {
    Parser_popChunks(p, base);
    return;
  }
  bool group = context != DECLARATOR_FILE;
  bool declared = parseGroupMember(p, ds, &d, group, uses);
  Parser_popChunks(p, base);
  // After an error in its asm label, Clang gives up the declaration where it stands: the `;`
  // is left for the next one.
  if (!declared)
    return;
  // Not by `__auto_type`: the declarators after the first are parsed as if it were known.
  bool canSpoil = !ds->isAutoType;
  bool spoiled = canSpoil && (d.invalid || ds->type == TST_ERROR);
  bool semiExpected = context != DECLARATOR_FOR;
  while (Parser_kind(p) == TOK_COMMA) {
    SMLoc commaLoc = Parser_consume(p).start;
    if (semiExpected && (Parser_tok(p)->flags & CTOKEN_FLAG_LINE_START) && !mightBeDeclarator(p)) {
      SourceMgr_reportError(p->sm_, commaLoc, "expected ';' at end of declaration");
      semiExpected = false;
      break;
    }
    // Attributes before a later declarator are its own.
    AttrList attrs;
    AttrList_init(&attrs);
    Parser_parseAttributes(p, &attrs, 0);
    base = Parser_parseDeclarator(p, ds, &d, context);
    Parser_finishDeclarator(p, &d, base);
    d.attrs = attrs;
    d.attrBatches = d.leadingAttrs = attrs.first != NULL;
    if (!spoiled && !d.invalid && d.ident)
      parseGroupMember(p, ds, &d, group, uses);
    spoiled = spoiled || (canSpoil && d.invalid);
    Parser_popChunks(p, base);
  }
  const char *message = context == DECLARATOR_FILE ? "expected ';' after top level declarator"
                                                   : "expected ';' at end of declaration";
  if (!semiExpected || Parser_expectSemi(p, message))
    return;
  // As in Clang, the type of a declaration after a missing `;` is a use in this one, where it is
  // dropped.
  Parser_useTypeName(p, Parser_tok(p));
  if (!Parser_isDeclarationSpecifier(p, Parser_tok(p)))
    Parser_skipMalformedDecl(p);
}

void Parser_parseDeclaration(
    Parser *p,
    DeclaratorContext context,
    AttrList *leading,
    SMRange leadingRange,
    DeclGroup *out) {
  assert((context == DECLARATOR_FILE) == !out && "the file scope keeps its declarations");
  // Clang looks a typedef name at the start of a statement, or of a `for`, up before it knows that
  // a declaration starts there: its use is one of the function.
  if (context != DECLARATOR_FILE)
    Parser_useTypeName(p, Parser_tok(p));
  DeclUses uses = Sema_openDeclUses(p->sema_);
  DeclSpec ds;
  DeclSpec_init(&ds, Parser_tokLoc(p));
  if (leading->first) {
    DeclSpec_addAttributes(&ds, leading, leadingRange);
    // As in Clang the declaration starts at its attributes only at file scope.
    if (context != DECLARATOR_FILE)
      ds.range.start = Parser_tokLoc(p);
  }
  Parser_parseDeclarationSpecifiers(p, &ds, context);
  if (ds.tagDefinition && missingSemiAfterTagDefinition(p, &ds))
    Parser_parseDeclarationSpecifiers(p, &ds, context);
  Sema_finishDeclSpec(p->sema_, &ds);
  size_t first = ParserStack_count(&p->groupDecls_, sizeof(Decl *));
  if (out && ds.tagDecl && ds.tagIsNew)
    ParserStack_push(&p->groupDecls_, &ds.tagDecl, sizeof(Decl *));
  if (Parser_kind(p) == TOK_SEMI) {
    if (context != DECLARATOR_FOR)
      Parser_consume(p);
    Sema_giveDeclUses(p->sema_, &uses, Sema_actOnNoDeclarators(p->sema_, &ds));
  } else {
    parseDeclarators(p, context, &ds, &uses);
  }
  Sema_closeDeclUses(p->sema_, &uses);
  if (!out)
    return;
  size_t count = ParserStack_count(&p->groupDecls_, sizeof(Decl *)) - first;
  *out = (DeclGroup){NULL, count};
  if (count) {
    out->decls = BumpAlloc_alloc(p->sema_->cur, count * sizeof(Decl *));
    memcpy(out->decls, (Decl **)p->groupDecls_.data + first, count * sizeof(Decl *));
  }
  ParserStack_truncate(&p->groupDecls_, first, sizeof(Decl *));
}
