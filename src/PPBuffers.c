/// \file PPBuffers.c
/// The buffers the preprocessor writes: the "<scratch space>" buffers, where the tokens created
/// by # and ## and the texts of the predefined macros (each of which several tokens can share)
/// are spelled, and the "<macro expansion>" buffers, where the result of each macro expansion is
/// written as a line.

#include "PPInternal.h"

#include "xmalloc.h"

#include <string.h>

/// Add a new buffer of \p size bytes, filled with spaces, to the SourceMgr and make it the one
/// \p lb fills, releasing the unused capacity of the previous one.
///
/// \param pp The preprocessor.
/// \param lb The line buffer.
/// \param size The size of the buffer, not counting its NUL terminator (must not be 0).
static void newBuffer(PP *pp, PPLineBuffer *lb, size_t size) {
  // No more lines go to the current buffer.
  if (lb->buf)
    SourceBuffer_shrinkToFit(lb->buf);
  char *data = BumpAlloc_alloc(pp->alloc_, size + 1);
  memset(data, ' ', size);
  data[size] = '\0';

  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + size, NULL, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufZ, lb->name, NULL);
  if (lb->expansions)
    SourceBuffer_enableExpansions(sb);
  SourceMgr_addBuffer(PP_getSourceMgr(pp), sb);
  lb->buf = sb;
  lb->cur = data;
  lb->left = size;
}

char *PP_beginLine(PP *pp, PPLineBuffer *lb, size_t maxLen) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(lb != NULL && "lb cannot be NULL");
  // The line and its new-line.
  if (lb->left <= maxLen)
    newBuffer(pp, lb, maxLen < lb->chunkSize ? lb->chunkSize : maxLen + 1);
  return lb->cur;
}

void PP_endLine(PPLineBuffer *lb, size_t len) {
  assert(lb != NULL && "lb cannot be NULL");
  assert(len < lb->left && "the line is longer than the reserved space");
  lb->cur[len] = '\n';
  lb->cur += len + 1;
  lb->left -= len + 1;
  // A final new-line does not start a line.
  if (lb->left)
    SourceBuffer_appendPhysicalLine(lb->buf, lb->cur);
}

/// Copy \p text to a new line of a scratch buffer, as PP_addScratchText() describes.
///
/// \param pp The preprocessor.
/// \param text The text, without a new-line.
/// \param len Its length (must not be 0).
/// \param predefined Whether the line is its own operator location (the text of a predefined
///   macro); if false, \p operatorLoc is.
/// \param operatorLoc The operator location of the line when \p predefined is false.
/// \return the start of the line.
static SMLoc
addScratchLine(PP *pp, const char *text, size_t len, bool predefined, SMLoc operatorLoc) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(text != NULL && "text cannot be NULL");
  assert(len != 0 && "a scratch text cannot be empty");
  assert(memchr(text, '\n', len) == NULL && "a scratch text cannot contain a new-line");

  char *start = PP_beginLine(pp, &pp->scratch_, len);
  // The line being written is the last physical line of the buffer: the locations recorded so
  // far are those of the lines before it.
  SourceBuffer_addOperatorLoc(pp->scratch_.buf, predefined ? start : operatorLoc);
  memcpy(start, text, len);
  PP_endLine(&pp->scratch_, len);
  return start;
}

SMLoc PP_addScratchText(PP *pp, const char *text, size_t len, SMLoc operatorLoc) {
  return addScratchLine(pp, text, len, false, operatorLoc);
}

SMLoc PP_addPredefinedText(PP *pp, const char *text, size_t len) {
  return addScratchLine(pp, text, len, true, NULL);
}

/// How a token is placed in an expansion line.
typedef enum PPPlacement {
  /// The first token of the line: it starts an entry at the start of the line.
  PLACE_FIRST,
  /// White space: written right after the previous token, without changing the entry.
  PLACE_WHITESPACE,
  /// Written right after the previous token, continuing the current entry.
  PLACE_CONTINUE,
  /// Written after a filler space, continuing the current entry: the token's origin is one byte
  /// past the address the entry gives the write position.
  PLACE_CONTINUE_AFTER_FILLER,
  /// Written after a separator space, starting a new entry.
  PLACE_NEW_ENTRY,
} PPPlacement;

/// The state of the writing of an expansion line. Positions are offsets from the start of the
/// line.
typedef struct PPLineState {
  /// The write position.
  size_t pos;
  /// The start of the current entry.
  size_t entryStart;
  /// The length of the current entry.
  size_t entryLength;
  /// The origin of the current entry, as an integer: it is compared with addresses in other
  /// buffers.
  uintptr_t entryOrigin;
  /// Whether the current entry holds argument tokens.
  bool entryIsArgument;
} PPLineState;

/// \param tok A token of an expansion.
/// \return the number of bytes \p tok takes in an expansion line: for white space, the number
///   of its bytes before its first new-line or carriage return, at least one.
static size_t tokenWidth(const Token *tok) {
  if (tok->kind != TOK_WHITESPACE) {
    assert(tok->range.end != tok->range.start && "a token of an expansion cannot be empty");
    return SMRange_size(tok->range);
  }
  const char *p = tok->range.start;
  while (p != tok->range.end && *p != '\n' && *p != '\r')
    ++p;
  return p != tok->range.start ? (size_t)(p - tok->range.start) : 1;
}

/// Decide how the token \p tok is placed after the tokens recorded in \p st.
///
/// \param st The state of the line.
/// \param first Whether \p tok is the first token of the line.
/// \param tok The token.
/// \return the placement.
static PPPlacement placeToken(const PPLineState *st, bool first, const Token *tok) {
  if (first)
    return PLACE_FIRST;
  if (tok->kind == TOK_WHITESPACE)
    return PLACE_WHITESPACE;
  bool isArgument = (tok->flags & TOKEN_FLAG_PP_ARGUMENT) != 0;
  if (isArgument != st->entryIsArgument)
    return PLACE_NEW_ENTRY;
  // Unsigned arithmetic: the origins may be in different buffers. An origin before the mapped
  // write position wraps around to a huge gap.
  uintptr_t gap = (uintptr_t)tok->range.start - (st->entryOrigin + (st->pos - st->entryStart));
  if (gap == 0)
    return PLACE_CONTINUE;
  if (gap == 1)
    return PLACE_CONTINUE_AFTER_FILLER;
  return PLACE_NEW_ENTRY;
}

/// \param placement A placement chosen by placeToken().
/// \return the number of bytes, a separator or a filler, written before a token placed with
///   \p placement.
static size_t bytesBefore(PPPlacement placement) {
  return placement == PLACE_NEW_ENTRY || placement == PLACE_CONTINUE_AFTER_FILLER ? 1 : 0;
}

/// Record in \p st that \p tok was placed with \p placement.
///
/// \param st The state of the line.
/// \param placement The placement chosen by placeToken().
/// \param tok The token.
/// \param width Its width (see tokenWidth()). The caller has checked that the line does not
///   grow past its limit.
/// \return the offset of the token in the line.
static size_t
applyPlacement(PPLineState *st, PPPlacement placement, const Token *tok, size_t width) {
  st->pos += bytesBefore(placement);
  size_t start = st->pos;
  st->pos += width;
  switch (placement) {
  case PLACE_FIRST:
  case PLACE_NEW_ENTRY:
    st->entryStart = start;
    st->entryLength = tok->kind == TOK_WHITESPACE ? 0 : width;
    st->entryOrigin = (uintptr_t)tok->range.start;
    st->entryIsArgument = (tok->flags & TOKEN_FLAG_PP_ARGUMENT) != 0;
    break;
  case PLACE_CONTINUE:
  case PLACE_CONTINUE_AFTER_FILLER:
    st->entryLength = st->pos - st->entryStart;
    break;
  case PLACE_WHITESPACE:
    break;
  }
  return start;
}

/// Add the current entry of \p st to the expansion buffer.
///
/// \param sb The expansion buffer.
/// \param line The start of the line being written.
/// \param st The state of the line.
static void addEntry(SourceBuffer *sb, char *line, const PPLineState *st) {
  SourceBuffer_addOriginEntry(
      sb, line + st->entryStart, st->entryLength, (SMLoc)st->entryOrigin, st->entryIsArgument);
}

bool PP_writeExpansionLine(
    PP *pp,
    UniqString *macroName,
    const Token *name,
    SMLoc invocationEnd,
    VarSizeVector *toks) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(macroName != NULL && "macroName cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(invocationEnd != NULL && "invocationEnd cannot be NULL");
  assert(toks != NULL && toks->size != 0 && "an expansion line cannot be empty");

  // The length of the line, accumulated so that it cannot overflow: st.pos never exceeds the
  // limit.
  size_t limit = pp->expansionLineLimit_;
  PPLineState st = {0};
  for (size_t i = 0; i < toks->size; ++i) {
    const Token *tok = VarSizeVector_at(toks, i);
    size_t width = tokenWidth(tok);
    PPPlacement placement = placeToken(&st, i == 0, tok);
    size_t before = bytesBefore(placement);
    if (before > limit - st.pos || width > limit - st.pos - before) {
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp), name->range, "macro expansion is too large");
      ++pp->expandErrors_;
      VarSizeVector_clear(toks);
      return false;
    }
    applyPlacement(&st, placement, tok, width);
  }
  size_t len = st.pos;

  PPLineBuffer *lb = &pp->expansions_;
  char *line = PP_beginLine(pp, lb, len);
  SourceBuffer_addExpansion(lb->buf, macroName, name->range.start, invocationEnd);
  // Each origin entry is added when it is complete: when the next one starts, or at the end.
  memset(&st, 0, sizeof(st));
  for (size_t i = 0; i < toks->size; ++i) {
    Token *tok = VarSizeVector_at(toks, i);
    size_t width = tokenWidth(tok);
    PPPlacement placement = placeToken(&st, i == 0, tok);
    if (placement == PLACE_NEW_ENTRY)
      addEntry(lb->buf, line, &st);
    char *dest = line + applyPlacement(&st, placement, tok, width);
    if (bytesBefore(placement))
      dest[-1] = ' ';
    if (tok->kind == TOK_WHITESPACE)
      memset(dest, ' ', width);
    else
      memcpy(dest, tok->range.start, width);
    tok->range.start = dest;
    tok->range.end = dest + width;
    tok->flags &= (uint8_t)~TOKEN_FLAG_PP_ARGUMENT;
  }
  addEntry(lb->buf, line, &st);
  assert(st.pos == len && "the two passes must agree");
  PP_endLine(lb, len);
  return true;
}

void PP_setExpansionLineLimit(PP *pp, size_t limit) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(limit < SOURCEBUFFER_MAX_EXPANSION_SIZE && "the limit is too large");
  pp->expansionLineLimit_ = limit;
}
