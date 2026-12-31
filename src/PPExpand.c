/// \file PPExpand.c
/// Macro expansion (C11 6.10.3): the context stack, the invocation of function-like macros and
/// the collection of their arguments, argument pre-expansion, the # and ## operators,
/// rescanning, and the expansion of the predefined macros. The built-in function-like macros,
/// __has_feature, __has_extension, __has_builtin, __has_attribute and __has_include, are expanded
/// in PPFeatureTest.c.

#include "PPInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Returned when reading past the end of a barrier context.
static const Token s_endTok = {.kind = TOK_EOF};

void PP_setMacro(PP *pp, UniqString *name, PPMacro *macro) {
  assert(macro != NULL && "macro cannot be NULL");
  ((UniqStringM *)name)->userData[PP_IDENT_SLOT] = macro;
  bool inserted;
  UintptrVoidTable_insertKey(&pp->macros_, (uintptr_t)name, &inserted)->value = macro;
}

void PP_removeMacro(PP *pp, UniqString *name) {
  ((UniqStringM *)name)->userData[PP_IDENT_SLOT] = NULL;
  UintptrVoidTable_remove(&pp->macros_, (uintptr_t)name);
}

/// Count the tokens of \p toks that the lexer marked as malformed in PP::directiveBadTokens_.
///
/// \param pp The preprocessor.
/// \param toks vector<Token>.
static COMPILER_NEVER_INLINE void countBadTokens(PP *pp, VarSizeVector *toks) {
  for (size_t i = 0; i != toks->size; ++i)
    if (((Token *)VarSizeVector_at(toks, i))->flags & TOKEN_FLAG_ERROR)
      ++pp->directiveBadTokens_;
}

/// Push a new context, moving the tokens of \p toks into it and disabling \p macro. While the
/// rest of a directive is read, its malformed tokens are counted (see PP::directiveBadTokens_).
///
/// \param pp The preprocessor.
/// \param macro The macro whose expansion this is, or NULL.
/// \param toks vector<Token>; left empty.
/// \return the new context.
static PPContext *pushContext(PP *pp, PPMacro *macro, VarSizeVector *toks) {
  if (UNLIKELY(pp->directiveTokens_))
    countBadTokens(pp, toks);
  PPContext *ctx = FixedSizePool_alloc(&pp->contextPool_);
  ctx->parent = pp->ctx_;
  ctx->macro = macro;
  ctx->barrier = false;
  ctx->cur = 0;
  VarSizeVector_initInline(
      &ctx->tokens, sizeof(Token), ctx->inlineTokens_, COUNT_OF(ctx->inlineTokens_));
  VarSizeVector_move(&ctx->tokens, toks);
  if (macro)
    macro->disabled = true;
  pp->ctx_ = ctx;
  return ctx;
}

/// \param toks vector<Token>: an expansion.
/// \return whether there is nothing but white space in it.
static bool isEmptyExpansion(const VarSizeVector *toks) {
  for (size_t i = 0; i < toks->size; ++i) {
    if (((const Token *)toks->data)[i].kind != TOK_WHITESPACE)
      return false;
  }
  return true;
}

/// Pop the innermost context, enabling its macro again.
///
/// \param pp The preprocessor (with a context).
static void popContext(PP *pp) {
  PPContext *ctx = pp->ctx_;
  if (ctx->macro) {
    ctx->macro->disabled = false;
    pp->afterEmptyMacro_ = isEmptyExpansion(&ctx->tokens);
  }
  pp->ctx_ = ctx->parent;
  VarSizeVector_done(&ctx->tokens);
  FixedSizePool_free(&pp->contextPool_, ctx);
}

void PP_popAllContexts(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  while (pp->ctx_)
    popContext(pp);
}

void PP_pushBarrier(PP *pp, VarSizeVector *toks) {
  assert(pp != NULL && "pp cannot be NULL");
  pushContext(pp, NULL, toks)->barrier = true;
}

void PP_popBarrier(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(
      pp->ctx_ && pp->ctx_->barrier && pp->ctx_->cur == pp->ctx_->tokens.size &&
      "the barrier context is the innermost one, read to its end");
  popContext(pp);
}

const Token *PP_readToken(PP *pp, bool stopAtDirective) {
  for (PPContext *ctx; (ctx = pp->ctx_) != NULL;) {
    if (ctx->cur < ctx->tokens.size)
      return VarSizeVector_at(&ctx->tokens, ctx->cur++);
    if (ctx->barrier)
      return &s_endTok;
    popContext(pp);
  }
  return PP_readSource(pp, stopAtDirective);
}

/// Paint \p tok if it is an identifier naming a disabled macro.
///
/// \param pp The preprocessor.
/// \param tok The token.
static void paintIfDisabled(PP *pp, Token *tok) {
  if (tok->kind != TOK_IDENT || (tok->flags & TOKEN_FLAG_MACRO_PAINTED))
    return;
  PPMacro *macro = PP_findMacro(pp, tok->u.ident);
  if (macro && macro->disabled)
    tok->flags |= TOKEN_FLAG_MACRO_PAINTED;
}

/// Look for the '(' of a function-like macro invocation after its name, skipping white space
/// and new-lines. The search may leave contexts (enabling their macros), but not a barrier
/// context, and does not go past a directive. If the next token is not '(', the tokens that
/// were read are pushed back.
///
/// \param pp The preprocessor.
/// \param lparenLoc Receives the location of the '(' if it was found; may be NULL.
/// \return true if the '(' was found (and consumed).
static COMPILER_NEVER_INLINE bool findLParen(PP *pp, SMLoc *lparenLoc) {
  VarSizeVector skipped;
  Token inlineSkipped[4];
  VarSizeVector_initInline(&skipped, sizeof(Token), inlineSkipped, COUNT_OF(inlineSkipped));

  bool found = false;
  for (;;) {
    const Token *tok = PP_readToken(pp, true);
    if (tok->kind == TOK_LPAREN) {
      if (lparenLoc)
        *lparenLoc = tok->range.start;
      found = true;
      break;
    }
    // TOK_EOF need not be pushed back: the next read meets the same end of the buffer. (At the
    // end of an included file, a read that does not stop at directives then ends the file's last
    // line or continues in the including file.)
    if (tok->kind != TOK_EOF)
      *(Token *)VarSizeVector_pushBack(&skipped) = *tok;
    if (tok->kind != TOK_WHITESPACE && tok->kind != TOK_EOL)
      break;
  }

  if (!found && skipped.size)
    pushContext(pp, NULL, &skipped);
  VarSizeVector_done(&skipped);
  return found;
}

bool PP_findLParen(PP *pp, SMLoc *lparenLoc) {
  return findLParen(pp, lparenLoc);
}

/// Report an error about an invocation of \p macro, followed by the note "macro 'X' defined
/// here" at its definition.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param loc The location of the error.
/// \param range The range to highlight ({NULL, NULL} for none).
/// \param message The message.
static COMPILER_NEVER_INLINE void
reportMacroError(PP *pp, const PPMacro *macro, SMLoc loc, SMRange range, const char *message) {
  StringBuffer noteMsg;
  StringBuffer_init(&noteMsg);
  StringBuffer_sprintf(&noteMsg, "macro '%s' defined here", macro->name->data);
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE, .message = noteMsg.data, .primaryLoc = macro->nameLoc};
  DiagnosticInfo info = {
      .kind = DIAG_KIND_ERROR, .message = message, .primaryLoc = loc, .primaryRange = range};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
  StringBuffer_done(&noteMsg);
  ++pp->expandErrors_;
}

/// Report a diagnostic found while building the expansion of an invocation of \p macro: at the
/// macro name of the invocation, highlighting it, followed by the note "expanded from macro 'X'"
/// at the operator of the definition that caused it.
///
/// \param pp The preprocessor.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param macro The macro being expanded.
/// \param name The macro name token of the invocation.
/// \param opLoc The location of the operator (# or ##) in the replacement list.
/// \param message The message.
static void reportOperatorDiag(
    PP *pp,
    DiagnosticKind kind,
    const PPMacro *macro,
    const Token *name,
    SMLoc opLoc,
    const char *message) {
  StringBuffer noteMsg;
  StringBuffer_init(&noteMsg);
  StringBuffer_sprintf(&noteMsg, "expanded from macro '%s'", macro->name->data);
  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = noteMsg.data, .primaryLoc = opLoc};
  DiagnosticInfo info = {
      .kind = kind,
      .warningId = WARN_NONE,
      .message = message,
      .primaryLoc = name->range.start,
      .primaryRange = name->range};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
  StringBuffer_done(&noteMsg);
  if (kind == DIAG_KIND_ERROR)
    ++pp->expandErrors_;
}

/// Finish the current argument: drop its trailing white space and record its end.
///
/// \param args The arguments.
/// \param argStart The index in PPArgs::toks of the first token of the argument.
static void finishArg(PPArgs *args, size_t argStart) {
  if (args->toks.size > argStart &&
      ((Token *)VarSizeVector_back(&args->toks))->kind == TOK_WHITESPACE)
    VarSizeVector_popBack(&args->toks);
  *(size_t *)VarSizeVector_pushBack(&args->ends) = args->toks.size;
}

/// How the collection of the arguments of an invocation ended.
typedef enum PPArgsStatus {
  /// The arguments were collected.
  ARGS_OK,
  /// There are too many or too few: the error has been reported.
  ARGS_WRONG_COUNT,
  /// The input or the directive ended before the ')': the error has been reported.
  ARGS_UNTERMINATED,
} PPArgsStatus;

/// Collect the arguments of an invocation of \p macro up to the closing ')' (C11 6.10.3p10-12),
/// after the '(' has been read, and check their number. The tokens are not macro-expanded;
/// identifiers naming disabled macros are painted. New-lines are white space, and directives
/// on the way are executed. The end of an included file is the end of the input meanwhile.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token of the invocation.
/// \param args Receives the arguments (initialized and empty), the location of the ')' and
///   PPArgs::vaOmitted.
/// \return ARGS_OK on success; otherwise the error has been reported and the invocation must be
///   dropped.
static PPArgsStatus
collectArgsUntracked(PP *pp, const PPMacro *macro, const Token *name, PPArgs *args);

/// collectArgsUntracked(), recording in PP::collecting_ and PP::collectingLoc_ that the
/// arguments of \p macro are being collected, and restoring their previous values on return.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token of the invocation.
/// \param args Receives the arguments (initialized and empty), the location of the ')' and
///   PPArgs::vaOmitted.
/// \return ARGS_OK on success; otherwise the error has been reported and the invocation must be
///   dropped.
static COMPILER_NEVER_INLINE PPArgsStatus
collectArgs(PP *pp, const PPMacro *macro, const Token *name, PPArgs *args) {
  const PPMacro *outerMacro = pp->collecting_;
  SMLoc outerLoc = pp->collectingLoc_;
  pp->collecting_ = macro;
  pp->collectingLoc_ = name->range.start;
  PPArgsStatus status = collectArgsUntracked(pp, macro, name, args);
  pp->collecting_ = outerMacro;
  pp->collectingLoc_ = outerLoc;
  return status;
}

static PPArgsStatus
collectArgsUntracked(PP *pp, const PPMacro *macro, const Token *name, PPArgs *args) {
  size_t depth = 0;
  size_t argStart = 0;
  // The location of the first argument that has no parameter, if any.
  SMLoc excessLoc = NULL;
  args->vaSpaceBefore = false;

  for (;;) {
    const Token *tok = PP_readToken(pp, false);
    if (tok->kind == TOK_EOF) {
      reportMacroError(
          pp, macro, name->range.start, name->range, "unterminated function-like macro invocation");
      return ARGS_UNTERMINATED;
    }
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL) {
      // Drop white space at the start of an argument, remembering it for the variable arguments,
      // and merge runs of it.
      if (args->toks.size == argStart) {
        if (macro->variadic && args->ends.size == macro->paramCount)
          args->vaSpaceBefore = true;
        continue;
      }
      if (((Token *)VarSizeVector_back(&args->toks))->kind == TOK_WHITESPACE)
        continue;
      // Spell it as a single space: a new-line, or a comment spanning lines, must not look like
      // a line break to the consumers of the expansion.
      Token *ws = VarSizeVector_pushBack(&args->toks);
      *ws = *tok;
      ws->kind = TOK_WHITESPACE;
      ws->range = pp->space_;
      continue;
    }

    if (!excessLoc && !macro->variadic && args->ends.size == macro->paramCount &&
        args->toks.size == argStart)
      excessLoc = tok->range.start;

    if (tok->kind == TOK_LPAREN) {
      ++depth;
    } else if (tok->kind == TOK_RPAREN) {
      if (depth == 0) {
        args->rparenLoc = tok->range.start;
        finishArg(args, argStart);
        break;
      }
      --depth;
    } else if (
        tok->kind == TOK_COMMA && depth == 0 &&
        !(macro->variadic && args->ends.size == macro->paramCount)) {
      // A comma separates arguments, except in the variable arguments.
      finishArg(args, argStart);
      argStart = args->toks.size;
      continue;
    }

    Token *copy = VarSizeVector_pushBack(&args->toks);
    *copy = *tok;
    paintIfDisabled(pp, copy);
  }

  // A single empty argument is no argument for a macro without parameters.
  if (macro->paramCount == 0 && !macro->variadic && args->ends.size == 1 && args->toks.size == 0)
    VarSizeVector_clear(&args->ends);

  size_t argc = args->ends.size;
  if (argc < macro->paramCount) {
    reportMacroError(
        pp,
        macro,
        args->rparenLoc,
        (SMRange){NULL, NULL},
        "too few arguments provided to function-like macro invocation");
    return ARGS_WRONG_COUNT;
  }
  if (!macro->variadic && argc > macro->paramCount) {
    reportMacroError(
        pp,
        macro,
        excessLoc,
        (SMRange){NULL, NULL},
        "too many arguments provided to function-like macro invocation");
    return ARGS_WRONG_COUNT;
  }
  // Without named parameters, the single argument is the variable one, and empty only if
  // nothing but white space was written for it.
  args->vaOmitted = macro->variadic &&
      (argc == macro->paramCount || (macro->paramCount == 0 && args->toks.size == 0));
  if (macro->variadic && argc == macro->paramCount) {
    // C11 6.10.3p4 requires at least one argument for '...'. Accept an empty one.
    SourceMgr_reportWarning(
        PP_getSourceMgr(pp),
        args->rparenLoc,
        WARN_ZERO_VARIADIC_ARGS,
        "ISO C requires at least one argument for the \"...\" in a variadic macro");
    *(size_t *)VarSizeVector_pushBack(&args->ends) = args->toks.size;
  }

  PPArgRange notExpanded = {SIZE_MAX, SIZE_MAX};
  VarSizeVector_resize(&args->expRanges, args->ends.size, &notExpanded);
  return ARGS_OK;
}

/// Get the range of an argument in PPArgs::toks.
///
/// \param args The arguments.
/// \param index The argument index.
/// \return the range of its tokens.
static PPArgRange argRange(PPArgs *args, size_t index) {
  PPArgRange r;
  r.start = index ? *(size_t *)VarSizeVector_at(&args->ends, index - 1) : 0;
  r.end = *(size_t *)VarSizeVector_at(&args->ends, index);
  return r;
}

/// The argument is nested too deeply to be expanded: report it and use its tokens as they are.
///
/// \param pp The preprocessor.
/// \param args The arguments.
/// \param raw The range of the argument in PPArgs::toks.
static COMPILER_NEVER_INLINE void useArgUnexpanded(PP *pp, PPArgs *args, PPArgRange raw) {
  if (raw.start != raw.end) {
    SourceMgr_reportError(
        PP_getSourceMgr(pp),
        ((Token *)VarSizeVector_at(&args->toks, raw.start))->range.start,
        "macro arguments nested too deeply (the limit is %d)",
        PP_MAX_ARG_DEPTH);
    ++pp->expandErrors_;
  }
  for (size_t i = raw.start; i < raw.end; ++i)
    VarSizeVector_insert(&args->expToks, args->expToks.size, VarSizeVector_at(&args->toks, i));
}

/// Push a barrier context holding a copy of the tokens of an argument, to expand them in
/// isolation.
///
/// \param pp The preprocessor.
/// \param args The arguments.
/// \param raw The range of the argument in PPArgs::toks.
/// \return the context.
static COMPILER_NEVER_INLINE PPContext *pushArgBarrier(PP *pp, PPArgs *args, PPArgRange raw) {
  VarSizeVector toks;
  VarSizeVector_initCapacity(&toks, sizeof(Token), raw.end - raw.start);
  for (size_t i = raw.start; i < raw.end; ++i)
    *(Token *)VarSizeVector_pushBack(&toks) = *(Token *)VarSizeVector_at(&args->toks, i);
  PPContext *barrier = pushContext(pp, NULL, &toks);
  barrier->barrier = true;
  VarSizeVector_done(&toks);
  return barrier;
}

/// Fully macro-expand an argument in isolation, as if it formed the rest of the input (C11
/// 6.10.3.1p1), the first time it is needed.
///
/// This function, substitute(), expandFunctionLike() and PP_expandNext() call each other once
/// for every invocation nested in an argument, up to PP_MAX_ARG_DEPTH deep: their frames are
/// kept small. What an invocation needs for as long as it is expanded is in a PPInvocation, not
/// in a frame, and what is needed only before or after the nested expansion is in functions
/// that are not inlined into these four.
///
/// \param pp The preprocessor.
/// \param args The arguments.
/// \param index The argument index.
/// \return the range of the expanded tokens in PPArgs::expToks.
static PPArgRange expandArg(PP *pp, PPArgs *args, size_t index) {
  PPArgRange *cached = VarSizeVector_at(&args->expRanges, index);
  if (cached->start != SIZE_MAX)
    return *cached;

  PPArgRange raw = argRange(args, index);
  size_t start = args->expToks.size;
  if (pp->argDepth_ == PP_MAX_ARG_DEPTH) {
    useArgUnexpanded(pp, args, raw);
  } else {
    PPContext *barrier = pushArgBarrier(pp, args, raw);
    ++pp->argDepth_;
    // Each token is expanded straight into its place. Nothing else appends to this vector
    // meanwhile: an invocation inside the argument has arguments of its own.
    while (PP_expandNext(pp, VarSizeVector_pushBack(&args->expToks)),
           ((Token *)VarSizeVector_back(&args->expToks))->kind != TOK_EOF) {
    }
    VarSizeVector_popBack(&args->expToks);
    --pp->argDepth_;
    assert(pp->ctx_ == barrier && "the barrier context must be the innermost one");
    (void)barrier;
    popContext(pp);
  }

  cached = VarSizeVector_at(&args->expRanges, index);
  cached->start = start;
  cached->end = args->expToks.size;
  return *cached;
}

/// Initialize a token spelled in a scratch buffer, with the flags a lexed token of its kind and
/// text has: a string literal with a backslash has TOKEN_FLAG_HAS_ESCAPE.
///
/// \param kind The token kind: TOK_STRING or TOK_NUMBER (an integer constant).
/// \param range The text of the token in a scratch buffer.
/// \param tok Receives the token.
static void initScratchToken(TokenKind kind, SMRange range, Token *tok) {
  memset(tok, 0, sizeof(*tok));
  tok->kind = kind;
  tok->range = range;
  if (kind == TOK_STRING && memchr(range.start, '\\', SMRange_size(range)))
    tok->flags |= TOKEN_FLAG_HAS_ESCAPE;
}

/// Create a token spelled on a new line of a scratch buffer (see initScratchToken()).
///
/// \param pp The preprocessor.
/// \param kind The token kind.
/// \param text The text of the token, without a new-line.
/// \param len Its length (must not be 0).
/// \param operatorLoc The location of the operator that made the token.
/// \param tok Receives the token.
static void makeScratchToken(
    PP *pp,
    TokenKind kind,
    const char *text,
    size_t len,
    SMLoc operatorLoc,
    Token *tok) {
  SMRange range;
  range.start = PP_addScratchText(pp, text, len, operatorLoc);
  range.end = range.start + len;
  initScratchToken(kind, range, tok);
}

/// Check where the closing quote of a text is. (Not a full check that the lexer would form one
/// string literal of it: a new-line would end the literal for the lexer.)
///
/// \param text A text that starts with '"' and has no new-line.
/// \param len Its length.
/// \return whether the first '"' after the opening one that no backslash escapes is the last
///   character of the text.
static bool isStringLiteralText(const char *text, size_t len) {
  for (size_t i = 1; i < len; ++i) {
    if (text[i] == '\\')
      ++i; // The escaped character, whatever it is.
    else if (text[i] == '"')
      return i == len - 1;
  }
  return false;
}

/// Apply the # operator (C11 6.10.3.2p2): spell the tokens of an argument as a character string
/// literal, with a single space for each white space between them, and with a backslash
/// inserted before each '"' and '\' of the string literals and character constants.
///
/// The result may not be a string literal (the behavior is then undefined): a backslash outside
/// a literal is copied as is, and escapes whatever follows it. One that would escape the closing
/// quote is dropped with a warning. If one escapes the backslash put before a quote, the quote
/// ends the literal early: that is an error, and the token is marked as malformed
/// (TOKEN_FLAG_ERROR), so that nothing parses it as a string literal. The token is also marked,
/// without a diagnostic of its own, if a token of the argument is: the lexer has reported that
/// one.
///
/// \param pp The preprocessor.
/// \param macro The macro being expanded.
/// \param args The arguments.
/// \param index The argument index.
/// \param name The macro name token of the invocation.
/// \param opLoc The location of the '#'.
/// \param out Receives the string literal token.
static void stringify(
    PP *pp,
    const PPMacro *macro,
    PPArgs *args,
    size_t index,
    const Token *name,
    SMLoc opLoc,
    Token *out) {
  PPArgRange raw = argRange(args, index);
  StringBuffer str;
  StringBuffer_init(&str);
  StringBuffer_pushBack(&str, '"');
  bool malformed = false;
  for (size_t i = raw.start; i < raw.end; ++i) {
    const Token *tok = VarSizeVector_at(&args->toks, i);
    if (tok->flags & TOKEN_FLAG_ERROR)
      malformed = true;
    if (tok->kind == TOK_WHITESPACE) {
      StringBuffer_pushBack(&str, ' ');
    } else if (tok->kind == TOK_STRING || tok->kind == TOK_CHAR_CONST) {
      for (const char *p = tok->range.start; p != tok->range.end; ++p) {
        if (*p == '"' || *p == '\\')
          StringBuffer_pushBack(&str, '\\');
        StringBuffer_pushBack(&str, *p);
      }
    } else {
      StringBuffer_appendSequence(&str, tok->range.start, tok->range.end);
    }
  }

  // Outside of literals, a backslash is copied as is, so a final odd one would escape the
  // closing quote. The behavior is undefined; drop it like GCC does.
  size_t backslashes = 0;
  while (backslashes < str.length - 1 && str.data[str.length - 1 - backslashes] == '\\')
    ++backslashes;
  if (backslashes % 2) {
    reportOperatorDiag(
        pp, DIAG_KIND_WARNING, macro, name, opLoc, "invalid string literal, ignoring final '\\'");
    StringBuffer_remove(&str, str.length - 1, 1);
  }
  StringBuffer_pushBack(&str, '"');

  if (!malformed && !isStringLiteralText(str.data, str.length)) {
    reportOperatorDiag(
        pp, DIAG_KIND_ERROR, macro, name, opLoc, "'#' formed an invalid string literal");
    malformed = true;
  }

  makeScratchToken(pp, TOK_STRING, str.data, str.length, opLoc, out);
  if (malformed)
    out->flags |= TOKEN_FLAG_ERROR;
  StringBuffer_done(&str);
}

/// Lex the concatenation of the spellings of \p lhs and \p rhs in a scratch buffer, with the
/// quiet PP::scratchLex_: a malformed result is not reported by the lexer.
///
/// \param pp The preprocessor.
/// \param opLoc The location of the ##.
/// \param lhs The left operand of ##.
/// \param rhs The right operand of ##.
/// \param text Receives the concatenation (initialized).
/// \param out Receives the resulting token if it is valid.
/// \return true if the concatenation is a single valid preprocessing token: it covers the whole
///   text and the lexer found no error in it.
static bool
lexPasted(PP *pp, SMLoc opLoc, const Token *lhs, const Token *rhs, StringBuffer *text, Token *out) {
  StringBuffer_appendSequence(text, lhs->range.start, lhs->range.end);
  StringBuffer_appendSequence(text, rhs->range.start, rhs->range.end);
  // "//" and "/*" would start a comment.
  if (lhs->kind == TOK_DIV && (*rhs->range.start == '/' || *rhs->range.start == '*'))
    return false;
  // No token of two or more characters ends with a backslash or a carriage return.
  if (PP_scratchTextSplices(text->data, text->length))
    return false;

  SMLoc start = PP_addScratchText(pp, text->data, text->length, opLoc);
  PPLex_startBufferAt(&pp->scratchLex_, pp->scratch_.buf, start);
  PPLex_next(&pp->scratchLex_);
  *out = pp->scratchLex_.tok;
  PPLex_stopBuffer(&pp->scratchLex_);

  // A single valid token must cover the whole text.
  return out->kind != TOK_WHITESPACE && out->kind != TOK_EOL && out->kind != TOK_EOF &&
      (out->flags & TOKEN_FLAG_ERROR) == 0 && out->range.start == start &&
      out->range.end == start + text->length;
}

/// Apply the ## operator (C11 6.10.3.3) to the last token of \p out and \p rhs. A placemarker
/// operand yields the other operand. If the result is not a valid preprocessing token, an error
/// is reported and both operands are kept.
///
/// \param pp The preprocessor.
/// \param macro The macro being expanded.
/// \param opLoc The location of the ##.
/// \param name The macro name token of the invocation.
/// \param rhs The right operand (not in \p out).
/// \param out vector<Token>: the expansion so far, ending with the left operand.
static void pasteTokens(
    PP *pp,
    const PPMacro *macro,
    SMLoc opLoc,
    const Token *name,
    const Token *rhs,
    VarSizeVector *out) {
  Token *lhs = VarSizeVector_back(out);
  if (rhs->kind == TOK_PP_PLACEMARKER)
    return;
  if (lhs->kind == TOK_PP_PLACEMARKER) {
    *lhs = *rhs;
    return;
  }

  StringBuffer text;
  StringBuffer_init(&text);
  Token result;
  if (lexPasted(pp, opLoc, lhs, rhs, &text, &result)) {
    *lhs = result;
  } else {
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_sprintf(&msg, "pasting formed '%s', an invalid preprocessing token", text.data);
    reportOperatorDiag(pp, DIAG_KIND_ERROR, macro, name, opLoc, msg.data);
    StringBuffer_done(&msg);
    *(Token *)VarSizeVector_pushBack(out) = *rhs;
  }
  StringBuffer_done(&text);
}

/// \param pp The preprocessor.
/// \param macro A macro.
/// \param i An index in its replacement list.
/// \return the index of the first token after \p i that is not white space, or
///   PPMacro::replEnd.
static size_t nextNonWs(PP *pp, const PPMacro *macro, size_t i) {
  ++i;
  if (i < macro->replEnd &&
      ((const Token *)VarSizeVector_at(&pp->replacements_, i))->kind == TOK_WHITESPACE)
    ++i;
  return i;
}

/// \return the token at index \p i of PP::replacements_.
static inline const Token *replAt(PP *pp, size_t i) {
  return VarSizeVector_at(&pp->replacements_, i);
}

/// \return true if \p tok is a parameter in a replacement list, the variable arguments
///   (__VA_ARGS__ or their name) included.
static inline bool isParam(const Token *tok) {
  return tok->kind == TOK_PP_MACRO_PARAM || tok->kind == TOK_PP_MACRO_VA_ARGS;
}

/// Append a copy of a token of an argument to \p out, marked with TOKEN_FLAG_PP_ARGUMENT.
///
/// \param out vector<Token>: the expansion so far.
/// \param tok The token.
static void appendArgToken(VarSizeVector *out, const Token *tok) {
  Token *copy = VarSizeVector_pushBack(out);
  *copy = *tok;
  copy->flags |= TOKEN_FLAG_PP_ARGUMENT;
}

/// Append the tokens of an argument, not macro-expanded, to \p out with TOKEN_FLAG_PP_ARGUMENT;
/// a placemarker if the argument is empty.
///
/// \param args The arguments.
/// \param index The argument index.
/// \param out vector<Token>: the expansion so far.
static void appendRawArg(PPArgs *args, size_t index, VarSizeVector *out) {
  PPArgRange raw = argRange(args, index);
  if (raw.start == raw.end) {
    Token *pm = VarSizeVector_pushBack(out);
    memset(pm, 0, sizeof(*pm));
    pm->kind = TOK_PP_PLACEMARKER;
    return;
  }
  for (size_t i = raw.start; i < raw.end; ++i)
    appendArgToken(out, VarSizeVector_at(&args->toks, i));
}

/// \param pp The preprocessor.
/// \param macro The macro being expanded.
/// \param args Its arguments (the macro is variadic).
/// \param i The index in the replacement list of the variable arguments after `, ##`.
/// \return true if GNU's comma rule removes the comma: the variable arguments are omitted (see
///   PPArgs::vaOmitted) and no ## follows them.
static bool commaRemoved(PP *pp, const PPMacro *macro, const PPArgs *args, size_t i) {
  if (!args->vaOmitted)
    return false;
  size_t next = nextNonWs(pp, macro, i);
  return next == macro->replEnd || replAt(pp, next)->kind != TOK_PP_POUNDPOUND;
}

/// Handle a ## operator of the replacement list: paste the last token of \p out with the
/// operand after the ##, appending the rest of the operand if it is an argument.
///
/// A comma followed by ## and the variable arguments is not pasted (a GNU extension): if the
/// arguments have tokens, they are appended after the comma, after one white space if white
/// space came before them in the invocation (see PPArgs::vaSpaceBefore); if they are omitted
/// (see PPArgs::vaOmitted) and no ## follows them, the comma is removed with the white space
/// before it. Otherwise (empty arguments, or omitted ones followed by ##) the paste is the usual
/// one, with a placemarker. A comma that is itself the right operand of ## and that this rule
/// removes is not pasted either: the ##, the comma, the second ## and the variable arguments
/// leave the left operand as it is, as in Clang.
///
/// \param pp The preprocessor.
/// \param macro The macro being expanded.
/// \param args Its arguments, or NULL for an object-like macro.
/// \param i The index of the ## in the replacement list.
/// \param name The macro name token of the invocation.
/// \param out vector<Token>: the expansion so far.
/// \return the index of the last token of the right operand.
static COMPILER_NEVER_INLINE size_t pasteOperator(
    PP *pp,
    const PPMacro *macro,
    PPArgs *args,
    size_t i,
    const Token *name,
    VarSizeVector *out) {
  SMLoc opLoc = replAt(pp, i)->range.start;

  // The left operand: the last token, skipping the white space before the ##.
  while (out->size && ((Token *)VarSizeVector_back(out))->kind == TOK_WHITESPACE)
    VarSizeVector_popBack(out);
  assert(out->size && "## cannot be first in a replacement list");

  size_t j = nextNonWs(pp, macro, i);
  assert(j < macro->replEnd && "## cannot be last in a replacement list");
  const Token *operand = replAt(pp, j);
  Token rhs;
  if (isParam(operand)) {
    PPArgRange raw = argRange(args, operand->u.ppParamIndex);
    // GNU: `, ## __VA_ARGS__` is not a paste (see the file comment of PP.h).
    if (operand->kind == TOK_PP_MACRO_VA_ARGS &&
        ((Token *)VarSizeVector_back(out))->kind == TOK_COMMA) {
      if (raw.start != raw.end) {
        if (args->vaSpaceBefore) {
          Token *ws = VarSizeVector_pushBack(out);
          memset(ws, 0, sizeof(*ws));
          ws->kind = TOK_WHITESPACE;
          ws->range = pp->space_;
        }
        appendRawArg(args, operand->u.ppParamIndex, out);
        return j;
      }
      if (commaRemoved(pp, macro, args, j)) {
        VarSizeVector_popBack(out);
        while (out->size && ((Token *)VarSizeVector_back(out))->kind == TOK_WHITESPACE)
          VarSizeVector_popBack(out);
        return j;
      }
    }
    if (raw.start == raw.end) {
      memset(&rhs, 0, sizeof(rhs));
      rhs.kind = TOK_PP_PLACEMARKER;
      pasteTokens(pp, macro, opLoc, name, &rhs, out);
      return j;
    }
    rhs = *(Token *)VarSizeVector_at(&args->toks, raw.start);
    rhs.flags |= TOKEN_FLAG_PP_ARGUMENT;
    pasteTokens(pp, macro, opLoc, name, &rhs, out);
    for (size_t k = raw.start + 1; k < raw.end; ++k)
      appendArgToken(out, VarSizeVector_at(&args->toks, k));
    return j;
  }

  if (operand->kind == TOK_COMMA && macro->variadic) {
    // `x ## , ## __VA_ARGS__` with the comma removed: x is pasted with nothing.
    size_t op2 = nextNonWs(pp, macro, j);
    if (op2 < macro->replEnd && replAt(pp, op2)->kind == TOK_PP_POUNDPOUND) {
      size_t va = nextNonWs(pp, macro, op2);
      if (replAt(pp, va)->kind == TOK_PP_MACRO_VA_ARGS && commaRemoved(pp, macro, args, va))
        return va;
    }
  }
  if (operand->kind == TOK_POUND && macro->funcLike) {
    SMLoc poundLoc = operand->range.start;
    j = nextNonWs(pp, macro, j);
    stringify(pp, macro, args, replAt(pp, j)->u.ppParamIndex, name, poundLoc, &rhs);
  } else {
    rhs = *operand;
    // A second ## is the operand here, not an operator.
    if (rhs.kind == TOK_PP_POUNDPOUND)
      rhs.kind = TOK_POUNDPOUND;
  }
  pasteTokens(pp, macro, opLoc, name, &rhs, out);
  return j;
}

/// Build the expansion of a macro (C11 6.10.3.1-6.10.3.3): replace the parameters with their
/// arguments (macro-expanded, unless they are operands of # or ##), apply # and ##, delete the
/// placemarkers and write the result as an expansion line (see PP_writeExpansionLine()). The
/// invocation ends at the ')' recorded in \p args, or at \p name for an object-like macro.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param args Its arguments, or NULL for an object-like macro.
/// \param name The macro name token of the invocation.
/// \param out vector<Token>: receives the expansion (initialized and empty).
static void
substitute(PP *pp, const PPMacro *macro, PPArgs *args, const Token *name, VarSizeVector *out) {
  for (size_t i = macro->replStart; i < macro->replEnd; ++i) {
    const Token *tok = replAt(pp, i);
    if (tok->kind == TOK_PP_POUNDPOUND) {
      i = pasteOperator(pp, macro, args, i, name, out);
    } else if (tok->kind == TOK_POUND && macro->funcLike) {
      SMLoc poundLoc = tok->range.start;
      i = nextNonWs(pp, macro, i);
      // Straight into its place: stringify() does not append to the expansion.
      stringify(
          pp,
          macro,
          args,
          replAt(pp, i)->u.ppParamIndex,
          name,
          poundLoc,
          VarSizeVector_pushBack(out));
    } else if (isParam(tok)) {
      size_t index = tok->u.ppParamIndex;
      size_t next = nextNonWs(pp, macro, i);
      if (next < macro->replEnd && replAt(pp, next)->kind == TOK_PP_POUNDPOUND) {
        appendRawArg(args, index, out);
      } else {
        PPArgRange exp = expandArg(pp, args, index);
        for (size_t k = exp.start; k < exp.end; ++k)
          appendArgToken(out, VarSizeVector_at(&args->expToks, k));
      }
    } else {
      *(Token *)VarSizeVector_pushBack(out) = *tok;
    }
  }

  // Delete the placemarkers.
  size_t n = 0;
  for (size_t i = 0; i < out->size; ++i) {
    Token *tok = VarSizeVector_at(out, i);
    if (tok->kind == TOK_PP_PLACEMARKER)
      continue;
    if (n != i)
      *(Token *)VarSizeVector_at(out, n) = *tok;
    ++n;
  }
  VarSizeVector_resize(out, n, NULL);
  if (n)
    PP_writeExpansionLine(pp, macro->name, name, args ? args->rparenLoc : name->range.start, out);
}

/// The capacity, in elements, above which a vector of a PPInvocation is freed instead of kept
/// when the record is released: one huge invocation must not hold its memory until PP_done().
#define PP_INVOCATION_KEEP_CAPACITY 1024

/// Get a record for a new invocation: one released earlier, with its vectors empty and their
/// storage kept, or a new one.
///
/// \param pp The preprocessor.
/// \return the record, with no arguments and no location of the ')'.
static PPInvocation *acquireInvocation(PP *pp) {
  PPInvocation *inv = pp->freeInvocations_;
  if (inv) {
    pp->freeInvocations_ = inv->next;
  } else {
    inv = xmalloc(sizeof(*inv));
    VarSizeVector_initCapacity(&inv->args.toks, sizeof(Token), 0);
    VarSizeVector_initCapacity(&inv->args.ends, sizeof(size_t), 0);
    VarSizeVector_initCapacity(&inv->args.expToks, sizeof(Token), 0);
    VarSizeVector_initCapacity(&inv->args.expRanges, sizeof(PPArgRange), 0);
  }
  inv->args.rparenLoc = NULL;
  return inv;
}

/// Empty a vector of a released PPInvocation, keeping its storage unless it grew large.
///
/// \param vec The vector.
static void recycleVector(VarSizeVector *vec) {
  if (vec->capacity > PP_INVOCATION_KEEP_CAPACITY) {
    size_t width = vec->elementWidth;
    VarSizeVector_done(vec);
    VarSizeVector_initCapacity(vec, width, 0);
  } else {
    VarSizeVector_clear(vec);
  }
}

/// Give back a record of acquireInvocation().
///
/// \param pp The preprocessor.
/// \param inv The record.
static void releaseInvocation(PP *pp, PPInvocation *inv) {
  recycleVector(&inv->args.toks);
  recycleVector(&inv->args.ends);
  recycleVector(&inv->args.expToks);
  recycleVector(&inv->args.expRanges);
  inv->next = pp->freeInvocations_;
  pp->freeInvocations_ = inv;
}

void PP_freeInvocations(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  for (PPInvocation *inv = pp->freeInvocations_, *next; inv; inv = next) {
    next = inv->next;
    VarSizeVector_done(&inv->args.expRanges);
    VarSizeVector_done(&inv->args.expToks);
    VarSizeVector_done(&inv->args.ends);
    VarSizeVector_done(&inv->args.toks);
    free(inv);
  }
  pp->freeInvocations_ = NULL;
}

/// Finish an invocation of a function-like macro whose arguments could not be collected. It is
/// not inlined into expandFunctionLike(): the status would then stay live across the call of
/// releaseInvocation() and cost a register save in the frame of every level of recursion.
///
/// \param pp The preprocessor.
/// \param inv The record of the invocation; given back.
/// \param status What collectArgs() returned; not ARGS_OK.
/// \return false if the invocation failed and gives its macro name (see
///   PP::expandingPragmaOperand_).
static COMPILER_NEVER_INLINE bool failInvocation(PP *pp, PPInvocation *inv, PPArgsStatus status) {
  bool result = status != ARGS_WRONG_COUNT || !pp->expandingPragmaOperand_;
  releaseInvocation(pp, inv);
  return result;
}

/// Expand an invocation of a function-like macro whose '(' has just been read: collect and
/// substitute the arguments, and push the expansion as a context.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token of the invocation.
/// \return false if the invocation failed and gives its macro name (see
///   PP::expandingPragmaOperand_): nothing was pushed.
static bool expandFunctionLike(PP *pp, PPMacro *macro, const Token *name) {
  PPInvocation *inv = acquireInvocation(pp);
  // A directive among the arguments may redefine or undefine the macro: keep using this
  // definition. The record stays allocated until PP_done() even then (see PP::macroPool_), so
  // pushContext() below can still disable and later enable it.
  inv->def = *macro;

  PPArgsStatus status = collectArgs(pp, &inv->def, name, &inv->args);
  // The status is not kept across substitute(), which recurses, nor across a call on this path:
  // the frame stays as small as it was before it existed.
  if (UNLIKELY(status != ARGS_OK))
    return failInvocation(pp, inv, status);
  VarSizeVector_initCapacity(&inv->out, sizeof(Token), 0);
  // The macro is still enabled here, so it is expanded in its arguments (C11 6.10.3.1).
  substitute(pp, &inv->def, &inv->args, name, &inv->out);
  // The context takes the tokens: the storage of this vector is not kept for reuse.
  pushContext(pp, macro, &inv->out);
  VarSizeVector_done(&inv->out);
  releaseInvocation(pp, inv);
  return true;
}

/// Expand an object-like macro: push its expansion as a context.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token.
static COMPILER_NEVER_INLINE void expandObjectLike(PP *pp, PPMacro *macro, const Token *name) {
  VarSizeVector out;
  VarSizeVector_initCapacity(&out, sizeof(Token), 0);
  substitute(pp, macro, NULL, name, &out);
  pushContext(pp, macro, &out);
  VarSizeVector_done(&out);
}

/// Replace \p tok, the name token of an invocation of the predefined macro \p macro, by the
/// token of kind \p kind spelled at \p text, written as an expansion line of one token that
/// starts at the name and ends at \p end. No context is pushed and the macro is not disabled: the
/// token is a number or a string literal, which is not rescanned.
///
/// \param pp The preprocessor.
/// \param macro The predefined macro.
/// \param tok The macro name token; receives the token of the expansion.
/// \param kind The kind of the token: TOK_NUMBER or TOK_STRING.
/// \param text Its text, in a scratch buffer.
/// \param end The location where the invocation ends: the start of the name for an object-like
///   macro.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
static bool writePredefinedToken(
    PP *pp,
    const PPMacro *macro,
    Token *tok,
    TokenKind kind,
    SMRange text,
    SMLoc end) {
  VarSizeVector toks;
  Token inlineToks[1];
  VarSizeVector_initInline(&toks, sizeof(Token), inlineToks, COUNT_OF(inlineToks));
  initScratchToken(kind, text, VarSizeVector_pushBack(&toks));
  bool written = PP_writeExpansionLine(pp, macro->name, tok, end, &toks);
  if (written)
    *tok = *(Token *)VarSizeVector_at(&toks, 0);
  VarSizeVector_done(&toks);
  return written;
}

/// Expand an object-like predefined macro: make its token (see PP_expandPredefinedText()) and
/// write it as an expansion line of one token, invoked and ending at the name (see
/// writePredefinedToken()).
///
/// \param pp The preprocessor.
/// \param macro The predefined macro.
/// \param tok The macro name token; receives the token of the expansion.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
static COMPILER_NEVER_INLINE bool expandPredefined(PP *pp, const PPMacro *macro, Token *tok) {
  TokenKind kind;
  SMRange text = PP_expandPredefinedText(pp, macro, tok, &kind);
  return writePredefinedToken(pp, macro, tok, kind, text, tok->range.start);
}

bool PP_writeFeatureTestResult(PP *pp, const PPMacro *macro, Token *tok, SMLoc end, bool value) {
  return writePredefinedToken(pp, macro, tok, TOK_NUMBER, PP_featureTestText(pp, value), end);
}

/// The body of PP_expandNext() and PP_expandNextTop(), inlined into each so that the test of
/// \p top costs nothing.
///
/// \param pp The preprocessor.
/// \param out Receives the token: PP::tok_ if \p top.
/// \param top Whether to execute the _Pragma operator (see PP_pragmaOperator()) on an identifier
///   `_Pragma` that names no macro and is returned unpainted.
COMPILER_ALWAYS_INLINE void expandNext(PP *pp, Token *out, bool top) {
  for (;;) {
    *out = *PP_readToken(pp, false);
    if (out->kind != TOK_IDENT || (out->flags & TOKEN_FLAG_MACRO_PAINTED))
      return;
    PPMacro *macro = PP_findMacro(pp, out->u.ident);
    if (!macro) {
      // `_Pragma` is the operator only while no macro has its name and no #define or #undef has
      // replaced or removed it (see PP::pragmaOpRemoved_), like a predefined macro. The token is
      // an unpainted identifier here, so u.ident is its name.
      if (top && UNLIKELY(out->u.ident == pp->pp_pragma_op_) && !pp->pragmaOpRemoved_)
        PP_pragmaOperator(pp);
      return;
    }
    if (macro->disabled) {
      // C11 6.10.3.4p2: never replace this token, even in another context.
      out->flags |= TOKEN_FLAG_MACRO_PAINTED;
      return;
    }

    if (!macro->funcLike) {
      if (UNLIKELY(macro->predefined)) {
        if (expandPredefined(pp, macro, out))
          return;
        // The expansion was too large: nothing is returned for the name.
        continue;
      }
      expandObjectLike(pp, macro, out);
    } else if (UNLIKELY(macro->predefined)) {
      if (PP_expandBuiltinFunction(pp, macro, out))
        return;
      // The expansion was too large: nothing is returned for the invocation.
      continue;
    } else if (findLParen(pp, NULL)) {
      if (!expandFunctionLike(pp, macro, out))
        return;
    } else {
      // Not an invocation: just an identifier.
      return;
    }
  }
}

void PP_expandNext(PP *pp, Token *out) {
  expandNext(pp, out, false);
}

const Token *PP_expandNextTop(PP *pp) {
  expandNext(pp, &pp->tok_, true);
  return &pp->tok_;
}
