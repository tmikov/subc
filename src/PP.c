/// \file PP.c
/// The preprocessor's public API and its token source: reading the source buffer line by line,
/// executing directives at the start of lines.

#include "PPInternal.h"

#include "xmalloc.h"

#include <string.h>

/// Returned by PP_readSource() when it stops at a directive.
static const Token s_directiveTok = {.kind = TOK_EOF};

/// The size of a scratch buffer, unless a text needs a larger one.
#define PP_SCRATCH_BUFFER_SIZE 4096

/// \param identTable The identifier table.
/// \param str A NUL-terminated identifier.
/// \return the identifier \p str, interned in \p identTable.
static UniqString *internIdent(StringTable *identTable, const char *str) {
  return StringTable_getString(identTable, StringRef_fromCString(str));
}

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(st != NULL && "st cannot be NULL");

  // PPLex_init() checks sm and identTable.
  PPLex_init(&pp->lex_, alloc, sm, identTable);
  PPLex_init(&pp->scratchLex_, alloc, sm, identTable);
  pp->alloc_ = alloc;
  pp->st_ = st;
  pp->scratchName_ = StringTable_getString(st, StringRef_fromCString("<scratch space>"));
  pp->scratchBuf_ = NULL;
  pp->scratchCur_ = NULL;
  pp->scratchLeft_ = 0;
  pp->space_.start = PP_addScratchText(pp, " ", 1);
  pp->space_.end = pp->space_.start + 1;

  pp->ctx_ = NULL;
  pp->argDepth_ = 0;
  FixedSizePool_init(&pp->contextPool_, sizeof(PPContext), 16);

  VarSizeVector_initCapacity(&pp->replacements_, sizeof(Token), 128);
  VarSizeVector_initCapacity(&pp->paramNames_, sizeof(UniqString *), 32);
  FixedSizePool_init(&pp->macroPool_, sizeof(PPMacro), 32);
  UintptrVoidTable_initWithCapacity(&pp->macros_, 32);
  UintptrVoidTable_initWithCapacity(&pp->params_, 16);

  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  memset(&pp->lineWs_, 0, sizeof(pp->lineWs_));
  memset(&pp->tok_, 0, sizeof(pp->tok_));

#define PP_KW(name, str) pp->name##_ = internIdent(identTable, str);
#include "pp-kw.def"
}

void PP_done(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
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
}

void PP_stop(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
  PPLex_stopBuffer(&pp->lex_);
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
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
/// \param tok A token from the source, outside of directives.
static void checkVaArgs(PP *pp, const Token *tok) {
  if (tok->kind == TOK_IDENT && tok->u.ident == pp->pp_va_args_)
    PP_warnVaArgs(pp, tok->range.start);
}

const Token *PP_readSource(PP *pp, bool stopAtDirective) {
  for (;;) {
    const Token *tok = lexNext(pp);
    if (!pp->atLineStart_) {
      if (tok->kind == TOK_EOL)
        pp->atLineStart_ = true;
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
    if (tok->kind == TOK_EOF)
      return tok;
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

/// Add a new scratch buffer of \p size bytes, filled with spaces, to the SourceMgr and make it
/// the current one.
///
/// \param pp The preprocessor.
/// \param size The size of the buffer, not counting its NUL terminator (must not be 0).
static void newScratchBuffer(PP *pp, size_t size) {
  char *data = BumpAlloc_alloc(pp->alloc_, size + 1);
  memset(data, ' ', size);
  data[size] = '\0';

  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + size, NULL, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufZ, pp->scratchName_, NULL);
  SourceMgr_addBuffer(PP_getSourceMgr(pp), sb);
  pp->scratchBuf_ = sb;
  pp->scratchCur_ = data;
  pp->scratchLeft_ = size;
}

SMLoc PP_addScratchText(PP *pp, const char *text, size_t len) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(text != NULL && "text cannot be NULL");
  assert(len != 0 && "a scratch text cannot be empty");
  assert(memchr(text, '\n', len) == NULL && "a scratch text cannot contain a new-line");

  // The text and its new-line.
  if (pp->scratchLeft_ <= len)
    newScratchBuffer(pp, len < PP_SCRATCH_BUFFER_SIZE ? PP_SCRATCH_BUFFER_SIZE : len + 1);
  char *start = pp->scratchCur_;
  memcpy(start, text, len);
  start[len] = '\n';
  pp->scratchCur_ += len + 1;
  pp->scratchLeft_ -= len + 1;
  // A final new-line does not start a line.
  if (pp->scratchLeft_)
    SourceBuffer_appendPhysicalLine(pp->scratchBuf_, pp->scratchCur_);
  return start;
}
