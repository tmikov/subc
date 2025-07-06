/// \file PPLex.c
/// Preprocessor lexer for C-like languages.

#include "PPLex.h"

#include "Algo.h"
#include "StringRefVector.h"
#include "xmalloc.h"

#include <ctype.h>

/// \return true if \p curChar points to the end of the current buffer.
#define IS_AT_EOF(curChar) (*(curChar) == '\0' && (curChar) == plex->buf.sb->buffer.end)

static void PPLexBuffer_init(PPLexBuffer *buf, PPLexBufferKind kind, SourceBuffer *sb) {
  buf->kind = kind;
  buf->sb = sb;
  buf->logicalFilename = NULL;
  buf->logicalLineOffset = 0;
  SourceBuffer_populatePhysicalLines(sb);
  buf->physLineCount = SourceBuffer_getPhysicalLineCount(sb);
  buf->physLineNo = 0;
  buf->curChar = sb->buffer.start;
}

/// Append a logical line mapping to the specified pplex buffer.
/// If the mapping is benign (no change in offset or filename), do nothing.
static void PPlexBuffer_appendLogicalLineMapping(
    PPLexBuffer *lexBuf,
    size_t logicalLine,
    UniqString *logicalFilename) {
  UniqString *oldName = lexBuf->logicalFilename ? lexBuf->logicalFilename : lexBuf->sb->filename;
  assert(oldName && "lexBuf->physFilename must not be NULL");
  size_t oldOffset = lexBuf->logicalFilename ? lexBuf->logicalLineOffset : 1;

  if (logicalFilename == NULL)
    logicalFilename = oldName;
  size_t newOffset = logicalLine - lexBuf->physLineNo;

  // If the mapping is benign, skip it.
  if (newOffset == oldOffset && logicalFilename == oldName)
    return;

  SourceBuffer_appendLogicalLineMapping(lexBuf->sb, lexBuf->curChar, logicalLine, logicalFilename);
  lexBuf->logicalFilename = logicalFilename;
  lexBuf->logicalLineOffset = logicalLine - lexBuf->physLineNo;
}

/// Save the current buffer state onto the buffer stack.
///
/// Used when switching to a new buffer (e.g., for line continuations).
///
/// \param plex The lexer whose buffer state to save.
static void pushCurBuffer(PPLex *plex) {
  *(PPLexBuffer *)VarSizeVector_pushBack(&plex->bufferStack) = plex->buf;
}

/// Restore the previous buffer state from the buffer stack.
///
/// Used when returning from a temporary buffer.
///
/// \param plex The lexer whose buffer state to restore.
static void popCurBuffer(PPLex *plex) {
  plex->buf = *(PPLexBuffer *)VarSizeVector_popBack(&plex->bufferStack);
}

/// Push the current buffer and switch to a new source buffer.
///
/// Saves the current buffer state and initializes lexing from the new buffer.
///
/// \param plex The lexer to update.
/// \param sb The new source buffer to switch to.
static void pushAndStartNewBuffer(
    PPLex *plex,
    PPLexBufferKind kind,
    SourceBuffer *sb,
    size_t logicalLineNo,
    UniqString *logicalFilename) {
  SourceBuffer_appendLogicalLineMapping(sb, sb->buffer.start, logicalLineNo, logicalFilename);
  pushCurBuffer(plex);
  PPLexBuffer_init(&plex->buf, kind, sb);
  plex->buf.logicalFilename = logicalFilename;
  plex->buf.logicalLineOffset = logicalLineNo /* - plex->buf.physLineNo : it is 0 */;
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
  StringRef line = SourceBuffer_getPhysicalLineContents(plex->buf.sb, plex->buf.physLineNo);
  if (line.length == 0 || line.data[line.length - 1] != '\\')
    return;

  // Save the physical line number where we started concatenating.
  size_t startPhysLineNo = plex->buf.physLineNo;
  StringRefVector origLines;
  StringRef _origLinesInlineStorage[4];
  StringRefVector_initInline(
      &origLines, 0, _origLinesInlineStorage, COUNT_OF(_origLinesInlineStorage));

  size_t size = line.length - 1;
  // Save the first line without the trailing backslash.
  StringRefVector_pushBack(&origLines, StringRef_dropBack(line, 1));
  ++plex->buf.physLineNo;

  // Continue concatenating while we have backslashes.
  while (plex->buf.physLineNo < plex->buf.physLineCount) {
    line = SourceBuffer_getPhysicalLineContents(plex->buf.sb, plex->buf.physLineNo);
    ++plex->buf.physLineNo;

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

  if (plex->buf.physLineNo < plex->buf.physLineCount) {
    plex->buf.curChar =
        SourceBuffer_getPhysicalLineContents(plex->buf.sb, plex->buf.physLineNo).data;
  } else {
    plex->buf.curChar = plex->buf.sb->buffer.end;
  }

  char *newSource = BumpAlloc_alloc(plex->alloc, size + 2); // \n\0

  SmallVoidVector lines;
  void *_linesInlineStorage[4];
  SmallVoidVector_initInline(
      &lines, origLines.size, _linesInlineStorage, COUNT_OF(_linesInlineStorage));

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
  SourceMgr_addBuffer(plex->sm, newSB);
  size_t logicalLineNo;
  UniqString *logicalFilename;
  if (plex->buf.logicalFilename) {
    logicalFilename = plex->buf.logicalFilename;
    logicalLineNo = plex->buf.physLineNo + plex->buf.logicalLineOffset;
  } else {
    logicalFilename = plex->buf.sb->filename;
    logicalLineNo = startPhysLineNo + 1; // Logical line is 1-based
  }
  pushAndStartNewBuffer(plex, PPLEX_CONCAT_BUFFER, newSB, logicalLineNo, logicalFilename);

  StringRefVector_done(&origLines);
}

static void propagateLogicalMappingToParent(PPLex *plex) {
  PPLexBuffer *curBuf = &plex->buf;
  assert(
      curBuf->kind == PPLEX_CONCAT_BUFFER &&
      "propagateLogicalMappingToParent only applies to concatenated buffers");

  // No mapping? Nothing to apply.
  // NOTE that this can't happen currently, since concat buffers always have a mapping.
  if (!curBuf->logicalFilename)
    return;

  size_t physLineCount = SourceBuffer_getPhysicalLineCount(curBuf->sb);

  PPLexBuffer *parent = VarSizeVector_back(&plex->bufferStack);

  PPlexBuffer_appendLogicalLineMapping(
      parent, physLineCount + curBuf->logicalLineOffset, curBuf->logicalFilename);
}

void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");

  plex->alloc = alloc;
  plex->sm = sm;

  VarSizeVector_init(&plex->bufferStack, sizeof(PPLexBuffer));

  plex->tok.kind = TOK_EOF;
  plex->tok.range.start = NULL;

  memset(&plex->buf, 0, sizeof(plex->buf));
}

void PPLex_done(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  VarSizeVector_done(&plex->bufferStack);
  memset(plex, 0, sizeof(PPLex));
}

void PPLex_start(PPLex *plex, SourceBuffer *sb) {
  assert(plex->buf.sb == NULL && "PPLex already started");

  PPLexBuffer_init(&plex->buf, PPLEX_SOURCE_BUFFER, sb);
  concatNewLines(plex);
}

void PPLex_appendLogicalLineMapping(PPLex *plex, size_t logicalLine, UniqString *logicalFilename) {
  assert(plex->buf.sb && "PPLex not started");
  PPlexBuffer_appendLogicalLineMapping(&plex->buf, logicalLine, logicalFilename);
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
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "empty character constant");
    return curChar + 1;
  }

  // Keep scanning until we find the closing quote or end of line/file
  while (!IS_AT_EOF(curChar) && *curChar != '\n') {
    if (*curChar == quote) {
      // Found closing quote
      return curChar + 1;
    }

    if (*curChar == '\\') {
      plex->tok.flags |= TOKEN_FLAG_HAS_ESCAPE;
      // Escape sequence
      ++curChar;
      if (IS_AT_EOF(curChar) || *curChar == '\n') {
        if (!(plex->tok.flags & TOKEN_FLAG_ERROR)) {
          plex->tok.flags |= TOKEN_FLAG_ERROR;
          SourceMgr_reportError(
              plex->sm,
              (SMLoc)(curChar - 1),
              quote == '\'' ? "unterminated character constant" : "unterminated string constant");
        }
        return curChar;
      }

      switch (*curChar) {
      // Simple escape sequences
      // clang-format off
      case '\'': case '"': case '?': case '\\': case 'a': case 'b': case 'f': case 'n': case 'r': case 't': case 'v':
        // clang-format on
        ++curChar;
        break;

      // Octal escape sequences: \nnn (up to 3 octal digits)
      // clang-format off
      case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7':
        // clang-format on
        ++curChar; // Skip first octal digit
        // Up to 2 more octal digits
        for (int i = 0; i < 2 && *curChar >= '0' && *curChar <= '7'; ++i)
          ++curChar;
        break;

      // Hexadecimal escape sequences: \xhh (unlimited hex digits)
      case 'x':
        ++curChar; // Skip 'x'
        if (!isxdigit(*curChar)) {
          if (!(plex->tok.flags & TOKEN_FLAG_ERROR)) {
            plex->tok.flags |= TOKEN_FLAG_ERROR;
            SourceMgr_reportErrorWithRange(
                plex->sm,
                SMRange_toHere(curChar - 2, curChar),
                "\\x used with no following hex digits");
          }
        }
        while (isxdigit(*curChar))
          ++curChar;
        break;

      // Universal character names
      case 'u':
        ++curChar; // Skip 'u'
        // Expect exactly 4 hex digits
        for (int i = 0; i < 4; ++i, ++curChar) {
          if (isxdigit(*curChar))
            continue;
          if (!(plex->tok.flags & TOKEN_FLAG_ERROR)) {
            plex->tok.flags |= TOKEN_FLAG_ERROR;
            SourceMgr_reportError(plex->sm, (SMLoc)curChar, "incomplete universal character");
          }
          break;
        }
        break;

      case 'U':
        ++curChar; // Skip 'U'
        // Expect exactly 8 hex digits
        for (int i = 0; i < 8; ++i, ++curChar) {
          if (isxdigit(*curChar))
            continue;
          if (!(plex->tok.flags & TOKEN_FLAG_ERROR)) {
            plex->tok.flags |= TOKEN_FLAG_ERROR;
            SourceMgr_reportError(plex->sm, (SMLoc)curChar, "incomplete universal character");
          }
          break;
        }
        break;

      default:
        // Unknown escape sequence
        if (!(plex->tok.flags & TOKEN_FLAG_ERROR)) {
          plex->tok.flags |= TOKEN_FLAG_ERROR;
          SourceMgr_reportError(plex->sm, (SMLoc)curChar, "unknown escape sequence");
        }
        ++curChar;
        break;
      }
    } else {
      // Regular character
      ++curChar;
    }
  }

  // If we get here, we hit end of line or file without closing quote
  plex->tok.flags |= TOKEN_FLAG_ERROR;
  SourceMgr_reportError(
      plex->sm,
      (SMLoc)curChar,
      quote == '\'' ? "unterminated character constant" : "unterminated string constant");
  return curChar;
}

void PPLex_skipPastEOL(PPLex *plex) {
  assert(plex->buf.sb && "PPLex not started");

  plex->tok.flags = 0;
  const char *curChar = plex->buf.curChar;
  for (;; ++curChar) {
    if (*curChar == '\n') {
      plex->tok.kind = TOK_EOL;
      plex->tok.range.start = curChar;
      ++plex->buf.physLineNo;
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
  plex->buf.curChar = curChar;
}

void PPLex_next(PPLex *plex) {
  assert(plex->buf.sb && "PPLex not started");

  plex->tok.flags = 0;

  const char *curChar = plex->buf.curChar;
  // Keep track of whether we encountered an unexpected character.
  bool unexpected = false;

  // Note that the input is zero-terminated, so we don't need to check for end of buffer.

loop:
  switch (*curChar) {
  case '\n':
    // End of line.
    plex->tok.range.start = curChar;
    ++curChar;
    plex->tok.kind = TOK_EOL;
    plex->tok.range.end = curChar;
    plex->buf.curChar = curChar;

    // Move to the next physical line if we are not at the end.
    if (plex->buf.physLineNo < plex->buf.physLineCount) {
      ++plex->buf.physLineNo;
      concatNewLines(plex);
    }
    return;

  case '\0':
    // End of buffer?
    if (curChar == plex->buf.sb->buffer.end) {
      plex->buf.curChar = curChar;
      plex->tok.range.start = plex->tok.range.end = curChar;

      // Is there a buffer to pop? If not, we are at EOF.
      if (plex->bufferStack.size == 0) {
        plex->tok.kind = TOK_EOF;
        return;
      }

      // If the previous token wasn't EOL, we need to synthesize one before continuing
      // in the previous buffer.
      if (plex->tok.kind != TOK_EOL) {
        plex->tok.kind = TOK_EOL;
        return;
      }

      if (plex->buf.kind == PPLEX_CONCAT_BUFFER) {
        // If we are in a concatenated buffer, we need to pop the previous buffer
        // and continue scanning from there.
        propagateLogicalMappingToParent(plex);
        popCurBuffer(plex);
        curChar = plex->buf.curChar;
        goto loop;
      }

      // Otherwise, pop the buffer and return an EOF token.
      popCurBuffer(plex);
      plex->tok.kind = TOK_EOF;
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
    plex->buf.curChar = curChar;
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
      plex->buf.curChar = curChar;
      return;
    } else if (curChar[1] == '*') {
    scan_block_comment:
      curChar += 2;
      for (;; ++curChar) {
        // Unterminated comment?
        if (IS_AT_EOF(curChar)) {
          SourceMgr_reportDiagnostic(
              plex->sm,
              &(DiagnosticInfo){
                  .kind = DIAG_KIND_ERROR,
                  .message = "unterminated comment",
                  .primaryLoc = curChar,
                  .secondaryLocs[0] = {.loc = plex->tok.range.start, .message = "start of comment"},
              });
          plex->tok.kind = TOK_WHITESPACE;
          plex->tok.range.end = curChar;
          plex->buf.curChar = curChar;
          return;
        }
        if (*curChar == '\n')
          ++plex->buf.physLineNo;
        else if (curChar[0] == '*' && curChar[1] == '/') {
          curChar += 2;
          break;
        }
      }
      if (*curChar == ' ' || *curChar == '\t' || *curChar == '\v' || *curChar == '\f')
        goto scan_whitespace;

      plex->tok.kind = TOK_WHITESPACE;
      plex->tok.range.end = curChar;
      plex->buf.curChar = curChar;
      return;
    } else if (curChar[1] == '=') {
      curChar += 2;
      plex->tok.kind = TOK_DIVEQ;
      plex->tok.range.end = curChar;
      plex->buf.curChar = curChar;
      return;
    } else {
      ++curChar;
      plex->tok.kind = TOK_DIV;
      plex->tok.range.end = curChar;
      plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return;

  case '\'':
    // Character constant
    plex->tok.range.start = curChar;
    curChar = scanCharOrStrConstant(plex, curChar, '\'');
    plex->tok.kind = TOK_CHAR_CONST;
    plex->tok.range.end = curChar;
    plex->buf.curChar = curChar;
    return;

  case '"':
    // String constant
    plex->tok.range.start = curChar;
    curChar = scanCharOrStrConstant(plex, curChar, '"');
    plex->tok.kind = TOK_STRING;
    plex->tok.range.end = curChar;
    plex->buf.curChar = curChar;
    return;

  case 'L':
    // Could be wide character constant L'x', string L"x" or identifier
    if (curChar[1] == '\'') {
      plex->tok.range.start = curChar;
      curChar = scanCharOrStrConstant(plex, curChar, '\'');
      plex->tok.kind = TOK_CHAR_CONST;
      plex->tok.range.end = curChar;
      plex->buf.curChar = curChar;
      return;
    }
    if (curChar[1] == '"') {
      plex->tok.range.start = curChar;
      curChar = scanCharOrStrConstant(plex, curChar, '"');
      plex->tok.kind = TOK_STRING;
      plex->tok.range.end = curChar;
      plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return;

  case '[':
    plex->tok.kind = TOK_LBRACKET;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case ']':
    plex->tok.kind = TOK_RBRACKET;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case '(':
    plex->tok.kind = TOK_LPAREN;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case ')':
    plex->tok.kind = TOK_RPAREN;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case '{':
    plex->tok.kind = TOK_LBRACE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case '}':
    plex->tok.kind = TOK_RBRACE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return;

  case '~':
    plex->tok.kind = TOK_TILDE;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return;

  case '?':
    plex->tok.kind = TOK_QUESTION;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return;

  case ';':
    plex->tok.kind = TOK_SEMI;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
    return;

  case ',':
    plex->tok.kind = TOK_COMMA;
    plex->tok.range.start = curChar;
    plex->tok.range.end = ++curChar;
    plex->buf.curChar = curChar;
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
  assert(plex->buf.sb && "PPLex not started");

  plex->tok.flags = 0;

  const char *curChar = plex->buf.curChar;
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
    plex->buf.curChar = curChar;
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
    plex->buf.curChar = curChar;
    return false;
  }

  ++curChar; // Skip closing delimiter
  plex->tok.range.end = curChar;
  plex->buf.curChar = curChar;
  return true;
}
