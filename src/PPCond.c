/// \file PPCond.c
/// Conditional inclusion (C11 6.10.1): #if, #ifdef, #ifndef, #elif, #else and #endif, the stack
/// of open conditionals (PP::conds_), and the skipping of groups.
///
/// A skipped group is read line by line straight from the lexer, with its literals quiet (see
/// PPLex_setQuietLiterals()), so that an apostrophe in text that is not C is not an error; the
/// other diagnostics of the lexer are still reported. Only the six conditional directives are
/// recognized there; the others, known or not, are ignored. Of a conditional directive only the
/// name is read, except in two cases, where the rest of the line is read with the literals not
/// quiet, as in a processed group: the expression of an #elif of the conditional being skipped
/// while none of its groups has been taken, which is evaluated, and the rest of the line of an
/// #else or #endif of a conditional that is not nested in a skipped group, which is checked for
/// extra tokens. Skipping runs inside the directive that started it and ends at the directive that
/// makes a group processed, or at the end of the buffer.

#include "PPInternal.h"

/// What a conditional directive met in a skipped group does to the skipping.
typedef enum SkipResult {
  /// The group that follows is skipped too.
  SKIP_CONTINUE,
  /// The group that follows is processed.
  SKIP_END,
} SkipResult;

/// \param pp The preprocessor.
/// \return the innermost open conditional of the active buffer, or NULL if there is none.
static PPCond *innermost(PP *pp) {
  return pp->conds_.size > pp->condBase_ ? VarSizeVector_back(&pp->conds_) : NULL;
}

/// Open a conditional.
///
/// \param pp The preprocessor.
/// \param loc The location of the directive name.
/// \param taken Whether a group of it counts as taken already.
/// \param nested Whether it is nested in a skipped group.
static void pushCond(PP *pp, SMLoc loc, bool taken, bool nested) {
  PPCond *cond = VarSizeVector_pushBack(&pp->conds_);
  cond->loc = loc;
  cond->taken = taken;
  cond->sawElse = false;
  cond->nested = nested;
}

/// Evaluate the condition of #ifdef or #ifndef. The current token is the directive name; on
/// return the current token ends the directive. The name __VA_ARGS__ gets the warning of
/// PP_warnVaArgs() and is then looked up like any other name.
///
/// \param pp The preprocessor.
/// \param name The directive name, for the messages.
/// \param value Receives whether the name is defined as a macro.
/// \param macroName Receives the name.
/// \return false if the name is missing or is not an identifier: the error has been reported.
static bool evalIfdef(PP *pp, const char *name, bool *value, UniqString **macroName) {
  const Token *tok = PP_readMacroName(pp);
  if (!tok)
    return false;
  if (tok->u.ident == pp->pp_va_args_)
    PP_warnVaArgs(pp, tok->range.start);
  *macroName = tok->u.ident;
  *value = PP_findMacro(pp, tok->u.ident) != NULL;
  PP_nextTok(pp);
  PP_checkEndOfDirective(pp, name);
  return true;
}

/// Evaluate the expression of #if or #elif, with the lexer's literal diagnostics on (the caller
/// may be skipping). The current token is the directive name; on return the current token ends
/// the directive.
///
/// \param pp The preprocessor.
/// \return whether the condition is true; an invalid expression is false.
static bool evalExpression(PP *pp) {
  PPLex_setQuietLiterals(&pp->lex_, false);
  bool value;
  PP_evalCondition(pp, &value);
  return value;
}

/// Check the end of an #else or #endif met while skipping, for a conditional that is not nested
/// in a skipped group, with the lexer's literal diagnostics on, so that the line reports what it
/// would report in a processed group. The current token is the directive name; on return the
/// current token ends the directive, and the literals of the lexer are not quiet.
///
/// \param pp The preprocessor.
/// \param name The directive name, for the message.
static void checkEndOfSkippedDirective(PP *pp, const char *name) {
  PPLex_setQuietLiterals(&pp->lex_, false);
  PP_nextTok(pp);
  PP_checkEndOfDirective(pp, name);
}

/// Update the guard detection state of the active buffer for an #elif, #else or #endif of a
/// conditional of the buffer: if it belongs to the conditional opened by the #ifndef of the
/// guard, its #endif closes the guard and its #elif or #else means there is no guard.
///
/// \param pp The preprocessor. The conditional of the directive is the innermost one, still
///   open.
/// \param ident The directive name.
static void checkGuardEnd(PP *pp, UniqString *ident) {
  if (pp->guardState_ == PP_GUARD_OPEN && pp->conds_.size == pp->condBase_ + 1)
    pp->guardState_ = ident == pp->pp_endif_ ? PP_GUARD_CLOSED : PP_GUARD_NONE;
}

/// Handle a directive in a skipped group. The current token is its name, an identifier. Only an
/// #elif whose expression is evaluated and the #else or #endif of a conditional that is not
/// nested in a skipped group read the rest of their line; every other directive returns with its
/// name still current.
///
/// On return with SKIP_END, the current token is the TOK_EOL or TOK_EOF that ends the directive.
/// With SKIP_CONTINUE, it is that token or still the name, the caller skips the rest of the line,
/// and the literals of the lexer are quiet.
///
/// \param pp The preprocessor.
/// \return SKIP_END if the group that follows is processed, SKIP_CONTINUE if it is skipped or
///   the directive is not a conditional one.
static SkipResult skippedDirective(PP *pp) {
  UniqString *ident = pp->lex_.tok.u.ident;
  SMLoc loc = pp->lex_.tok.range.start;

  if (ident == pp->pp_if_ || ident == pp->pp_ifdef_ || ident == pp->pp_ifndef_) {
    pushCond(pp, loc, true, true);
    return SKIP_CONTINUE;
  }

  PPCond *cond = innermost(pp);
  // The group being skipped belongs to a conditional of this buffer.
  assert(cond != NULL && "a skipped group is in an open conditional");
  if (ident == pp->pp_elif_ || ident == pp->pp_else_ || ident == pp->pp_endif_)
    checkGuardEnd(pp, ident);

  if (ident == pp->pp_elif_) {
    if (cond->sawElse) {
      SourceMgr_reportError(PP_getSourceMgr(pp), loc, "#elif after #else");
      return SKIP_CONTINUE;
    }
    if (cond->taken)
      return SKIP_CONTINUE;
    if (!evalExpression(pp)) {
      PPLex_setQuietLiterals(&pp->lex_, true);
      return SKIP_CONTINUE;
    }
    cond->taken = true;
    return SKIP_END;
  }

  if (ident == pp->pp_else_) {
    if (cond->sawElse)
      SourceMgr_reportError(PP_getSourceMgr(pp), loc, "#else after #else");
    cond->sawElse = true;
    if (!cond->nested)
      checkEndOfSkippedDirective(pp, "else");
    if (cond->taken) {
      PPLex_setQuietLiterals(&pp->lex_, true);
      return SKIP_CONTINUE;
    }
    cond->taken = true;
    return SKIP_END;
  }

  if (ident == pp->pp_endif_) {
    bool nested = cond->nested;
    VarSizeVector_popBack(&pp->conds_);
    if (nested)
      return SKIP_CONTINUE;
    // A conditional that is not nested in a skipped group was opened in a processed one.
    checkEndOfSkippedDirective(pp, "endif");
    return SKIP_END;
  }

  return SKIP_CONTINUE;
}

/// Skip lines up to the directive that makes a group processed, or to the end of the buffer.
/// The current token is the last token of the directive whose group is skipped, or one before
/// it on its line; on return the current token is the TOK_EOL or TOK_EOF that ends the last
/// line read. The literals of the lexer are quiet meanwhile, and not quiet on return.
///
/// \param pp The preprocessor.
static void skipGroup(PP *pp) {
  PPLex_setQuietLiterals(&pp->lex_, true);
  PP_skipLine(pp);
  while (pp->lex_.tok.kind != TOK_EOF) {
    // At the start of a line.
    const Token *tok = PP_nextTok(pp);
    if (tok->kind == TOK_WHITESPACE)
      tok = PP_nextTok(pp);
    if (tok->kind == TOK_POUND) {
      PP_nextTok(pp);
      tok = PP_skipWs(pp);
      if (tok->kind == TOK_IDENT && skippedDirective(pp) == SKIP_END)
        break;
    }
    PP_skipLine(pp);
  }
  PPLex_setQuietLiterals(&pp->lex_, false);
}

/// Execute #if, #ifdef or #ifndef in a processed group. The current token is the directive
/// name.
///
/// \param pp The preprocessor.
/// \param ident The directive name.
static void processIf(PP *pp, UniqString *ident) {
  SMLoc loc = pp->lex_.tok.range.start;
  bool value = false;
  UniqString *macroName = NULL;
  if (ident == pp->pp_if_) {
    value = evalExpression(pp);
  } else if (evalIfdef(pp, ident->data, &value, &macroName)) {
    if (ident == pp->pp_ifndef_) {
      value = !value;
      // The first directive of the file, a well-formed #ifndef: it may open a guard.
      if (pp->guardState_ == PP_GUARD_START) {
        pp->guardState_ = PP_GUARD_OPEN;
        pp->guardMacro_ = macroName;
      }
    }
  }
  // An #ifndef without a macro name.
  if (pp->guardState_ == PP_GUARD_START)
    pp->guardState_ = PP_GUARD_NONE;
  pushCond(pp, loc, value, false);
  if (!value)
    skipGroup(pp);
}

/// Execute #elif, #else or #endif at the end of a processed group. The current token is the
/// directive name.
///
/// \param pp The preprocessor.
/// \param ident The directive name.
static void processElse(PP *pp, UniqString *ident) {
  SMLoc loc = pp->lex_.tok.range.start;
  PPCond *cond = innermost(pp);
  if (!cond) {
    SourceMgr_reportError(PP_getSourceMgr(pp), loc, "#%s without #if", ident->data);
    PP_skipLine(pp);
    return;
  }
  // The group that ends here was processed, so it was taken.
  assert(cond->taken && !cond->nested && "a processed group was taken");
  checkGuardEnd(pp, ident);

  if (ident == pp->pp_endif_) {
    VarSizeVector_popBack(&pp->conds_);
    PP_nextTok(pp);
    PP_checkEndOfDirective(pp, "endif");
    return;
  }

  if (ident == pp->pp_elif_) {
    // Its tokens are not checked: skipping starts right away.
    if (cond->sawElse)
      SourceMgr_reportError(PP_getSourceMgr(pp), loc, "#elif after #else");
  } else {
    if (cond->sawElse)
      SourceMgr_reportError(PP_getSourceMgr(pp), loc, "#else after #else");
    cond->sawElse = true;
    PP_nextTok(pp);
    PP_checkEndOfDirective(pp, "else");
  }
  skipGroup(pp);
}

bool PP_processConditional(PP *pp) {
  UniqString *ident = pp->lex_.tok.u.ident;
  if (ident == pp->pp_if_ || ident == pp->pp_ifdef_ || ident == pp->pp_ifndef_) {
    processIf(pp, ident);
    return true;
  }
  if (ident == pp->pp_elif_ || ident == pp->pp_else_ || ident == pp->pp_endif_) {
    processElse(pp, ident);
    return true;
  }
  return false;
}

void PP_reportOpenConditionals(PP *pp) {
  while (pp->conds_.size > pp->condBase_) {
    PPCond *cond = VarSizeVector_back(&pp->conds_);
    SourceMgr_reportError(PP_getSourceMgr(pp), cond->loc, "unterminated conditional directive");
    VarSizeVector_popBack(&pp->conds_);
  }
}

void PP_discardOpenConditionals(PP *pp) {
  VarSizeVector_resize(&pp->conds_, pp->condBase_, NULL);
}
