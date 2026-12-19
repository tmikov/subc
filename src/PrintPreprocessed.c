/// \file PrintPreprocessed.c
/// Implementation of PrintPreprocessed.

#include "PrintPreprocessed.h"

#include "SmallVoidVector.h"
#include "StringBuffer.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// \param info The line information of a location.
/// \return the logical file name of the location, as in diagnostics.
static const char *logicalFileName(const SourceBufferLineInfo *info) {
  if (info->logicalFileName)
    return info->logicalFileName->data;
  return info->physicalFileName ? info->physicalFileName->data : "<unknown>";
}

/// Print a line of --debug to stderr: \p head, then \p kind if it is not NULL, padded, the
/// location of the spelling of \p range and the spelling; then, if the spelling comes from a
/// macro expansion, a line with the location of the outermost invocation.
///
/// \param sm The source manager of the spelling's buffer.
/// \param head The start of the line: "tok", "ctok" or "  piece".
/// \param kind The name of the token's kind, or NULL.
/// \param range The spelling.
static void printDebugLine(SourceMgr *sm, const char *head, const char *kind, SMRange range) {
  SourceBufferLineInfo lineInfo;

  if (!SourceMgr_getLineInfo(sm, SourceMgr_getSpellingLoc(sm, range.start), &lineInfo)) {
    fprintf(stderr, "%s%s%s at unknown location\n", head, kind ? " " : "", kind ? kind : "");
    return;
  }
  if (kind)
    fprintf(stderr, "%s %-8s", head, kind);
  else
    fprintf(stderr, "%s", head);
  fprintf(
      stderr,
      " at %s:%3zu:%3td: '",
      logicalFileName(&lineInfo),
      lineInfo.logicalLineNo,
      lineInfo.loc - lineInfo.lineContents.data + 1);
  fwrite(range.start, 1, SMRange_size(range), stderr);
  fprintf(stderr, "'\n");
  SMLoc invocation = SourceMgr_getExpansionLoc(sm, range.start);
  if (invocation != range.start && SourceMgr_getLineInfo(sm, invocation, &lineInfo)) {
    fprintf(
        stderr,
        "  macro invocation at %s:%3zu:%3td\n",
        logicalFileName(&lineInfo),
        lineInfo.logicalLineNo,
        lineInfo.loc - lineInfo.lineContents.data + 1);
  }
}

void PrintPreprocessed_debugToken(SourceMgr *sm, const Token *tok) {
  printDebugLine(sm, "tok", TokenKind_str(tok->kind), tok->range);
}

void PrintPreprocessed_debugCToken(SourceMgr *sm, const CToken *tok) {
  // The range of a string is that of its first piece.
  printDebugLine(sm, "ctok", CToken_kindName(tok->kind), tok->range);
  if (tok->kind == TOK_STRING) {
    for (size_t i = 1; i < tok->u.string.pieceCount; ++i)
      printDebugLine(sm, "  piece", NULL, tok->u.string.pieces[i]);
  }
}

/// \param c A character of a token's spelling.
/// \return true if \p c can continue an identifier or a pp-number: a letter, digit or '_', a
///   byte of a UTF-8 sequence (other characters are allowed in identifiers by GCC and Clang,
///   C11 6.4.2.1p1), or the backslash of a universal character name.
static bool isWordChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
      (unsigned char)c >= 0x80 || c == '\\';
}

/// \param r A token's spelling.
/// \param s A C string.
/// \return true if \p r is spelled exactly \p s.
static bool spelledAs(SMRange r, const char *s) {
  size_t len = strlen(s);
  return SMRange_size(r) == len && memcmp(r.start, s, len) == 0;
}

/// \param r A token's spelling.
/// \param s A C string.
/// \return true if \p r starts with \p s.
static bool spellingStartsWith(SMRange r, const char *s) {
  size_t len = strlen(s);
  return SMRange_size(r) >= len && memcmp(r.start, s, len) == 0;
}

/// Decide whether two tokens printed with nothing between them would be read back as different
/// tokens (C11 6.4p4: the longest sequence of characters that could form a pp-token is taken),
/// or would start a comment. Only pairs are checked, except for '.' runs: ".." stays two tokens,
/// but a third '.' turns them into "...".
///
/// \param prev The token printed last (not white space).
/// \param cur The token to print after it (not white space).
/// \param dotRun The number of TOK_DOT tokens printed back to back at the end of the output,
///   ending with \p prev.
/// \return true if a space must be printed between \p prev and \p cur.
static bool wouldPaste(const Token *prev, const Token *cur, unsigned dotRun) {
  char c = *cur->range.start;
  char last = prev->range.end[-1];

  switch (prev->kind) {
  case TOK_IDENT:
    // An encoding prefix and the opening quote of a literal right after it would form one token
    // (C11 has no u8 character constant).
    if ((c == '"' || c == '\'') &&
        (spelledAs(prev->range, "L") || spelledAs(prev->range, "u") ||
         spelledAs(prev->range, "U") || (c == '"' && spelledAs(prev->range, "u8")))) {
      return true;
    }
    return isWordChar(c);
  case TOK_NUMBER:
    // A pp-number continues with '.', a word character, or a sign after an exponent letter.
    return isWordChar(c) || c == '.' ||
        ((c == '+' || c == '-') && (last == 'e' || last == 'E' || last == 'p' || last == 'P'));
  case TOK_OTHER:
    return isWordChar(last) && isWordChar(c);
  case TOK_DOT:
    return (cur->kind == TOK_NUMBER && c >= '0' && c <= '9') ||
        (c == '.' && (cur->kind == TOK_DOTDOTDOT || dotRun >= 2));
  case TOK_PLUS:
    return c == '+' || c == '=';
  case TOK_MINUS:
    return c == '-' || c == '=' || c == '>';
  case TOK_DIV:
    return c == '/' || c == '*' || c == '=';
  case TOK_PERCENT:
    return c == '=' || c == ':' || c == '>';
  case TOK_LT:
    return c == '<' || c == '=' || c == ':' || c == '%';
  case TOK_GT:
    return c == '>' || c == '=';
  case TOK_AMP:
    return c == '&' || c == '=';
  case TOK_PIPE:
    return c == '|' || c == '=';
  case TOK_STAR:
  case TOK_BANG:
  case TOK_EQ:
  case TOK_CARET:
  case TOK_LTLT:
  case TOK_GTGT:
    return c == '=';
  case TOK_COLON:
    return c == '>';
  case TOK_POUND:
    if (last == '#')
      return c == '#';
    return spellingStartsWith(cur->range, "%:");
  default:
    return false;
  }
}

/// Prints a file name as a string literal for a line marker, escaping the characters a string
/// literal cannot contain as they are: `"`, `\` and control characters (as octal escapes), so
/// that the marker reads back as the same name.
///
/// \param name The file name.
static void printQuotedFileName(UniqString *name) {
  putchar('"');
  for (size_t i = 0; i < name->str.length; ++i) {
    unsigned char c = (unsigned char)name->str.data[i];
    if (c == '"' || c == '\\')
      printf("\\%c", c);
    else if (c < 0x20 || c == 0x7F)
      printf("\\%03o", c);
    else
      putchar(c);
  }
  putchar('"');
}

/// What a line marker says about the file it names, besides its name.
enum LineMarkerFlag {
  /// Nothing.
  LINE_MARKER_NONE = 0,
  /// The file is entered.
  LINE_MARKER_ENTER = 1,
  /// The output returns to the file.
  LINE_MARKER_RETURN = 2,
};

/// Print a line marker for line \p line of \p filename, or of the current file if \p filename is
/// NULL. A marker with a file name ends with \p flag, if there is one, and with 3 if the output
/// is in a system header from the marker on.
///
/// \param line The logical line number.
/// \param filename The logical file name, or NULL.
/// \param flag Whether the marker enters a file or returns to one.
/// \param system Whether the output is in a system header.
static void
printLineMarker(size_t line, UniqString *filename, enum LineMarkerFlag flag, bool system) {
  printf("# %zu", line);
  if (filename) {
    putchar(' ');
    printQuotedFileName(filename);
    if (flag != LINE_MARKER_NONE)
      printf(" %d", (int)flag);
    if (system)
      printf(" 3");
  }
  putchar('\n');
}

/// \param sm The source manager.
/// \param file The buffer of a file.
/// \return the buffer of the file that includes \p file, or NULL if it was not included.
static SourceBuffer *includingFile(SourceMgr *sm, const SourceBuffer *file) {
  SMLoc includeLoc = SourceBuffer_getIncludeLoc(file);
  return includeLoc ? SourceMgr_getFileBuffer(sm, includeLoc) : NULL;
}

/// \param sm The source manager.
/// \param file The buffer of a file.
/// \return the number of files that include \p file, directly or not.
static size_t includeDepth(SourceMgr *sm, SourceBuffer *file) {
  size_t depth = 0;
  while ((file = includingFile(sm, file)) != NULL)
    ++depth;
  return depth;
}

/// \param sm The source manager.
/// \param a The buffer of a file.
/// \param b The buffer of a file.
/// \return the first buffer that is in the chains of \p a and \p b, or NULL if there is none.
///   The chain of a file is the file, the file that includes it, and so on.
static SourceBuffer *commonIncludingFile(SourceMgr *sm, SourceBuffer *a, SourceBuffer *b) {
  size_t depthA = includeDepth(sm, a);
  size_t depthB = includeDepth(sm, b);
  for (; depthA > depthB; --depthA)
    a = includingFile(sm, a);
  for (; depthB > depthA; --depthB)
    b = includingFile(sm, b);
  while (a != b) {
    a = includingFile(sm, a);
    b = includingFile(sm, b);
  }
  return a;
}

/// Find the logical line and file name of the #include that includes \p file.
///
/// \param sm The source manager.
/// \param file The buffer of a file that was included.
/// \param filename Receives the logical file name of the include location, or the name of the
///   including file if the location is unknown.
/// \param logicalLine Receives the logical line number of the include location, or 1 if it is
///   unknown.
static void includeLocation(
    SourceMgr *sm,
    const SourceBuffer *file,
    UniqString **filename,
    size_t *logicalLine) {
  SourceBufferLineInfo info;
  if (SourceMgr_getLineInfo(sm, SourceBuffer_getIncludeLoc(file), &info)) {
    *filename = info.logicalFileName;
    *logicalLine = info.logicalLineNo;
  } else {
    *filename = includingFile(sm, file)->filename;
    *logicalLine = 1;
  }
}

/// Print the marker that returns the output to \p parent from the file \p file that it includes,
/// at the line after the #include, when no token of \p parent follows the marker.
///
/// \param sm The source manager.
/// \param file The buffer of the file left.
/// \param parent The buffer of the file that includes \p file.
/// \param filename Receives the logical file name of the marker.
/// \param logicalLine Receives the logical line number of the marker.
static void printPassThroughMarker(
    SourceMgr *sm,
    const SourceBuffer *file,
    const SourceBuffer *parent,
    UniqString **filename,
    size_t *logicalLine) {
  includeLocation(sm, file, filename, logicalLine);
  ++*logicalLine;
  printLineMarker(*logicalLine, *filename, LINE_MARKER_RETURN, SourceBuffer_isSystemHeader(parent));
}

/// Print the markers that enter \p file from \p stop: an enter marker for every file in the chain
/// of \p file below \p stop, outermost first. Before the enter marker of a file, if the logical
/// file name of its include location is not the name the output is under, a marker without a flag
/// gives the logical line and file name of the include location (ending with 3 if the including
/// file is a system header), so that the marker that returns from the file names the same file.
///
/// \param sm The source manager.
/// \param file The buffer of the file to enter.
/// \param stop The buffer of a file in the chain of \p file, or NULL.
/// \param filename The logical file name the output is under, or NULL if nothing was printed;
///   receives the name of the last marker.
static void printEnterMarkers(
    SourceMgr *sm,
    SourceBuffer *file,
    const SourceBuffer *stop,
    UniqString **filename) {
  if (file == stop || SourceBuffer_getIncludeLoc(file) == NULL)
    return;
  SourceBuffer *parent = includingFile(sm, file);
  printEnterMarkers(sm, parent, stop, filename);
  UniqString *includeName;
  size_t includeLine;
  includeLocation(sm, file, &includeName, &includeLine);
  if (includeName != *filename) {
    printLineMarker(
        includeLine, includeName, LINE_MARKER_NONE, SourceBuffer_isSystemHeader(parent));
  }
  printLineMarker(1, file->filename, LINE_MARKER_ENTER, SourceBuffer_isSystemHeader(file));
  *filename = file->filename;
}

/// Print the line markers that take the output from the file \p from to the file \p to, where a
/// token on the line described by \p info is printed next: a return marker for every file left
/// and an enter marker for every file entered. The marker that returns to \p to names the logical
/// file name of the #include of the file left, as a reader of the output expects: if the token is
/// under another name, the caller gives that name with a marker of its own.
///
/// \param sm The source manager.
/// \param from The buffer of the file the output is in, or NULL if nothing was printed.
/// \param to The buffer of the file of the token, not \p from.
/// \param info The line of the token.
/// \param filename The logical file name the output is under, or NULL if nothing was printed;
///   receives the logical file name of the last marker.
/// \param logicalLine Receives the logical line number of the last marker.
/// \return false, with nothing printed, if \p from is NULL and \p to was not included, or if
///   \p from and \p to have no file in common.
static bool printFileChange(
    SourceMgr *sm,
    SourceBuffer *from,
    SourceBuffer *to,
    const SourceBufferLineInfo *info,
    UniqString **filename,
    size_t *logicalLine) {
  if (from == NULL) {
    if (SourceBuffer_getIncludeLoc(to) == NULL)
      return false;
    printEnterMarkers(sm, to, NULL, filename);
  } else {
    SourceBuffer *common = commonIncludingFile(sm, from, to);
    if (common == NULL)
      return false;
    for (SourceBuffer *file = from; file != common;) {
      SourceBuffer *parent = includingFile(sm, file);
      if (parent == to) {
        UniqString *includeName;
        size_t includeLine;
        includeLocation(sm, file, &includeName, &includeLine);
        if (info->logicalFileName != includeName) {
          printPassThroughMarker(sm, file, parent, filename, logicalLine);
          return true;
        }
        *filename = info->logicalFileName;
        *logicalLine = info->logicalLineNo;
        printLineMarker(
            *logicalLine, *filename, LINE_MARKER_RETURN, SourceBuffer_isSystemHeader(to));
        return true;
      }
      printPassThroughMarker(sm, file, parent, filename, logicalLine);
      file = parent;
    }
    printEnterMarkers(sm, to, common, filename);
  }
  *filename = to->filename;
  *logicalLine = 1;
  return true;
}

/// End the current output line.
///
/// \param last The token printed last on the line, if nothing was printed after it, or NULL.
static void endOutputLine(const Token *last) {
  // A backslash printed last would splice the line with the next one when the output is read
  // back (it can only be a stray '\' or the end of an unterminated literal).
  if (last && last->range.end[-1] == '\\')
    putchar(' ');
  putchar('\n');
}

/// What findOutputLine() keeps from one token to the next: the source line of the tokens of an
/// expansion line it has seen (usually the last one, except that a line that consists of one
/// token and is invoked from the cached line leaves it alone, see findOutputLine()), and the
/// buffer it found last.
typedef struct OutputLineCache {
  /// The bounds of the expansion line, as integers: they are compared with locations in other
  /// buffers. Both 0 if there is none.
  uintptr_t start, end;
  /// Whether \c info is valid.
  bool located;
  /// The line of the expansion location of the expansion line.
  SourceBufferLineInfo info;
  /// The buffer of the file that holds the expansion location, or NULL.
  SourceBuffer *fileBuffer;
  /// The buffer that findBuffer() found last, or NULL. Consecutive tokens are nearly always in
  /// the same buffer, so checking it first spares most lookups in the SourceMgr, whose cost grows
  /// with the number of buffers.
  SourceBuffer *lastBuffer;
} OutputLineCache;

/// \param buffer A buffer, or NULL.
/// \return the buffer of the file that \p buffer holds text of: its base buffer, if it has one.
static SourceBuffer *fileBufferOf(SourceBuffer *buffer) {
  while (buffer && SourceBuffer_getBaseBuffer(buffer))
    buffer = SourceBuffer_getBaseBuffer(buffer);
  return buffer;
}

/// Find the buffer that contains a location, checking first the one found last.
///
/// \param sm The source manager.
/// \param loc The location.
/// \param cache Holds the buffer found last; updated.
/// \return the buffer, or NULL if no buffer contains \p loc.
static SourceBuffer *findBuffer(SourceMgr *sm, SMLoc loc, OutputLineCache *cache) {
  SourceBuffer *last = cache->lastBuffer;
  // Compare as integers: relational comparisons of pointers into different objects are undefined.
  // A location at a buffer's NUL terminator is in that buffer, as in the SourceMgr.
  if (last && (uintptr_t)loc >= (uintptr_t)BufferZ_getStart(&last->buffer) &&
      (uintptr_t)loc <= (uintptr_t)BufferZ_getEnd(&last->buffer))
    return last;
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  if (id == INVALID_BUFFER_ID)
    return NULL;
  cache->lastBuffer = SourceMgr_getBuffer(sm, id);
  return cache->lastBuffer;
}

/// Find the source line that a token is printed on: the line of its expansion location. All the
/// tokens of one expansion line have the same expansion location, so the result for an expansion
/// line is kept in \p cache, and a token in that line costs no buffer lookup.
///
/// An expansion line whose invocation lies in the cached line is printed on the same source line
/// as the cached one (its expansion location resolves through the cached line), so it gets the
/// cached line information without a lookup. If the token is that whole line (the token of a
/// predefined macro, or of a macro that expands to one token), the cache is left as it is, so
/// that the following tokens of the cached line still find it; otherwise the cache describes the
/// new line from then on, with the same line information, so that its other tokens find it.
///
/// \param sm The source manager.
/// \param range The range of the token.
/// \param cache The result for an expansion line seen earlier.
/// \param info Receives the line information if the function returns true.
/// \param fileBuffer Receives the buffer of the file that holds the line (a buffer that has a
///   base buffer stands for its base), or NULL.
/// \return false if the line is unknown.
static bool findOutputLine(
    SourceMgr *sm,
    const SMRange *range,
    OutputLineCache *cache,
    SourceBufferLineInfo *info,
    SourceBuffer **fileBuffer) {
  SMLoc loc = range->start;
  if ((uintptr_t)loc >= cache->start && (uintptr_t)loc < cache->end) {
    *info = cache->info;
    *fileBuffer = cache->fileBuffer;
    return cache->located;
  }
  *fileBuffer = NULL;
  SourceBuffer *buffer = findBuffer(sm, loc, cache);
  if (!buffer)
    return false;
  SourceExpansionInfo expansion;
  if (!SourceBuffer_hasExpansions(buffer) ||
      !SourceBuffer_getExpansionInfo(buffer, loc, &expansion)) {
    *fileBuffer = fileBufferOf(buffer);
    return SourceBuffer_getLineInfo(buffer, loc, info);
  }

  if ((uintptr_t)expansion.invocationLoc >= cache->start &&
      (uintptr_t)expansion.invocationLoc < cache->end) {
    if (range->start != expansion.line.start || range->end != expansion.line.end) {
      cache->start = (uintptr_t)expansion.line.start;
      cache->end = (uintptr_t)expansion.line.end;
    }
    *info = cache->info;
    *fileBuffer = cache->fileBuffer;
    return cache->located;
  }

  SMLoc expansionLoc = SourceMgr_getExpansionLocAndBuffer(sm, expansion.invocationLoc, &buffer);
  cache->start = (uintptr_t)expansion.line.start;
  cache->end = (uintptr_t)expansion.line.end;
  cache->located = buffer && SourceBuffer_getLineInfo(buffer, expansionLoc, &cache->info);
  cache->fileBuffer = fileBufferOf(buffer);
  *info = cache->info;
  *fileBuffer = cache->fileBuffer;
  return cache->located;
}

/// Print the rest of a pragma run whose TOK_PRAGMA has just been read, as a line of its own:
/// `#pragma`, then a space before the first token, a space for each TOK_WHITESPACE and the
/// spelling of every other token, and a new-line. The tokens are not looked up for their file
/// or line.
///
/// \param pp The preprocessor.
/// \param debug Whether to print the tokens of the run, except white space, to stderr.
static void printPragmaRun(PP *pp, bool debug) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  fputs("#pragma", stdout);
  bool first = true;
  Token last;
  bool lastValid = false;
  for (;;) {
    const Token *tok = PP_next(pp);
    if (tok->kind == TOK_WHITESPACE) {
      putchar(' ');
      lastValid = false;
      continue;
    }
    if (debug)
      PrintPreprocessed_debugToken(sm, tok);
    if (tok->kind == TOK_PRAGMA_END)
      break;
    if (first)
      putchar(' ');
    first = false;
    // The spelling may contain NUL characters.
    fwrite(tok->range.start, 1, SMRange_size(tok->range), stdout);
    last = *tok;
    lastValid = true;
  }
  endOutputLine(lastValid ? &last : NULL);
}

void PrintPreprocessed_run(PP *pp, bool debug) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  const Token *tok;

  // The buffer of the file that the line markers printed so far say the output is in, or NULL
  // before the first one.
  SourceBuffer *outputFile = NULL;
  UniqString *filename = NULL;
  // The logical line number of the current output line.
  size_t logicalLine = 0;
  // Whether nothing has been printed on the current output line.
  bool atLineStart = true;
  // Whether a TOK_EOL was read since the last token was printed.
  bool sawEol = false;
  // Whether a '#' was kept on the current output line, which belongs to an earlier logical
  // line: the next token that is not a '#' starts a new output line with a line marker.
  bool needMarker = false;
  // The last token printed on the current output line, if prevValid.
  Token prev;
  bool prevValid = false;
  // Whether a space was printed after prev.
  bool spaceAfterPrev = false;
  // The number of TOK_DOT tokens printed back to back, ending with prev.
  unsigned dotRun = 0;
  // The width of the white space that starts a new line, printed with the line's first token
  // if that is on logical line pendingWsLine of the file of pendingWsFile.
  size_t pendingWs = 0;
  size_t pendingWsLine = 0;
  SourceBuffer *pendingWsFile = NULL;
  OutputLineCache cache = {0};

  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    if (tok->kind == TOK_EOL) {
      sawEol = true;
      pendingWs = 0;
      continue;
    }

    SourceBufferLineInfo info;
    SourceBuffer *fileBuffer;
    bool located = findOutputLine(sm, &tok->range, &cache, &info, &fileBuffer);
    // A new logical file, a different logical line, the same one again after a #line
    // directive, or the rest of a line whose '#' was kept on the previous output line.
    bool newFile = located && info.logicalFileName && info.logicalFileName != filename;
    // A pragma run is printed on a line of its own. The other terms do not see a run that
    // _Pragma makes in the middle of a line, as in `x _Pragma("p") y`, which is on the line of
    // the token before it.
    bool pragma = tok->kind == TOK_PRAGMA;
    bool newLine = located &&
        (newFile || info.logicalLineNo != logicalLine || (sawEol && !atLineStart) || needMarker ||
         pragma);

    if (tok->kind == TOK_WHITESPACE) {
      const char *p = tok->range.start;
      while (p < tok->range.end && *p != '\n' && *p != '\r')
        ++p;
      if (newLine) {
        // Wait for the first token of the line. An empty macro expansion can separate several
        // white space tokens of the same line; add them up.
        size_t width = (size_t)(p - tok->range.start);
        if (pendingWs != 0 && pendingWsLine == info.logicalLineNo && pendingWsFile == fileBuffer) {
          pendingWs += width;
        } else {
          pendingWs = width;
          pendingWsLine = info.logicalLineNo;
          pendingWsFile = fileBuffer;
        }
      } else if (p != tok->range.start) {
        printf("%*s", (int)(p - tok->range.start), "");
        atLineStart = false;
        spaceAfterPrev = true;
      }
      continue;
    }

    if (debug)
      PrintPreprocessed_debugToken(sm, tok);
    if (newLine && !atLineStart && tok->kind == TOK_POUND) {
      // Keep the '#' on the current line, which stays under the file name it has: the marker
      // that starts the next output line names the file of the next token.
      logicalLine = info.logicalLineNo;
      needMarker = true;
      if (!spaceAfterPrev) {
        putchar(' ');
        spaceAfterPrev = true;
      }
    } else if (newLine) {
      if (!atLineStart) {
        endOutputLine(prevValid && !spaceAfterPrev ? &prev : NULL);
        ++logicalLine;
        atLineStart = true;
      }
      if (fileBuffer && fileBuffer != outputFile) {
        // A token of another file, at the start of an output line: the markers that take the
        // output to its file come first.
        if (printFileChange(sm, outputFile, fileBuffer, &info, &filename, &logicalLine)) {
          needMarker = false;
          newFile = info.logicalFileName && info.logicalFileName != filename;
        }
        outputFile = fileBuffer;
      }
      bool system = outputFile && SourceBuffer_isSystemHeader(outputFile);
      if (newFile) {
        filename = info.logicalFileName;
        logicalLine = info.logicalLineNo;
        printLineMarker(logicalLine, filename, LINE_MARKER_NONE, system);
        needMarker = false;
      } else if (
          needMarker || !logicalLine || info.logicalLineNo < logicalLine ||
          info.logicalLineNo - logicalLine > 10) {
        logicalLine = info.logicalLineNo;
        printLineMarker(logicalLine, needMarker ? filename : NULL, LINE_MARKER_NONE, system);
        needMarker = false;
      } else {
        for (; logicalLine < info.logicalLineNo; ++logicalLine)
          putchar('\n');
      }
    }
    sawEol = false;
    if (pragma) {
      if (!atLineStart) {
        // Only for a run whose line is unknown: the line has not been ended above.
        endOutputLine(prevValid && !spaceAfterPrev ? &prev : NULL);
        ++logicalLine;
      }
      printPragmaRun(pp, debug);
      ++logicalLine;
      atLineStart = true;
      prevValid = false;
      spaceAfterPrev = false;
      dotRun = 0;
      pendingWs = 0;
      continue;
    }
    if (atLineStart) {
      prevValid = false;
      // The end of each file clears pendingWs: the file test is a safeguard no input reaches.
      if (pendingWs && pendingWsLine == logicalLine && pendingWsFile == fileBuffer)
        printf("%*s", (int)pendingWs, "");
      else if (tok->kind == TOK_POUND)
        // A '#' that no earlier output line can keep (the first token of the output, or the
        // first after a pragma run) must not be in the first column, where a reader of
        // preprocessed text may take it for a directive.
        putchar(' ');
    }
    pendingWs = 0;

    if (prevValid && !spaceAfterPrev && wouldPaste(&prev, tok, dotRun)) {
      putchar(' ');
      spaceAfterPrev = true;
    }
    dotRun = tok->kind != TOK_DOT ? 0 : prevValid && !spaceAfterPrev ? dotRun + 1 : 1;
    // The spelling may contain NUL characters.
    fwrite(tok->range.start, 1, SMRange_size(tok->range), stdout);
    atLineStart = false;
    prev = *tok;
    prevValid = true;
    spaceAfterPrev = false;
  }

  if (!atLineStart)
    endOutputLine(prevValid && !spaceAfterPrev ? &prev : NULL);
  // Return to the main file.
  for (SourceBuffer *file = outputFile, *parent; file && (parent = includingFile(sm, file));
       file = parent) {
    printPassThroughMarker(sm, file, parent, &filename, &logicalLine);
  }
}

/// Compare two macro names byte by byte, for qsort().
///
/// \param a Points to the first name (UniqString *).
/// \param b Points to the second name (UniqString *).
/// \return negative, 0 or positive as the first name sorts before, with or after the second.
static int compareMacroNames(const void *a, const void *b) {
  UniqString *nameA = *(UniqString *const *)a;
  UniqString *nameB = *(UniqString *const *)b;
  return StringRef_compare(nameA->str, nameB->str);
}

void PrintPreprocessed_macros(PP *pp, bool debug) {
  const Token *tok;
  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    if (debug && tok->kind != TOK_WHITESPACE && tok->kind != TOK_EOL)
      PrintPreprocessed_debugToken(PP_getSourceMgr(pp), tok);
  }

  SmallVoidVector names;
  SmallVoidVector_init(&names);
  PP_getMacroNames(pp, &names);
  if (names.size != 0)
    qsort(names.data, names.size, sizeof(void *), compareMacroNames);

  StringBuffer def;
  StringBuffer_init(&def);
  for (size_t i = 0; i != names.size; ++i) {
    StringBuffer_clear(&def);
    if (!PP_formatMacroDefinition(pp, (UniqString *)names.data[i], &def))
      continue;
    fputs("#define ", stdout);
    fwrite(def.data, 1, def.length, stdout);
    putchar('\n');
  }
  StringBuffer_done(&def);
  SmallVoidVector_done(&names);
}
