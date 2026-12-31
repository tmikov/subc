/// \file ParseBody.c
/// The parser of function bodies and of the blocks in them (C11 6.8.2), with Clang 18's recovery.
///
/// Only a `{` recurses, and the bracket limit bounds it. A statement in another one without braces
/// (`if (a) while (b) ...`, `else if` after `else if`) does not: the loop of the block they are in
/// parses the beginning of a statement (`if (a)`), makes its node, and leaves on a stack of the
/// parser's own that it waits for a statement; the next one goes there, which may complete the one
/// that waited, and so on outwards. An `else` or the `while` of a `do` is looked for when the
/// statement before it is complete. A label or attributes wait so for the statement they are on.
///
/// What an error leaves of a statement is the statement, marked (Stmt::hasError), or nothing, as in
/// Clang. In the place of a statement, nothing completes the one that waits as a statement does: a
/// loop around nothing is itself nothing; an `if` is, unless one of its two statements is left, and
/// has an empty statement for the other one; a label is on an empty statement.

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
  p->stmtContext_.breakTarget = p->stmtContext_.continueTarget = loop;
  return outer;
}

void Parser_pushPending(Parser *p, PendingStmtKind kind, Stmt *node, bool isNothing) {
  PendingStmt s = {.kind = kind, .isNothing = isNothing, .node = node, .outer = p->stmtContext_};
  ParserStack_push(&p->pendingStmts_, &s, sizeof(s));
  if (kind == PENDING_SWITCH)
    p->stmtContext_.breakTarget = p->stmtContext_.switchTarget = node;
  else if (kind != PENDING_THEN)
    Parser_enterLoop(p, node);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
}

void Parser_pushLabel(
    Parser *p,
    PendingStmtKind kind,
    StmtPlace place,
    Stmt *node,
    const AttrList *attrs) {
  PendingStmt s = {
      .kind = kind, .place = place, .node = node, .attrs = attrs, .outer = p->stmtContext_};
  ParserStack_push(&p->pendingStmts_, &s, sizeof(s));
}

/// \param p The parser.
/// \param place Where the current token is.
/// \return the innermost statement that waits, if it is a `case` right before the current token;
///   NULL otherwise.
static PendingStmt *caseBefore(Parser *p, StmtPlace place) {
  if (place == STMT_PLACE_ITEM)
    return NULL;
  PendingStmt *top = ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  return top->kind == PENDING_CASE ? top : NULL;
}

void Parser_loseCase(Parser *p, StmtPlace place) {
  PendingStmt *before = caseBefore(p, place);
  if (!before)
    Parser_pushLabel(p, PENDING_LOST_CASE, place, NULL, NULL);
  else if (before->node)
    before->node->hasError = true;
}

void Parser_dropCases(Parser *p, StmtPlace place) {
  PendingStmt *s = caseBefore(p, place);
  if (!s)
    return;
  // One that is no item of the block has what waits before it in the same block.
  s->isNothing = true;
  while (s->place != STMT_PLACE_ITEM && s[-1].kind == PENDING_CASE)
    (--s)->isNothing = true;
}

/// \param p The parser.
/// \param loc Where it is.
/// \return an empty statement in the place of one that an error left nothing of.
static Stmt *lostStmt(Parser *p, SMLoc loc) {
  Stmt *s = Stmt_create(p->sema_->cur, STMT_NULL, (SMRange){loc, loc});
  s->hasError = true;
  return s;
}

/// Give the innermost label or attributes that wait the statement they are on.
///
/// \param p The parser.
/// \param stmt The statement, or NULL for nothing; receives the label with it, or the statement
///   alone, marked, if nothing is left of the label; or the statement with its attributes, or alone
///   if it keeps none.
static void completePrefix(Parser *p, Stmt **stmt) {
  PendingStmt top = *(PendingStmt *)ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  ParserStack_truncate(&p->pendingStmts_, pendingCount(p) - 1, sizeof(PendingStmt));
  Parser_restoreDepths(p, top.start);
  Stmt *s = top.node;
  Stmt *part = *stmt;
  if (top.kind == PENDING_ATTRIBUTED) {
    if (part)
      *stmt = Sema_actOnAttributed(p->sema_, s, part, p->stmtContext_.switchTarget);
    return;
  }
  if (top.kind != PENDING_LOST_CASE) {
    if (part && part->kind == STMT_DECL) {
      SourceMgr_reportWarning(
          p->sm_,
          part->range.start,
          WARN_C23_FREE_LABEL,
          "label followed by a declaration is a C23 extension");
    }
    if (!part)
      part = lostStmt(p, p->prevEnd_);
  }
  bool ok = s != NULL;
  if (top.kind == PENDING_LABEL) {
    s->u.label.body = part;
    ok = Sema_actOnLabel(p->sema_, s, top.attrs);
  } else if (ok) {
    s->u.caseLabel.body = part;
    if (top.kind == PENDING_DEFAULT)
      ok = Sema_actOnDefault(p->sema_, s, p->stmtContext_.switchTarget);
  }
  if (ok) {
    s->range.end = part->range.end;
    Stmt_noteErrors(s);
  } else if (part) {
    part->hasError = true;
  }
  *stmt = top.isNothing ? NULL : ok ? s : part;
}

/// Give the innermost statement that waits the statement in it, and close their scopes. If it is an
/// `if` with an `else` after that statement, it goes on waiting.
///
/// \param p The parser.
/// \param stmt The statement in it, or NULL for nothing; receives what the one that waited is,
///   which is NULL if nothing is left of it.
/// \param elseLoc The last `else` of the statement in it, if that ends with the one after the
///   `else` and an `if` around it without `else` may be the one it is meant for; NULL if not.
///   Receives the same of what waited. As in Clang, a label and `do` have none, whatever is in
///   them, and that something is lost to an error changes nothing.
/// \return false if it goes on waiting.
static bool completeInnermost(Parser *p, Stmt **stmt, SMLoc *elseLoc) {
  PendingStmt *top = ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  if (PendingStmtKind_isPrefix(top->kind)) {
    if (top->kind != PENDING_ATTRIBUTED)
      *elseLoc = NULL;
    completePrefix(p, stmt);
    return true;
  }
  Sema_popScope(p->sema_);
  Stmt *s = top->node;
  Stmt *part = *stmt;
  Stmt *result = part && !top->isNothing ? s : NULL;
  switch (top->kind) {
  case PENDING_THEN:
    s->u.ifElse.then = part;
    if (Parser_keyword(p) == KW_else) {
      SMRange kw = Parser_consume(p);
      s->u.ifElse.elseLoc = kw.start;
      s->range.end = kw.end;
      top->kind = PENDING_ELSE;
      Sema_pushScope(p->sema_, SCOPE_CONTROL);
      return false;
    }
    if (*elseLoc)
      Sema_warnDanglingElse(p->sema_, *elseLoc);
    *elseLoc = NULL;
    break;
  case PENDING_ELSE:
    // One of the two is enough.
    if (part && !s->u.ifElse.then)
      s->u.ifElse.then = lostStmt(p, part->range.start);
    else if (!part && s->u.ifElse.then)
      part = lostStmt(p, s->range.end);
    s->u.ifElse.otherwise = part;
    *elseLoc = s->u.ifElse.elseLoc;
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
    *elseLoc = NULL;
    break;
  case PENDING_SWITCH:
    s->u.switchOn.body = part;
    break;
  case PENDING_CASE:
  case PENDING_DEFAULT:
  case PENDING_LABEL:
  case PENDING_LOST_CASE:
  case PENDING_ATTRIBUTED:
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
  if (result && kind == PENDING_SWITCH && !Sema_finishSwitch(p->sema_, s))
    result = NULL;
  if (result && (kind == PENDING_THEN || kind == PENDING_SWITCH))
    Sema_warnEmptyBody(p->sema_, result);
  if (result)
    Stmt_noteErrors(result);
  Sema_popScope(p->sema_);
  Parser_restoreDepths(p, start);
  *stmt = result;
  return true;
}

/// Parse a statement, or the beginning of one, after a label or not. A `}` right after a label ends
/// a block without a statement, which is C23's.
///
/// \param p The parser.
/// \param place Where it is.
/// \param stmt Receives the statement, or NULL if nothing is left of it.
/// \return false if a statement is wanted still.
static bool parseInBlock(Parser *p, StmtPlace place, Stmt **stmt) {
  size_t pending = pendingCount(p);
  BracketDepths start = Parser_bracketDepths(p);
  if (Parser_parseStatement(p, place, stmt)) {
    Parser_restoreDepths(p, start);
    return true;
  }
  PendingStmt *top = ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  if (pendingCount(p) != pending)
    top->start = start;
  if (Parser_kind(p) != TOK_RBRACE || !PendingStmtKind_isPrefix(top->kind) ||
      top->kind == PENDING_LOST_CASE || top->kind == PENDING_ATTRIBUTED)
    return false;
  SourceMgr_reportWarning(
      p->sm_,
      Parser_tokLoc(p),
      WARN_C23_FREE_LABEL,
      "label at end of compound statement is a C23 extension");
  *stmt = Stmt_create(p->sema_->cur, STMT_NULL, (SMRange){p->prevEnd_, p->prevEnd_});
  return true;
}

/// \param p The parser, in a block.
/// \param base The number of statements that waited before the block.
/// \return where the statement at the current token is.
static StmtPlace currentPlace(Parser *p, size_t base) {
  if (pendingCount(p) == base)
    return STMT_PLACE_ITEM;
  const PendingStmt *top = ParserStack_top(&p->pendingStmts_, sizeof(PendingStmt));
  if (!PendingStmtKind_isPrefix(top->kind))
    return STMT_PLACE_PART;
  return top->place == STMT_PLACE_ITEM ? STMT_PLACE_LABELED : top->place;
}

/// \param s A statement.
/// \return whether it is a loop whose body is a `;`: one that Sema_warnEmptyLoopBody() looks at.
static bool isEmptyLoop(const Stmt *s) {
  const Stmt *body = s->kind == STMT_WHILE ? s->u.loop.body
      : s->kind == STMT_FOR                ? s->u.forLoop.body
                                           : NULL;
  return body && body->kind == STMT_NULL;
}

Stmt *Parser_parseCompound(Parser *p) {
  ParserBracket br;
  if (!Parser_openBracket(p, &br))
    return NULL;
  size_t base = pendingCount(p);
  size_t first = ParserStack_count(&p->stmtItems_, sizeof(Stmt *));
  bool hasError = false, hasEmptyLoop = false;
  for (;;) {
    StmtPlace place = currentPlace(p, base);
    if (Parser_kind(p) == CTOK_PRAGMA_PACK) {
      Parser_applyPragma(p);
      continue;
    }
    if (place == STMT_PLACE_ITEM && (Parser_kind(p) == TOK_RBRACE || Parser_kind(p) == TOK_EOF))
      break;
    unsigned errors = SourceMgr_getErrorCount(p->sm_);
    Stmt *stmt;
    if (!parseInBlock(p, place, &stmt))
      continue;
    // It may complete those that wait, the innermost first.
    bool done = true;
    SMLoc elseLoc = NULL;
    while (done && pendingCount(p) > base)
      done = completeInnermost(p, &stmt, &elseLoc);
    if (!done)
      continue;
    // `int;` leaves nothing without an error.
    if (stmt ? stmt->hasError
             : SourceMgr_getErrorCount(p->sm_) != errors || place != STMT_PLACE_ITEM)
      hasError = true;
    if (!stmt)
      continue;
    ParserStack_push(&p->stmtItems_, &stmt, sizeof(stmt));
    hasEmptyLoop |= isEmptyLoop(stmt);
  }
  SMLoc closeLoc = Parser_tokLoc(p);
  if (!Parser_closeBracket(p, &br)) {
    closeLoc = NULL;
    hasError = true;
  }
  Stmt *s = Stmt_create(p->sema_->cur, STMT_COMPOUND, (SMRange){br.openLoc, p->prevEnd_});
  s->u.compound.closeLoc = closeLoc;
  s->hasError = hasError;
  size_t count = ParserStack_count(&p->stmtItems_, sizeof(Stmt *)) - first;
  if (count) {
    s->u.compound.items = BumpAlloc_alloc(p->sema_->cur, count * sizeof(Stmt *));
    memcpy(s->u.compound.items, (Stmt **)p->stmtItems_.data + first, count * sizeof(Stmt *));
    s->u.compound.count = count;
  }
  for (size_t i = 1; hasEmptyLoop && i < count; ++i)
    Sema_warnEmptyLoopBody(p->sema_, s->u.compound.items[i - 1], s->u.compound.items[i]);
  ParserStack_truncate(&p->stmtItems_, first, sizeof(Stmt *));
  return s;
}

void Parser_parseFunctionBody(Parser *p, Decl *fn, const DeclChunk *params) {
  assert(!p->prototypeDepth_ && !p->inRecord_ && !p->colonTaken_ && "at file scope");
  FunctionState state;
  Sema_startFunctionBody(p->sema_, &state, fn);
  Sema_enterBodyScope(p->sema_, params);
  ParserStmtContext outer = p->stmtContext_;
  p->stmtContext_ = (ParserStmtContext){NULL, NULL, NULL};
  Stmt *body = Parser_parseCompound(p);
  p->stmtContext_ = outer;
  Sema_popScope(p->sema_);
  Sema_finishFunctionBody(p->sema_, body);
  if (body && p->bodyObserver_)
    p->bodyObserver_(p->bodyObserverContext_, fn);
  fn->u.function.body = NULL;
  Sema_releaseBody(p->sema_);
}
