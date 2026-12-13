/// \file PPDirective.c
/// Preprocessing directives: #define (C11 6.10.3), #undef (C11 6.10.3.5), #line (C11 6.10.4),
/// GNU line markers and #error (C11 6.10.5). The other directives are reported as invalid.
///
/// A directive is parsed straight from the lexer: its tokens are never macro-expanded.

#include "PPInternal.h"

#include "ParseString.h"
#include "StringBuffer.h"

#include <string.h>

/// The largest line number allowed by #line (C11 6.10.4p3).
#define PP_MAX_LINE_NUMBER 2147483647u

/// Lex the next token of the directive.
///
/// \param pp The preprocessor.
/// \return the new current token of the lexer.
static const Token *nextTok(PP *pp) {
  PPLex_next(&pp->lex_);
  return &pp->lex_.tok;
}

/// \param pp The preprocessor.
/// \return the current token of the lexer, or the one after it if it is white space.
static const Token *skipWs(PP *pp) {
  const Token *tok = &pp->lex_.tok;
  return tok->kind == TOK_WHITESPACE ? nextTok(pp) : tok;
}

/// \return true if \p tok ends a directive.
static inline bool isEndOfLine(const Token *tok) {
  return tok->kind == TOK_EOL || tok->kind == TOK_EOF;
}

/// Skip the rest of the directive, unless the current token already ends it.
///
/// \param pp The preprocessor.
static void skipLine(PP *pp) {
  if (!isEndOfLine(&pp->lex_.tok))
    PPLex_skipPastEOL(&pp->lex_);
}

/// Report an error at the current token and skip the rest of the directive.
///
/// \param pp The preprocessor.
/// \param message The error message.
static void errorAndSkip(PP *pp, const char *message) {
  SourceMgr_reportError(PP_getSourceMgr(pp), pp->lex_.tok.range.start, "%s", message);
  skipLine(pp);
}

/// Parse the digit sequence of a #line directive or a line marker (C11 6.10.4p3): decimal even
/// with leading zeros, from 1 to 2147483647. Reports an error if it is invalid. GCC accepts 0 in
/// a line marker (and emits `# 0 "<built-in>"` itself); we reject it, because a SourceBuffer
/// cannot represent logical line 0.
///
/// \param pp The preprocessor.
/// \param tok The token.
/// \param lineNo Receives the line number.
/// \return true if the line number is valid.
static bool parseLineNumber(PP *pp, const Token *tok, size_t *lineNo) {
  if (tok->kind != TOK_NUMBER) {
    SourceMgr_reportError(
        PP_getSourceMgr(pp), tok->range.start, "invalid line directive: expected integer");
    return false;
  }

  size_t value = 0;
  bool overflow = false;
  for (const char *p = tok->range.start; p != tok->range.end; ++p) {
    if (*p < '0' || *p > '9') {
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp),
          tok->range,
          "invalid line directive: the line number must be a simple digit sequence");
      return false;
    }
    // Check before accumulating, so that even a 32-bit size_t cannot wrap around.
    size_t digit = (size_t)(*p - '0');
    if (value > (PP_MAX_LINE_NUMBER - digit) / 10)
      overflow = true; // Keep checking the digits, but stop accumulating.
    else
      value = value * 10 + digit;
  }

  if (value == 0 || overflow) {
    SourceMgr_reportErrorWithRange(
        PP_getSourceMgr(pp),
        tok->range,
        "invalid line directive: the line number must be between 1 and 2147483647");
    return false;
  }
  *lineNo = value;
  return true;
}

/// Decode the file name of a #line directive, a character string literal, and intern it.
/// Reports an error if it is invalid.
///
/// \param pp The preprocessor.
/// \param tok The TOK_STRING token.
/// \param out Receives the interned file name.
/// \return true on success.
static bool internFileName(PP *pp, const Token *tok, UniqString **out) {
  if (tok->flags & TOKEN_FLAG_ERROR)
    return false; // Already reported.
  if (*tok->range.start != '"') {
    // C11 6.10.4p1: a wide string literal is not allowed.
    SourceMgr_reportError(
        PP_getSourceMgr(pp), tok->range.start, "invalid filename in line directive");
    return false;
  }

  StringBuffer strBuf;
  StringBuffer_init(&strBuf);
  StringRef name = {.data = tok->range.start + 1, .length = SMRange_size(tok->range) - 2};
  bool ok = true;
  if (tok->flags & TOKEN_FLAG_HAS_ESCAPE) {
    ok = ParseString_parseLiteral(PP_getSourceMgr(pp), tok->range, false, &strBuf);
    name = (StringRef){.data = strBuf.data, .length = strBuf.length};
  }
  if (ok)
    *out = StringTable_getString(pp->st_, name);
  StringBuffer_done(&strBuf);
  return ok;
}

/// Check the flags of a GNU line marker after its file name, which are otherwise ignored: 1
/// (entering an included file) or 2 (returning to a file), then 3 (a system header), then 4
/// (implicitly extern "C"), each optional but in this order, as GCC requires. Reports an error
/// if they are invalid.
///
/// \param pp The preprocessor. The current token is the first one after the file name that is
///   not white space.
/// \return true if the flags are valid, with the current token ending the directive; false
///   after reporting an error and skipping the rest of the directive.
static bool checkLineMarkerFlags(PP *pp) {
  unsigned last = 0;
  for (const Token *tok = &pp->lex_.tok; !isEndOfLine(tok);) {
    unsigned flag = 0;
    if (tok->kind == TOK_NUMBER && SMRange_size(tok->range) == 1 && *tok->range.start >= '1' &&
        *tok->range.start <= '4')
      flag = (unsigned)(*tok->range.start - '0');
    if (flag <= last || (last == 1 && flag == 2)) {
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp), tok->range, "invalid flag in line marker directive");
      skipLine(pp);
      return false;
    }
    last = flag;
    nextTok(pp);
    tok = skipWs(pp);
  }
  return true;
}

/// Execute a #line directive or a GNU line marker. The current token is the first token after
/// `line` (or after '#' for a line marker).
///
/// \param pp The preprocessor.
/// \param lineMarker True for a line marker, which may have flags after the file name (extra
///   tokens are an error), false for #line (extra tokens are a warning).
static void processLineDirective(PP *pp, bool lineMarker) {
  size_t lineNo;
  if (!parseLineNumber(pp, &pp->lex_.tok, &lineNo)) {
    skipLine(pp);
    return;
  }

  // The optional file name.
  UniqString *fileName = NULL;
  nextTok(pp);
  const Token *tok = skipWs(pp);
  if (!isEndOfLine(tok)) {
    if (tok->kind != TOK_STRING) {
      errorAndSkip(pp, "invalid filename in line directive");
      return;
    }
    if (!internFileName(pp, tok, &fileName)) {
      skipLine(pp);
      return;
    }
    nextTok(pp);
    tok = skipWs(pp);
  }

  if (lineMarker) {
    // Without a file name, the directive has ended already.
    if (!checkLineMarkerFlags(pp))
      return;
  } else if (!isEndOfLine(tok)) {
    SourceMgr_reportWarning(
        PP_getSourceMgr(pp),
        tok->range.start,
        WARN_EXTRA_TOKENS,
        "extra tokens at end of line directive");
    skipLine(pp);
  }

  PPLex_appendLogicalLineMapping(&pp->lex_, lineNo, fileName);
}

/// Parse the parameter list of a function-like macro definition into \p minfo, appending the
/// names to PP::paramNames_ and mapping them to their indexes in PP::params_. The current token
/// is the '('. On success the current token is the one after the ')'.
///
/// \param pp The preprocessor.
/// \param minfo The macro being defined.
/// \return true on success; on error, it is reported and the directive is skipped.
static bool parseParameterList(PP *pp, PPMacro *minfo) {
  assert(pp->lex_.tok.kind == TOK_LPAREN);
  minfo->paramCount = 0;
  minfo->variadic = false;
  minfo->paramStart = pp->paramNames_.size;
  UintptrVoidTable_clear(&pp->params_);

  nextTok(pp);
  const Token *tok = skipWs(pp);
  if (tok->kind == TOK_RPAREN) {
    nextTok(pp);
    return true;
  }

  for (;;) {
    if (tok->kind == TOK_IDENT) {
      if (tok->u.ident == pp->pp_va_args_)
        PP_warnVaArgs(pp, tok->range.start);
      bool inserted;
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_insertKey(&pp->params_, (uintptr_t)tok->u.ident, &inserted);
      if (!inserted) {
        SourceMgr_reportError(
            PP_getSourceMgr(pp),
            tok->range.start,
            "duplicated macro parameter name '%s'",
            tok->u.ident->data);
        goto fail;
      }
      entry->value = (void *)(uintptr_t)minfo->paramCount++;
      *(UniqString **)VarSizeVector_pushBack(&pp->paramNames_) = tok->u.ident;
      nextTok(pp);
      tok = skipWs(pp);
    } else if (tok->kind == TOK_DOTDOTDOT) {
      minfo->variadic = true;
      nextTok(pp);
      tok = skipWs(pp);
      if (tok->kind != TOK_RPAREN) {
        SourceMgr_reportError(
            PP_getSourceMgr(pp),
            tok->range.start,
            "expected ')' after '...' in macro parameter list");
        goto fail;
      }
    } else {
      SourceMgr_reportError(
          PP_getSourceMgr(pp),
          tok->range.start,
          "expected identifier or '...' in macro parameter list");
      goto fail;
    }

    if (tok->kind == TOK_RPAREN) {
      nextTok(pp);
      return true;
    }
    if (tok->kind != TOK_COMMA) {
      SourceMgr_reportError(
          PP_getSourceMgr(pp), tok->range.start, "expected ',' or ')' in macro parameter list");
      goto fail;
    }
    nextTok(pp);
    tok = skipWs(pp);
  }

fail:
  VarSizeVector_resize(&pp->paramNames_, minfo->paramStart, NULL);
  skipLine(pp);
  return false;
}

/// Check that each '#' in the replacement list of a function-like macro is followed by a
/// parameter (C11 6.10.3.2p1).
///
/// \param pp The preprocessor.
/// \param minfo The macro being defined, with its replacement list.
/// \return true if the replacement list is valid; otherwise an error has been reported.
static bool checkStringification(PP *pp, const PPMacro *minfo) {
  for (size_t i = minfo->replStart; i < minfo->replEnd; ++i) {
    const Token *tok = VarSizeVector_at(&pp->replacements_, i);
    if (tok->kind != TOK_POUND)
      continue;
    size_t j = i + 1;
    if (j < minfo->replEnd &&
        ((const Token *)VarSizeVector_at(&pp->replacements_, j))->kind == TOK_WHITESPACE)
      ++j;
    const Token *next = j < minfo->replEnd ? VarSizeVector_at(&pp->replacements_, j) : NULL;
    if (next && (next->kind == TOK_PP_MACRO_PARAM || next->kind == TOK_PP_MACRO_VA_ARGS)) {
      i = j;
      continue;
    }
    SourceMgr_reportErrorWithRange(
        PP_getSourceMgr(pp),
        (SMRange){.start = tok->range.start, .end = next ? next->range.start : tok->range.end},
        "'#' must be followed by a macro parameter");
    return false;
  }
  return true;
}

/// Collect the replacement list of the macro being defined into PP::replacements_. The current
/// token is the first one after the macro name or the parameter list. On return the current
/// token ends the directive.
///
/// \param pp The preprocessor.
/// \param minfo The macro being defined; its replacement list range is set.
/// \return true on success; on error, it is reported and nothing is added.
static bool collectReplacementList(PP *pp, PPMacro *minfo) {
  minfo->replStart = pp->replacements_.size;
  minfo->replEnd = minfo->replStart;

  const Token *tok = skipWs(pp);
  if (tok->kind == TOK_POUNDPOUND) {
    errorAndSkip(pp, "'##' cannot appear at start of macro expansion");
    return false;
  }

  for (; !isEndOfLine(tok); tok = nextTok(pp)) {
    Token copy = *tok;
    if (copy.kind == TOK_IDENT) {
      UintptrVoidTableEntry *entry =
          minfo->funcLike ? UintptrVoidTable_find(&pp->params_, (uintptr_t)copy.u.ident) : NULL;
      if (entry) {
        copy.kind = TOK_PP_MACRO_PARAM;
        copy.u.ppParamIndex = (size_t)(uintptr_t)entry->value;
      } else if (copy.u.ident == pp->pp_va_args_) {
        if (minfo->variadic) {
          copy.kind = TOK_PP_MACRO_VA_ARGS;
          copy.u.ppParamIndex = minfo->paramCount;
        } else {
          PP_warnVaArgs(pp, copy.range.start);
        }
      }
    } else if (copy.kind == TOK_POUNDPOUND) {
      // Only a '##' in a replacement list is an operator.
      copy.kind = TOK_PP_POUNDPOUND;
    }
    *(Token *)VarSizeVector_pushBack(&pp->replacements_) = copy;
  }

  // Trim the trailing white space.
  if (pp->replacements_.size > minfo->replStart &&
      ((Token *)VarSizeVector_back(&pp->replacements_))->kind == TOK_WHITESPACE)
    VarSizeVector_popBack(&pp->replacements_);
  minfo->replEnd = pp->replacements_.size;

  if (minfo->replEnd > minfo->replStart) {
    const Token *last = VarSizeVector_back(&pp->replacements_);
    if (last->kind == TOK_PP_POUNDPOUND) {
      SourceMgr_reportError(
          PP_getSourceMgr(pp), last->range.start, "'##' cannot appear at end of macro expansion");
      goto fail;
    }
  }
  if (minfo->funcLike && !checkStringification(pp, minfo))
    goto fail;
  return true;

fail:
  VarSizeVector_resize(&pp->replacements_, minfo->replStart, NULL);
  return false;
}

/// Compare two macro definitions (C11 6.10.3p2): they must be of the same kind, with the same
/// parameters spelled the same, and identical replacement lists, where any white space
/// separation is equivalent to any other.
///
/// \return true if the definitions are the same.
static bool equalMacros(PP *pp, const PPMacro *a, const PPMacro *b) {
  if (a->funcLike != b->funcLike || a->variadic != b->variadic || a->paramCount != b->paramCount ||
      a->replEnd - a->replStart != b->replEnd - b->replStart)
    return false;

  for (size_t i = 0; i < a->paramCount; ++i) {
    if (*(UniqString **)VarSizeVector_at(&pp->paramNames_, a->paramStart + i) !=
        *(UniqString **)VarSizeVector_at(&pp->paramNames_, b->paramStart + i))
      return false;
  }

  for (size_t i = a->replStart, j = b->replStart; i < a->replEnd; ++i, ++j) {
    const Token *tokA = VarSizeVector_at(&pp->replacements_, i);
    const Token *tokB = VarSizeVector_at(&pp->replacements_, j);
    if (tokA->kind != tokB->kind)
      return false;
    if (tokA->kind == TOK_WHITESPACE)
      continue;
    if (SMRange_size(tokA->range) != SMRange_size(tokB->range) ||
        memcmp(tokA->range.start, tokB->range.start, SMRange_size(tokA->range)) != 0)
      return false;
  }
  return true;
}

/// Define a macro, warning if it redefines a different macro. A new definition gets a new
/// record from PP::macroPool_; the record of a definition it replaces stays allocated until
/// PP_done(), like that of an undefined macro, because an expansion of the old definition may
/// still be in progress: a directive among the arguments of an invocation runs before the
/// expansion is pushed, and pushContext() disables and later enables that record. A definition
/// that repeats the existing one keeps its record: only the locations change, so that a later
/// diagnostic refers to the latest definition, as in GCC and Clang.
///
/// \param pp The preprocessor.
/// \param minfo The new definition.
static void defineMacro(PP *pp, const PPMacro *minfo) {
  bool inserted;
  UintptrVoidTableEntry *entry =
      UintptrVoidTable_insertKey(&pp->macros_, (uintptr_t)minfo->name, &inserted);
  if (!inserted) {
    PPMacro *old = entry->value;
    if (equalMacros(pp, old, minfo)) {
      // Directives run only when the context stack is empty (only then does readToken() read
      // the source), so the record in the table is not disabled. A record that a pending
      // expansion will disable is that of the same definition.
      assert(!old->disabled && "directives run with an empty context stack");
      *old = *minfo;
      return;
    }
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_sprintf(&msg, "'%s' macro redefined", minfo->name->data);
    DiagnosticInfo info = {
        .kind = DIAG_KIND_WARNING,
        .warningId = WARN_MACRO_REDEFINED,
        .primaryLoc = minfo->nameLoc,
        .message = msg.data,
    };
    DiagnosticInfo_addSecondaryLoc(&info, old->nameLoc, "previous definition is here");
    SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
    StringBuffer_done(&msg);
  }

  PPMacro *macro = FixedSizePool_alloc(&pp->macroPool_);
  *macro = *minfo;
  macro->disabled = false;
  entry->value = macro;
}

/// Check the name of the macro of a #define or #undef directive: `defined` cannot be one, and
/// the names of the predefined macros and __VA_ARGS__ get a warning (C11 6.10.8p2, 6.10.3p5).
///
/// \param pp The preprocessor.
/// \param tok The TOK_IDENT of the macro name.
/// \param define True for #define, false for #undef.
/// \return false if the name is `defined`: the error has been reported and the directive must
///   be skipped; true if the directive goes on, possibly after a warning.
static bool checkMacroName(PP *pp, const Token *tok, bool define) {
  UniqString *name = tok->u.ident;
  if (name == pp->pp_defined_) {
    SourceMgr_reportError(
        PP_getSourceMgr(pp), tok->range.start, "'defined' cannot be used as a macro name");
    return false;
  }
  if (name == pp->pp_va_args_) {
    PP_warnVaArgs(pp, tok->range.start);
    return true;
  }
  for (size_t i = 0; i != PP_BUILTIN_COUNT; ++i) {
    if (name == pp->builtinNames_[i]) {
      SourceMgr_reportWarning(
          PP_getSourceMgr(pp),
          tok->range.start,
          WARN_BUILTIN_MACRO_REDEFINED,
          define ? "redefining builtin macro" : "undefining builtin macro");
      break;
    }
  }
  return true;
}

/// Execute a #define directive. The current token is `define`.
///
/// \param pp The preprocessor.
static void processDefineDirective(PP *pp) {
  nextTok(pp);
  const Token *tok = skipWs(pp);
  if (tok->kind != TOK_IDENT) {
    errorAndSkip(pp, "macro name must be an identifier");
    return;
  }
  if (!checkMacroName(pp, tok, true)) {
    skipLine(pp);
    return;
  }

  PPMacro minfo = {.name = tok->u.ident, .nameLoc = tok->range.start};
  minfo.paramStart = pp->paramNames_.size;

  tok = nextTok(pp);
  if (tok->kind == TOK_LPAREN) {
    // No white space between the name and '(': a function-like macro.
    minfo.funcLike = true;
    if (!parseParameterList(pp, &minfo))
      return;
  } else if (!isEndOfLine(tok) && tok->kind != TOK_WHITESPACE) {
    SourceMgr_reportWarning(
        PP_getSourceMgr(pp),
        tok->range.start,
        WARN_OBJMACRO_NO_SPACE,
        "ISO C requires whitespace after the macro name");
  }

  if (!collectReplacementList(pp, &minfo)) {
    VarSizeVector_resize(&pp->paramNames_, minfo.paramStart, NULL);
    skipLine(pp);
    return;
  }
  defineMacro(pp, &minfo);
}

/// Execute a #undef directive. The current token is `undef`. The record of the macro stays
/// allocated until PP_done(): an expansion of the macro in progress (a #undef can run among the
/// arguments of an invocation of the macro) disables it and enables it again later, so it must
/// not be handed to another macro.
///
/// \param pp The preprocessor.
static void processUndefDirective(PP *pp) {
  nextTok(pp);
  const Token *tok = skipWs(pp);
  if (isEndOfLine(tok)) {
    errorAndSkip(pp, "macro name missing");
    return;
  }
  if (tok->kind != TOK_IDENT) {
    errorAndSkip(pp, "macro name must be an identifier");
    return;
  }
  if (!checkMacroName(pp, tok, false)) {
    skipLine(pp);
    return;
  }
  UintptrVoidTable_remove(&pp->macros_, (uintptr_t)tok->u.ident);

  nextTok(pp);
  tok = skipWs(pp);
  if (!isEndOfLine(tok)) {
    SourceMgr_reportWarning(
        PP_getSourceMgr(pp),
        tok->range.start,
        WARN_EXTRA_TOKENS,
        "extra tokens at end of #undef directive");
    skipLine(pp);
  }
}

/// Execute a #error directive: report an error at `error` whose message is the tokens of the
/// directive, each separated from the previous one by a space where white space or a comment
/// separated them. The tokens are lexed with quiet literals (see PPLex_setQuietLiterals()): an
/// unmatched quote is not reported, but an unterminated comment or a NUL character is. A NUL
/// character inside a token is written to the message as a space. The current token is `error`.
///
/// \param pp The preprocessor.
static void processErrorDirective(PP *pp) {
  SMLoc loc = pp->lex_.tok.range.start;
  StringBuffer msg;
  StringBuffer_init(&msg);
  bool ws = false;
  PPLex_setQuietLiterals(&pp->lex_, true);
  for (const Token *tok = nextTok(pp); !isEndOfLine(tok); tok = nextTok(pp)) {
    if (tok->kind == TOK_WHITESPACE) {
      ws = true;
      continue;
    }
    if (ws && msg.length != 0)
      StringBuffer_pushBack(&msg, ' ');
    ws = false;
    for (const char *p = tok->range.start; p != tok->range.end; ++p)
      StringBuffer_pushBack(&msg, *p ? *p : ' ');
  }
  PPLex_setQuietLiterals(&pp->lex_, false);
  SourceMgr_reportError(PP_getSourceMgr(pp), loc, "%s", msg.data);
  StringBuffer_done(&msg);
}

void PP_processDirective(PP *pp) {
  assert(pp->lex_.tok.kind == TOK_POUND && "a directive starts with '#'");

  nextTok(pp);
  const Token *tok = skipWs(pp);
  if (isEndOfLine(tok))
    return; // The null directive.

  if (tok->kind == TOK_NUMBER) {
    processLineDirective(pp, true);
    return;
  }
  if (tok->kind == TOK_IDENT) {
    if (tok->u.ident == pp->pp_define_) {
      processDefineDirective(pp);
      return;
    }
    if (tok->u.ident == pp->pp_undef_) {
      processUndefDirective(pp);
      return;
    }
    if (tok->u.ident == pp->pp_error_) {
      processErrorDirective(pp);
      return;
    }
    if (tok->u.ident == pp->pp_line_) {
      nextTok(pp);
      skipWs(pp);
      processLineDirective(pp, false);
      return;
    }
  }
  errorAndSkip(pp, "invalid preprocessing directive");
}
