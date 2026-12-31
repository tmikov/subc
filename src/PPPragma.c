/// \file PPPragma.c
/// The #pragma directive (C11 6.10.6), the _Pragma operator (C11 6.10.9), #pragma once, which the
/// preprocessor executes itself, #pragma mark, which it consumes as a comment, the expansion of the
/// pragmas named by PP_setExpandedPragma(), and the delivery of the other pragma runs by PP_next():
/// the run is kept in PP::pragmaToks_ while its TOK_PRAGMA travels up the token source (or, for the
/// operator, is made by PP_expandNextTop()), and PP_next() returns the rest of it from there.

#include "PPInternal.h"

#include "StringBuffer.h"

#include <string.h>

const Token *PP_beginPragmaRun(PP *pp, SMRange start, SMLoc end) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(!pp->pragmaActive_ && "one run at a time");
  pp->pragmaStart_.kind = TOK_PRAGMA;
  pp->pragmaStart_.flags = 0;
  pp->pragmaStart_.range = start;
  pp->pragmaStart_.u.ident = NULL;
  pp->pragmaEnd_.kind = TOK_PRAGMA_END;
  pp->pragmaEnd_.flags = 0;
  pp->pragmaEnd_.range.start = pp->pragmaEnd_.range.end = end;
  pp->pragmaEnd_.u.ident = NULL;
  pp->pragmaPos_ = 0;
  pp->pragmaActive_ = true;
  return &pp->pragmaStart_;
}

const Token *PP_nextPragmaToken(PP *pp) {
  assert(pp->pragmaActive_ && "a run is being delivered");
  if (pp->pragmaPos_ < pp->pragmaToks_.size)
    return VarSizeVector_at(&pp->pragmaToks_, pp->pragmaPos_++);
  pp->pragmaActive_ = false;
  return &pp->pragmaEnd_;
}

void PP_discardPragmaRun(PP *pp) {
  pp->pragmaActive_ = false;
  VarSizeVector_clear(&pp->pragmaToks_);
}

/// Append a token to the run being built in PP::pragmaToks_, with the white space before it: one
/// TOK_WHITESPACE, the first of those that came before it, if any did and it is not the first
/// token of the run. White space is not appended itself, only remembered.
///
/// \param pp The preprocessor.
/// \param tok The token.
/// \param ws Whether white space has come since the last token appended; updated.
/// \param wsTok The first TOK_WHITESPACE since the last token appended; updated.
static void appendRunToken(PP *pp, const Token *tok, bool *ws, Token *wsTok) {
  if (tok->kind == TOK_WHITESPACE) {
    if (!*ws)
      *wsTok = *tok;
    *ws = true;
    return;
  }
  if (*ws && pp->pragmaToks_.size != 0)
    *(Token *)VarSizeVector_pushBack(&pp->pragmaToks_) = *wsTok;
  *ws = false;
  *(Token *)VarSizeVector_pushBack(&pp->pragmaToks_) = *tok;
}

/// Execute the run in PP::pragmaToks_ if its first token is the identifier `once`: warn about any
/// token after it (WARN_EXTRA_TOKENS), then mark the file being lexed read once (see
/// PP_markFileOnce()) if it has an identity, or warn that the top-level buffer has none
/// (WARN_PRAGMA_ONCE_OUTSIDE_HEADER). The run is then empty.
///
/// \param pp The preprocessor.
/// \param opLoc The location of the `_Pragma` token for a run made by the operator, where both
///   warnings are reported; NULL for a directive, where they are reported at the first extra
///   token and at `once`.
/// \return true if the run was `once` and has been executed; false if it is to be delivered.
static bool executeOnce(PP *pp, SMLoc opLoc) {
  if (pp->pragmaToks_.size == 0)
    return false;
  const Token *once = VarSizeVector_at(&pp->pragmaToks_, 0);
  if (once->kind != TOK_IDENT || once->u.ident != pp->pp_once_)
    return false;
  SourceMgr *sm = PP_getSourceMgr(pp);
  // The run has at most one TOK_WHITESPACE between two tokens, and none at its end.
  if (pp->pragmaToks_.size > 1) {
    const Token *extra = VarSizeVector_at(&pp->pragmaToks_, 1);
    if (extra->kind == TOK_WHITESPACE)
      extra = VarSizeVector_at(&pp->pragmaToks_, 2);
    SourceMgr_reportWarning(
        sm,
        opLoc ? opLoc : extra->range.start,
        WARN_EXTRA_TOKENS,
        "extra tokens at end of #pragma once directive");
  }
  if (pp->fileIdentity_ != 0) {
    PP_markFileOnce(pp);
  } else {
    SourceMgr_reportWarning(
        sm,
        opLoc ? opLoc : once->range.start,
        WARN_PRAGMA_ONCE_OUTSIDE_HEADER,
        "#pragma once in main file");
  }
  VarSizeVector_clear(&pp->pragmaToks_);
  return true;
}

/// Consume the run in PP::pragmaToks_ if its first token is the identifier `mark`: the run is a
/// comment, and is then empty.
///
/// \param pp The preprocessor.
/// \return true if the run was `mark` and has been consumed; false if it is to be executed or
///   delivered.
static bool consumeMark(PP *pp) {
  if (pp->pragmaToks_.size == 0)
    return false;
  const Token *mark = VarSizeVector_at(&pp->pragmaToks_, 0);
  if (mark->kind != TOK_IDENT || mark->u.ident != pp->pp_mark_)
    return false;
  VarSizeVector_clear(&pp->pragmaToks_);
  return true;
}

/// \param pp The preprocessor.
/// \param tok A token, not macro-expanded.
/// \return true if \p tok is an identifier given to PP_setExpandedPragma().
static bool isExpandedPragma(PP *pp, const Token *tok) {
  if (tok->kind != TOK_IDENT)
    return false;
  for (size_t i = 0; i != pp->expandedPragmas_.size; ++i)
    if (*(const UniqString **)VarSizeVector_at(&pp->expandedPragmas_, i) == tok->u.ident)
      return true;
  return false;
}

/// Append to PP::pragmaToks_ the tokens PP_expandNext() returns up to TOK_EOF, as appendRunToken()
/// does.
///
/// \param pp The preprocessor.
/// \return the TOK_EOF.
static Token appendExpandedTokens(PP *pp) {
  bool ws = false;
  Token wsTok = {.kind = TOK_WHITESPACE};
  Token tok;
  for (PP_expandNext(pp, &tok); tok.kind != TOK_EOF; PP_expandNext(pp, &tok))
    appendRunToken(pp, &tok, &ws, &wsTok);
  return tok;
}

/// Macro-expand the tokens after the first one of the run in PP::pragmaToks_, made by the _Pragma
/// operator, on their own (see PP_pushBarrier()), within the expansion the operator may sit in.
/// They are first written as an expansion line of `_Pragma` invoked at \p op and ending at
/// \p rparen, so that their location is the operator's: __LINE__ among them is the line of the
/// `)`, __FILE__ the file of `_Pragma`, and a diagnostic is located at `_Pragma`, with the note
/// "expanded from here" at the destringized text, as in Clang.
///
/// \param pp The preprocessor.
/// \param op The `_Pragma` token.
/// \param rparen The start of the `)` of the operator.
static void expandOperatorRun(PP *pp, const Token *op, SMLoc rparen) {
  VarSizeVector toks;
  VarSizeVector_init(&toks, sizeof(Token));
  for (size_t i = 1; i != pp->pragmaToks_.size; ++i)
    *(Token *)VarSizeVector_pushBack(&toks) = *(const Token *)VarSizeVector_at(&pp->pragmaToks_, i);
  VarSizeVector_resize(&pp->pragmaToks_, 1, NULL);
  // A line that would be too long is reported at `_Pragma`, and the operand is then empty.
  if (PP_writeExpansionLine(pp, pp->pp_pragma_op_, op, rparen, &toks)) {
    PP_pushBarrier(pp, &toks);
    pp->expandingPragmaOperand_ = true;
    appendExpandedTokens(pp);
    pp->expandingPragmaOperand_ = false;
    PP_popBarrier(pp);
  }
  VarSizeVector_done(&toks);
}

bool PP_processPragmaDirective(PP *pp) {
  assert(
      pp->lex_.tok.kind == TOK_IDENT && pp->lex_.tok.u.ident == pp->pp_pragma_ &&
      "the current token is the directive name");
  // The line is dropped: the run would be delivered in the middle of the arguments. Its literals
  // are lexed quietly, as those of any pragma line.
  if (pp->collecting_) {
    PP_reportDirectiveInArgs(pp, "pragma");
    PPLex_setQuietLiterals(&pp->lex_, true);
    PP_skipLine(pp);
    PPLex_setQuietLiterals(&pp->lex_, false);
    return false;
  }

  SMRange start = pp->lex_.tok.range;
  VarSizeVector_clear(&pp->pragmaToks_);
  // White space between two tokens; its token is kept until a token follows it.
  bool ws = false;
  Token wsTok = {.kind = TOK_WHITESPACE};
  PPLex_setQuietLiterals(&pp->lex_, true);
  // White space before the first token is not part of the run.
  PP_nextTok(pp);
  const Token *tok = PP_skipWs(pp);
  // `#pragma mark` is a comment: the rest of its line is text, not tokens.
  if (tok->kind == TOK_IDENT && tok->u.ident == pp->pp_mark_) {
    PPLex_setQuietLiterals(&pp->lex_, false);
    PPLex_skipLineAsText(&pp->lex_);
    return false;
  }
  // The rest of the line is expanded as the operand of #line is.
  if (isExpandedPragma(pp, tok)) {
    appendRunToken(pp, tok, &ws, &wsTok);
    PP_beginDirectiveTokens(pp);
    pp->expandingPragmaOperand_ = true;
    SMLoc end = appendExpandedTokens(pp).range.start;
    pp->expandingPragmaOperand_ = false;
    // An error of macro expansion has been reported, and the run holds what Clang delivers after
    // it (see PP::expandingPragmaOperand_): its consumer reads it as it is.
    (void)PP_endDirectiveTokens(pp);
    PPLex_setQuietLiterals(&pp->lex_, false);
    PP_beginPragmaRun(pp, start, end);
    return true;
  }
  for (; !PP_isEndOfLine(tok); tok = PP_nextTok(pp))
    appendRunToken(pp, tok, &ws, &wsTok);
  PPLex_setQuietLiterals(&pp->lex_, false);
  if (executeOnce(pp, NULL))
    return false;
  PP_beginPragmaRun(pp, start, tok->range.start);
  return true;
}

/// Read the next token of the operand of a _Pragma operator into PP::tok_, macro-expanded,
/// skipping white space and new-lines.
///
/// \param pp The preprocessor.
/// \return the token: PP::tok_.
static const Token *nextOperandToken(PP *pp) {
  do
    PP_expandNext(pp, &pp->tok_);
  while (pp->tok_.kind == TOK_WHITESPACE || pp->tok_.kind == TOK_EOL);
  return &pp->tok_;
}

/// Read `(`, a string literal and `)` after a _Pragma operator, as nextOperandToken() does.
///
/// \param pp The preprocessor.
/// \param str Receives the string literal.
/// \param rparen Receives the start of the `)`.
/// \return true if all three were read; false if a token read is not the expected one: it is
///   PP::tok_.
static bool readOperand(PP *pp, Token *str, SMLoc *rparen) {
  if (nextOperandToken(pp)->kind != TOK_LPAREN)
    return false;
  const Token *tok = nextOperandToken(pp);
  // A malformed literal has been reported by the lexer.
  if (tok->kind != TOK_STRING || (tok->flags & TOKEN_FLAG_ERROR))
    return false;
  *str = *tok;
  if (nextOperandToken(pp)->kind != TOK_RPAREN)
    return false;
  *rparen = pp->tok_.range.start;
  return true;
}

/// Destringize the string literal \p str (C11 6.10.9p1) and lex the result into
/// PP::pragmaToks_ as the tokens of a run, on a line of a scratch buffer that stands for nothing
/// written anywhere (see PP_addPredefinedText()), quietly. Nothing is reported: a comment that the
/// text leaves unterminated is told to the caller, and the run holds the tokens before it.
///
/// \param pp The preprocessor.
/// \param str The string literal, without TOKEN_FLAG_ERROR.
/// \param openComment Set to whether the text leaves a comment unterminated.
static void lexDestringized(PP *pp, const Token *str, bool *openComment) {
  // An encoding prefix is dropped with the opening quote.
  const char *p = memchr(str->range.start, '"', SMRange_size(str->range));
  assert(p != NULL && "a string literal has a quote");
  const char *end = str->range.end - 1;
  StringBuffer text;
  StringBuffer_init(&text);
  for (++p; p < end; ++p) {
    if (*p == '\\' && (p[1] == '"' || p[1] == '\\'))
      ++p;
    StringBuffer_pushBack(&text, *p);
  }
  VarSizeVector_clear(&pp->pragmaToks_);
  *openComment = false;
  if (text.length != 0) {
    if (PP_scratchTextSplices(text.data, text.length))
      StringBuffer_pushBack(&text, ' ');
    SMLoc start = PP_addPredefinedText(pp, text.data, text.length);
    bool ws = false;
    Token wsTok = {.kind = TOK_WHITESPACE};
    PPLex_startBufferAt(&pp->scratchLex_, pp->scratch_.buf, start);
    for (PPLex_next(&pp->scratchLex_); !PP_isEndOfLine(&pp->scratchLex_.tok);
         PPLex_next(&pp->scratchLex_)) {
      // Only an unterminated comment makes white space malformed. It runs to the end of the
      // scratch buffer, so nothing follows it.
      if (pp->scratchLex_.tok.kind == TOK_WHITESPACE &&
          (pp->scratchLex_.tok.flags & TOKEN_FLAG_ERROR))
        *openComment = true;
      appendRunToken(pp, &pp->scratchLex_.tok, &ws, &wsTok);
    }
    PPLex_stopBuffer(&pp->scratchLex_);
  }
  StringBuffer_done(&text);
}

void PP_pragmaOperator(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  // An offending token that is itself the operator is processed in turn, unless a #define or
  // #undef of `_Pragma` has run meanwhile.
  while (pp->tok_.kind == TOK_IDENT && !(pp->tok_.flags & TOKEN_FLAG_MACRO_PAINTED) &&
         pp->tok_.u.ident == pp->pp_pragma_op_ && !pp->pragmaOpRemoved_) {
    Token op = pp->tok_;
    SMRange range = op.range;
    Token str;
    SMLoc rparen = NULL;
    if (readOperand(pp, &str, &rparen)) {
      pp->afterEmptyMacro_ = false;
      bool openComment = false;
      lexDestringized(pp, &str, &openComment);
      // A run of `mark` is dropped quietly, a comment it leaves unterminated included.
      if (!consumeMark(pp)) {
        if (openComment)
          SourceMgr_reportErrorWithRange(PP_getSourceMgr(pp), range, "unterminated comment");
        if (!executeOnce(pp, range.start)) {
          if (pp->pragmaToks_.size > 1 &&
              isExpandedPragma(pp, VarSizeVector_at(&pp->pragmaToks_, 0)))
            expandOperatorRun(pp, &op, rparen);
          pp->tok_ = *PP_beginPragmaRun(pp, range, range.start);
          return;
        }
      }
      // Nothing is delivered: the stream goes on, possibly with another `_Pragma`.
      PP_expandNext(pp, &pp->tok_);
      continue;
    }
    // After a fatal error, the end of the input that follows is not the user's.
    if (!pp->stopped_)
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp), range, "_Pragma takes a parenthesized string literal");
  }
}
