/// \file ParseBody.c
/// The parser of function bodies and of the blocks in them (C11 6.8.2), with Clang 18's recovery.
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

#include "ParseStmtInternal.h"

#include <assert.h>
#include <string.h>

/// \param p The parser.
/// \return the number of statements that wait.
static size_t pendingCount(const Parser *p) {
  return ParserStack_count(&p->pendingStmts_, sizeof(PendingStmt));
}

ParserStmtContext Parser_enterLoop(Parser *p, Stmt *loop) {
  ParserStmtContext outer = p->stmtContext_;
  p->stmtContext_ = (ParserStmtContext){loop, loop};
  return outer;
}

void Parser_pushPending(Parser *p, PendingStmtKind kind, Stmt *node, bool isNothing) {
  PendingStmt s = {kind, isNothing, node, p->stmtContext_, {0, 0, 0}};
  ParserStack_push(&p->pendingStmts_, &s, sizeof(s));
  if (kind != PENDING_THEN)
    Parser_enterLoop(p, node);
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
    result = Parser_finishDo(p, s);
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

Stmt *Parser_parseCompound(Parser *p) {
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
    if (!Parser_parseStatement(p, blockItem, &stmt)) {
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
  Stmt *body = Parser_parseCompound(p);
  p->stmtContext_ = outer;
  Sema_popScope(p->sema_);
  Sema_finishFunctionBody(p->sema_, body);
  if (body && p->bodyObserver_)
    p->bodyObserver_(p->bodyObserverContext_, fn);
  fn->u.function.body = NULL;
  Sema_releaseBody(p->sema_);
}
