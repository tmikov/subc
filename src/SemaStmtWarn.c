/// \file SemaStmtWarn.c
/// Clang's warnings on by default about how a statement is written: an assignment as a condition,
/// `==` in parentheses of its own as one, a `;` as a body on the line of the `)`, an `else` that
/// may be meant for another `if`, a `switch` on a truth value. Each is given at once, not at the
/// end of the body.

#include "SemaExprInternal.h"
#include "SemaStmt.h"

#include "SourceBuffer.h"

#include <assert.h>

// ---------------------------------------------------------------------------------------------
// Conditions

/// Clang's DiagnoseAssignmentAsCondition().
///
/// \param s The state.
/// \param cond The condition.
static void warnAssignment(Sema *s, const Expr *cond) {
  if (cond->kind != EXPR_ASSIGN)
    return;
  ExprOp op = cond->u.assign.op;
  if (op != EXPR_OP_ASSIGN && op != EXPR_OP_OR_ASSIGN)
    return;
  Sema_warnWithNotes(
      s,
      WARN_PARENTHESES,
      cond->loc,
      "using the result of an assignment as a condition without parentheses",
      "place parentheses around the assignment to silence this warning",
      op == EXPR_OP_ASSIGN
          ? "use '==' to turn this assignment into an equality comparison"
          : "use '!=' to turn this compound assignment into an inequality comparison");
}

/// Clang's DiagnoseEqualityWithExtraParens().
///
/// \param s The state.
/// \param paren The condition, in parentheses.
static void warnExtraParens(Sema *s, const Expr *paren) {
  if (Expr_isUnchecked(paren))
    return;
  const Expr *e = Expr_ignoreParensAndSelections(paren);
  if (e->kind != EXPR_BINARY || e->u.binary.op != EXPR_OP_EQ ||
      !Sema_isModifiableLvalue(Sema_ignoreParenImpCasts(e->u.binary.lhs)) ||
      Sema_isInMacro(s, paren->range.start))
    return;
  Sema_warnWithNotes(
      s,
      WARN_PARENTHESES_EQUALITY,
      e->loc,
      "equality comparison with extraneous parentheses",
      "remove extraneous parentheses around the comparison to silence this warning",
      "use '=' to turn this equality comparison into an assignment");
}

void Sema_warnConditionForm(Sema *s, const Expr *cond) {
  assert(s && cond && "a condition");
  warnAssignment(s, cond);
  if (cond->kind == EXPR_PAREN)
    warnExtraParens(s, cond);
}

void Sema_warnSwitchCondition(Sema *s, SMLoc kwLoc, const Expr *cond) {
  assert(s && cond && "what a switch selects by");
  if (Expr_hasFlag(cond, EXPR_FLAG_BOOLEAN) && !Expr_isUnchecked(cond))
    SourceMgr_reportWarning(s->sm, kwLoc, WARN_SWITCH_BOOL, "switch condition has boolean value");
}

void Sema_warnDanglingElse(Sema *s, SMLoc elseLoc) {
  assert(s && elseLoc && "an else");
  SourceMgr_reportWarning(
      s->sm, elseLoc, WARN_DANGLING_ELSE, "add explicit braces to avoid dangling else");
}

// ---------------------------------------------------------------------------------------------
// Empty bodies

/// The most macro expansions in each other that a token of an empty body is looked for through.
/// With a loop at every depth of a deep nest, the steps would grow as the square of the depth.
#define MAX_EXPANSION_DEPTH 100

/// SourceMgr_getExpansionLoc() in a bounded number of steps.
///
/// \param s The state.
/// \param loc A token.
/// \return where the outermost macro it comes from is invoked, or \p loc if it comes from none;
/// NULL
///   if more than MAX_EXPANSION_DEPTH expansions are around it.
static SMLoc getExpansionLoc(const Sema *s, SMLoc loc) {
  SourceExpansionInfo info;
  for (unsigned depth = 0; SourceMgr_getExpansionInfo(s->sm, loc, &info); ++depth) {
    if (depth == MAX_EXPANSION_DEPTH)
      return NULL;
    loc = info.invocationLoc;
  }
  return loc;
}

/// Find the line a token is on, as Clang has it: of one that is the first thing after a `\` at the
/// end of a line, that is where the `\` is.
///
/// \param s The state.
/// \param loc The token, in no macro expansion, or NULL.
/// \param line Receives the line.
/// \param column Receives the distance in bytes from the start of the line.
/// \return false if it is nowhere.
static bool getTokenLine(const Sema *s, SMLoc loc, SourceBufferLineInfo *line, size_t *column) {
  SourceBuffer *sb;
  if (!loc)
    return false;
  SourceMgr_getExpansionLocAndBuffer(s->sm, loc, &sb);
  if (!sb || !SourceBuffer_getLineInfo(sb, loc, line))
    return false;
  *column = (size_t)(loc - line->lineContents.data);
  // The buffer of the lines joined by `\` starts with the first of them.
  if (*column || !SourceBuffer_getBaseLocation(sb) || !SourceBuffer_isValidLocation(sb, loc - 1) ||
      !SourceBuffer_getLineInfo(sb, loc - 1, line))
    return true;
  *column = (size_t)(loc - line->lineContents.data);
  return true;
}

/// Clang's ShouldDiagnoseEmptyStmtBody(): whether a body is a `;` on the line of what is before it.
/// As in Clang the number of the line a `#line` gives the one is compared with the number of the
/// line of the other in its file.
///
/// \param s The state.
/// \param before Where the `)` before the body is, or for a `switch` the last token before it; NULL
///   if it is not there.
/// \param body The body, or NULL.
/// \return false also if the `;` is right after a macro without a token in it, and if the `)` is in
///   too many expansions.
static bool isEmptyBody(const Sema *s, SMLoc before, const Stmt *body) {
  if (!before || !body || body->kind != STMT_NULL || body->isAfterEmptyMacro)
    return false;
  SourceBufferLineInfo beforeLine, semiLine;
  size_t column;
  return getTokenLine(s, getExpansionLoc(s, before), &beforeLine, &column) &&
      getTokenLine(s, SourceMgr_getSpellingLoc(s->sm, body->range.start), &semiLine, &column) &&
      beforeLine.logicalLineNo == semiLine.physicalLineNo + 1;
}

/// \param s The state.
/// \param body The empty body.
/// \param message The warning.
static void reportEmptyBody(Sema *s, const Stmt *body, const char *message) {
  Sema_warnWithNotes(
      s,
      WARN_EMPTY_BODY,
      body->range.start,
      message,
      "put the semicolon on a separate line to silence this warning",
      NULL);
}

void Sema_warnEmptyBody(Sema *s, const Stmt *stmt) {
  assert(s && stmt && (stmt->kind == STMT_IF || stmt->kind == STMT_SWITCH) && "if or switch");
  if (stmt->kind == STMT_SWITCH) {
    if (isEmptyBody(s, stmt->u.switchOn.condEndLoc, stmt->u.switchOn.body))
      reportEmptyBody(s, stmt->u.switchOn.body, "switch statement has empty body");
  } else if (isEmptyBody(s, stmt->u.ifElse.rParenLoc, stmt->u.ifElse.then)) {
    assert(!stmt->u.ifElse.elseLoc && "Clang says nothing of an if with an else");
    reportEmptyBody(s, stmt->u.ifElse.then, "if statement has empty body");
  }
}

/// \param s The state.
/// \param stmt A statement.
/// \param column Receives the column it starts in, that of the macro invocation if it comes from
///   one (see getTokenLine()).
/// \return false if it is nowhere, or in too many expansions.
static bool getStartColumn(const Sema *s, const Stmt *stmt, size_t *column) {
  SourceBufferLineInfo line;
  return getTokenLine(s, getExpansionLoc(s, stmt->range.start), &line, column);
}

void Sema_warnEmptyLoopBody(Sema *s, const Stmt *loop, const Stmt *next) {
  assert(s && loop && next && "a loop and what follows it");
  bool isFor = loop->kind == STMT_FOR;
  if (!isFor && loop->kind != STMT_WHILE)
    return;
  const Stmt *body = isFor ? loop->u.forLoop.body : loop->u.loop.body;
  if (!isEmptyBody(s, isFor ? loop->u.forLoop.rParenLoc : loop->u.loop.rParenLoc, body))
    return;
  if (next->kind != STMT_COMPOUND) {
    size_t column, nextColumn;
    if (!getStartColumn(s, loop, &column) || !getStartColumn(s, next, &nextColumn) ||
        nextColumn <= column)
      return;
  }
  reportEmptyBody(s, body, isFor ? "for loop has empty body" : "while loop has empty body");
}
