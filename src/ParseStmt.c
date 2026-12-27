/// \file ParseStmt.c
/// The parser of the statements of a function body (C11 6.8), with Clang 18's recovery: the
/// statements that others are in, which it leaves waiting (see ParseBody.c), and the others.

#include "ParseStmtInternal.h"

// ---------------------------------------------------------------------------------------------
// The parts of statements

void Parser_skipStatement(Parser *p, bool takeSemi) {
  Parser_skipUntil(p, TOK_RBRACE, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  if (takeSemi)
    Parser_tryConsume(p, TOK_SEMI);
}

void Parser_finishWithSemi(Parser *p, Stmt *stmt, const char *name) {
  if (Parser_kind(p) != TOK_SEMI && stmt) {
    // A `:` or a `,` in its place is a typo, and is consumed.
    bool typo = Parser_kind(p) == TOK_COLON || Parser_kind(p) == TOK_COMMA;
    SourceMgr_reportError(
        p->sm_, typo ? Parser_tokLoc(p) : p->prevEnd_, "expected ';' after %s statement", name);
    if (typo)
      Parser_consume(p);
    Parser_skipStatement(p, false);
    return;
  }
  Parser_tryConsume(p, TOK_SEMI);
  if (stmt)
    stmt->range.end = p->prevEnd_;
}

/// Report the `(` after the keyword of a statement as missing: Clang's `expected '(' after 'if'`,
/// at the current token.
///
/// \param p The parser.
/// \param name The keyword, as Clang names it.
static void reportMissingParen(Parser *p, const char *name) {
  SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected '(' after '%s'", name);
}

/// Consume the `(` after the keyword of a statement, or report it (see reportMissingParen()).
///
/// \param p The parser.
/// \param name The keyword, as Clang names it.
/// \param br Receives the bracket.
/// \return false if it is missing, or the parse was cut off.
static bool openAfter(Parser *p, const char *name, ParserBracket *br) {
  if (Parser_kind(p) == TOK_LPAREN)
    return Parser_openBracket(p, br);
  reportMissingParen(p, name);
  return false;
}

/// \param p The parser.
/// \param start Where the condition should have started.
/// \return what stands for a condition of which nothing is left.
static Expr *lostCondition(Parser *p, SMLoc start) {
  SMRange range = {start, start == Parser_tokLoc(p) ? start : p->prevEnd_};
  return Sema_recoveryExpr(p->sema_, range, start, NULL, 0);
}

COMPILER_NEVER_INLINE bool
Parser_parseCondition(Parser *p, SMLoc kwLoc, const char *name, Expr **cond) {
  ParserBracket br;
  if (!openAfter(p, name, &br)) {
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    return false;
  }
  SMLoc start = Parser_tokLoc(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseExpression(p);
  if (e) {
    Sema_actOnCondition(p->sema_, kwLoc, open, &e);
  } else {
    Sema_closeUndeclared(p->sema_, open, NULL);
    if (Parser_kind(p) != TOK_RPAREN) {
      Parser_skipUntil(p, TOK_SEMI, 0, 0);
      if (Parser_kind(p) != TOK_RPAREN) {
        Parser_abandonBracket(p, &br);
        return false;
      }
    }
    e = lostCondition(p, start);
  }
  Parser_closeBracket(p, &br);
  while (Parser_kind(p) == TOK_RPAREN) {
    SourceMgr_reportError(
        p->sm_, Parser_tokLoc(p), "extraneous ')' after condition, expected a statement");
    Parser_consume(p);
  }
  *cond = e;
  return true;
}

/// Report a construct as not supported yet, at the current token.
///
/// \param p The parser.
/// \param what What is not, with its verb: `labels are`.
static void reportUnsupported(Parser *p, const char *what) {
  SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "%s not supported yet", what);
}

// ---------------------------------------------------------------------------------------------
// The beginnings of statements

/// Parse `if (c)`, the current token being the `if`, and leave it waiting. A `!` before the `(` is
/// consumed, and the `(` then reported as missing all the same: Clang takes `if !consteval` here.
///
/// \param p The parser.
/// \return false if nothing is left of the statement.
static COMPILER_NEVER_INLINE bool parseIf(Parser *p) {
  SMRange kw = Parser_consume(p);
  if (Parser_tryConsume(p, TOK_BANG)) {
    reportMissingParen(p, "if");
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    return false;
  }
  Stmt *s = Stmt_create(p->sema_->cur, STMT_IF, kw);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  if (!Parser_parseCondition(p, kw.start, "if", &s->u.ifElse.cond)) {
    Sema_popScope(p->sema_);
    return false;
  }
  Parser_pushPending(p, PENDING_THEN, s, false);
  return true;
}

/// Parse `while (c)`, the current token being the `while`, and leave it waiting.
///
/// \param p The parser.
/// \return false if nothing is left of the statement.
static COMPILER_NEVER_INLINE bool parseWhile(Parser *p) {
  SMRange kw = Parser_consume(p);
  Stmt *s = Stmt_create(p->sema_->cur, STMT_WHILE, kw);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  ParserStmtContext outer = Parser_enterLoop(p, s);
  bool ok = Parser_parseCondition(p, kw.start, "while", &s->u.loop.cond);
  p->stmtContext_ = outer;
  if (!ok) {
    Sema_popScope(p->sema_);
    return false;
  }
  Parser_pushPending(p, PENDING_LOOP, s, false);
  return true;
}

/// Consume the `do`, the current token, and leave it waiting.
///
/// \param p The parser.
static void parseDo(Parser *p) {
  Stmt *s = Stmt_create(p->sema_->cur, STMT_DO, Parser_consume(p));
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  Parser_pushPending(p, PENDING_DO, s, false);
}

/// Report a `;` missing between two clauses of a `for`, at the token in its place.
///
/// \param p The parser.
static void reportMissingForSemi(Parser *p) {
  SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected ';' in 'for' statement specifier");
}

/// Skip to the end of a clause of a `for`: its `;` or the `)`.
///
/// \param p The parser.
static void skipForClause(Parser *p) {
  Parser_skipUntil(p, TOK_RPAREN, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
}

/// Parse a declaration as the first clause of a `for`, and its `;`.
///
/// \param p The parser.
/// \param s The statement.
static void parseForDeclaration(Parser *p, Stmt *s) {
  SMLoc start = Parser_tokLoc(p);
  BracketDepths depths = Parser_bracketDepths(p);
  AttrList none;
  AttrList_init(&none);
  DeclGroup group;
  unsigned errors = SourceMgr_getErrorCount(p->sm_);
  Parser_parseDeclaration(p, DECLARATOR_FOR, &none, (SMRange){NULL, NULL}, &group);
  s->u.forLoop.init = Parser_declStmt(p, (SMRange){start, p->prevEnd_}, &group, errors);
  if (!Parser_tryConsume(p, TOK_SEMI))
    reportMissingForSemi(p);
  Parser_restoreDepths(p, depths);
}

/// Parse the first clause of a `for`, a declaration or an expression, and its `;`. One of which
/// nothing is left is as if it was not there.
///
/// \param p The parser.
/// \param s The statement.
static void parseForInit(Parser *p, Stmt *s) {
  if (Parser_tryConsume(p, TOK_SEMI))
    return;
  if (Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
    parseForDeclaration(p, s);
    return;
  }
  SMLoc start = Parser_tokLoc(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  // Unlike in an expression statement, an undeclared identifier anywhere leaves nothing.
  Expr *e = Sema_closeUndeclared(p->sema_, open, Parser_parseExpression(p));
  bool parsed = e != NULL;
  if (e)
    e = Sema_finishFullExpr(p->sema_, open, e, e->loc);
  if (e) {
    Stmt *init = Stmt_create(p->sema_->cur, STMT_EXPR, (SMRange){start, p->prevEnd_});
    init->u.expr.expr = e;
    Stmt_noteErrors(init);
    s->u.forLoop.init = init;
  } else {
    s->hasError = true;
  }
  if (Parser_tryConsume(p, TOK_SEMI))
    return;
  if (parsed) {
    reportMissingForSemi(p);
  } else {
    skipForClause(p);
    Parser_tryConsume(p, TOK_SEMI);
  }
}

/// Parse the condition of a `for`, if it has one, and the `;` after it.
///
/// \param p The parser.
/// \param s The statement.
/// \return false if there is one of which nothing is left: nothing is then left of the statement
///   either, once its body has been parsed.
static bool parseForCondition(Parser *p, Stmt *s) {
  bool ok = true;
  int kind = Parser_kind(p);
  if (kind != TOK_SEMI && kind != TOK_RPAREN) {
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    Expr *e = Parser_parseExpression(p);
    if (e)
      Sema_actOnCondition(p->sema_, s->range.start, open, &e);
    else
      Sema_closeUndeclared(p->sema_, open, NULL);
    s->u.forLoop.cond = e;
    ok = e != NULL;
  }
  if (Parser_kind(p) != TOK_SEMI) {
    if (ok)
      reportMissingForSemi(p);
    skipForClause(p);
  }
  Parser_tryConsume(p, TOK_SEMI);
  return ok;
}

/// Parse `for (...)`, the current token being the `for`, and leave it waiting. As in Clang, an
/// error in a clause loses nothing that follows it.
///
/// \param p The parser.
/// \return false if nothing is left of the statement.
static COMPILER_NEVER_INLINE bool parseFor(Parser *p) {
  SMRange kw = Parser_consume(p);
  ParserBracket br;
  if (!openAfter(p, "for", &br)) {
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    return false;
  }
  Stmt *s = Stmt_create(p->sema_->cur, STMT_FOR, kw);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  parseForInit(p, s);
  ParserStmtContext outer = Parser_enterLoop(p, s);
  bool ok = parseForCondition(p, s);
  if (Parser_kind(p) != TOK_RPAREN) {
    UndeclaredMark open = Sema_openUndeclared(p->sema_);
    Expr *e = Parser_parseExpression(p);
    e = Sema_finishFullExpr(p->sema_, open, e, e ? e->loc : NULL);
    s->u.forLoop.step = e;
    if (!e)
      s->hasError = true;
  }
  p->stmtContext_ = outer;
  Parser_closeBracket(p, &br);
  Parser_pushPending(p, PENDING_LOOP, s, !ok);
  return true;
}

// ---------------------------------------------------------------------------------------------
// The ends of statements

COMPILER_NEVER_INLINE Stmt *Parser_finishDo(Parser *p, Stmt *s) {
  bool hasBody = s->u.loop.body != NULL;
  if (Parser_keyword(p) != KW_while) {
    if (hasBody) {
      SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected 'while' in do/while loop");
      SourceMgr_reportNote(p->sm_, s->range.start, "to match this 'do'");
      Parser_skipUntil(p, TOK_SEMI, 0, 0);
    } else {
      Parser_tryConsume(p, TOK_SEMI);
    }
    return NULL;
  }
  Parser_consume(p);
  ParserBracket br;
  if (!openAfter(p, "do/while", &br)) {
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    return NULL;
  }
  SMLoc start = Parser_tokLoc(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseExpression(p);
  int kind = Parser_kind(p);
  if (!e && kind != TOK_RPAREN && kind != TOK_RBRACKET && kind != TOK_RBRACE)
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
  SMLoc lostEnd = Parser_tokLoc(p) == start ? start : p->prevEnd_;
  Parser_closeBracket(p, &br);
  s->range.end = p->prevEnd_;
  // As in Clang, the condition is checked last, and not without a body. One that is none leaves
  // nothing of the statement, while one that an error in its syntax leaves nothing of is replaced.
  bool ok = true;
  if (e && hasBody)
    ok = Sema_actOnCondition(p->sema_, s->range.start, open, &e);
  else
    Sema_closeUndeclared(p->sema_, open, NULL);
  if (!e)
    e = Sema_recoveryExpr(p->sema_, (SMRange){start, lostEnd}, start, NULL, 0);
  s->u.loop.cond = e;
  Stmt *result = ok && hasBody ? s : NULL;
  Parser_finishWithSemi(p, result, "do/while");
  return result;
}

// ---------------------------------------------------------------------------------------------
// Whole statements

/// \param p The parser, at the start of a statement.
/// \return whether it starts with an identifier that is not declared, and is no call: as in Clang,
///   nothing is then left of the statement.
static bool startsUndeclared(Parser *p) {
  const CToken *tok = Parser_tok(p);
  return tok->kind == TOK_IDENT && !Scope_lookup(tok->u.ident, NS_ORDINARY) &&
      Parser_peekNext(p)->kind != TOK_LPAREN;
}

COMPILER_NEVER_INLINE Stmt *Parser_parseExprStatement(Parser *p, bool blockItem) {
  SMLoc start = Parser_tokLoc(p);
  // Clang has a way of its own here with `__extension__` at the start of a block item.
  bool extension = blockItem && Parser_keyword(p) == KW___extension__;
  // An identifier that typo correction finds a name for counts as undeclared only beside another
  // one that is.
  bool undeclared = startsUndeclared(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseExpression(p);
  if (undeclared || !e)
    e = Sema_closeUndeclared(p->sema_, open, e);
  if (!e) {
    if (extension)
      Parser_skipUntil(p, TOK_SEMI, 0, 0);
    else
      Parser_skipStatement(p, true);
    return NULL;
  }
  Parser_expectSemi(p, "expected ';' after expression");
  e = Sema_finishFullExpr(p->sema_, open, e, e->loc);
  if (!e)
    return NULL;
  Stmt *s = Stmt_create(p->sema_->cur, STMT_EXPR, (SMRange){start, p->prevEnd_});
  s->u.expr.expr = e;
  Stmt_noteErrors(s);
  return s;
}

/// Parse a `return` statement (C11 6.8.6.4), the current token being the `return`. After an error
/// that leaves nothing of its value, nothing is left of it.
///
/// \param p The parser.
/// \return the statement, or NULL.
static COMPILER_NEVER_INLINE Stmt *parseReturn(Parser *p) {
  SMRange range = Parser_consume(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *value = NULL;
  if (Parser_kind(p) != TOK_SEMI) {
    value = Parser_parseExpression(p);
    if (!value) {
      Sema_closeUndeclared(p->sema_, open, NULL);
      Parser_skipStatement(p, true);
      return NULL;
    }
    range.end = p->prevEnd_;
  }
  Stmt *s = Sema_actOnReturn(p->sema_, range, open, value);
  Parser_finishWithSemi(p, s, "return");
  return s;
}

/// Parse a `break` or a `continue` statement, the current token being its keyword.
///
/// \param p The parser.
/// \param kind STMT_BREAK or STMT_CONTINUE.
/// \return the statement, or NULL outside of a statement it could leave.
static Stmt *parseJump(Parser *p, StmtKind kind) {
  bool leaves = kind == STMT_BREAK;
  Stmt *target = leaves ? p->stmtContext_.breakTarget : p->stmtContext_.continueTarget;
  Stmt *s = Sema_actOnJump(p->sema_, kind, Parser_consume(p), target);
  Parser_finishWithSemi(p, s, leaves ? "break" : "continue");
  return s;
}

// ---------------------------------------------------------------------------------------------
// What is not supported yet

/// Report and skip a statement that is not supported yet, the current token being its keyword: a
/// `switch` with its body, another one past its `;`.
///
/// \param p The parser.
/// \param keyword KW_switch, KW_goto or KW___asm__.
static COMPILER_NEVER_INLINE void skipUnsupportedStmt(Parser *p, Keyword keyword) {
  switch (keyword) {
  case KW_switch:
    reportUnsupported(p, "'switch' is");
    break;
  case KW_goto:
    reportUnsupported(p, "'goto' is");
    break;
  default:
    reportUnsupported(p, "'asm' is");
    break;
  }
  Parser_consume(p);
  if (keyword == KW_switch && Parser_tryConsume(p, TOK_LPAREN)) {
    Parser_skipUntil(p, TOK_RPAREN, 0, 0);
    if (Parser_tryConsume(p, TOK_LBRACE)) {
      Parser_skipUntil(p, TOK_RBRACE, 0, 0);
      return;
    }
  }
  Parser_skipStatement(p, true);
}

/// Report and consume a label that is not supported yet, `case`, `default` or an identifier, the
/// current token its first one, to its `:`. What follows is parsed as a statement.
///
/// \param p The parser.
/// \param keyword KW_case, KW_default, or KW_NONE for an identifier.
static COMPILER_NEVER_INLINE void skipUnsupportedLabel(Parser *p, Keyword keyword) {
  if (keyword == KW_case)
    reportUnsupported(p, "'case' is");
  else if (keyword == KW_default)
    reportUnsupported(p, "'default' is");
  else
    reportUnsupported(p, "labels are");
  Parser_consume(p);
  int kind = Parser_kind(p);
  if (keyword == KW_case && kind != TOK_RBRACE && kind != TOK_COLON)
    Parser_skipUntil(p, TOK_COLON, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  Parser_tryConsume(p, TOK_COLON);
}

bool Parser_parseStatement(Parser *p, bool blockItem, Stmt **stmt) {
  *stmt = NULL;
  if (Parser_kind(p) == TOK_IDENT)
    Parser_correctFirstName(p, blockItem);
  switch (Parser_kind(p)) {
  case CTOK_PRAGMA_PACK:
    Parser_applyPragma(p);
    return false;
  case TOK_LBRACE:
    Sema_pushScope(p->sema_, SCOPE_BLOCK);
    *stmt = Parser_parseCompound(p);
    Sema_popScope(p->sema_);
    return true;
  case TOK_SEMI:
    *stmt = Stmt_create(p->sema_->cur, STMT_NULL, Parser_consume(p));
    return true;
  case TOK_RBRACE:
    // The `}` is the block's.
    Parser_errorExpected(p, "statement");
    return true;
  case TOK_IDENT:
    if (Parser_peekNext(p)->kind == TOK_COLON) {
      skipUnsupportedLabel(p, KW_NONE);
      return false;
    }
    if (!blockItem && Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
      // A typedef name: no expression follows it as after one inside of an expression.
      Parser_errorExpected(p, "expression");
      Parser_skipStatement(p, true);
      return true;
    }
    break;
  case CTOK_KEYWORD: {
    Keyword keyword = Parser_keyword(p);
    switch (keyword) {
    case KW_if:
      return !parseIf(p);
    case KW_while:
      return !parseWhile(p);
    case KW_for:
      return !parseFor(p);
    case KW_do:
      parseDo(p);
      return false;
    case KW_return:
      *stmt = parseReturn(p);
      return true;
    case KW_break:
      *stmt = parseJump(p, STMT_BREAK);
      return true;
    case KW_continue:
      *stmt = parseJump(p, STMT_CONTINUE);
      return true;
    case KW_switch:
    case KW_goto:
    case KW___asm__:
      skipUnsupportedStmt(p, keyword);
      return true;
    case KW___attribute__:
      *stmt = Parser_parseAttributed(p, blockItem);
      return true;
    case KW___extension__:
      if (!blockItem)
        break;
      *stmt = Parser_parseExtension(p);
      return true;
    case KW_case:
    case KW_default:
      skipUnsupportedLabel(p, keyword);
      return false;
    default:
      break;
    }
    break;
  }
  default:
    break;
  }
  if (blockItem && Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
    AttrList none;
    AttrList_init(&none);
    *stmt = Parser_parseBlockDeclaration(p, Parser_tokLoc(p), &none, (SMRange){NULL, NULL});
    return true;
  }
  *stmt = Parser_parseExprStatement(p, blockItem);
  return true;
}
