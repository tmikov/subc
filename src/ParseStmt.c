/// \file ParseStmt.c
/// The parser of function bodies and their statements (C11 6.8), with Clang 18's recovery.
///
/// Only a `{` recurses, and the bracket limit bounds it. A statement in another one without braces
/// (`if (a) while (b) ...`, `else if` after `else if`) does not: the loop of the block they are in
/// parses the beginning of a statement (`if (a)`), makes its node, and leaves on a stack of the
/// parser's own that it waits for a statement; the next one goes there, which may complete the one
/// that waited, and so on outwards. An `else` or the `while` of a `do` is looked for when the
/// statement before it is complete.
///
/// What an error leaves of a statement is the statement, marked (Stmt::hasError), or nothing, as in
/// Clang. In the place of a statement, nothing completes the one that waits as a statement does: a
/// loop around nothing is itself nothing; an `if` is, unless one of its two statements is left, and
/// has an empty statement for the other one.

#include "ParserInternal.h"

#include "SemaStmt.h"

#include <assert.h>
#include <string.h>

/// What a statement that waits for one in it waits for.
typedef enum PendingStmtKind {
  /// `if (c)`: the statement the condition controls.
  PENDING_THEN,
  /// `if (c) x else`: the other one.
  PENDING_ELSE,
  /// `while (c)` or `for (...)`: the body.
  PENDING_LOOP,
  /// `do`: the body, then the `while`.
  PENDING_DO,
} PendingStmtKind;

/// A statement that waits for a statement in it. Two scopes are open for it: its own, and that of
/// the statement in it (C11 6.8.4p3, 6.8.5p5).
typedef struct PendingStmt {
  /// What it waits for.
  PendingStmtKind kind;
  /// Whether it is nothing whatever comes: of the condition of a `for`, nothing is left.
  bool isNothing;
  /// Its node. What is known of it already is there.
  Stmt *node;
  /// What `break` and `continue` mean outside of it.
  ParserStmtContext outer;
  /// The brackets open where it starts. Those it leaves open count, and stop the skipping after an
  /// error in it, until it ends, as in Clang (its ParenBraceBracketBalancer).
  BracketDepths start;
} PendingStmt;

/// \param p The parser.
/// \return the number of statements that wait.
static size_t pendingCount(const Parser *p) {
  return ParserStack_count(&p->pendingStmts_, sizeof(PendingStmt));
}

/// Make a loop what `break` and `continue` leave from here on: its condition, the last clause of a
/// `for` and its body. Clang counts the first two in when it corrects a name there.
///
/// \param p The parser.
/// \param loop The loop.
/// \return what they meant before, for Parser::stmtContext_ after it.
static ParserStmtContext enterLoop(Parser *p, Stmt *loop) {
  ParserStmtContext outer = p->stmtContext_;
  p->stmtContext_ = (ParserStmtContext){loop, loop};
  return outer;
}

/// Leave a statement waiting for the one in it, and open their scopes. In a loop, `break` and
/// `continue` are its own from here on. PendingStmt::start is left to parseCompound().
///
/// \param p The parser. The scope of the statement itself is open.
/// \param kind What it waits for.
/// \param node Its node.
/// \param isNothing See PendingStmt::isNothing.
static void pushPending(Parser *p, PendingStmtKind kind, Stmt *node, bool isNothing) {
  PendingStmt s = {kind, isNothing, node, p->stmtContext_, {0, 0, 0}};
  ParserStack_push(&p->pendingStmts_, &s, sizeof(s));
  if (kind != PENDING_THEN)
    enterLoop(p, node);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
}

/// \param p The parser.
/// \param loc Where it is.
/// \return an empty statement in the place of one that an error left nothing of.
static Stmt *lostStmt(Parser *p, SMLoc loc) {
  Stmt *s = Stmt_create(p->sema_->cur, STMT_NULL, (SMRange){loc, loc});
  s->hasError = true;
  return s;
}

// ---------------------------------------------------------------------------------------------
// The parts of statements

/// Skip what is left of a statement after an error: to the next `;`, or the `}` of the block, which
/// is not consumed.
///
/// \param p The parser.
/// \param takeSemi Whether to consume the `;`.
static void skipStatement(Parser *p, bool takeSemi) {
  Parser_skipUntil(p, TOK_RBRACE, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
  if (takeSemi)
    Parser_tryConsume(p, TOK_SEMI);
}

/// Expect the `;` after `return`, `break`, `continue` or `do ... while (c)`. Without it, Clang's
/// `expected ';' after return statement`, where Parser_expectSemi() has it, after which, unlike
/// after an expression, the rest is skipped to the next `;`, which stays there. After a statement
/// of which nothing is left, a missing one is not reported.
///
/// \param p The parser.
/// \param stmt The statement, or NULL; it is extended to the `;`.
/// \param name What Clang calls it.
static void finishWithSemi(Parser *p, Stmt *stmt, const char *name) {
  if (Parser_kind(p) != TOK_SEMI && stmt) {
    // A `:` or a `,` in its place is a typo, and is consumed.
    bool typo = Parser_kind(p) == TOK_COLON || Parser_kind(p) == TOK_COMMA;
    SourceMgr_reportError(
        p->sm_, typo ? Parser_tokLoc(p) : p->prevEnd_, "expected ';' after %s statement", name);
    if (typo)
      Parser_consume(p);
    skipStatement(p, false);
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

/// Parse the condition of `if` or `while` in its parentheses, as Clang's
/// ParseParenExprOrCondition() does: after an error that leaves nothing of it, the statement goes
/// on if the `)` follows; each `)` too many is `extraneous ')' after condition, expected a
/// statement`.
///
/// \param p The parser.
/// \param kwLoc The keyword.
/// \param name The keyword, as Clang names it.
/// \param cond Receives the condition.
/// \return false if nothing is left of the statement: the rest was skipped past the next `;`.
static COMPILER_NEVER_INLINE bool
parseCondition(Parser *p, SMLoc kwLoc, const char *name, Expr **cond) {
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
  if (!parseCondition(p, kw.start, "if", &s->u.ifElse.cond)) {
    Sema_popScope(p->sema_);
    return false;
  }
  pushPending(p, PENDING_THEN, s, false);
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
  ParserStmtContext outer = enterLoop(p, s);
  bool ok = parseCondition(p, kw.start, "while", &s->u.loop.cond);
  p->stmtContext_ = outer;
  if (!ok) {
    Sema_popScope(p->sema_);
    return false;
  }
  pushPending(p, PENDING_LOOP, s, false);
  return true;
}

/// Consume the `do`, the current token, and leave it waiting.
///
/// \param p The parser.
static void parseDo(Parser *p) {
  Stmt *s = Stmt_create(p->sema_->cur, STMT_DO, Parser_consume(p));
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  pushPending(p, PENDING_DO, s, false);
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

/// Make the statement of a declaration.
///
/// \param p The parser.
/// \param range Where it is.
/// \param group What it declares.
/// \param errors The number of errors reported before it.
/// \return the statement, or NULL if it declares nothing, as in Clang.
static Stmt *declStmt(Parser *p, SMRange range, const DeclGroup *group, unsigned errors) {
  if (!group->count)
    return NULL;
  Stmt *s = Stmt_create(p->sema_->cur, STMT_DECL, range);
  s->u.decl.decls = group->decls;
  s->u.decl.count = group->count;
  s->hasError = SourceMgr_getErrorCount(p->sm_) != errors;
  return s;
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
  s->u.forLoop.init = declStmt(p, (SMRange){start, p->prevEnd_}, &group, errors);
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
  ParserStmtContext outer = enterLoop(p, s);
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
  pushPending(p, PENDING_LOOP, s, !ok);
  return true;
}

// ---------------------------------------------------------------------------------------------
// The ends of statements

/// Parse what follows the body of a `do`: `while ( c ) ;`. Without the `while`, Clang's `expected
/// 'while' in do/while loop` with the note `to match this 'do'`, and the rest is skipped past the
/// next `;`; after a body of which nothing is left, neither, but a `;` right there is consumed.
///
/// \param p The parser.
/// \param s The statement; its body is there, or NULL.
/// \return the statement, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Stmt *finishDo(Parser *p, Stmt *s) {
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
  finishWithSemi(p, result, "do/while");
  return result;
}

/// Give the innermost statement that waits the statement in it, and close their scopes. If it is an
/// `if` with an `else` after that statement, it goes on waiting.
///
/// \param p The parser.
/// \param stmt The statement in it, or NULL for nothing; receives what the one that waited is,
///   which is NULL if nothing is left of it.
/// \return false if it goes on waiting.
static bool completeInnermost(Parser *p, Stmt **stmt) {
  Sema_popScope(p->sema_);
  PendingStmt *top = ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  Stmt *s = top->node;
  Stmt *part = *stmt;
  Stmt *result = part && !top->isNothing ? s : NULL;
  switch (top->kind) {
  case PENDING_THEN:
    s->u.ifElse.then = part;
    if (Parser_keyword(p) == KW_else) {
      s->range.end = Parser_consume(p).end;
      top->kind = PENDING_ELSE;
      Sema_pushScope(p->sema_, SCOPE_CONTROL);
      return false;
    }
    break;
  case PENDING_ELSE:
    // One of the two is enough.
    if (part && !s->u.ifElse.then)
      s->u.ifElse.then = lostStmt(p, part->range.start);
    else if (!part && s->u.ifElse.then)
      part = lostStmt(p, s->range.end);
    s->u.ifElse.otherwise = part;
    result = part ? s : NULL;
    break;
  case PENDING_LOOP:
    if (s->kind == STMT_FOR)
      s->u.forLoop.body = part;
    else
      s->u.loop.body = part;
    break;
  case PENDING_DO:
    s->u.loop.body = part;
    break;
  }
  PendingStmtKind kind = top->kind;
  BracketDepths start = top->start;
  ParserStmtContext outer = top->outer;
  ParserStack_truncate(&p->pendingStmts_, pendingCount(p) - 1, sizeof(PendingStmt));
  if (part)
    s->range.end = part->range.end;
  if (kind == PENDING_DO)
    result = finishDo(p, s);
  p->stmtContext_ = outer;
  if (result && result->kind == STMT_FOR)
    Sema_checkForDeclaration(p->sema_, result->u.forLoop.init);
  if (result)
    Stmt_noteErrors(result);
  Sema_popScope(p->sema_);
  Parser_restoreDepths(p, start);
  *stmt = result;
  return true;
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

/// Parse an expression statement (C11 6.8.3p2). After an error that leaves nothing of the
/// expression, the rest is skipped past the next `;`, or to the `}`; a missing `;` is `expected ';'
/// after expression`, and what follows is the next statement.
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block, not the part of another one.
/// \return the statement, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Stmt *parseExprStatement(Parser *p, bool blockItem) {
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
      skipStatement(p, true);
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
      skipStatement(p, true);
      return NULL;
    }
    range.end = p->prevEnd_;
  }
  Stmt *s = Sema_actOnReturn(p->sema_, range, open, value);
  finishWithSemi(p, s, "return");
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
  finishWithSemi(p, s, leaves ? "break" : "continue");
  return s;
}

// ---------------------------------------------------------------------------------------------
// Declarations

/// Parse a declaration of a block (C11 6.8.2).
///
/// \param p The parser.
/// \param start Where it starts.
/// \param leading The attributes before it.
/// \param leadingRange Where they are written.
/// \return the statement, or NULL if it declares nothing.
static COMPILER_NEVER_INLINE Stmt *
parseBlockDeclaration(Parser *p, SMLoc start, AttrList *leading, SMRange leadingRange) {
  DeclGroup group = {NULL, 0};
  unsigned errors = SourceMgr_getErrorCount(p->sm_);
  if (Parser_keyword(p) == KW__Static_assert) {
    if (leading->first)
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
  return declStmt(p, (SMRange){start, p->prevEnd_}, &group, errors);
}

/// Parse an item of a block that starts with `__extension__`, the current token: a declaration,
/// whose extensions are not reported, or an expression. Of several, all but the last are dropped.
///
/// \param p The parser.
/// \return the statement, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Stmt *parseExtension(Parser *p) {
  SMLoc start = Parser_tokLoc(p);
  const CToken *next = Parser_peekNext(p);
  while (next->kind == CTOK_KEYWORD && next->u.ident->canonical == KW___extension__) {
    Parser_consume(p);
    next = Parser_peekNext(p);
  }
  if (!Parser_isDeclarationSpecifier(p, next))
    return parseExprStatement(p, true);
  Parser_consume(p);
  // As in Clang, the token after it is read before the extensions are silenced, and that after the
  // declaration while they are.
  Parser_tok(p);
  SourceMgr_pushExtensionsSilenced(p->sm_);
  AttrList none;
  AttrList_init(&none);
  Stmt *s = parseBlockDeclaration(p, start, &none, (SMRange){NULL, NULL});
  Parser_tok(p);
  SourceMgr_popExtensionsSilenced(p->sm_);
  return s;
}

/// \param attrs Attributes.
/// \return whether there are some, and Clang has each for statements.
static bool areStmtAttrs(const AttrList *attrs) {
  static const char *const kNames[] = {
      "always_inline", "fallthrough", "musttail", "noinline", "nomerge", "suppress"};
  for (const Attr *a = attrs->first; a; a = a->next) {
    bool found = false;
    for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]) && !found; ++i)
      found = a->info && !strcmp(a->info->name, kNames[i]);
    if (!found)
      return false;
  }
  return attrs->first != NULL;
}

/// \param p The parser, after attributes in a block.
/// \return whether a statement of a keyword, a label or a block starts at the current token, which
///   the attributes are then on.
static bool isAttributedStatement(Parser *p) {
  switch (Parser_kind(p)) {
  case TOK_LBRACE:
  case TOK_SEMI:
    return true;
  case TOK_IDENT:
    return Parser_peekNext(p)->kind == TOK_COLON;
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

/// Parse a statement that starts with GNU attributes, the current token. One of a block is a
/// declaration, unless a keyword of a statement, a label or a block follows, or Clang has the
/// attributes for statements and what follows is no declaration. A part of another statement is
/// none. Attributes on a statement are not supported yet, and it is skipped.
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block.
/// \return the statement, or NULL if nothing is left of it.
static COMPILER_NEVER_INLINE Stmt *parseAttributed(Parser *p, bool blockItem) {
  AttrList attrs;
  AttrList_init(&attrs);
  SMRange range = {Parser_tokLoc(p), NULL};
  Parser_parseAttributes(p, &attrs, 0);
  range.end = p->prevEnd_;
  if (!isAttributedStatement(p)) {
    bool declares = Parser_isDeclarationSpecifier(p, Parser_tok(p));
    if (blockItem && (declares || !areStmtAttrs(&attrs)))
      return parseBlockDeclaration(p, range.start, &attrs, range);
    // A declaration is not a statement: this reports it.
    if (declares)
      return parseExprStatement(p, false);
  }
  SourceMgr_reportError(p->sm_, range.start, "attributes on a statement are not supported yet");
  skipStatement(p, true);
  return NULL;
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
  skipStatement(p, true);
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

// ---------------------------------------------------------------------------------------------
// Blocks

/// Parse a compound statement (C11 6.8.2), the current token being its `{`, in the current scope.
/// A missing `}` is Clang's `expected '}'` with its note; the statement is what was parsed.
///
/// \param p The parser.
/// \return the statement, or NULL if the parse was cut off at the `{`.
static Stmt *parseCompound(Parser *p);

/// Correct the identifier a statement starts with, the current token, if it is not declared or
/// hides a tag, and is neither called nor a label (see Sema_correctStatementName()): what it may
/// have meant is the current token then.
///
/// \param p The parser.
/// \param blockItem Whether the statement is one of those of a block.
static COMPILER_NEVER_INLINE void correctFirstName(Parser *p, bool blockItem) {
  const Ident *id = Parser_tok(p)->u.ident;
  if (!Sema_isUndeclared(id) && !Scope_lookup(id, NS_TAG))
    return;
  StatementNameContext ctx = {
      Parser_peekNext(p)->kind,
      blockItem,
      p->stmtContext_.breakTarget != NULL,
      p->stmtContext_.continueTarget != NULL};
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
      correctFirstName(p, blockItem);
    return;
  case STATEMENT_NAME_TAG:
    Parser_synthesizeWord(p, word, range);
    return;
  case STATEMENT_NAME_DROPPED:
    Parser_consume(p);
    return;
  }
}

/// Parse a statement, or the beginning of one that others are in, which is left waiting (see
/// PendingStmt).
///
/// \param p The parser.
/// \param blockItem Whether it is one of the statements of a block, not the part of another one: it
///   may be a declaration then.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
static bool parseStatement(Parser *p, bool blockItem, Stmt **stmt) {
  *stmt = NULL;
  if (Parser_kind(p) == TOK_IDENT)
    correctFirstName(p, blockItem);
  switch (Parser_kind(p)) {
  case CTOK_PRAGMA_PACK:
    Parser_applyPragma(p);
    return false;
  case TOK_LBRACE:
    Sema_pushScope(p->sema_, SCOPE_BLOCK);
    *stmt = parseCompound(p);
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
      skipStatement(p, true);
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
      *stmt = parseAttributed(p, blockItem);
      return true;
    case KW___extension__:
      if (!blockItem)
        break;
      *stmt = parseExtension(p);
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
    *stmt = parseBlockDeclaration(p, Parser_tokLoc(p), &none, (SMRange){NULL, NULL});
    return true;
  }
  *stmt = parseExprStatement(p, blockItem);
  return true;
}

static Stmt *parseCompound(Parser *p) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  size_t base = pendingCount(p);
  size_t first = ParserStack_count(&p->stmtItems_, sizeof(Stmt *));
  bool hasError = false;
  for (;;) {
    bool blockItem = pendingCount(p) == base;
    if (blockItem && (Parser_kind(p) == TOK_RBRACE || Parser_kind(p) == TOK_EOF))
      break;
    size_t pending = pendingCount(p);
    BracketDepths start = Parser_bracketDepths(p);
    unsigned errors = SourceMgr_getErrorCount(p->sm_);
    Stmt *stmt;
    if (!parseStatement(p, blockItem, &stmt)) {
      if (pendingCount(p) != pending)
        ((PendingStmt *)ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt)))->start = start;
      continue;
    }
    Parser_restoreDepths(p, start);
    // It may complete those that wait, the innermost first.
    bool done = true;
    while (done && pendingCount(p) > base)
      done = completeInnermost(p, &stmt);
    if (!done)
      continue;
    // `int;` leaves nothing without an error.
    if (stmt ? stmt->hasError : SourceMgr_getErrorCount(p->sm_) != errors || !blockItem)
      hasError = true;
    if (stmt)
      ParserStack_push(&p->stmtItems_, &stmt, sizeof(stmt));
  }
  if (!Parser_closeBracket(p, &br))
    hasError = true;
  Stmt *s = Stmt_create(p->sema_->cur, STMT_COMPOUND, (SMRange){br.openLoc, p->prevEnd_});
  s->hasError = hasError;
  size_t count = ParserStack_count(&p->stmtItems_, sizeof(Stmt *)) - first;
  if (count) {
    s->u.compound.items = BumpAlloc_alloc(p->sema_->cur, count * sizeof(Stmt *));
    memcpy(s->u.compound.items, (Stmt **)p->stmtItems_.data + first, count * sizeof(Stmt *));
    s->u.compound.count = count;
  }
  ParserStack_truncate(&p->stmtItems_, first, sizeof(Stmt *));
  return s;
}

void Parser_parseFunctionBody(Parser *p, Decl *fn, const DeclChunk *params) {
  assert(!p->prototypeDepth_ && !p->inRecord_ && !p->colonTaken_ && "at file scope");
  FunctionState state;
  Sema_startFunctionBody(p->sema_, &state, fn);
  Sema_enterBodyScope(p->sema_, params);
  ParserStmtContext outer = p->stmtContext_;
  p->stmtContext_ = (ParserStmtContext){NULL, NULL};
  Stmt *body = parseCompound(p);
  p->stmtContext_ = outer;
  Sema_popScope(p->sema_);
  Sema_finishFunctionBody(p->sema_, body);
  if (body && p->bodyObserver_)
    p->bodyObserver_(p->bodyObserverContext_, fn);
  fn->u.function.body = NULL;
  Sema_releaseBody(p->sema_);
}
