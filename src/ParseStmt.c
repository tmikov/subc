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

/// \param kind STMT_IF, STMT_WHILE or STMT_SWITCH.
/// \return the keyword.
static const char *keywordOf(StmtKind kind) {
  return kind == STMT_IF ? "if" : kind == STMT_WHILE ? "while" : "switch";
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
/// \param kind What it is the condition of.
/// \param start Where the condition should have started.
/// \return what stands for a condition of which nothing is left.
static Expr *lostCondition(Parser *p, StmtKind kind, SMLoc start) {
  SMRange range = {start, start == Parser_tokLoc(p) ? start : p->prevEnd_};
  if (kind == STMT_SWITCH)
    return Sema_lostSwitchCondition(p->sema_, range);
  return Sema_recoveryExpr(p->sema_, range, start, NULL, 0);
}

/// Close the parentheses of the condition or the clauses of a statement.
///
/// \param p The parser.
/// \param br The bracket.
/// \return the `)`, also one after what was skipped; NULL if there is none.
static SMLoc closeParen(Parser *p, const ParserBracket *br) {
  return Parser_endBracket(p, br) == BRACKET_LEFT_OPEN ? NULL : p->prevStart_;
}

COMPILER_NEVER_INLINE bool
Parser_parseCondition(Parser *p, SMLoc kwLoc, StmtKind kind, ParsedCondition *cond) {
  ParserBracket br;
  if (!openAfter(p, keywordOf(kind), &br)) {
    Parser_skipUntil(p, TOK_SEMI, 0, 0);
    return false;
  }
  SMLoc start = Parser_tokLoc(p);
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseExpression(p);
  if (e && kind == STMT_SWITCH) {
    e = Sema_actOnSwitchCondition(p->sema_, kwLoc, open, e);
  } else if (e) {
    Sema_actOnCondition(p->sema_, kwLoc, open, &e);
  } else {
    Sema_closeUndeclared(p->sema_, open, NULL);
    if (Parser_kind(p) != TOK_RPAREN) {
      Parser_skipUntil(p, TOK_SEMI, 0, 0);
      if (Parser_kind(p) != TOK_RPAREN)
        return false;
    }
    e = lostCondition(p, kind, start);
  }
  cond->endLoc = p->prevStart_;
  cond->rParenLoc = closeParen(p, &br);
  while (Parser_kind(p) == TOK_RPAREN) {
    SourceMgr_reportError(
        p->sm_, Parser_tokLoc(p), "extraneous ')' after condition, expected a statement");
    Parser_consume(p);
  }
  cond->expr = e;
  return true;
}

void Parser_reportUnsupported(Parser *p, const char *what) {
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
  ParsedCondition cond;
  if (!Parser_parseCondition(p, kw.start, STMT_IF, &cond)) {
    Sema_popScope(p->sema_);
    return false;
  }
  s->u.ifElse.cond = cond.expr;
  s->u.ifElse.rParenLoc = cond.rParenLoc;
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
  ParsedCondition cond;
  bool ok = Parser_parseCondition(p, kw.start, STMT_WHILE, &cond);
  p->stmtContext_ = outer;
  if (!ok) {
    Sema_popScope(p->sema_);
    return false;
  }
  s->u.loop.cond = cond.expr;
  s->u.loop.rParenLoc = cond.rParenLoc;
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
    e = Sema_finishUnusedExpr(p->sema_, open, e);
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
    e = Sema_finishUnusedExpr(p->sema_, open, e);
    s->u.forLoop.step = e;
    if (!e)
      s->hasError = true;
  }
  p->stmtContext_ = outer;
  s->u.forLoop.rParenLoc = closeParen(p, &br);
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
  s->u.loop.whileLoc = Parser_consume(p).start;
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
  s->u.loop.rParenLoc = closeParen(p, &br);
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

COMPILER_NEVER_INLINE bool Parser_parseExprStatement(Parser *p, StmtPlace place, Stmt **stmt) {
  *stmt = NULL;
  SMLoc start = Parser_tokLoc(p);
  // Clang has a way of its own here with `__extension__` at the start of a block item.
  bool extension = place == STMT_PLACE_ITEM && Parser_keyword(p) == KW___extension__;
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
    return true;
  }
  if (Parser_kind(p) == TOK_COLON && p->stmtContext_.switchTarget && !extension &&
      Sema_isCaseValue(p->sema_, e)) {
    Sema_closeUndeclared(p->sema_, open, NULL);
    Parser_parseCaseWithoutKeyword(p, place, e);
    return false;
  }
  Parser_expectSemi(p, "expected ';' after expression");
  e = Sema_finishUnusedExpr(p->sema_, open, e);
  if (!e)
    return true;
  Stmt *s = Stmt_create(p->sema_->cur, STMT_EXPR, (SMRange){start, p->prevEnd_});
  s->u.expr.expr = e;
  Stmt_noteErrors(s);
  *stmt = s;
  return true;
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

/// Report and skip an `asm` statement, the current token being its keyword.
///
/// \param p The parser.
static COMPILER_NEVER_INLINE void skipAsm(Parser *p) {
  Parser_reportUnsupported(p, "'asm' is");
  Parser_skipStatement(p, true);
}

bool Parser_parseStatement(Parser *p, StmtPlace place, Stmt **stmt) {
  *stmt = NULL;
  if (Parser_kind(p) == TOK_IDENT)
    Parser_correctFirstName(p, place);
  switch (Parser_kind(p)) {
  case TOK_LBRACE:
    Sema_pushScope(p->sema_, SCOPE_BLOCK);
    *stmt = Parser_parseCompound(p);
    Sema_popScope(p->sema_);
    return true;
  case TOK_SEMI: {
    bool isAfterEmptyMacro = Parser_tok(p)->flags & CTOKEN_FLAG_AFTER_EMPTY_MACRO;
    *stmt = Stmt_create(p->sema_->cur, STMT_NULL, Parser_consume(p));
    (*stmt)->isAfterEmptyMacro = isAfterEmptyMacro;
    return true;
  }
  case TOK_RBRACE:
    // The `}` is the block's.
    Parser_errorExpected(p, "statement");
    return true;
  case TOK_IDENT:
    if (Parser_peekNext(p)->kind == TOK_COLON) {
      Parser_parseLabel(p, place, NULL);
      return false;
    }
    if (place == STMT_PLACE_ITEM && Parser_isLocalLabels(p)) {
      Parser_skipLocalLabels(p);
      return true;
    }
    if (place == STMT_PLACE_PART && Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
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
      return !Parser_parseSwitch(p);
    case KW_case:
      return !Parser_parseCase(p, place);
    case KW_default:
      Parser_parseDefault(p, place);
      return false;
    case KW_goto:
      *stmt = Parser_parseGoto(p);
      return true;
    case KW___asm__:
      skipAsm(p);
      return true;
    case KW___attribute__:
      return Parser_parseAttributed(p, place, stmt);
    case KW___extension__:
      if (place != STMT_PLACE_ITEM)
        break;
      return Parser_parseExtension(p, stmt);
    default:
      break;
    }
    break;
  }
  default:
    break;
  }
  if (place != STMT_PLACE_PART && Parser_isDeclarationSpecifier(p, Parser_tok(p))) {
    AttrList none;
    AttrList_init(&none);
    *stmt = Parser_parseBlockDeclaration(p, Parser_tokLoc(p), &none, (SMRange){NULL, NULL});
    return true;
  }
  return Parser_parseExprStatement(p, place, stmt);
}
