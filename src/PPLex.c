/// \file PPLex.c
/// Preprocessor lexer for C-like languages.

#include "PPLex.h"

#include "CompilerSupport.h"
#include "StringRefVector.h"
#include "xmalloc.h"

#include <ctype.h>

/// \return true if \p curChar points to the end of the current buffer.
#define IS_AT_EOF(curChar) (*(curChar) == '\0' && (curChar) == plex->buf_.sb->buffer.end)

static const char *s_tokenNames[] = {
#define DEF_TOKEN(name) [TOK_##name] = #name,
#include "TokenKinds.def"
};

const char *TokenKind_str(TokenKind kind) {
  assert(kind < _TOK_LAST);
  return s_tokenNames[kind];
}

/// Reset the current token before lexing the next token.
/// This doesn't completely clear the token, but resets its flags and identifier.
static inline void resetTok(PPLex *plex) {
  plex->tok.flags = 0;
  plex->tok.macroInvocation = NULL;
  plex->tok.macroDefinition = NULL;
  plex->tok.u.ident = NULL;
}

static void PPLexBuffer_init(PPLexBuffer *buf, PPLexBufferKind kind, SourceBuffer *sb) {
  buf->kind = kind;
  buf->sb = sb;
  buf->logicalFilename = NULL;
  buf->curChar = sb->buffer.start;

  buf->cachedLineStart = SourceBuffer_getPhysicalLineStart(sb, 0);
  buf->cachedLineIndex = 0;
}

/// Save the current buffer state onto the buffer stack.
///
/// Used when switching to a new buffer (e.g., for line continuations).
///
/// \param plex The lexer whose buffer state to save.
static void pushCurBuffer(PPLex *plex) {
  *(PPLexBuffer *)VarSizeVector_pushBack(&plex->bufferStack_) = plex->buf_;
}

/// Restore the previous buffer state from the buffer stack.
///
/// Used when returning from a temporary buffer.
///
/// \param plex The lexer whose buffer state to restore.
static void popCurBuffer(PPLex *plex) {
  plex->buf_ = *(PPLexBuffer *)VarSizeVector_popBack(&plex->bufferStack_);
}

/// Push the current buffer and switch to a new source buffer.
///
/// Saves the current buffer state and initializes lexing from the new buffer.
///
/// \param plex The lexer to update.
/// \param sb The new source buffer to switch to.
static void pushAndStartNewBuffer(PPLex *plex, PPLexBufferKind kind, SourceBuffer *sb) {
  pushCurBuffer(plex);
  PPLexBuffer_init(&plex->buf_, kind, sb);
}

/// Handle line continuations by concatenating lines ending with backslash.
///
/// When a line ends with a backslash (line continuation), this function
/// creates a new buffer containing the concatenated lines with backslashes
/// removed. The new buffer is pushed onto the buffer stack and becomes
/// the current buffer for lexing.
///
/// \param plex The lexer to process line continuations for.
static void concatNewLines(PPLex *plex) {
  if (IS_AT_EOF(plex->buf_.curChar))
    return;
  SMLoc baseLocation = plex->buf_.curChar;

  size_t lineIndex = SourceBuffer_getPhysicalLineNumberAfter(
      plex->buf_.sb, plex->buf_.curChar, plex->buf_.cachedLineIndex, plex->buf_.cachedLineStart);
  plex->buf_.cachedLineIndex = lineIndex;
  plex->buf_.cachedLineStart = baseLocation;
  size_t lineCount = SourceBuffer_getPhysicalLineCount(plex->buf_.sb);

  StringRef line = SourceBuffer_getPhysicalLineContents(plex->buf_.sb, lineIndex);
  if (line.length == 0 || line.data[line.length - 1] != '\\')
    return;

  StringRefVector origLines;
  StringRef _origLinesInlineStorage[4];
  StringRefVector_initInline(
      &origLines, _origLinesInlineStorage, COUNT_OF(_origLinesInlineStorage));

  size_t size = line.length - 1;
  // Save the first line without the trailing backslash.
  StringRefVector_pushBack(&origLines, StringRef_dropBack(line, 1));
  ++lineIndex;

  // Continue concatenating while we have backslashes.
  while (lineIndex < lineCount) {
    line = SourceBuffer_getPhysicalLineContents(plex->buf_.sb, lineIndex);
    plex->buf_.cachedLineIndex = lineIndex;
    plex->buf_.cachedLineStart = line.data;
    ++lineIndex;

    // If the next line does not end with a backslash, we stop concatenating.
    if (line.length == 0 || line.data[line.length - 1] != '\\') {
      size += line.length;
      StringRefVector_pushBack(&origLines, line);
      break;
    }

    size += line.length - 1;
    // Save the line without the trailing backslash.
    StringRefVector_pushBack(&origLines, StringRef_dropBack(line, 1));
  }

  if (lineIndex < lineCount) {
    plex->buf_.curChar = SourceBuffer_getPhysicalLineStart(plex->buf_.sb, lineIndex);
    plex->buf_.cachedLineIndex = lineIndex;
    plex->buf_.cachedLineStart = line.data;
  } else {
    plex->buf_.curChar = plex->buf_.sb->buffer.end;
  }

  char *newSource = BumpAlloc_alloc(plex->alloc, size + 2); // \n\0

  SmallVoidVector lines;
  void *_linesInlineStorage[4];
  SmallVoidVector_initInline(&lines, _linesInlineStorage, COUNT_OF(_linesInlineStorage));
  SmallVoidVector_reserve(&lines, origLines.size);

  // Copy all concatenated lines into the new source.
  char *dest = newSource;
  for (size_t i = 0; i < origLines.size; ++i) {
    SmallVoidVector_pushBack(&lines, dest);
    memcpy(dest, origLines.data[i].data, origLines.data[i].length);
    dest += origLines.data[i].length;
  }
  *dest++ = '\n';
  *dest = '\0'; // Null-terminate the new source

  BufferZ bufZ;
  BufferZ_init(&bufZ, newSource, dest, NULL, NULL);

  SourceBuffer *newSB = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(newSB, &bufZ, NULL, &lines);
  SourceBuffer_setBaseLocation(newSB, plex->buf_.sb, baseLocation);
  SourceMgr_addBuffer(plex->sm, newSB);
  pushAndStartNewBuffer(plex, PPLEX_CONCAT_BUFFER, newSB);

  StringRefVector_done(&origLines);
}

void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(identTable != NULL && "identTable cannot be NULL");

  plex->alloc = alloc;
  plex->sm = sm;
  plex->identTable = identTable;

  VarSizeVector_init(&plex->bufferStack_, sizeof(PPLexBuffer));

  plex->tok.kind = TOK_INVALID;
  plex->tok.range.start = NULL;

  memset(&plex->buf_, 0, sizeof(plex->buf_));
}

void PPLex_done(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  VarSizeVector_done(&plex->bufferStack_);
  memset(plex, 0, sizeof(PPLex));
}

void PPLex_startBuffer(PPLex *plex, SourceBuffer *sb) {
  assert(plex->buf_.sb == NULL && "PPLex already started");

  PPLexBuffer_init(&plex->buf_, PPLEX_SOURCE_BUFFER, sb);
  concatNewLines(plex);
}

void PPLex_stopBuffer(PPLex *plex) {
  assert(plex->buf_.sb != NULL && "PPLex not started");
  VarSizeVector_clear(&plex->bufferStack_);

  plex->tok.kind = TOK_INVALID;
  plex->tok.range.start = NULL;

  memset(&plex->buf_, 0, sizeof(plex->buf_));
}

/// Upon and end line, if necessary pop the current buffer.
/// If the next source line has continuations, concatenate them into a new buffer.
static void PPLex_endLine(PPLex *plex) {
  while (IS_AT_EOF(plex->buf_.curChar) && plex->buf_.kind == PPLEX_CONCAT_BUFFER) {
    assert(plex->bufferStack_.size && "Buffer stack cannot be empty with a current concat buffer");
    popCurBuffer(plex);
  }

  concatNewLines(plex);
}

void PPLex_appendLogicalLineMapping(PPLex *plex, size_t logicalLine, UniqString *logicalFilename) {
  if (logicalFilename)
    plex->buf_.logicalFilename = logicalFilename;

  SourceBuffer_appendLogicalLineMapping(
      plex->buf_.sb,
      plex->buf_.curChar,
      logicalLine,
      plex->buf_.logicalFilename ? plex->buf_.logicalFilename : plex->buf_.sb->filename);
}

/// Parse a character or string constant starting at the given position.
///
/// Handles regular and wide character/string constants, including all C99
/// escape sequences (simple, octal, hexadecimal, and universal character names).
/// Sets plex->tok.error if malformed and reports appropriate diagnostics.
///
/// \param plex The lexer for error reporting.
/// \param curChar Pointer to the opening quote (', ", or L prefix).
/// \param quote The quote character to match (' or ").
/// \return Pointer to the character after the closing quote.
static const char *scanCharOrStrConstant(PPLex *plex, const char *curChar, char quote) {
  assert(*curChar == quote || (*curChar == 'L' && curChar[1] == quote));

  if (*curChar == 'L')
    ++curChar; // Skip 'L'

  assert(*curChar == quote);
  ++curChar; // Skip opening quote

  // Check for empty character constant
  if (quote == '\'' && *curChar == '\'') {
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    SourceMgr_reportErrorWithRange(
        plex->sm, SMRange_toHere(curChar - 1, curChar), "empty character constant");
    return curChar + 1;
  }

  // Keep scanning until we find the closing quote or end of line/file
  while (!IS_AT_EOF(curChar) && *curChar != '\n') {
    // Closing quote?
    if (*curChar == quote)
      return curChar + 1;

    if (*curChar == '\\') {
      plex->tok.flags |= TOKEN_FLAG_HAS_ESCAPE;
      // Escape sequence
      ++curChar;
      if (IS_AT_EOF(curChar) || *curChar == '\n') {
        SourceMgr_reportErrorWithRange(
            plex->sm, SMRange_toHere(curChar - 1, curChar), "unterminated escape sequence");
        plex->tok.flags |= TOKEN_FLAG_ERROR;
        return curChar;
      }
      ++curChar;
    } else {
      // Regular character
      ++curChar;
    }
  }

  // If we get here, we hit end of line or file without closing quote
  SourceMgr_reportError(
      plex->sm,
      curChar,
      quote == '"' ? "unterminated string literal" : "unterminated character constant");
  plex->tok.flags |= TOKEN_FLAG_ERROR;
  return curChar;
}

void PPLex_skipPastEOL(PPLex *plex) {
  assert(plex->buf_.sb && "PPLex not started");

  resetTok(plex);

  const char *curChar = plex->buf_.curChar;
  for (;; ++curChar) {
    if (*curChar == '\n') {
      plex->tok.kind = TOK_EOL;
      plex->tok.range.start = curChar;
      ++curChar;
      break;
    }
    if (IS_AT_EOF(curChar)) {
      plex->tok.kind = TOK_EOF;
      plex->tok.range.start = curChar;
      break;
    }
  }
  plex->tok.range.end = curChar;
  plex->buf_.curChar = curChar;
  PPLex_endLine(plex);
}

void PPLex_next(PPLex *plex) {
  assert(plex->buf_.sb && "PPLex not started");

  resetTok(plex);

  const char *curChar = plex->buf_.curChar;
  // Keep track of whether we encountered an unexpected character.
  bool unexpected = false;
  // The start of a block comment, for the "unterminated comment" diagnostic.
  const char *commentStart = NULL;

  // Note that the input is zero-terminated, so we don't need to check for end of buffer.

loop:
  switch (*curChar) {
  case '\n':
    // End of line.
    plex->tok.range.start = curChar;
    ++curChar;
    plex->tok.kind = TOK_EOL;
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    PPLex_endLine(plex);
    return;

  case '\0':
    // End of buffer?
    if (curChar == plex->buf_.sb->buffer.end) {
      plex->buf_.curChar = curChar;
      plex->tok.range.start = plex->tok.range.end = curChar;

      plex->tok.kind = TOK_EOF;
      PPLex_endLine(plex);
      return;
    } else {
      // A zero character in the middle of the buffer is unexpected.
      goto case_unexpected;
    }

  // White space characters.
  case ' ':
  case '\t':
  case '\v':
  case '\f':
    plex->tok.range.start = curChar;
  scan_whitespace:
    do
      ++curChar;
    while (*curChar == ' ' || *curChar == '\t' || *curChar == '\r');
    if (curChar[0] == '/') {
      if (curChar[1] == '/')
        goto scan_line_comment;
      if (curChar[1] == '*')
        goto scan_block_comment;
    }
    plex->tok.kind = TOK_WHITESPACE;
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '/':
    plex->tok.range.start = curChar;
    if (curChar[1] == '/') {
    scan_line_comment:
      curChar += 2;
      while (*curChar != '\n' && *curChar != '\0')
        ++curChar;
      plex->tok.kind = TOK_WHITESPACE;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    } else if (curChar[1] == '*') {
    scan_block_comment:
      commentStart = curChar;
      curChar += 2;
      for (;; ++curChar) {
        // Unterminated comment?
        if (IS_AT_EOF(curChar)) {
          DiagnosticInfo info = {
              .kind = DIAG_KIND_ERROR,
              .message = "unterminated comment",
              .primaryLoc = curChar,
          };
          DiagnosticInfo_addSecondaryLoc(&info, commentStart, "start of comment");
          SourceMgr_reportDiagnostic(plex->sm, &info);
          plex->tok.kind = TOK_WHITESPACE;
          plex->tok.range.end = curChar;
          plex->buf_.curChar = curChar;
          return;
        }
        if (*curChar == '\n')
          ;
        else if (curChar[0] == '*' && curChar[1] == '/') {
          curChar += 2;
          break;
        }
      }
      if (*curChar == ' ' || *curChar == '\t' || *curChar == '\v' || *curChar == '\f')
        goto scan_whitespace;

      plex->tok.kind = TOK_WHITESPACE;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_DIVEQ;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    } else {
      ++curChar;
      plex->tok.kind = TOK_DIV;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    }

    // clang-format off
  case '_':
  case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g': case 'h': case 'i': case 'j': case 'k': case 'l': case 'm': case 'n': case 'o': case 'p': case 'q': case 'r': case 's': case 't': case 'u': case 'v': case 'w': case 'x': case 'y': case 'z':
  case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': case 'H': case 'I': case 'J': case 'K': case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R': case 'S': case 'T': case 'U': case 'V': case 'W': case 'X': case 'Y': case 'Z':
  // clang-format on
  case_identifier:
    plex->tok.range.start = curChar;
    do
      ++curChar;
    while (isalnum(*curChar) || *curChar == '_');
    plex->tok.kind = TOK_IDENT;
    plex->tok.range.end = curChar;
    plex->tok.u.ident = StringTable_getString(
        plex->identTable,
        (StringRef){.data = plex->tok.range.start, .length = SMRange_size(plex->tok.range)});
    plex->buf_.curChar = curChar;
    return;

  case '\'':
    // Character constant
    plex->tok.range.start = curChar;
    curChar = scanCharOrStrConstant(plex, curChar, '\'');
    plex->tok.kind = TOK_CHAR_CONST;
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '"':
    // String constant
    plex->tok.range.start = curChar;
    curChar = scanCharOrStrConstant(plex, curChar, '"');
    plex->tok.kind = TOK_STRING;
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case 'L':
    // Could be wide character constant L'x', string L"x" or identifier
    if (curChar[1] == '\'') {
      plex->tok.range.start = curChar;
      curChar = scanCharOrStrConstant(plex, curChar, '\'');
      plex->tok.kind = TOK_CHAR_CONST;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    }
    if (curChar[1] == '"') {
      plex->tok.range.start = curChar;
      curChar = scanCharOrStrConstant(plex, curChar, '"');
      plex->tok.kind = TOK_STRING;
      plex->tok.range.end = curChar;
      plex->buf_.curChar = curChar;
      return;
    }
    // Otherwise it's an identifier starting with 'L'
    goto case_identifier;

    // clang-format off
  case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
    // clang-format on
    plex->tok.range.start = curChar;
  scan_pp_number:
    for (;;) {
      if (isdigit(*curChar)) {
        ++curChar;
        continue;
      }
      if (*curChar == '.') {
        plex->tok.flags |= TOKEN_FLAG_FLOATING;
        ++curChar;
        continue;
      }
      // Convert to lowercase for case-insensitive check
      int lower = *curChar | 0x20;
      if (lower == 'e' || lower == 'p') {
        plex->tok.flags |= TOKEN_FLAG_FLOATING;
        ++curChar;
        if (curChar[1] == '+' || curChar[1] == '-') {
          // Scientific notation: e+ or e-
          ++curChar;
          continue;
        }
      }
      // identifier_nondigit?
      if ((lower >= 'a' && lower <= 'z') || lower == '_') {
        ++curChar;
        continue;
      }

      break;
    }
    plex->tok.kind = TOK_NUMBER;
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '#':
    plex->tok.range.start = curChar;
    if (curChar[1] == '#') {
      curChar += 2;
      plex->tok.kind = TOK_POUNDPOUND;
    } else {
      ++curChar;
      plex->tok.kind = TOK_POUND;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '.':
    plex->tok.range.start = curChar;
    if (isdigit(curChar[1])) {
      curChar += 2;
      goto scan_pp_number;
    }
    if (curChar[1] == '.' && curChar[2] == '.') {
      curChar += 3;
      plex->tok.kind = TOK_DOTDOTDOT;
    } else {
      ++curChar;
      plex->tok.kind = TOK_DOT;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '[':
    plex->tok.kind = TOK_LBRACKET;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case ']':
    plex->tok.kind = TOK_RBRACKET;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case '(':
    plex->tok.kind = TOK_LPAREN;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case ')':
    plex->tok.kind = TOK_RPAREN;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case '{':
    plex->tok.kind = TOK_LBRACE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case '}':
    plex->tok.kind = TOK_RBRACE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case '-':
    plex->tok.range.start = curChar;
    if (curChar[1] == '>') {
      curChar += 2;
      plex->tok.kind = TOK_ARROW;
    } else if (curChar[1] == '-') {
      curChar += 2;
      plex->tok.kind = TOK_MINUSMINUS;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_MINUSEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_MINUS;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '+':
    plex->tok.range.start = curChar;
    if (curChar[1] == '+') {
      curChar += 2;
      plex->tok.kind = TOK_PLUSPLUS;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_PLUSEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_PLUS;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '&':
    plex->tok.range.start = curChar;
    if (curChar[1] == '&') {
      curChar += 2;
      plex->tok.kind = TOK_AMPAMP;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_AMPEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_AMP;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '*':
    plex->tok.range.start = curChar;
    if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_STAREQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_STAR;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '~':
    plex->tok.kind = TOK_TILDE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case '!':
    plex->tok.range.start = curChar;
    if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_BANGEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_BANG;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '%':
    plex->tok.range.start = curChar;
    if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_PERCENTEQ;
    } else if (curChar[1] == '>') {
      curChar += 2;
      plex->tok.kind = TOK_RBRACE; // %> is }
    } else if (curChar[1] == ':') {
      if (curChar[2] == '%' && curChar[3] == ':') {
        curChar += 4;
        plex->tok.kind = TOK_POUNDPOUND; // %:%: is ##
      } else {
        curChar += 2;
        plex->tok.kind = TOK_POUND; // %: is #
      }
    } else {
      ++curChar;
      plex->tok.kind = TOK_PERCENT;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '<':
    plex->tok.range.start = curChar;
    if (curChar[1] == '<') {
      if (curChar[2] == '=') {
        curChar += 3;
        plex->tok.kind = TOK_LTLTEQ;
      } else {
        curChar += 2;
        plex->tok.kind = TOK_LTLT;
      }
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_LTEQ;
    } else if (curChar[1] == ':') {
      curChar += 2;
      plex->tok.kind = TOK_LBRACKET; // <: is [
    } else if (curChar[1] == '%') {
      curChar += 2;
      plex->tok.kind = TOK_LBRACE; // <% is {
    } else {
      ++curChar;
      plex->tok.kind = TOK_LT;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '>':
    plex->tok.range.start = curChar;
    if (curChar[1] == '>') {
      if (curChar[2] == '=') {
        curChar += 3;
        plex->tok.kind = TOK_GTGTEQ;
      } else {
        curChar += 2;
        plex->tok.kind = TOK_GTGT;
      }
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_GTEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_GT;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '=':
    plex->tok.range.start = curChar;
    if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_EQEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_EQ;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '^':
    plex->tok.range.start = curChar;
    if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_CARETEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_CARET;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '|':
    plex->tok.range.start = curChar;
    if (curChar[1] == '|') {
      curChar += 2;
      plex->tok.kind = TOK_PIPEPIPE;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_PIPEEQ;
    } else {
      ++curChar;
      plex->tok.kind = TOK_PIPE;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case '?':
    plex->tok.kind = TOK_QUESTION;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case ':':
    plex->tok.range.start = curChar;
    if (curChar[1] == '>') {
      curChar += 2;
      plex->tok.kind = TOK_RBRACKET; // :> is ]
    } else {
      ++curChar;
      plex->tok.kind = TOK_COLON;
    }
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return;

  case ';':
    plex->tok.kind = TOK_SEMI;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  case ',':
    plex->tok.kind = TOK_COMMA;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf_.curChar = curChar;
    return;

  default:
  case_unexpected:
    // Report only the first unexpected character.
    if (!unexpected) {
      unexpected = true;
      SourceMgr_reportError(plex->sm, (SMLoc)curChar, "unexpected character");
    }
    // Skip the unexpected character.
    goto loop;
  }
}

bool PPLex_scanIncludeName(PPLex *plex) {
  assert(plex->buf_.sb && "PPLex not started");

  resetTok(plex);

  const char *curChar = plex->buf_.curChar;
  plex->tok.range.start = curChar;

  char endChar;

  if (*curChar == '<') {
    endChar = '>';
    plex->tok.kind = TOK_HEADER_NAME;
  } else if (*curChar == '"') {
    endChar = '"';
    plex->tok.kind = TOK_Q_HEADER_NAME;
  } else {
    // Not a valid header name
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "expected < or \" after #include");
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return false;
  }

  // Skip the opening delimiter
  ++curChar;

  // Scan until we find the closing delimiter or end of line/file
  // Note: According to C99 6.4.7, if '\' appears in a header name,
  // the behavior is undefined. We don't interpret escape sequences.
  while (!IS_AT_EOF(curChar) && *curChar != '\n' && *curChar != endChar) {
    ++curChar;
  }

  if (*curChar != endChar) {
    plex->tok.flags |= TOKEN_FLAG_ERROR;
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "missing terminating %c character", endChar);
    plex->tok.range.end = curChar;
    plex->buf_.curChar = curChar;
    return false;
  }

  ++curChar; // Skip closing delimiter
  plex->tok.range.end = curChar;
  plex->buf_.curChar = curChar;
  return true;
}
