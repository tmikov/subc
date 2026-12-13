#include "FileReader.h"
#include "PP.h"
#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// What the driver does with the source file.
enum Mode {
  /// Check the tokens (-c, the default).
  MODE_COMPILER,
  /// Print the preprocessed source to stdout (-E).
  MODE_PREPROCESSOR,
};

/// Whether --debug was given: print every token except white space and new-lines to stderr.
static bool g_debug = false;

/// \param info The line information of a location.
/// \return the logical file name of the location, as in diagnostics.
static const char *logicalFileName(const SourceBufferLineInfo *info) {
  if (info->logicalFileName)
    return info->logicalFileName->data;
  return info->physicalFileName ? info->physicalFileName->data : "<unknown>";
}

/// With --debug, print a token, at the location of its spelling, and the location of its
/// outermost macro invocation, if it comes from a macro expansion, to stderr. Locations are
/// logical, and columns are 1-based, like those of diagnostics.
///
/// \param sm The source manager of the token's buffers.
/// \param tok The token to print (not white space or a new-line).
static void debugToken(SourceMgr *sm, const Token *tok) {
  if (!g_debug)
    return;
  SourceBufferLineInfo lineInfo;

  if (!SourceMgr_getLineInfo(sm, SourceMgr_getSpellingLoc(sm, tok->range.start), &lineInfo)) {
    fprintf(stderr, "tok %s at unknown location\n", TokenKind_str(tok->kind));
    return;
  }
  fprintf(
      stderr,
      "tok %-8s at %s:%3zu:%3td: '",
      TokenKind_str(tok->kind),
      logicalFileName(&lineInfo),
      lineInfo.logicalLineNo,
      lineInfo.loc - lineInfo.lineContents.data + 1);
  fwrite(tok->range.start, 1, SMRange_size(tok->range), stderr);
  fprintf(stderr, "'\n");
  SMLoc invocation = SourceMgr_getExpansionLoc(sm, tok->range.start);
  if (invocation != tok->range.start && SourceMgr_getLineInfo(sm, invocation, &lineInfo)) {
    fprintf(
        stderr,
        "  macro invocation at %s:%3zu:%3td\n",
        logicalFileName(&lineInfo),
        lineInfo.logicalLineNo,
        lineInfo.loc - lineInfo.lineContents.data + 1);
  }
}

/// Compile mode: there is no parser yet, so only check the tokens. String literals and numbers
/// are parsed to report their errors, and a TOK_OTHER is an error (it is a valid pp-token, but
/// not a token, C11 6.4p2).
///
/// \param pp The preprocessor, started on the source file.
static void compile(PP *pp) {
  const Token *tok;
  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL)
      continue;

    debugToken(PP_getSourceMgr(pp), tok);

    // The lexer has already reported the error of a malformed token.
    if (tok->flags & TOKEN_FLAG_ERROR)
      continue;

    if (tok->kind == TOK_STRING) {
      StringBuffer strBuf;
      StringBuffer_init(&strBuf);
      ParseString_parseLiteral(PP_getSourceMgr(pp), tok->range, false, &strBuf);
      StringBuffer_done(&strBuf);
    } else if (tok->kind == TOK_NUMBER) {
      if (tok->flags & TOKEN_FLAG_FLOATING) {
        ParsedFloat num;
        ParseHostFloat_parse(PP_getSourceMgr(pp), tok->range, &num);
      } else {
        ParsedInt num;
        ParseHostInt_parse(PP_getSourceMgr(pp), tok->range, &num);
      }
    } else if (tok->kind == TOK_OTHER) {
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp),
          tok->range,
          "stray '%.*s' in program",
          (int)SMRange_size(tok->range),
          tok->range.start);
    }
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
    // L"x" is a wide string literal; u, U and u8 are the C11 encoding prefixes.
    if ((cur->kind == TOK_STRING || cur->kind == TOK_CHAR_CONST) &&
        (spelledAs(prev->range, "L") || spelledAs(prev->range, "u") ||
         spelledAs(prev->range, "U") || spelledAs(prev->range, "u8"))) {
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

/// Print a line marker for line \p line of \p filename, or of the current file if \p filename is
/// NULL.
///
/// \param line The logical line number.
/// \param filename The logical file name, or NULL.
static void printLineMarker(size_t line, UniqString *filename) {
  printf("# %zu", line);
  if (filename) {
    putchar(' ');
    printQuotedFileName(filename);
  }
  putchar('\n');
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

/// The source line of the tokens of the last expansion line seen by findOutputLine().
typedef struct OutputLineCache {
  /// The bounds of the expansion line, as integers: they are compared with locations in other
  /// buffers. Both 0 if there is none.
  uintptr_t start, end;
  /// Whether \c info is valid.
  bool located;
  /// The line of the expansion location of the expansion line.
  SourceBufferLineInfo info;
} OutputLineCache;

/// Find the source line that a token is printed on: the line of its expansion location. All the
/// tokens of one expansion line have the same expansion location, so the result for the last
/// expansion line is kept in \p cache, and a token in that line costs no buffer lookup.
///
/// \param sm The source manager.
/// \param loc The start of the token.
/// \param cache The result for the last expansion line seen.
/// \param info Receives the line information if the function returns true.
/// \return false if the line is unknown.
static bool
findOutputLine(SourceMgr *sm, SMLoc loc, OutputLineCache *cache, SourceBufferLineInfo *info) {
  if ((uintptr_t)loc >= cache->start && (uintptr_t)loc < cache->end) {
    *info = cache->info;
    return cache->located;
  }
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  if (id == INVALID_BUFFER_ID)
    return false;
  SourceBuffer *buffer = SourceMgr_getBuffer(sm, id);
  SourceExpansionInfo expansion;
  if (!SourceBuffer_hasExpansions(buffer) ||
      !SourceBuffer_getExpansionInfo(buffer, loc, &expansion))
    return SourceBuffer_getLineInfo(buffer, loc, info);

  SMLoc expansionLoc = SourceMgr_getExpansionLocAndBuffer(sm, expansion.invocationLoc, &buffer);
  cache->start = (uintptr_t)expansion.line.start;
  cache->end = (uintptr_t)expansion.line.end;
  cache->located = buffer && SourceBuffer_getLineInfo(buffer, expansionLoc, &cache->info);
  *info = cache->info;
  return cache->located;
}

/// Preprocess mode (-E): print the preprocessed tokens to stdout, with line markers where the
/// output would otherwise not follow the logical source lines. White space is printed as as many
/// spaces as it is wide up to its first new-line (so a comment becomes spaces), and a space is
/// added between adjacent tokens that would otherwise be read back differently. A '#' produced
/// by a macro is not a directive (C11 6.10.3.4p3), but it would start one if it were printed
/// first on a line, even after white space: so it stays on the previous output line, and the
/// rest of its line follows on a new output line after a line marker (only a '#' that is the
/// very first token of the output cannot be helped). The output ends with a new-line unless it
/// is empty.
///
/// \param pp The preprocessor, started on the source file.
static void preprocess(PP *pp) {
  const Token *tok;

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
  // if that is on logical line pendingWsLine.
  size_t pendingWs = 0;
  size_t pendingWsLine = 0;
  OutputLineCache cache = {0};

  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    if (tok->kind == TOK_EOL) {
      sawEol = true;
      pendingWs = 0;
      continue;
    }

    SourceBufferLineInfo info;
    bool located = findOutputLine(PP_getSourceMgr(pp), tok->range.start, &cache, &info);
    // A new logical file, a different logical line, the same one again after a #line
    // directive, or the rest of a line whose '#' was kept on the previous output line.
    bool newFile = located && info.logicalFileName && info.logicalFileName != filename;
    bool newLine = located &&
        (newFile || info.logicalLineNo != logicalLine || (sawEol && !atLineStart) || needMarker);

    if (tok->kind == TOK_WHITESPACE) {
      const char *p = tok->range.start;
      while (p < tok->range.end && *p != '\n' && *p != '\r')
        ++p;
      if (newLine) {
        // Wait for the first token of the line. An empty macro expansion can separate several
        // white space tokens of the same line; add them up.
        size_t width = (size_t)(p - tok->range.start);
        if (pendingWs != 0 && pendingWsLine == info.logicalLineNo) {
          pendingWs += width;
        } else {
          pendingWs = width;
          pendingWsLine = info.logicalLineNo;
        }
      } else if (p != tok->range.start) {
        printf("%*s", (int)(p - tok->range.start), "");
        atLineStart = false;
        spaceAfterPrev = true;
      }
      continue;
    }

    debugToken(PP_getSourceMgr(pp), tok);
    if (newLine && !atLineStart && tok->kind == TOK_POUND) {
      // Keep the '#' on the current line.
      if (newFile)
        filename = info.logicalFileName;
      logicalLine = info.logicalLineNo;
      needMarker = true;
      if (!spaceAfterPrev) {
        putchar(' ');
        spaceAfterPrev = true;
      }
    } else if (newFile) {
      if (!atLineStart)
        endOutputLine(prevValid && !spaceAfterPrev ? &prev : NULL);
      filename = info.logicalFileName;
      logicalLine = info.logicalLineNo;
      printLineMarker(logicalLine, filename);
      needMarker = false;
      atLineStart = true;
    } else if (newLine) {
      if (!atLineStart) {
        endOutputLine(prevValid && !spaceAfterPrev ? &prev : NULL);
        ++logicalLine;
      }
      if (needMarker || !logicalLine || info.logicalLineNo < logicalLine ||
          info.logicalLineNo - logicalLine > 10) {
        logicalLine = info.logicalLineNo;
        printLineMarker(logicalLine, needMarker ? filename : NULL);
        needMarker = false;
      } else {
        for (; logicalLine < info.logicalLineNo; ++logicalLine)
          putchar('\n');
      }
      atLineStart = true;
    }
    sawEol = false;
    if (atLineStart) {
      prevValid = false;
      if (pendingWs && pendingWsLine == logicalLine)
        printf("%*s", (int)pendingWs, "");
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
}

/// Add a buffer holding the #define directive of a -D option to \p sm and run it through \p pp.
/// Each -D gets its own buffer, so that a value ending in a backslash or starting a comment
/// cannot reach the next one.
///
/// \param pp The preprocessor, with no active buffer.
/// \param sm Its source manager, which takes ownership of the buffer.
/// \param name The file name of the buffer.
/// \param def The text of the option after -D: MACRO or MACRO=VALUE.
static void runCommandLineDefine(PP *pp, SourceMgr *sm, UniqString *name, const char *def) {
  StringBuffer text;
  StringBuffer_initFromCString(&text, "#define ");
  const char *eq = strchr(def, '=');
  if (eq) {
    StringBuffer_appendSequence(&text, def, eq);
    StringBuffer_pushBack(&text, ' ');
    StringBuffer_append(&text, eq + 1);
  } else {
    // -DMACRO defines it as 1, like other C compilers.
    StringBuffer_append(&text, def);
    StringBuffer_append(&text, " 1");
  }
  // The space keeps a final backslash from splicing the new-line (C11 5.1.1.2p1 phase 2).
  StringBuffer_append(&text, " \n");

  size_t len;
  char *data = StringBuffer_steal(&text, &len);
  StringBuffer_done(&text);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufZ, name, NULL);
  SourceMgr_addBuffer(sm, sb);

  // The directive produces no tokens.
  PP_start(pp, sb);
  while (PP_next(pp)->kind != TOK_EOF) {
  }
  PP_stop(pp);
}

/// Compile or preprocess one source file, printing its diagnostics to stderr.
///
/// \param mode Whether to compile or only preprocess.
/// \param sourcePath The path of the source file.
/// \param defines The texts of the -D options after "-D", processed in order before the source
///   file.
/// \param defineCount The number of \p defines.
/// \return true on success, false if the file could not be read or errors were reported.
static bool processFile(
    enum Mode mode,
    const char *sourcePath,
    const char *const *defines,
    size_t defineCount) {
  BufferZ source;
  if (!FileReader_readPath(sourcePath, FILE_READER_DEFAULT, &source)) {
    fprintf(stderr, "Error: cannot read file '%s': %s\n", sourcePath, strerror(errno));
    return false;
  }

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16384);

  StringTable identTable;
  StringTable_init(&identTable, &alloc);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &source, StringTable_getString(&st, StringRef_fromCString(sourcePath)), NULL);
  SourceMgr_addBuffer(&sm, sb);

  PP pp;
  PP_init(&pp, &alloc, &sm, &identTable, &st);

  UniqString *cmdLineName = StringTable_getString(&st, StringRef_fromCString("<command-line>"));
  for (size_t i = 0; i < defineCount; ++i)
    runCommandLineDefine(&pp, &sm, cmdLineName, defines[i]);

  PP_start(&pp, sb);
  if (mode == MODE_COMPILER)
    compile(&pp);
  else
    preprocess(&pp);
  PP_stop(&pp);

  bool ok = !SourceMgr_hasErrors(&sm);

  PP_done(&pp);
  SourceMgr_done(&sm);
  StringTable_done(&st);
  StringTable_done(&identTable);
  BumpAlloc_done(&alloc);

  return ok;
}

/// Flush stdout and check that everything written to it was written successfully, reporting
/// an error to stderr if not.
///
/// \return true if the output was written.
static bool finishOutput(void) {
  errno = 0;
  if (fflush(stdout) == 0 && !ferror(stdout))
    return true;
  if (errno)
    fprintf(stderr, "Error: cannot write the output: %s\n", strerror(errno));
  else
    fprintf(stderr, "Error: cannot write the output\n");
  return false;
}

/// The driver: parse the options (see -h) and compile or preprocess the source file.
///
/// \return 0 on success, 1 on a bad command line, an unreadable source file, an output that
///   could not be written or any error.
int main(int argc, char *argv[]) {
  const char *filename = NULL;
  enum Mode mode = MODE_COMPILER;

  // The texts of the -D options, after "-D".
  const char **defines = xmallocArray((size_t)argc, sizeof(const char *));
  size_t defineCount = 0;
  int status = -1;

  for (int arg = 1; arg < argc && status < 0; ++arg) {
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf("Usage: %s [-c | -E] [-D<macro>[=<value>]] [--debug] <source-file>\n", argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only, to stdout\n");
      printf("  -D<macro>           Define a macro as 1\n");
      printf("  -D<macro>=<value>   Define a macro as <value> (empty if <value> is empty)\n");
      printf("  --debug             Print each token (except white space and new-lines) and its\n");
      printf("                      location to stderr\n");
      status = 0;
    } else if (strcmp(argv[arg], "-c") == 0) {
      mode = MODE_COMPILER;
    } else if (strcmp(argv[arg], "-E") == 0) {
      mode = MODE_PREPROCESSOR;
    } else if (strcmp(argv[arg], "--debug") == 0) {
      g_debug = true;
    } else if (strncmp(argv[arg], "-D", 2) == 0) {
      if (argv[arg][2] == '\0') {
        fprintf(stderr, "Error: -D requires an argument\n");
        status = 1;
      } else {
        defines[defineCount++] = argv[arg] + 2;
      }
    } else if (argv[arg][0] == '-') {
      fprintf(stderr, "Unknown option %s\n", argv[arg]);
      fprintf(stderr, "Use -h for help\n");
      status = 1;
    } else if (filename != NULL) {
      fprintf(stderr, "Error: multiple source files specified\n");
      status = 1;
    } else {
      filename = argv[arg];
    }
  }

  if (status < 0 && !filename) {
    fprintf(stderr, "Error: source file not specified\n");
    status = 1;
  }
  if (status < 0)
    status = processFile(mode, filename, defines, defineCount) ? 0 : 1;
  free(defines);
  if (!finishOutput())
    status = 1;
  return status;
}
