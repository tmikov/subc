/// \file ParseLabel.c
/// The parser of `switch` (C11 6.8.4.2), of the labels of statements (6.8.1) and of `goto`
/// (6.8.6.1), with Clang 18's recovery. A label waits for the statement it is on as a statement
/// waits for the one in it (see ParseBody.c).

#include "ParseStmtInternal.h"

#include <assert.h>
#include <string.h>

COMPILER_NEVER_INLINE bool Parser_parseSwitch(Parser *p) {
  SMRange kw = Parser_consume(p);
  Stmt *s = Stmt_create(p->sema_->cur, STMT_SWITCH, kw);
  Sema_pushScope(p->sema_, SCOPE_CONTROL);
  ParsedCondition cond;
  if (!Parser_parseCondition(p, kw.start, STMT_SWITCH, &cond)) {
    Sema_popScope(p->sema_);
    return false;
  }
  s->u.switchOn.cond = cond.expr;
  s->u.switchOn.condEndLoc = cond.endLoc;
  s->u.switchOn.rParenLoc = cond.rParenLoc;
  Sema_warnSwitchCondition(p->sema_, kw.start, cond.expr);
  Parser_pushPending(p, PENDING_SWITCH, s, false);
  return true;
}

/// Consume the `:` after `case c` or `default`. A `;` in its place is taken for one after
/// Clang's error, and anything else is what follows it.
///
/// \param p The parser.
/// \param name The keyword.
static void finishWithColon(Parser *p, const char *name) {
  if (Parser_tryConsume(p, TOK_COLON))
    return;
  bool semi = Parser_kind(p) == TOK_SEMI;
  SourceMgr_reportError(
      p->sm_, semi ? Parser_tokLoc(p) : p->prevEnd_, "expected ':' after '%s'", name);
  if (semi)
    Parser_consume(p);
}

/// Skip what is left of the constant of a `case` after an error.
///
/// \param p The parser.
/// \return whether it ends at a `:` or a `}`, which is not consumed.
static bool skipCaseValue(Parser *p) {
  return Parser_skipUntil(
      p, TOK_COLON, TOK_RBRACE, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH);
}

COMPILER_NEVER_INLINE bool Parser_parseCase(Parser *p, StmtPlace place) {
  Stmt *target = p->stmtContext_.switchTarget;
  SMRange range = Parser_consume(p);
  CaseValue value = {NULL, NULL};
  UndeclaredMark open = Sema_openUndeclared(p->sema_);
  Expr *e = Parser_parseOpenConstant(p);
  // As in Clang, one with an undeclared identifier is still there where there is no `switch`.
  Expr *declared = Sema_closeUndeclared(p->sema_, open, e);
  if (target)
    e = declared;
  if (e)
    Sema_checkCaseValue(p->sema_, target, e, &value);
  bool isRange = Parser_kind(p) == TOK_DOTDOTDOT;
  if (isRange) {
    Parser_reportUnsupported(p, "ranges of 'case' are");
    if (target)
      target->u.switchOn.lacksCase = true;
  }
  if ((isRange || !value.expr) && !skipCaseValue(p)) {
    Parser_dropCases(p, place);
    return false;
  }
  finishWithColon(p, "case");
  range.end = p->prevEnd_;
  Stmt *s = NULL;
  if (!isRange) {
    s = Sema_actOnCase(p->sema_, range, target, &value);
    if (!s) {
      Parser_loseCase(p, place);
      return true;
    }
  }
  Parser_pushLabel(p, PENDING_CASE, place, s, NULL);
  return true;
}

COMPILER_NEVER_INLINE void Parser_parseCaseWithoutKeyword(Parser *p, StmtPlace place, Expr *e) {
  Stmt *target = p->stmtContext_.switchTarget;
  CaseValue value;
  Sema_takeCaseValue(p->sema_, target, e, &value);
  Parser_consume(p);
  Stmt *s = Sema_actOnCase(p->sema_, (SMRange){e->range.start, p->prevEnd_}, target, &value);
  s->hasError = true;
  Parser_pushLabel(p, PENDING_CASE, place, s, NULL);
}

COMPILER_NEVER_INLINE void Parser_parseDefault(Parser *p, StmtPlace place) {
  Stmt *s = Stmt_create(p->sema_->cur, STMT_DEFAULT, Parser_consume(p));
  finishWithColon(p, "default");
  s->range.end = p->prevEnd_;
  Parser_pushLabel(p, PENDING_DEFAULT, place, s, NULL);
}

COMPILER_NEVER_INLINE void Parser_parseLabel(Parser *p, StmtPlace place, AttrList *leading) {
  Ident *id = Parser_tok(p)->u.ident;
  SMRange range = Parser_consume(p);
  Stmt *s = Stmt_create(p->sema_->cur, STMT_LABEL, range);
  s->u.label.decl = Sema_lookupLabel(p->sema_, id, range);
  Parser_consume(p);
  AttrList attrs;
  AttrList_init(&attrs);
  if (Parser_keyword(p) == KW___attribute__)
    Parser_parseAttributes(p, &attrs, 0);
  // As in Clang, those before the label come last.
  if (leading)
    AttrList_appendList(&attrs, leading);
  s->range.end = p->prevEnd_;
  AttrList *kept = NULL;
  if (attrs.first) {
    kept = BumpAlloc_alloc(p->sema_->cur, sizeof(*kept));
    *kept = attrs;
  }
  Parser_pushLabel(p, PENDING_LABEL, place, s, kept);
}

COMPILER_NEVER_INLINE Stmt *Parser_parseGoto(Parser *p) {
  SMRange range = Parser_consume(p);
  Stmt *s = NULL;
  if (Parser_kind(p) == TOK_IDENT) {
    Ident *id = Parser_tok(p)->u.ident;
    SMRange name = Parser_consume(p);
    range.end = name.end;
    s = Sema_actOnGoto(p->sema_, range, Sema_lookupLabel(p->sema_, id, name));
  } else if (Parser_kind(p) == TOK_STAR) {
    Parser_reportUnsupported(p, "'goto' to a computed address is");
    Parser_skipStatement(p, false);
  } else {
    Parser_errorExpected(p, "identifier");
  }
  Parser_finishWithSemi(p, s, "goto");
  return s;
}

bool Parser_isLocalLabels(Parser *p) {
  return !strcmp(Parser_tok(p)->u.ident->name->str.data, "__label__") &&
      Parser_peekNext(p)->kind == TOK_IDENT;
}

COMPILER_NEVER_INLINE void Parser_skipLocalLabels(Parser *p) {
  Parser_reportUnsupported(p, "'__label__' is");
  do {
    Parser_consume(p);
    if (Parser_kind(p) != TOK_IDENT)
      break;
    Ident *id = Parser_tok(p)->u.ident;
    SMRange name = Parser_consume(p);
    Sema_lookupLabel(p->sema_, id, name)->invalid = true;
  } while (Parser_kind(p) == TOK_COMMA);
  Parser_skipStatement(p, true);
}
