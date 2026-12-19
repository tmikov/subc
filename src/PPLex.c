/// \file PPLex.c
/// Preprocessing lexer: translation phases 1-3 of C11.

#include "PPLex.h"

#include "CompilerSupport.h"
#include "StringRefVector.h"
#include "xmalloc.h"

#include <string.h>

static const char *s_tokenNames[] = {
#define DEF_TOKEN(name) [TOK_##name] = #name,
#include "TokenKinds.def"
};

const char *TokenKind_str(TokenKind kind) {
  assert(kind < TOK_NUM_KINDS && "invalid token kind");
  return s_tokenNames[kind];
}

/// \return true if \p cur is the end of the current buffer (its NUL terminator).
static inline bool isAtEOF(const PPLex *plex, const char *cur) {
  return *cur == '\0' && cur == plex->buf_.sb->buffer.end;
}

/// \return true if \p c is white space other than a new-line. A carriage return counts as white
///   space, so a CR LF line ending is white space followed by a new-line.
static inline bool isHorizontalSpace(char c) {
  return c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r';
}

/// \return true if \p c is a decimal digit.
static inline bool isDigit(char c) {
  return c >= '0' && c <= '9';
}

/// \return true if \p c is a nondigit (C11 6.4.2.1): a letter or an underscore.
static inline bool isNondigit(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

/// Reset the attributes of the current token before lexing the next one.
static inline void resetTok(PPLex *plex) {
  plex->tok.flags = 0;
  plex->tok.u.ident = NULL;
}

/// Finish the current token and continue lexing after it.
///
/// \param plex The lexer.
/// \param kind The kind of the token.
/// \param start The first character of the token.
/// \param end The character after the token, where lexing continues (in the current buffer).
static inline void finishToken(PPLex *plex, TokenKind kind, const char *start, const char *end) {
  plex->tok.kind = kind;
  plex->tok.range.start = start;
  plex->tok.range.end = end;
  plex->buf_.curChar = end;
}

/// What a diagnostic of the lexer is about, which decides whether a lexer with quiet literals
/// reports it.
typedef enum LexDiagGroup {
  /// A malformed character constant or string literal: silenced by PPLex_setQuietLiterals().
  LEX_DIAG_LITERAL,
  /// Every other diagnostic.
  LEX_DIAG_OTHER,
} LexDiagGroup;

/// Report a diagnostic unless the lexer is quiet (see PPLex_setQuiet()), or it is about a
/// literal and the lexer has quiet literals (see PPLex_setQuietLiterals()). Every diagnostic of
/// the lexer is reported through here.
///
/// \param plex The lexer.
/// \param group What the diagnostic is about.
/// \param info The diagnostic.
static void report(PPLex *plex, LexDiagGroup group, const DiagnosticInfo *info) {
  if (!plex->quiet_ && !(group == LEX_DIAG_LITERAL && plex->quietLiterals_))
    SourceMgr_reportDiagnostic(plex->sm_, info);
}

/// Report a diagnostic with no secondary location or note (see report()).
///
/// \param plex The lexer.
/// \param group What the diagnostic is about.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param loc The location.
/// \param range The range to highlight, starting at \p loc, or {NULL, NULL}.
/// \param message The message.
static void reportAt(
    PPLex *plex,
    LexDiagGroup group,
    DiagnosticKind kind,
    SMLoc loc,
    SMRange range,
    const char *message) {
  DiagnosticInfo info = {
      .kind = kind,
      .warningId = WARN_NONE,
      .message = message,
      .primaryLoc = loc,
      .primaryRange = range,
  };
  report(plex, group, &info);
}

/// Initialize a buffer position at the start of \p sb.
///
/// \param buf The position to initialize.
/// \param kind The kind of buffer.
/// \param sb The buffer.
static void PPLexBuffer_init(PPLexBuffer *buf, PPLexBufferKind kind, SourceBuffer *sb) {
  buf->kind = kind;
  buf->sb = sb;
  buf->logicalFilename = NULL;
  buf->curChar = sb->buffer.start;

  buf->cachedLineStart = SourceBuffer_getPhysicalLineStart(sb, 0);
  buf->cachedLineIndex = 0;
}

/// \param line The contents of a physical line, without the new-line.
/// \return true if \p line ends with a backslash, i.e. it is spliced with the next line. The
///   line contents exclude a CR before the new-line, so a backslash before CR LF counts too.
static inline bool isSpliced(StringRef line) {
  return line.length != 0 && line.data[line.length - 1] == '\\';
}

/// If the line starting at the current position of the current (source) buffer is spliced with
/// the following lines, copy the group of spliced lines without the backslash-new-line pairs
/// into a new continuation buffer, advance the source buffer past the group, save it in
/// savedSource_ and continue lexing in the continuation buffer.
///
/// \param plex The lexer, positioned at the start of a line of a source buffer.
static void concatNewLines(PPLex *plex) {
  if (isAtEOF(plex, plex->buf_.curChar))
    return;
  assert(plex->buf_.kind == PPLEX_SOURCE_BUFFER && "continuation buffers are not spliced");
  SMLoc baseLocation = plex->buf_.curChar;

  size_t lineIndex = SourceBuffer_getPhysicalLineNumberAfter(
      plex->buf_.sb, baseLocation, plex->buf_.cachedLineIndex, plex->buf_.cachedLineStart);
  assert(
      SourceBuffer_getPhysicalLineStart(plex->buf_.sb, lineIndex) == baseLocation &&
      "must be at the start of a line");
  plex->buf_.cachedLineIndex = lineIndex;
  plex->buf_.cachedLineStart = baseLocation;

  StringRef line = SourceBuffer_getPhysicalLineContents(plex->buf_.sb, lineIndex);
  if (!isSpliced(line))
    return;

  size_t lineCount = SourceBuffer_getPhysicalLineCount(plex->buf_.sb);
  StringRefVector origLines;
  StringRef _origLinesInlineStorage[4];
  StringRefVector_initInline(
      &origLines, _origLinesInlineStorage, COUNT_OF(_origLinesInlineStorage));

  // Collect the lines of the group, without the backslashes. The group ends with the first line
  // that is not spliced, or with the last line of the buffer.
  size_t size = 0;
  for (;;) {
    bool spliced = isSpliced(line);
    if (spliced)
      line = StringRef_dropBack(line, 1);
    StringRefVector_pushBack(&origLines, line);
    size += line.length;
    ++lineIndex;
    if (!spliced || lineIndex == lineCount)
      break;
    line = SourceBuffer_getPhysicalLineContents(plex->buf_.sb, lineIndex);
  }

  // Continue the source buffer after the group.
  if (lineIndex < lineCount) {
    plex->buf_.curChar = SourceBuffer_getPhysicalLineStart(plex->buf_.sb, lineIndex);
    plex->buf_.cachedLineIndex = lineIndex;
    plex->buf_.cachedLineStart = plex->buf_.curChar;
  } else {
    plex->buf_.curChar = plex->buf_.sb->buffer.end;
  }

  char *newSource = BumpAlloc_alloc(plex->alloc_, size + 2); // \n\0

  SmallVoidVector lines;
  void *_linesInlineStorage[4];
  SmallVoidVector_initInline(&lines, _linesInlineStorage, COUNT_OF(_linesInlineStorage));
  SmallVoidVector_reserve(&lines, origLines.size);

  // Copy the lines, recording where each physical line starts in the copy.
  char *dest = newSource;
  for (size_t i = 0; i < origLines.size; ++i) {
    SmallVoidVector_pushBack(&lines, dest);
    memcpy(dest, origLines.data[i].data, origLines.data[i].length);
    dest += origLines.data[i].length;
  }
  *dest++ = '\n';
  *dest = '\0';
  StringRefVector_done(&origLines);

  BufferZ bufZ;
  BufferZ_init(&bufZ, newSource, dest, NULL, NULL);

  SourceBuffer *newSB = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(newSB, &bufZ, NULL, &lines);
  SourceBuffer_setBaseLocation(newSB, plex->buf_.sb, baseLocation);
  SourceMgr_addBuffer(plex->sm_, newSB);

  plex->savedSource_ = plex->buf_;
  PPLexBuffer_init(&plex->buf_, PPLEX_CONCAT_BUFFER, newSB);
}

void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(identTable != NULL && "identTable cannot be NULL");

  plex->alloc_ = alloc;
  plex->sm_ = sm;
  plex->identTable_ = identTable;
  plex->quiet_ = false;
  plex->quietLiterals_ = false;

  memset(&plex->tok, 0, sizeof(plex->tok));
  plex->tok.kind = TOK_INVALID;

  memset(&plex->buf_, 0, sizeof(plex->buf_));
  memset(&plex->savedSource_, 0, sizeof(plex->savedSource_));
}

void PPLex_done(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  memset(plex, 0, sizeof(PPLex));
}

void PPLex_startBuffer(PPLex *plex, SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  const char *start = BufferZ_getStart(&sb->buffer);
  PPLex_startBufferAt(plex, sb, start);
  // Skip a UTF-8 byte-order mark. The position is at the start of the first line, in sb or in
  // the continuation buffer of the first group of spliced lines, which starts with the same
  // bytes. The cached line start is left alone, so columns count the mark.
  if (BufferZ_getEnd(&sb->buffer) - start >= 3 && memcmp(start, "\xEF\xBB\xBF", 3) == 0)
    plex->buf_.curChar += 3;
}

void PPLex_startBufferAt(PPLex *plex, SourceBuffer *sb, SMLoc lineStart) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(sb != NULL && "sb cannot be NULL");
  assert(plex->buf_.sb == NULL && "PPLex already started");
#ifndef NDEBUG
  BufferID id = SourceMgr_findBufferContainingLoc(plex->sm_, BufferZ_getStart(&sb->buffer));
  assert(
      id != INVALID_BUFFER_ID && SourceMgr_getBuffer(plex->sm_, id) == sb &&
      "sb must have been added to the SourceMgr");
#endif

  PPLexBuffer_init(&plex->buf_, PPLEX_SOURCE_BUFFER, sb);
  if (lineStart != plex->buf_.curChar) {
    size_t line = SourceBuffer_getPhysicalLineNumber(sb, lineStart);
    assert(
        line != SIZE_MAX && SourceBuffer_getPhysicalLineStart(sb, line) == lineStart &&
        "lineStart must be the start of a physical line");
    plex->buf_.curChar = lineStart;
    plex->buf_.cachedLineStart = lineStart;
    plex->buf_.cachedLineIndex = line;
  }
  concatNewLines(plex);
}

void PPLex_stopBuffer(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb != NULL && "PPLex not started");
  memset(&plex->savedSource_, 0, sizeof(plex->savedSource_));

  memset(&plex->tok, 0, sizeof(plex->tok));
  plex->tok.kind = TOK_INVALID;

  memset(&plex->buf_, 0, sizeof(plex->buf_));
}

void PPLex_suspendBuffer(PPLex *plex, PPLexPosition *pos) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(pos != NULL && "pos cannot be NULL");
  assert(plex->buf_.sb != NULL && "PPLex not started");
  pos->buf = plex->buf_;
  pos->savedSource = plex->savedSource_;
  PPLex_stopBuffer(plex);
}

void PPLex_resumeBuffer(PPLex *plex, const PPLexPosition *pos) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(pos != NULL && "pos cannot be NULL");
  assert(plex->buf_.sb == NULL && "PPLex already started");
  assert(pos->buf.sb != NULL && "pos must be a saved position");
  plex->buf_ = pos->buf;
  plex->savedSource_ = pos->savedSource;

  memset(&plex->tok, 0, sizeof(plex->tok));
  plex->tok.kind = TOK_INVALID;
}

void PPLex_skipToEnd(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb != NULL && "PPLex not started");
  if (plex->buf_.kind == PPLEX_CONCAT_BUFFER)
    plex->buf_ = plex->savedSource_;
  assert(plex->buf_.kind == PPLEX_SOURCE_BUFFER && "continuation buffers are not nested");
  plex->buf_.curChar = plex->buf_.sb->buffer.end;
}

void PPLex_setQuiet(PPLex *plex, bool quiet) {
  assert(plex != NULL && "plex cannot be NULL");
  plex->quiet_ = quiet;
}

void PPLex_setQuietLiterals(PPLex *plex, bool quiet) {
  assert(plex != NULL && "plex cannot be NULL");
  plex->quietLiterals_ = quiet;
}

/// Called at the start of a line: if the current buffer is a finished continuation buffer,
/// return to its source buffer; then, if the line is spliced, continue in a new continuation
/// buffer.
///
/// \param plex The lexer, positioned at the start of a line.
static void endLine(PPLex *plex) {
  if (plex->buf_.kind == PPLEX_CONCAT_BUFFER) {
    // A continuation buffer holds a single line.
    assert(isAtEOF(plex, plex->buf_.curChar) && "a continuation buffer has one line");
    plex->buf_ = plex->savedSource_;
  }
  assert(plex->buf_.kind == PPLEX_SOURCE_BUFFER && "continuation buffers are not nested");

  concatNewLines(plex);
}

void PPLex_appendLogicalLineMapping(PPLex *plex, size_t logicalLine, UniqString *logicalFilename) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb != NULL && "PPLex not started");
  assert(
      (plex->tok.kind == TOK_EOL || plex->tok.kind == TOK_EOF) &&
      "the mapping must be added at the start of a line");

  // The mapping belongs in the source buffer, so it covers all the following lines. If the line
  // is spliced, we are at the start of its continuation buffer, which begins at its base
  // location in the source buffer.
  PPLexBuffer *buf = &plex->buf_;
  SMLoc loc = buf->curChar;
  if (buf->kind == PPLEX_CONCAT_BUFFER) {
    loc = SourceBuffer_getBaseLocation(buf->sb);
    buf = &plex->savedSource_;
    assert(buf->kind == PPLEX_SOURCE_BUFFER && "continuation buffers are not nested");
  }

  if (logicalFilename)
    buf->logicalFilename = logicalFilename;

  SourceBuffer_appendLogicalLineMapping(
      buf->sb, loc, logicalLine, buf->logicalFilename ? buf->logicalFilename : buf->sb->filename);
}

/// Skip a block comment. A new-line in it ends the physical line as usual (see endLine()), so
/// the comment may continue in another buffer.
///
/// \param plex The lexer.
/// \param cur The "/*" starting the comment, in the current buffer.
/// \param rangeEnd Set to the end of the line of the original buffer when the comment first
///   continues in another buffer; left alone if it is not NULL already.
/// \return the character after the comment, in the current buffer (or the end of the buffer if
///   the comment is unterminated).
static const char *skipBlockComment(PPLex *plex, const char *cur, const char **rangeEnd) {
  const char *commentStart = cur;
  cur += 2;
  for (;;) {
    if (cur[0] == '*' && cur[1] == '/')
      return cur + 2;

    if (*cur == '\n') {
      const SourceBuffer *sb = plex->buf_.sb;
      plex->buf_.curChar = cur + 1;
      endLine(plex);
      if ((plex->buf_.sb != sb || plex->buf_.curChar != cur + 1) && !*rangeEnd)
        *rangeEnd = cur + 1;
      cur = plex->buf_.curChar;
    } else if (isAtEOF(plex, cur)) {
      DiagnosticInfo info = {
          .kind = DIAG_KIND_ERROR,
          .message = "unterminated comment",
          .primaryLoc = cur,
      };
      DiagnosticInfo_addSecondaryLoc(&info, commentStart, "start of comment");
      report(plex, LEX_DIAG_OTHER, &info);
      plex->tok.flags |= TOKEN_FLAG_ERROR;
      return cur;
    } else {
      ++cur;
    }
  }
}

/// Lex a run of white space and comments (not including new-lines outside of comments) into
/// a single TOK_WHITESPACE token.
///
/// \param plex The lexer.
/// \param start The first character of the run, in the current buffer.
static void scanWhitespace(PPLex *plex, const char *start) {
  const char *cur = start;
  // The end of the token range, once the run has continued into another buffer.
  const char *rangeEnd = NULL;
  bool reportedNul = false;

  for (;;) {
    if (isHorizontalSpace(*cur)) {
      ++cur;
    } else if (*cur == '\0' && !isAtEOF(plex, cur)) {
      if (!reportedNul) {
        reportedNul = true;
        reportAt(
            plex,
            LEX_DIAG_OTHER,
            DIAG_KIND_WARNING,
            cur,
            (SMRange){NULL, NULL},
            "null character ignored");
      }
      ++cur;
    } else if (cur[0] == '/' && cur[1] == '/') {
      // A line comment extends to the new-line, which is not part of it.
      for (cur += 2; *cur != '\n' && !isAtEOF(plex, cur); ++cur) {
      }
    } else if (cur[0] == '/' && cur[1] == '*') {
      cur = skipBlockComment(plex, cur, &rangeEnd);
    } else {
      break;
    }
  }

  finishToken(plex, TOK_WHITESPACE, start, rangeEnd ? rangeEnd : cur);
  plex->buf_.curChar = cur;
}

/// \param plex The lexer.
/// \param cur A position in the current buffer.
/// \return true if an unterminated character constant or string literal ends at \p cur: at a
///   new-line, at the end of the buffer, or, in a source buffer, at a CR directly followed by a
///   new-line (the CR of a CR LF line ending is white space, not part of the token). A
///   continuation buffer holds the contents of its lines without their line endings, and ends
///   with a new-line of its own, so a CR before that new-line is a lone CR of the contents and
///   belongs to the token.
static inline bool isLiteralLineEnd(const PPLex *plex, const char *cur) {
  return *cur == '\n' ||
      (plex->buf_.kind == PPLEX_SOURCE_BUFFER && cur[0] == '\r' && cur[1] == '\n') ||
      isAtEOF(plex, cur);
}

/// Lex a character constant or a string literal, with an optional encoding prefix (`L`, `u` or
/// `U`, or `u8` for a string literal). Escape sequences are not interpreted here, a backslash
/// just keeps the next character from ending the token. An unterminated token ends at the end of
/// the line (before the CR of a CR LF) and is reported; so is a backslash at the end of a line
/// (left by splicing "\\\\" + new-line + new-line).
///
/// \param plex The lexer.
/// \param start The first character: the opening quote or the prefix.
/// \param prefixLength The length of the prefix (0, 1 or 2).
/// \param quote The quote character (' or ").
/// \param kind TOK_CHAR_CONST or TOK_STRING.
static void scanCharOrStrConstant(
    PPLex *plex,
    const char *start,
    size_t prefixLength,
    char quote,
    TokenKind kind) {
  const char *cur = start + prefixLength;
  assert(*cur == quote && "expected an opening quote");
  ++cur;

  if (quote == '\'' && *cur == '\'') {
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    // Reported at the start of the token, the prefix if there is one, as Clang does.
    SMRange range = SMRange_toHere(start, cur);
    reportAt(
        plex, LEX_DIAG_LITERAL, DIAG_KIND_ERROR, range.start, range, "empty character constant");
    finishToken(plex, kind, start, cur + 1);
    return;
  }

  while (!isLiteralLineEnd(plex, cur)) {
    if (*cur == quote) {
      finishToken(plex, kind, start, cur + 1);
      return;
    }
    if (*cur == '\\') {
      plex->tok.flags |= TOKEN_FLAG_HAS_ESCAPE;
      ++cur;
      // Splicing removes only one backslash-new-line, so "\\" + new-line + new-line leaves a
      // backslash at the end of the line.
      if (*cur == '\n' || isAtEOF(plex, cur)) {
        plex->tok.flags |= TOKEN_FLAG_ERROR;
        SMRange range = SMRange_toHere(cur - 1, cur);
        reportAt(
            plex,
            LEX_DIAG_LITERAL,
            DIAG_KIND_ERROR,
            range.start,
            range,
            "unterminated escape sequence");
        finishToken(plex, kind, start, cur);
        return;
      }
    }
    ++cur;
  }

  plex->tok.flags |= TOKEN_FLAG_ERROR;
  reportAt(
      plex,
      LEX_DIAG_LITERAL,
      DIAG_KIND_ERROR,
      cur,
      (SMRange){NULL, NULL},
      quote == '"' ? "unterminated string literal" : "unterminated character constant");
  finishToken(plex, kind, start, cur);
}

/// Lex a pp-number (C11 6.4.8) and classify it as integer or floating.
///
/// \param plex The lexer.
/// \param start The first character: a digit, or a '.' followed by a digit.
static void scanPPNumber(PPLex *plex, const char *start) {
  const char *cur = start;
  for (;;) {
    char c = *cur;
    if ((c == 'e' || c == 'E' || c == 'p' || c == 'P') && (cur[1] == '+' || cur[1] == '-'))
      cur += 2;
    else if (isDigit(c) || isNondigit(c) || c == '.')
      ++cur;
    else
      break;
  }

  // It is floating if it has a '.' or an exponent. In a hex number 'e' is a digit. A binary
  // number (`0b` and a binary digit, a GNU extension) is never floating: as in Clang, anything
  // after its digits is an invalid digit or suffix.
  bool hex = start[0] == '0' && (start[1] == 'x' || start[1] == 'X');
  if (start[0] == '0' && (start[1] == 'b' || start[1] == 'B') && cur - start > 2 &&
      (start[2] == '0' || start[2] == '1')) {
    finishToken(plex, TOK_NUMBER, start, cur);
    return;
  }
  for (const char *p = hex ? start + 2 : start; p < cur; ++p) {
    if (*p == '.' || (hex ? *p == 'p' || *p == 'P' : *p == 'e' || *p == 'E')) {
      plex->tok.flags |= TOKEN_FLAG_FLOATING;
      break;
    }
  }

  finishToken(plex, TOK_NUMBER, start, cur);
}

/// Lex an identifier.
///
/// \param plex The lexer.
/// \param start The first character, a nondigit.
static void scanIdentifier(PPLex *plex, const char *start) {
  const char *cur = start + 1;
  while (isNondigit(*cur) || isDigit(*cur))
    ++cur;
  finishToken(plex, TOK_IDENT, start, cur);
  plex->tok.u.ident = StringTable_getString(
      plex->identTable_, (StringRef){.data = start, .length = (size_t)(cur - start)});
}

/// Lex a token that starts with `u` or `U`: a literal with an encoding prefix (u'x', u"x", U'x',
/// U"x" or u8"x"; C11 has no u8 character constant), otherwise an identifier.
///
/// \param plex The lexer.
/// \param start The first character, `u` or `U`.
static void scanUPrefixOrIdentifier(PPLex *plex, const char *start) {
  if (start[1] == '\'') {
    scanCharOrStrConstant(plex, start, 1, '\'', TOK_CHAR_CONST);
    return;
  }
  if (start[1] == '"') {
    scanCharOrStrConstant(plex, start, 1, '"', TOK_STRING);
    return;
  }
  if (start[0] == 'u' && start[1] == '8' && start[2] == '"') {
    scanCharOrStrConstant(plex, start, 2, '"', TOK_STRING);
    return;
  }
  scanIdentifier(plex, start);
}

/// Lex a single character that cannot start any other pp-token into a TOK_OTHER token. A UTF-8
/// lead byte is taken together with the continuation bytes that follow it, up to the number its
/// sequence length allows; any other byte is a character by itself.
///
/// \param plex The lexer.
/// \param start The character.
static void scanOther(PPLex *plex, const char *start) {
  unsigned char lead = (unsigned char)*start;
  // The number of continuation bytes the lead byte announces.
  int count = 0;
  if (lead >= 0xC0 && lead <= 0xDF)
    count = 1;
  else if (lead >= 0xE0 && lead <= 0xEF)
    count = 2;
  else if (lead >= 0xF0 && lead <= 0xF7)
    count = 3;
  const char *cur = start + 1;
  for (int i = 0; i < count && (unsigned char)*cur >= 0x80 && (unsigned char)*cur < 0xC0; ++i)
    ++cur;
  finishToken(plex, TOK_OTHER, start, cur);
}

void PPLex_next(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb && "PPLex not started");

  resetTok(plex);

  // Note that the input is zero-terminated, so peeking at the next character is always safe
  // as long as the current one is not the terminator.
  const char *cur = plex->buf_.curChar;
  // The punctuators break out of the switch with their kind and length.
  TokenKind kind;
  size_t len = 1;

  switch (*cur) {
  case '\n':
    finishToken(plex, TOK_EOL, cur, cur + 1);
    endLine(plex);
    return;

  case '\0':
    if (isAtEOF(plex, cur)) {
      assert(plex->buf_.kind == PPLEX_SOURCE_BUFFER && "continuation buffers end with a new-line");
      finishToken(plex, TOK_EOF, cur, cur);
      return;
    }
    // A NUL character in the middle of the buffer is white space.
    scanWhitespace(plex, cur);
    return;

  case ' ':
  case '\t':
  case '\v':
  case '\f':
  case '\r':
    scanWhitespace(plex, cur);
    return;

  case '/':
    if (cur[1] == '/' || cur[1] == '*') {
      scanWhitespace(plex, cur);
      return;
    }
    if (cur[1] == '=') {
      kind = TOK_DIVEQ;
      len = 2;
    } else {
      kind = TOK_DIV;
    }
    break;

  // L and the u prefixes are separate cases: with one case for the three, GCC lowers the switch
  // to two jump tables and bit tests, which costs every token.
  case 'L':
    // L'x' or L"x", otherwise an identifier.
    if (cur[1] == '\'') {
      scanCharOrStrConstant(plex, cur, 1, '\'', TOK_CHAR_CONST);
      return;
    }
    if (cur[1] == '"') {
      scanCharOrStrConstant(plex, cur, 1, '"', TOK_STRING);
      return;
    }
    scanIdentifier(plex, cur);
    return;

  case 'u':
  case 'U':
    scanUPrefixOrIdentifier(plex, cur);
    return;

    // clang-format off
  case '_':
  case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g': case 'h': case 'i': case 'j': case 'k': case 'l': case 'm': case 'n': case 'o': case 'p': case 'q': case 'r': case 's': case 't': case 'v': case 'w': case 'x': case 'y': case 'z':
  case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': case 'H': case 'I': case 'J': case 'K': case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R': case 'S': case 'T': case 'V': case 'W': case 'X': case 'Y': case 'Z':
    // clang-format on
    scanIdentifier(plex, cur);
    return;

  case '\'':
    scanCharOrStrConstant(plex, cur, 0, '\'', TOK_CHAR_CONST);
    return;

  case '"':
    scanCharOrStrConstant(plex, cur, 0, '"', TOK_STRING);
    return;

    // clang-format off
  case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
    // clang-format on
    scanPPNumber(plex, cur);
    return;

  case '.':
    if (isDigit(cur[1])) {
      scanPPNumber(plex, cur);
      return;
    }
    if (cur[1] == '.' && cur[2] == '.') {
      kind = TOK_DOTDOTDOT;
      len = 3;
    } else {
      kind = TOK_DOT;
    }
    break;

  case '#':
    if (cur[1] == '#') {
      kind = TOK_POUNDPOUND;
      len = 2;
    } else {
      kind = TOK_POUND;
    }
    break;

  case '[':
    kind = TOK_LBRACKET;
    break;
  case ']':
    kind = TOK_RBRACKET;
    break;
  case '(':
    kind = TOK_LPAREN;
    break;
  case ')':
    kind = TOK_RPAREN;
    break;
  case '{':
    kind = TOK_LBRACE;
    break;
  case '}':
    kind = TOK_RBRACE;
    break;
  case '~':
    kind = TOK_TILDE;
    break;
  case '?':
    kind = TOK_QUESTION;
    break;
  case ';':
    kind = TOK_SEMI;
    break;
  case ',':
    kind = TOK_COMMA;
    break;

  case '-':
    if (cur[1] == '>') {
      kind = TOK_ARROW;
      len = 2;
    } else if (cur[1] == '-') {
      kind = TOK_MINUSMINUS;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_MINUSEQ;
      len = 2;
    } else {
      kind = TOK_MINUS;
    }
    break;

  case '+':
    if (cur[1] == '+') {
      kind = TOK_PLUSPLUS;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_PLUSEQ;
      len = 2;
    } else {
      kind = TOK_PLUS;
    }
    break;

  case '&':
    if (cur[1] == '&') {
      kind = TOK_AMPAMP;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_AMPEQ;
      len = 2;
    } else {
      kind = TOK_AMP;
    }
    break;

  case '|':
    if (cur[1] == '|') {
      kind = TOK_PIPEPIPE;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_PIPEEQ;
      len = 2;
    } else {
      kind = TOK_PIPE;
    }
    break;

  case '*':
    if (cur[1] == '=') {
      kind = TOK_STAREQ;
      len = 2;
    } else {
      kind = TOK_STAR;
    }
    break;

  case '!':
    if (cur[1] == '=') {
      kind = TOK_BANGEQ;
      len = 2;
    } else {
      kind = TOK_BANG;
    }
    break;

  case '=':
    if (cur[1] == '=') {
      kind = TOK_EQEQ;
      len = 2;
    } else {
      kind = TOK_EQ;
    }
    break;

  case '^':
    if (cur[1] == '=') {
      kind = TOK_CARETEQ;
      len = 2;
    } else {
      kind = TOK_CARET;
    }
    break;

  case '%':
    if (cur[1] == '=') {
      kind = TOK_PERCENTEQ;
      len = 2;
    } else if (cur[1] == '>') {
      kind = TOK_RBRACE; // %>
      len = 2;
    } else if (cur[1] == ':' && cur[2] == '%' && cur[3] == ':') {
      kind = TOK_POUNDPOUND; // %:%:
      len = 4;
    } else if (cur[1] == ':') {
      kind = TOK_POUND; // %:
      len = 2;
    } else {
      kind = TOK_PERCENT;
    }
    break;

  case '<':
    if (cur[1] == '<' && cur[2] == '=') {
      kind = TOK_LTLTEQ;
      len = 3;
    } else if (cur[1] == '<') {
      kind = TOK_LTLT;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_LTEQ;
      len = 2;
    } else if (cur[1] == ':') {
      kind = TOK_LBRACKET; // <:
      len = 2;
    } else if (cur[1] == '%') {
      kind = TOK_LBRACE; // <%
      len = 2;
    } else {
      kind = TOK_LT;
    }
    break;

  case '>':
    if (cur[1] == '>' && cur[2] == '=') {
      kind = TOK_GTGTEQ;
      len = 3;
    } else if (cur[1] == '>') {
      kind = TOK_GTGT;
      len = 2;
    } else if (cur[1] == '=') {
      kind = TOK_GTEQ;
      len = 2;
    } else {
      kind = TOK_GT;
    }
    break;

  case ':':
    if (cur[1] == '>') {
      kind = TOK_RBRACKET; // :>
      len = 2;
    } else {
      kind = TOK_COLON;
    }
    break;

  default:
    scanOther(plex, cur);
    return;
  }

  finishToken(plex, kind, cur, cur + len);
}

void PPLex_skipPastEOL(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb && "PPLex not started");

  do
    PPLex_next(plex);
  while (plex->tok.kind != TOK_EOL && plex->tok.kind != TOK_EOF);
}

void PPLex_skipLineAsText(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb && "PPLex not started");

  // A spliced line is lexed from its continuation buffer, which holds the whole line: the rest
  // of the line ends at the first new-line of the current buffer, or at its end.
  const char *cur = plex->buf_.curChar;
  while (*cur != '\n' && !isAtEOF(plex, cur))
    ++cur;
  plex->buf_.curChar = cur;
  PPLex_next(plex);
}

bool PPLex_skipWhitespace(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb && "PPLex not started");

  const char *cur = plex->buf_.curChar;
  if (!isHorizontalSpace(*cur) && !(*cur == '\0' && !isAtEOF(plex, cur)) &&
      !(cur[0] == '/' && (cur[1] == '/' || cur[1] == '*')))
    return false;
  resetTok(plex);
  scanWhitespace(plex, cur);
  return true;
}

bool PPLex_scanIncludeName(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb && "PPLex not started");

  resetTok(plex);

  const char *start = plex->buf_.curChar;
  const char *cur = start;
  char endChar;

  if (*cur == '<') {
    endChar = '>';
    plex->tok.kind = TOK_HEADER_NAME;
  } else if (*cur == '"') {
    endChar = '"';
    plex->tok.kind = TOK_Q_HEADER_NAME;
  } else {
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    reportAt(
        plex,
        LEX_DIAG_OTHER,
        DIAG_KIND_ERROR,
        cur,
        (SMRange){NULL, NULL},
        "expected \"FILENAME\" or <FILENAME>");
    finishToken(plex, TOK_HEADER_NAME, start, cur);
    return false;
  }

  // A backslash in a header name is undefined behavior (C11 6.4.7p3); it is just a character.
  for (++cur; *cur != endChar; ++cur) {
    if (*cur == '\n' || isAtEOF(plex, cur)) {
      plex->tok.flags |= TOKEN_FLAG_ERROR;
      DiagnosticInfo note = {
          .kind = DIAG_KIND_NOTE, .message = "to match this '<'", .primaryLoc = start};
      DiagnosticInfo info = {
          .kind = DIAG_KIND_ERROR,
          .message = endChar == '>' ? "expected '>'" : "missing terminating '\"' character",
          .primaryLoc = cur,
      };
      if (endChar == '>')
        DiagnosticInfo_addNote(&info, &note);
      report(plex, LEX_DIAG_OTHER, &info);
      finishToken(plex, plex->tok.kind, start, cur);
      return false;
    }
  }

  finishToken(plex, plex->tok.kind, start, cur + 1);
  // The character sequence of a header name is not empty (C11 6.4.7p1).
  if (cur == start + 1) {
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    reportAt(
        plex,
        LEX_DIAG_OTHER,
        DIAG_KIND_ERROR,
        plex->tok.range.start,
        plex->tok.range,
        "empty filename");
    return false;
  }
  return true;
}
