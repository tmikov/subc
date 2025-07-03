/// \file PPLex.c
/// Preprocessor lexer for C-like languages.

#include "PPLex.h"

#include "StringRefVector.h"
#include "xmalloc.h"

#include <ctype.h>

/// \return true if \p curChar points to the end of the current buffer.
#define IS_AT_EOF(curChar) (*(curChar) == '\0' && (curChar) == plex->buf.sb->buffer.end)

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
  plex->buf = *(PPLexBuffer *)VarSizeVector_back(&plex->bufferStack);
  VarSizeVector_popBack(&plex->bufferStack);
}

/// Push the current buffer and switch to a new source buffer.
///
/// Saves the current buffer state and initializes lexing from the new buffer.
///
/// \param plex The lexer to update.
/// \param sb The new source buffer to switch to.
static void pushAndStartNewBuffer(PPLex *plex, SourceBuffer *sb) {
  pushCurBuffer(plex);

  plex->buf.sb = sb;
  SourceBuffer_populatePhysicalLines(sb);
  plex->buf.lastPhysLineNo = SourceBuffer_getLastPhysicalLineNo(sb);
  plex->buf.physLineNo = sb->firstPhysicalLine;
  plex->buf.curChar = sb->buffer.start;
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

  size_t startPhysLineNo = plex->buf.physLineNo;
  StringRefVector origLines;
  StringRefVector_init(&origLines);

  size_t size = line.length - 1;
  // Save the first line without the trailing backslash.
  StringRefVector_pushBack(&origLines, StringRef_dropBack(line, 1));

  // Continue concatenating while we have backslashes.
  while (++plex->buf.physLineNo < plex->buf.lastPhysLineNo) {
    line = SourceBuffer_getPhysicalLineContents(plex->buf.sb, plex->buf.physLineNo);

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

  if (plex->buf.physLineNo < plex->buf.lastPhysLineNo) {
    plex->buf.curChar =
        SourceBuffer_getPhysicalLineContents(plex->buf.sb, plex->buf.physLineNo).data;
  } else {
    plex->buf.curChar = plex->buf.sb->buffer.end;
  }

  char *newSource = BumpAlloc_alloc(plex->alloc, size + 1); // +1 for null terminator

  VoidVector lines;
  VoidVector_initWithCapacity(&lines, origLines.size);

  // Copy all concatenated lines into the new source.
  char *dest = newSource;
  for (size_t i = 0; i < origLines.size; ++i) {
    VoidVector_pushBack(&lines, dest);
    memcpy(dest, origLines.data[i].data, origLines.data[i].length);
    dest += origLines.data[i].length;
  }
  *dest = '\0'; // Null-terminate the new source

  BufferZ bufZ;
  BufferZ_init(&bufZ, newSource, newSource + size, NULL, NULL);

  SourceBuffer *newSB = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(newSB, &bufZ, &lines, startPhysLineNo);

  BufferID newBufID = SourceMgr_addBuffer(plex->sm, newSB, "");

  pushAndStartNewBuffer(plex, SourceMgr_getBuffer(plex->sm, newBufID));

  StringRefVector_done(&origLines);
}

/// Initialize a preprocessor lexer with the given allocator and source buffer.
///
/// \param plex The lexer to initialize (must not be NULL).
/// \param alloc Bump allocator for temporary allocations during lexing.
/// \param sm Source manager for error reporting and buffer management.
/// \param sb Initial source buffer to begin lexing from.
void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm, SourceBuffer *sb) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(sb != NULL && "sb cannot be NULL");

  plex->alloc = alloc;
  plex->sm = sm;

  VarSizeVector_init(&plex->bufferStack, sizeof(PPLexBuffer));

  plex->tok.kind = TOK_EOF;
  plex->tok.range.start = NULL;

  plex->buf.sb = sb;
  SourceBuffer_populatePhysicalLines(sb);
  plex->buf.lastPhysLineNo = SourceBuffer_getPhysicalLineCount(sb);
  plex->buf.physLineNo = sb->firstPhysicalLine;
  plex->buf.curChar = sb->buffer.start;

  concatNewLines(plex);
}

/// Clean up and release resources used by the preprocessor lexer.
///
/// \param plex The lexer to clean up (must not be NULL).
void PPLex_done(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  VarSizeVector_done(&plex->bufferStack);
  memset(plex, 0, sizeof(PPLex));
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
  assert(*curChar == '\'' || (*curChar == 'L' && curChar[1] == '\''));

  if (*curChar == 'L')
    ++curChar; // Skip 'L'

  assert(*curChar == quote);
  ++curChar; // Skip opening quote

  // Check for empty character constant
  if (quote == '\'' && *curChar == '\'') {
    plex->tok.error = true;
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Empty character constant");
    return curChar + 1;
  }

  // Keep scanning until we find the closing quote or end of line/file
  while (!IS_AT_EOF(curChar) && *curChar != '\n') {
    if (*curChar == quote) {
      // Found closing quote
      return curChar + 1;
    }

    if (*curChar == '\\') {
      plex->tok.hasEscapes = true;
      // Escape sequence
      ++curChar;
      if (IS_AT_EOF(curChar) || *curChar == '\n') {
        if (!plex->tok.error) {
          plex->tok.error = true;
          SourceMgr_reportError(
              plex->sm,
              (SMLoc)(curChar - 1),
              quote == '\'' ? "Unterminated character constant" : "Unterminated string constant");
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
          if (!plex->tok.error) {
            plex->tok.error = true;
            SourceMgr_reportError(
                plex->sm, (SMLoc)(curChar - 1), "\\x used with no following hex digits");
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
          if (!plex->tok.error) {
            plex->tok.error = true;
            SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Incomplete universal character");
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
          if (!plex->tok.error) {
            plex->tok.error = true;
            SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Incomplete universal character");
          }
          break;
        }
        break;

      default:
        // Unknown escape sequence
        if (!plex->tok.error) {
          plex->tok.error = true;
          SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Unknown escape sequence");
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
  plex->tok.error = true;
  SourceMgr_reportError(
      plex->sm,
      (SMLoc)curChar,
      quote == '\'' ? "Unterminated character constant" : "Unterminated string constant");
  return curChar;
}

/// Advance to the next token in the input stream.
///
/// Updates plex->tok with the next token information. Sets tok.kind to
/// TOK_EOF when the end of input is reached. Handles line continuations,
/// comments, and all preprocessing tokens according to C99 rules.
///
/// \param plex The lexer to advance (must not be NULL).
void PPLex_next(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  plex->tok.error = false;
  plex->tok.hasEscapes = false;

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
    if (plex->buf.physLineNo < plex->buf.lastPhysLineNo) {
      ++plex->buf.physLineNo;
      concatNewLines(plex);
    }
    return;

  case '\0':
    // End of buffer?
    if (curChar == plex->buf.sb->buffer.end) {
      // Is there a buffer to pop? If not, we are at EOF.
      if (plex->bufferStack.size == 0) {
        plex->tok.kind = TOK_EOF;
        plex->tok.range.start = plex->tok.range.end = curChar;
        plex->buf.curChar = curChar;
        return;
      }

      // If the previous token wasn't EOL, we need to synthesize one before continuing
      // in the previous buffer.
      if (plex->tok.kind != TOK_EOL) {
        plex->tok.kind = TOK_EOL;
        plex->tok.range.start = plex->tok.range.end = curChar;
        plex->buf.curChar = curChar;
        return;
      }

      // Continue scanning from the previous buffer.
      popCurBuffer(plex);
      curChar = plex->buf.curChar;
      goto loop;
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
                  .message = "Unterminated comment",
                  .primaryLoc = curChar,
                  .secondaryLocs[0] = {.loc = plex->tok.range.start, .message = "Start of comment"},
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
      if (isdigit(*curChar) || *curChar == '.') {
        ++curChar;
        continue;
      }
      // Convert to lowercase for case-insensitive check
      int lower = *curChar | 0x20;
      if ((lower == 'e' || lower == 'p') && (curChar[1] == '+' || curChar[1] == '-')) {
        // Scientific notation: e+ or e-
        curChar += 2;
        continue;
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
      SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Unexpected character");
    }
    // Skip the unexpected character.
    goto loop;
  }
}

/// Scan an include file name after #include directive.
///
/// This function should be called after the caller has parsed:
/// newline, #, optional whitespace, "include", optional whitespace.
/// It will attempt to parse either a <filename> or "filename" form.
/// Sets tok.kind to TOK_HEADER_NAME for <...> or TOK_Q_HEADER_NAME for "...".
///
/// \param plex The lexer to use for scanning (must not be NULL).
/// \return true if a valid header name was found, false on error.
bool PPLex_scanIncludeName(PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");

  plex->tok.error = false;
  plex->tok.hasEscapes = false;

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
    plex->tok.error = true;
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Expected < or \" after #include");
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
    plex->tok.error = true;
    SourceMgr_reportError(plex->sm, (SMLoc)curChar, "Missing terminating %c character", endChar);
    plex->tok.range.end = curChar;
    plex->buf.curChar = curChar;
    return false;
  }

  ++curChar; // Skip closing delimiter
  plex->tok.range.end = curChar;
  plex->buf.curChar = curChar;
  return true;
}
