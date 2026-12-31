/// \file PP.c
/// The preprocessor's public API and its token source: reading the source buffer line by line,
/// executing directives at the start of lines. Also the predefined macros: their records and
/// the texts they expand to.

#include "PPInternal.h"

#include "StringBuffer.h"

#include <stdint.h>
#include <string.h>

/// Returned by PP_readSource() when it stops at a directive.
static const Token s_directiveTok = {.kind = TOK_EOF};

/// The size of a scratch buffer, unless a text needs a larger one.
#define PP_SCRATCH_BUFFER_SIZE 4096

/// The size of an expansion buffer, unless a line needs a larger one.
#define PP_EXPANSION_BUFFER_SIZE 65536

/// How each predefined macro name is defined, indexed by PP_BUILTIN_* (see pp-builtin.def).
static const struct {
  /// A PPPredefinedKind.
  uint8_t how;
  /// The expansion of a PP_PREDEF_CONST macro, NULL otherwise.
  const char *text;
} s_predefined[PP_BUILTIN_COUNT] = {
#define PP_BUILTIN(id, str, how, text) {PP_PREDEF_##how, text},
#include "pp-builtin.def"
};

/// The English abbreviations of the month names, as asctime() spells them.
static const char s_monthNames[12][4] =
    {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/// \param identTable The identifier table.
/// \param str A NUL-terminated identifier.
/// \return the identifier \p str, interned in \p identTable.
static UniqString *internIdent(StringTable *identTable, const char *str) {
  return StringTable_getString(identTable, StringRef_fromCString(str));
}

/// Set PP::unitSizes_ to the sizes of the code units of every encoding on \p target.
///
/// \param pp The preprocessor.
/// \param target The target, or NULL.
static void setUnitSizes(PP *pp, const Target *target) {
  for (int e = LITERAL_ENCODING_ORDINARY; e <= LITERAL_ENCODING_UTF32; ++e)
    pp->unitSizes_[e] = (unsigned char)ParseString_getUnitSize((LiteralEncoding)e, target);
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
  // The identifiers hold the macro definitions of one preprocessor at a time.
  StringTable_claimUserData(identTable, PP_IDENT_SLOT, pp);
  pp->identTable_ = identTable;
  initLineBuffer(&pp->scratch_, st, "<scratch space>", PP_SCRATCH_BUFFER_SIZE, false);
  initLineBuffer(&pp->expansions_, st, "<macro expansion>", PP_EXPANSION_BUFFER_SIZE, true);
  pp->expansionLineLimit_ = SOURCEBUFFER_MAX_EXPANSION_SIZE - 1;
  pp->space_.start = PP_addScratchText(pp, " ", 1, NULL);
  pp->space_.end = pp->space_.start + 1;

  pp->ctx_ = NULL;
  pp->argDepth_ = 0;
  pp->expandErrors_ = 0;
  FixedSizePool_init(&pp->contextPool_, sizeof(PPContext), 16);
  pp->freeInvocations_ = NULL;
  VoidVector_initCapacity(&pp->hasIncludeOperands_, 0);
  pp->hasIncludeDepth_ = 0;

  VarSizeVector_initCapacity(&pp->replacements_, sizeof(Token), 128);
  VarSizeVector_initCapacity(&pp->paramNames_, sizeof(UniqString *), 32);
  FixedSizePool_init(&pp->macroPool_, sizeof(PPMacro), 32);
  UintptrVoidTable_initWithCapacity(&pp->macros_, 256);
  UintptrVoidTable_initWithCapacity(&pp->params_, 16);

  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  pp->directiveTokens_ = false;
  pp->condExpr_ = false;
  memset(&pp->directiveEnd_, 0, sizeof(pp->directiveEnd_));
  pp->directiveBadTokens_ = 0;
  pp->directiveStartExpandErrors_ = 0;
  pp->directiveStartBadTokens_ = 0;
  memset(&pp->lineWs_, 0, sizeof(pp->lineWs_));
  memset(&pp->tok_, 0, sizeof(pp->tok_));
  VarSizeVector_init(&pp->conds_, sizeof(PPCond));
  pp->condBase_ = 0;

#define PP_KW(name, str) pp->name##_ = internIdent(identTable, str);
#include "pp-kw.def"
#define PP_BUILTIN(id, str, how, text) \
  pp->builtinNames_[PP_BUILTIN_##id] = internIdent(identTable, str);
#include "pp-builtin.def"

  pp->started_ = false;
  pp->charUnsigned_ = false;
  pp->wcharUnsigned_ = false;
  setUnitSizes(pp, NULL);
  memset(&pp->featureLists_, 0, sizeof(pp->featureLists_));
  PP_setDateTime(pp, 1970, 1, 1, 0, 0, 0);
  memset(pp->predefinedText_, 0, sizeof(pp->predefinedText_));
  memset(pp->featureTestText_, 0, sizeof(pp->featureTestText_));
  pp->lastFileName_ = NULL;
  pp->lastFileText_.start = pp->lastFileText_.end = NULL;
  pp->lastLine_ = 0;
  pp->lastLineText_.start = pp->lastLineText_.end = NULL;
  memset(&pp->includeHandler_, 0, sizeof(pp->includeHandler_));
  memset(&pp->includeObserver_, 0, sizeof(pp->includeObserver_));
  pp->fileHandle_ = 0;
  VarSizeVector_init(&pp->includeStack_, sizeof(PPIncludeEntry));
  memset(&pp->fileEndEol_, 0, sizeof(pp->fileEndEol_));
  pp->collecting_ = NULL;
  pp->collectingLoc_ = NULL;
  pp->includeLimitHit_ = false;
  UintptrVoidTable_init(&pp->enteredFiles_);
  pp->fileIdentity_ = 0;
  pp->guardState_ = PP_GUARD_NONE;
  pp->guardMacro_ = NULL;
  StringBuffer_init(&pp->includeName_);
  VarSizeVector_init(&pp->pragmaToks_, sizeof(Token));
  memset(&pp->pragmaStart_, 0, sizeof(pp->pragmaStart_));
  memset(&pp->pragmaEnd_, 0, sizeof(pp->pragmaEnd_));
  pp->pragmaPos_ = 0;
  pp->pragmaActive_ = false;
  pp->pragmaOpRemoved_ = false;
  pp->expandingPragmaOperand_ = false;
  VarSizeVector_init(&pp->expandedPragmas_, sizeof(const UniqString *));
  pp->stopped_ = false;
  // The records of the predefined macros, which nothing but #undef and #define removes.
  for (size_t i = 0; i != PP_BUILTIN_COUNT; ++i) {
    if (s_predefined[i].how == PP_PREDEF_NONE)
      continue;
    PPMacro *macro = FixedSizePool_alloc(&pp->macroPool_);
    memset(macro, 0, sizeof(*macro));
    macro->name = pp->builtinNames_[i];
    macro->predefined = (uint8_t)(i + 1);
    macro->funcLike = s_predefined[i].how >= PP_PREDEF_HAS_FEATURE;
    PP_setMacro(pp, macro->name, macro);
  }
}

/// \param year A year.
/// \param month A month of it, 1 to 12.
/// \return the number of days of the month in the Gregorian calendar.
static int daysInMonth(int year, int month) {
  static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
    return 29;
  return days[month - 1];
}

/// Write the two decimal digits of \p value.
///
/// \param p Where to write them.
/// \param value A value from 0 to 99.
static void putTwoDigits(char *p, int value) {
  p[0] = (char)('0' + value / 10);
  p[1] = (char)('0' + value % 10);
}

void PP_setDateTime(PP *pp, int year, int month, int day, int hour, int minute, int second) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(!pp->started_ && "the date and time can be set only before the first buffer");
  bool validDate = year >= 0 && year <= 9999 && month >= 1 && month <= 12 && day >= 1 &&
      day <= daysInMonth(year, month);
  assert(validDate && "invalid date");
  (void)validDate;
  assert(
      hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59 && second >= 0 && second <= 60 &&
      "invalid time");

  // "Mmm dd yyyy", the day padded with a space.
  char *d = pp->date_;
  d[0] = '"';
  memcpy(d + 1, s_monthNames[month - 1], 3);
  d[4] = ' ';
  putTwoDigits(d + 5, day);
  if (day < 10)
    d[5] = ' ';
  d[7] = ' ';
  putTwoDigits(d + 8, year / 100);
  putTwoDigits(d + 10, year % 100);
  d[12] = '"';
  d[13] = '\0';

  // "hh:mm:ss".
  char *t = pp->time_;
  t[0] = '"';
  putTwoDigits(t + 1, hour);
  t[3] = ':';
  putTwoDigits(t + 4, minute);
  t[6] = ':';
  putTwoDigits(t + 7, second);
  t[9] = '"';
  t[10] = '\0';
}

void PP_setTarget(PP *pp, const Target *target) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(!pp->started_ && "the target can be set only before the first buffer");
  pp->charUnsigned_ = target && !target->charSigned;
  pp->wcharUnsigned_ = target && !Target_isIntTypeSigned(target->wcharType);
  setUnitSizes(pp, target);
  assert(
      (pp->unitSizes_[LITERAL_ENCODING_WIDE] == 2 || pp->unitSizes_[LITERAL_ENCODING_WIDE] == 4) &&
      "wchar_t has 2 or 4 bytes");
}

void PP_setFeatures(PP *pp, const PPFeatureLists *lists) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(lists != NULL && "lists cannot be NULL");
  assert(!pp->started_ && "the features can be set only before the first buffer");
  assert((lists->features != NULL || lists->featureCount == 0) && "features cannot be NULL");
  assert((lists->extensions != NULL || lists->extensionCount == 0) && "extensions cannot be NULL");
  assert((lists->builtins != NULL || lists->builtinCount == 0) && "builtins cannot be NULL");
  assert((lists->attributes != NULL || lists->attributeCount == 0) && "attributes cannot be NULL");
  pp->featureLists_ = *lists;
}

void PP_setExpandedPragma(PP *pp, const UniqString *name) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(!pp->started_ && "the expanded pragmas can be set only before the first buffer");
  assert(name != pp->pp_once_ && name != pp->pp_mark_ && "once and mark are consumed");
  *(const UniqString **)VarSizeVector_pushBack(&pp->expandedPragmas_) = name;
}

/// Copy \p len bytes of \p text to a scratch line made by a predefined macro.
///
/// \param pp The preprocessor.
/// \param text The text, without a new-line.
/// \param len Its length (must not be 0).
/// \return the range of the copy.
static SMRange predefinedTextRange(PP *pp, const char *text, size_t len) {
  SMRange range;
  range.start = PP_addPredefinedText(pp, text, len);
  range.end = range.start + len;
  return range;
}

/// \param pp The preprocessor.
/// \param name The macro name token of __LINE__.
/// \return the text of __LINE__ at \p name: the presumed line where the outermost invocation
///   that produced \p name ends, or of \p name itself if it is written in the source.
static SMRange lineText(PP *pp, const Token *name) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  SourceBufferLineInfo info;
  bool found =
      SourceMgr_getLineInfo(sm, SourceMgr_getExpansionEndLoc(sm, name->range.start), &info);
  assert(found && "the end of an invocation is in a buffer");
  (void)found;
  size_t line = info.logicalLineNo;
  if (pp->lastLineText_.start && line == pp->lastLine_)
    return pp->lastLineText_;

  // The decimal digits, from the last one.
  char buf[3 * sizeof(size_t)];
  char *p = buf + sizeof(buf);
  size_t value = line;
  do {
    *--p = (char)('0' + value % 10);
    value /= 10;
  } while (value);
  pp->lastLine_ = line;
  pp->lastLineText_ = predefinedTextRange(pp, p, (size_t)(buf + sizeof(buf) - p));
  return pp->lastLineText_;
}

/// \param pp The preprocessor.
/// \param name The macro name token of __FILE__.
/// \return the text of __FILE__ at \p name: the presumed file name where the outermost
///   invocation that produced \p name starts, or of \p name itself if it is written in the
///   source, as a string literal that decodes to exactly its bytes.
static SMRange fileText(PP *pp, const Token *name) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  SourceBufferLineInfo info;
  bool found = SourceMgr_getLineInfo(sm, SourceMgr_getExpansionLoc(sm, name->range.start), &info);
  assert(found && "the start of an invocation is in a buffer");
  (void)found;
  UniqString *file = info.logicalFileName;
  if (pp->lastFileText_.start && file == pp->lastFileName_)
    return pp->lastFileText_;

  // The name is counted: it may contain a NUL. At most four bytes for each of its bytes, and the
  // quotes; a length past that limit leaves the buffer to grow, which aborts rather than wraps.
  const char *data = file ? file->str.data : "";
  size_t len = file ? file->str.length : 0;
  StringBuffer str;
  StringBuffer_initWithCapacity(&str, len <= (SIZE_MAX - 3) / 4 ? 4 * len + 3 : 0);
  StringBuffer_pushBack(&str, '"');
  for (size_t i = 0; i != len; ++i) {
    unsigned char c = (unsigned char)data[i];
    if (c == '"' || c == '\\') {
      StringBuffer_pushBack(&str, '\\');
      StringBuffer_pushBack(&str, (char)c);
    } else if (c == '\n') {
      StringBuffer_pushBack(&str, '\\');
      StringBuffer_pushBack(&str, 'n');
    } else if (c < 0x20 || c == 0x7F) {
      // Three octal digits, so that a digit after the escape is not part of it.
      StringBuffer_pushBack(&str, '\\');
      StringBuffer_pushBack(&str, (char)('0' + (c >> 6)));
      StringBuffer_pushBack(&str, (char)('0' + ((c >> 3) & 7)));
      StringBuffer_pushBack(&str, (char)('0' + (c & 7)));
    } else {
      StringBuffer_pushBack(&str, (char)c);
    }
  }
  StringBuffer_pushBack(&str, '"');
  pp->lastFileName_ = file;
  pp->lastFileText_ = predefinedTextRange(pp, str.data, str.length);
  StringBuffer_done(&str);
  return pp->lastFileText_;
}

SMRange PP_expandPredefinedText(PP *pp, const PPMacro *macro, const Token *name, TokenKind *kind) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(macro != NULL && macro->predefined != 0 && "not a predefined macro");
  assert(name != NULL && "name cannot be NULL");
  assert(kind != NULL && "kind cannot be NULL");
  assert(!macro->funcLike && "a function-like predefined macro has no predefined text");
  size_t index = (size_t)macro->predefined - 1;
  switch (s_predefined[index].how) {
  case PP_PREDEF_LINE:
    *kind = TOK_NUMBER;
    return lineText(pp, name);
  case PP_PREDEF_FILE:
    *kind = TOK_STRING;
    return fileText(pp, name);
  case PP_PREDEF_DATE:
  case PP_PREDEF_TIME:
    *kind = TOK_STRING;
    break;
  default:
    assert(s_predefined[index].how == PP_PREDEF_CONST && "a predefined macro is defined");
    *kind = TOK_NUMBER;
    break;
  }

  SMRange *text = &pp->predefinedText_[index];
  if (!text->start) {
    const char *str = s_predefined[index].how == PP_PREDEF_DATE ? pp->date_
        : s_predefined[index].how == PP_PREDEF_TIME             ? pp->time_
                                                                : s_predefined[index].text;
    *text = predefinedTextRange(pp, str, strlen(str));
  }
  return *text;
}

SMRange PP_featureTestText(PP *pp, bool value) {
  assert(pp != NULL && "pp cannot be NULL");
  SMRange *text = &pp->featureTestText_[value];
  if (!text->start)
    *text = predefinedTextRange(pp, value ? "1" : "0", 1);
  return *text;
}

PPPredefinedKind PP_predefinedKind(const PPMacro *macro) {
  assert(macro != NULL && macro->predefined != 0 && "not a predefined macro");
  return (PPPredefinedKind)s_predefined[macro->predefined - 1].how;
}

const char *PP_predefinedConstText(const PPMacro *macro) {
  assert(macro != NULL && macro->predefined != 0 && "not a predefined macro");
  return s_predefined[macro->predefined - 1].text;
}

void PP_done(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
  pp->pragmaActive_ = false;
  VarSizeVector_done(&pp->pragmaToks_);
  VarSizeVector_done(&pp->expandedPragmas_);
  StringBuffer_done(&pp->includeName_);
  UintptrVoidTable_done(&pp->enteredFiles_);
  VarSizeVector_done(&pp->includeStack_);
  VarSizeVector_done(&pp->conds_);
  UintptrVoidTable_done(&pp->params_);
  // Take the definitions out of the identifiers: the identifier table may outlive this
  // preprocessor and serve another one.
  UintptrVoidTableIterator it;
  UintptrVoidTable_createIterator(&pp->macros_, &it);
  for (UintptrVoidTableEntry *entry; (entry = UintptrVoidTable_iteratorNext(&it)) != NULL;)
    ((UniqStringM *)entry->key)->userData[PP_IDENT_SLOT] = NULL;
  UintptrVoidTable_done(&pp->macros_);
  if (pp->identTable_ != NULL) {
    StringTable_releaseUserData(pp->identTable_, PP_IDENT_SLOT, pp);
    pp->identTable_ = NULL;
  }
  FixedSizePool_done(&pp->macroPool_);
  VarSizeVector_done(&pp->paramNames_);
  VarSizeVector_done(&pp->replacements_);
  FixedSizePool_done(&pp->contextPool_);
  PP_freeInvocations(pp);
  PP_freeHasIncludeOperands(pp);
  PPLex_done(&pp->scratchLex_);
  PPLex_done(&pp->lex_);
}

void PP_startFile(PP *pp, SourceBuffer *sb, uintptr_t handle) {
  assert(pp != NULL && "pp cannot be NULL");
  pp->started_ = true;
  PPLex_startBuffer(&pp->lex_, sb);
  pp->atLineStart_ = true;
  pp->afterEmptyMacro_ = false;
  pp->lexPending_ = false;
  PP_discardPragmaRun(pp);
  // With one top-level buffer at a time, no conditional and no included file can be open here:
  // PP_stop() and the end of the previous buffer have discarded them all.
  assert(pp->conds_.size == 0 && "no conditional is open when a buffer starts");
  assert(pp->includeStack_.size == 0 && "no included file is open when a buffer starts");
  pp->condBase_ = pp->conds_.size;
  pp->fileHandle_ = handle;
  pp->includeLimitHit_ = false;
  pp->stopped_ = false;
  pp->fileIdentity_ = 0;
  pp->guardState_ = PP_GUARD_NONE;
  pp->guardMacro_ = NULL;
}

void PP_start(PP *pp, SourceBuffer *sb) {
  PP_startFile(pp, sb, 0);
}

void PP_stop(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_popAllContexts(pp);
  // The included files are dropped without resuming them: their conditionals go with the rest.
  VarSizeVector_clear(&pp->includeStack_);
  pp->condBase_ = 0;
  PP_discardOpenConditionals(pp);
  PP_discardPragmaRun(pp);
  PPLex_stopBuffer(&pp->lex_);
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  pp->directiveTokens_ = false;
  pp->condExpr_ = false;
}

const Token *PP_next(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  // The rest of a run whose TOK_PRAGMA was returned by an earlier call.
  if (UNLIKELY(pp->pragmaActive_))
    return PP_nextPragmaToken(pp);
  const Token *tok = PP_expandNextTop(pp);
  if (UNLIKELY(pp->afterEmptyMacro_) && tok->kind != TOK_WHITESPACE && tok->kind != TOK_EOL) {
    pp->afterEmptyMacro_ = false;
    // A token of an expansion leaves its context on the stack until the next one is read.
    if (!pp->ctx_)
      pp->tok_.flags |= TOKEN_FLAG_AFTER_EMPTY_MACRO;
  }
  // Only a run made ready by this call is announced by TOK_PRAGMA.
  assert((tok->kind == TOK_PRAGMA) == pp->pragmaActive_ && "a run starts with TOK_PRAGMA");
  return tok;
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
      WARN_VA_ARGS_OUTSIDE_VARIADIC,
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
  pp->directiveStartExpandErrors_ = pp->expandErrors_;
  pp->directiveStartBadTokens_ = pp->directiveBadTokens_;
}

bool PP_endDirectiveTokens(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(pp->directiveTokens_ && "not reading the tokens of a directive");
  bool clean = pp->expandErrors_ == pp->directiveStartExpandErrors_ &&
      pp->directiveBadTokens_ == pp->directiveStartBadTokens_;
  PP_popAllContexts(pp);
  pp->directiveTokens_ = false;
  if (pp->lexPending_) {
    // The end of the directive has been reached: it is the current token of the lexer.
    pp->lexPending_ = false;
  } else {
    PP_skipLine(pp);
  }
  return clean;
}

/// The lexer has returned TOK_EOF outside of a directive: report the conditionals still open in
/// the buffer. They are discarded, so a further TOK_EOF reports nothing.
///
/// \param pp The preprocessor.
static void endOfBuffer(PP *pp) {
  if (pp->conds_.size > pp->condBase_)
    PP_reportOpenConditionals(pp);
}

/// The lexer has returned TOK_EOF at the end of an included file whose last line has tokens:
/// end the line. The next read comes back to the end of the buffer at the start of a line.
///
/// \param pp The preprocessor.
/// \param eof The TOK_EOF.
/// \return a TOK_EOL with the empty range of \p eof.
static const Token *endIncludedLine(PP *pp, const Token *eof) {
  pp->atLineStart_ = true;
  pp->fileEndEol_ = *eof;
  pp->fileEndEol_.kind = TOK_EOL;
  return &pp->fileEndEol_;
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
      if (tok->kind == TOK_EOL) {
        pp->atLineStart_ = true;
      } else if (tok->kind == TOK_EOF) {
        if (pp->includeStack_.size && !stopAtDirective && !pp->collecting_)
          return endIncludedLine(pp, tok);
        endOfBuffer(pp);
      }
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
      // The end of an included file is not the end of the input, unless a macro invocation is
      // looking for its '(' or collecting its arguments.
      if (!stopAtDirective && !pp->collecting_ && PP_leaveFile(pp))
        continue;
      return tok;
    }
    if (tok->kind == TOK_POUND) {
      if (stopAtDirective) {
        pp->lexPending_ = true;
        return &s_directiveTok;
      }
      // A #pragma's run is delivered at once: the TOK_PRAGMA goes up to PP_next() unchanged.
      bool isRun = PP_processDirective(pp);
      pp->afterEmptyMacro_ = false;
      if (isRun)
        return &pp->pragmaStart_;
      continue;
    }

    pp->atLineStart_ = false;
    // A token before the guard's #ifndef or after its #endif.
    if (pp->guardState_ >= PP_GUARD_START)
      pp->guardState_ = PP_GUARD_NONE;
    if (hasWs) {
      pp->lexPending_ = true;
      return &pp->lineWs_;
    }
    checkVaArgs(pp, tok);
    return tok;
  }
}
