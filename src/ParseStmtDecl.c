/// \file ParseStmtDecl.c
/// The declarations among the statements of a block (C11 6.8.2), what may start with an attribute
/// or with `__extension__`, and Clang 18's corrections of the name a statement starts with.

#include "ParseStmtInternal.h"

Stmt *Parser_declStmt(Parser *p, SMRange range, const DeclGroup *group, unsigned errors) {
  if (!group->count)
    return NULL;
  Stmt *s = Stmt_create(p->sema_->cur, STMT_DECL, range);
  s->u.decl.decls = group->decls;
  s->u.decl.count = group->count;
  s->hasError = SourceMgr_getErrorCount(p->sm_) != errors;
  return s;
}

COMPILER_NEVER_INLINE Stmt *
Parser_parseBlockDeclaration(Parser *p, SMLoc start, AttrList *leading, SMRange leadingRange) {
  DeclGroup group = {NULL, 0};
  unsigned errors = SourceMgr_getErrorCount(p->sm_);
  if (Parser_keyword(p) == KW__Static_assert) {
    // Also a list without an attribute in it.
    if (leadingRange.start)
      SourceMgr_reportError(p->sm_, leadingRange.start, "an attribute list cannot appear here");
    Decl *d = Parser_parseStaticAssert(p);
    if (d) {
      group.decls = BumpAlloc_alloc(p->sema_->cur, sizeof(Decl *));
      group.decls[0] = d;
      group.count = 1;
    }
  } else {
    Parser_parseDeclaration(p, DECLARATOR_BLOCK, leading, leadingRange, &group);
  }
  return Parser_declStmt(p, (SMRange){start, p->prevEnd_}, &group, errors);
}

COMPILER_NEVER_INLINE bool Parser_parseExtension(Parser *p, Stmt **stmt) {
  const CToken *next = Parser_peekNext(p);
  while (next->kind == CTOK_KEYWORD && next->u.ident->canonical == KW___extension__) {
    Parser_consume(p);
    next = Parser_peekNext(p);
  }
  if (!Parser_isDeclarationSpecifier(p, next))
    return Parser_parseExprStatement(p, STMT_PLACE_ITEM, stmt);
  Parser_consume(p);
  // As in Clang, the token after it is read before the extensions are silenced, and that after the
  // declaration while they are; the declaration starts there.
  SMLoc start = Parser_tokLoc(p);
  SourceMgr_pushExtensionsSilenced(p->sm_);
  AttrList none;
  AttrList_init(&none);
  *stmt = Parser_parseBlockDeclaration(p, start, &none, (SMRange){NULL, NULL});
  Parser_tok(p);
  SourceMgr_popExtensionsSilenced(p->sm_);
  return true;
}

/// \param attrs Attributes.
/// \return whether there are some, and Clang has each for statements.
static bool areStmtAttrs(const AttrList *attrs) {
  for (const Attr *a = attrs->first; a; a = a->next) {
    if (!a->info || !(Attr_subjects(a->info)->on & ATTR_ON_STATEMENTS))
      return false;
  }
  return attrs->first != NULL;
}

/// \param p The parser, after attributes in a block.
/// \return whether a statement of a keyword or a block starts at the current token, which the
///   attributes are then on.
static bool isAttributedStatement(Parser *p) {
  switch (Parser_kind(p)) {
  case TOK_LBRACE:
  case TOK_SEMI:
    return true;
  case CTOK_KEYWORD:
    switch (Parser_keyword(p)) {
    case KW_if:
    case KW_while:
    case KW_for:
    case KW_do:
    case KW_return:
    case KW_break:
    case KW_continue:
    case KW_switch:
    case KW_goto:
    case KW___asm__:
    case KW_case:
    case KW_default:
      return true;
    default:
      return false;
    }
  default:
    return false;
  }
}

/// \param p The parser, at an identifier after attributes, where a declaration is parsed.
/// \return whether it names something that is no type, and so cannot start one: the declaration is
///   then Clang's `expected identifier or '('` at it. As in Clang a function that is called is
///   declared first, with the diagnostics of a call.
static bool namesNoType(Parser *p) {
  Ident *id = Parser_tok(p)->u.ident;
  if (Scope_lookup(id, NS_ORDINARY))
    return true;
  bool called = Parser_peekNext(p)->kind == TOK_LPAREN;
  if (!called && Sema_isUndeclared(id))
    return false;
  IdentifierContext ctx = {.called = called};
  const char *replacement;
  Sema_actOnIdentifier(p->sema_, id, Parser_tok(p)->range, &ctx, &replacement);
  return true;
}

COMPILER_NEVER_INLINE bool Parser_parseAttributed(Parser *p, StmtPlace place, Stmt **stmt) {
  AttrList attrs;
  AttrList_init(&attrs);
  SMRange range = {Parser_tokLoc(p), NULL};
  Parser_parseAttributes(p, &attrs, 0);
  range.end = p->prevEnd_;
  if (Parser_kind(p) == TOK_IDENT && Parser_peekNext(p)->kind == TOK_COLON) {
    Parser_parseLabel(p, place, &attrs);
    return false;
  }
  if (!isAttributedStatement(p)) {
    bool declares = Parser_isDeclarationSpecifier(p, Parser_tok(p));
    // A declaration is not a statement: this reports it.
    if (declares && place == STMT_PLACE_PART)
      return Parser_parseExprStatement(p, place, stmt);
    if (declares || !areStmtAttrs(&attrs)) {
      if (Parser_kind(p) == TOK_IDENT && namesNoType(p))
        p->notName_ = Parser_tokLoc(p);
      *stmt = Parser_parseBlockDeclaration(p, range.start, &attrs, range);
      p->notName_ = NULL;
      return true;
    }
  }
  if (Parser_keyword(p) == KW___asm__) {
    SourceMgr_reportError(p->sm_, range.start, "an attribute list cannot appear here");
    return Parser_parseStatement(p, place, stmt);
  }
  Stmt *s = Stmt_create(p->sema_->cur, STMT_ATTRIBUTED, range);
  s->u.attributed.attrs = attrs.first;
  s->u.attributed.callsBefore = p->sema_->function->callCount;
  Parser_pushLabel(p, PENDING_ATTRIBUTED, place, s, NULL);
  return false;
}

COMPILER_NEVER_INLINE void Parser_correctFirstName(Parser *p, StmtPlace place) {
  const Ident *id = Parser_tok(p)->u.ident;
  // The name of a declaration with an error makes no reference, but as the first of a statement
  // Clang has looked at it before.
  const Decl *d = Scope_lookup(id, NS_ORDINARY);
  if (d && d->invalid && Parser_peekNext(p)->kind != TOK_COLON) {
    if (d->kind == DECL_TYPEDEF)
      Parser_useTypeName(p, Parser_tok(p));
    else
      Sema_checkAvailability(p->sema_, d, Parser_tokLoc(p));
  }
  if (!Sema_isUndeclared(id) && !Scope_lookup(id, NS_TAG))
    return;
  StatementNameContext ctx = {
      Parser_peekNext(p)->kind,
      place != STMT_PLACE_PART,
      p->stmtContext_.breakTarget != NULL,
      p->stmtContext_.continueTarget != NULL,
      p->stmtContext_.switchTarget != NULL};
  if (ctx.next == TOK_COLON || ctx.next == TOK_LPAREN)
    return;
  SMRange range = Parser_tok(p)->range;
  const char *word;
  switch (Sema_correctStatementName(p->sema_, id, range, &ctx, &word)) {
  case STATEMENT_NAME_KEPT:
    return;
  case STATEMENT_NAME_REPLACED:
    Parser_consume(p);
    Parser_synthesizeWord(p, word, range);
    // What it is now may hide a tag.
    if (Parser_kind(p) == TOK_IDENT)
      Parser_correctFirstName(p, place);
    return;
  case STATEMENT_NAME_TAG:
    p->usedTypeName_ = range.start;
    Parser_synthesizeWord(p, word, range);
    return;
  case STATEMENT_NAME_DROPPED:
    Parser_consume(p);
    return;
  }
}
