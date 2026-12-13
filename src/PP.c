/// \file PP.c
/// The preprocessor's public API and its token source: reading the source buffer line by line,
/// executing directives at the start of lines.

#include "PPInternal.h"

#include <string.h>

/// Returned by PP_readSource() when it stops at a directive.
static const Token s_directiveTok = {.kind = TOK_EOF};

/// The size of a scratch buffer, unless a text needs a larger one.
#define PP_SCRATCH_BUFFER_SIZE 4096

/// The size of an expansion buffer, unless a line needs a larger one.
#define PP_EXPANSION_BUFFER_SIZE 65536

/// \param identTable The identifier table.
/// \param str A NUL-terminated identifier.
/// \return the identifier \p str, interned in \p identTable.
static UniqString *internIdent(StringTable *identTable, const char *str) {
  return StringTable_getString(identTable, StringRef_fromCString(str));
}

/// Initialize a line buffer that has no buffer yet.
///
/// \param lb The line buffer.
/// \param st The string table for its file name.
/// \param name The NUL-terminated file name of its buffers.
/// \param chunkSize The size of a buffer, unless a line needs a larger one.
/// \param expansions Whether the buffers record expansions.
static void initLineBuffer(
    PPLineBuffer *lb,
    StringTable *st,
    const char *name,
    size_t chunkSize,
    bool expansions) {
  lb->name = StringTable_getString(st, StringRef_fromCString(name));
  lb->chunkSize = chunkSize;
  lb->expansions = expansions;
  lb->buf = NULL;
  lb->cur = NULL;
  lb->left = 0;
}

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(st != NULL && "st cannot be NULL");

  // PPLex_init() checks sm and identTable.
  PPLex_init(&pp->lex_, alloc, sm, identTable);
  PPLex_init(&pp->scratchLex_, alloc, sm, identTable);
  // An error in a pasted text makes the paste invalid, which is reported instead.
  PPLex_setQuiet(&pp->scratchLex_, true);
  pp->alloc_ = alloc;
  pp->st_ = st;
  initLineBuffer(&pp->scratch_, st, "<scratch space>", PP_SCRATCH_BUFFER_SIZE, false);
  initLineBuffer(&pp->expansions_, st, "<macro expansion>", PP_EXPANSION_BUFFER_SIZE, true);
  pp->expansionLineLimit_ = SOURCEBUFFER_MAX_EXPANSION_SIZE - 1;
  pp->space_.start = PP_addScratchText(pp, " ", 1, NULL);
  pp->space_.end = pp->space_.start + 1;

  pp->ctx_ = NULL;
  pp->argDepth_ = 0;
  pp->expandErrors_ = 0;
  FixedSizePool_init(&pp->contextPool_, sizeof(PPContext), 16);

  VarSizeVector_initCapacity(&pp->replacements_, sizeof(Token), 128);
  VarSizeVector_initCapacity(&pp->paramNames_, sizeof(UniqString *), 32);
  FixedSizePool_init(&pp->macroPool_, sizeof(PPMacro), 32);
  UintptrVoidTable_initWithCapacity(&pp->macros_, 32);
  UintptrVoidTable_initWithCapacity(&pp->params_, 16);

  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  pp->directiveTokens_ = false;
  memset(&pp->directiveEnd_, 0, sizeof(pp->directiveEnd_));
  pp->directiveBadTokens_ = 0;
  memset(&pp->lineWs_, 0, sizeof(pp->lineWs_));
  memset(&pp->tok_, 0, sizeof(pp->tok_));
  VarSizeVector_init(&pp->conds_, sizeof(PPCond));
  pp->condBase_ = 0;

#define PP_KW(name, str) pp->name##_ = internIdent(identTable, str);
#include "pp-kw.def"
#define PP_BUILTIN(id, str) pp->builtinNames_[PP_BUILTIN_##id] = internIdent(identTable, str);
#include "pp-builtin.def"
}

void PP_done(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
  VarSizeVector_done(&pp->conds_);
  UintptrVoidTable_done(&pp->params_);
  UintptrVoidTable_done(&pp->macros_);
  FixedSizePool_done(&pp->macroPool_);
  VarSizeVector_done(&pp->paramNames_);
  VarSizeVector_done(&pp->replacements_);
  FixedSizePool_done(&pp->contextPool_);
  PPLex_done(&pp->scratchLex_);
  PPLex_done(&pp->lex_);
}

void PP_start(PP *pp, SourceBuffer *sb) {
  assert(pp != NULL && "pp cannot be NULL");
  PPLex_startBuffer(&pp->lex_, sb);
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  // With one buffer at a time, no conditional can be open here: PP_stop() and the end of the
  // previous buffer have discarded them all.
  assert(pp->conds_.size == 0 && "no conditional is open when a buffer starts");
  pp->condBase_ = pp->conds_.size;
}

void PP_stop(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
  PP_discardOpenConditionals(pp);
  PPLex_stopBuffer(&pp->lex_);
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  pp->directiveTokens_ = false;
}

const Token *PP_next(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_expandNext(pp, &pp->tok_);
  return &pp->tok_;
}

/// \return the current token of the lexer: the pending one if there is one, otherwise the next
///   one.
static const Token *lexNext(PP *pp) {
  if (pp->lexPending_)
    pp->lexPending_ = false;
  else
    PPLex_next(&pp->lex_);
  return &pp->lex_.tok;
}

void PP_warnVaArgs(PP *pp, SMLoc loc) {
  SourceMgr_reportWarning(
      PP_getSourceMgr(pp),
      loc,
      WARN_NONE,
      "__VA_ARGS__ can only appear in the expansion of a variadic macro");
}

/// Warn if \p tok is __VA_ARGS__, which may only appear in the replacement list of a variadic
/// macro (C11 6.10.3p5).
///
/// \param pp The preprocessor.
/// \param tok A token from the source, outside of directives or in the rest of a directive read
///   through the token source (see PP_beginDirectiveTokens()).
static void checkVaArgs(PP *pp, const Token *tok) {
  if (tok->kind == TOK_IDENT && tok->u.ident == pp->pp_va_args_)
    PP_warnVaArgs(pp, tok->range.start);
}

void PP_beginDirectiveTokens(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(!pp->directiveTokens_ && "already reading the tokens of a directive");
  assert(!pp->lexPending_ && "no token may be pending in a directive");
  assert(pp->ctx_ == NULL && "the expansion stack must be empty");
  pp->directiveTokens_ = true;
}

void PP_endDirectiveTokens(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(pp->directiveTokens_ && "not reading the tokens of a directive");
  PP_popAllContexts(pp);
  pp->directiveTokens_ = false;
  if (pp->lexPending_) {
    // The end of the directive has been reached: it is the current token of the lexer.
    pp->lexPending_ = false;
    return;
  }
  PP_skipLine(pp);
}

/// The lexer has returned TOK_EOF outside of a directive: report the conditionals still open in
/// the buffer. They are discarded, so a further TOK_EOF reports nothing.
///
/// \param pp The preprocessor.
static void endOfBuffer(PP *pp) {
  if (pp->conds_.size > pp->condBase_)
    PP_reportOpenConditionals(pp);
}

const Token *PP_readSource(PP *pp, bool stopAtDirective) {
  if (pp->directiveTokens_) {
    const Token *tok = lexNext(pp);
    if (PP_isEndOfLine(tok)) {
      // Leave it current and pending, so that every further read ends here too.
      pp->lexPending_ = true;
      pp->directiveEnd_.kind = TOK_EOF;
      pp->directiveEnd_.flags = 0;
      pp->directiveEnd_.range.start = pp->directiveEnd_.range.end = tok->range.start;
      pp->directiveEnd_.u.ident = NULL;
      return &pp->directiveEnd_;
    }
    // A malformed token of the directive's line: see PP::directiveBadTokens_.
    if (tok->flags & TOKEN_FLAG_ERROR)
      ++pp->directiveBadTokens_;
    checkVaArgs(pp, tok);
    return tok;
  }

  for (;;) {
    const Token *tok = lexNext(pp);
    if (!pp->atLineStart_) {
      if (tok->kind == TOK_EOL)
        pp->atLineStart_ = true;
      else if (tok->kind == TOK_EOF)
        endOfBuffer(pp);
      checkVaArgs(pp, tok);
      return tok;
    }

    // At the start of a line: the line may be blank or a directive.
    bool hasWs = false;
    if (tok->kind == TOK_WHITESPACE) {
      pp->lineWs_ = *tok;
      hasWs = true;
      tok = lexNext(pp);
    }

    if (tok->kind == TOK_EOL)
      continue;
    if (tok->kind == TOK_EOF) {
      endOfBuffer(pp);
      return tok;
    }
    if (tok->kind == TOK_POUND) {
      if (stopAtDirective) {
        pp->lexPending_ = true;
        return &s_directiveTok;
      }
      PP_processDirective(pp);
      continue;
    }

    pp->atLineStart_ = false;
    if (hasWs) {
      pp->lexPending_ = true;
      return &pp->lineWs_;
    }
    checkVaArgs(pp, tok);
    return tok;
  }
}
