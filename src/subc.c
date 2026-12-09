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

/// Whether --debug was given: print every token to stderr.
static bool g_debug = false;

/// With --debug, print a token and the location of its macro invocation, if any, to stderr.
/// Columns are 1-based like those of diagnostics.
///
/// \param sm The source manager of the token's buffers.
/// \param tok The token to print.
static void debugToken(SourceMgr *sm, const Token *tok) {
  if (!g_debug)
    return;
  SourceBufferLineInfo lineInfo;

  if (!SourceMgr_getLineInfo(sm, NULL, tok->range.start, &lineInfo)) {
    fprintf(stderr, "tok %s at unknown location\n", TokenKind_str(tok->kind));
    return;
  }
  fprintf(
      stderr,
      "tok %-8s at %s:%3zu:%3td: '%.*s'\n",
      TokenKind_str(tok->kind),
      lineInfo.physicalFileName->data,
      lineInfo.logicalLineNo,
      lineInfo.loc - lineInfo.lineContents.data + 1,
      (int)SMRange_size(tok->range),
      tok->range.start);
  if (tok->macroInvocation && SourceMgr_getLineInfo(sm, NULL, tok->macroInvocation, &lineInfo)) {
    fprintf(
        stderr,
        "  macro invocation at %s:%3zu:%3td\n",
        lineInfo.physicalFileName->data,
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

/// Preprocess mode (-E): print the preprocessed tokens to stdout, with line markers where the
/// output would otherwise not follow the logical source lines. White space is printed as as many
/// spaces as it is wide up to its first new-line (so a comment becomes spaces), and a space is
/// added between adjacent tokens that would otherwise be read back differently. The output ends
/// with a new-line unless it is empty.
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
  // The last token printed on the current output line, if prevValid.
  Token prev;
  bool prevValid = false;
  // Whether a space was printed after prev.
  bool spaceAfterPrev = false;
  // The number of TOK_DOT tokens printed back to back, ending with prev.
  unsigned dotRun = 0;

  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    debugToken(PP_getSourceMgr(pp), tok);
    if (tok->kind == TOK_EOL) {
      sawEol = true;
      continue;
    }

    SourceBufferLineInfo info;
    if (SourceMgr_getLineInfo(
            PP_getSourceMgr(pp),
            NULL,
            tok->macroInvocation ? tok->macroInvocation : tok->range.start,
            &info)) {
      if (info.logicalFileName && info.logicalFileName != filename) {
        // New logical file, reset logical line number.
        if (!atLineStart)
          printf("\n");
        filename = info.logicalFileName;
        logicalLine = info.logicalLineNo;
        printf("# %zu ", logicalLine);
        printQuotedFileName(filename);
        printf("\n");
        atLineStart = true;
      } else if (info.logicalLineNo != logicalLine || (sawEol && !atLineStart)) {
        // A different logical line, or the same one again after a #line directive.
        if (!atLineStart) {
          printf("\n");
          ++logicalLine;
        }
        if (!logicalLine || info.logicalLineNo < logicalLine ||
            info.logicalLineNo - logicalLine > 10) {
          logicalLine = info.logicalLineNo;
          printf("# %zu\n", logicalLine);
        } else {
          for (; logicalLine < info.logicalLineNo; ++logicalLine)
            printf("\n");
        }
        atLineStart = true;
      }
    }
    sawEol = false;
    if (atLineStart)
      prevValid = false;

    if (tok->kind == TOK_WHITESPACE) {
      const char *p = tok->range.start;
      while (p < tok->range.end && *p != '\n' && *p != '\r')
        ++p;
      if (p == tok->range.start)
        continue;
      printf("%*s", (int)(p - tok->range.start), "");
      atLineStart = false;
      spaceAfterPrev = true;
      continue;
    }

    if (prevValid && !spaceAfterPrev && wouldPaste(&prev, tok, dotRun)) {
      printf(" ");
      spaceAfterPrev = true;
    }
    dotRun = tok->kind != TOK_DOT ? 0 : prevValid && !spaceAfterPrev ? dotRun + 1 : 1;
    printf("%.*s", (int)SMRange_size(tok->range), tok->range.start);
    atLineStart = false;
    prev = *tok;
    prevValid = true;
    spaceAfterPrev = false;
  }

  if (!atLineStart)
    printf("\n");
}

/// Compile or preprocess one source file, printing its diagnostics to stderr.
///
/// \param mode Whether to compile or only preprocess.
/// \param sourcePath The path of the source file.
/// \param cmdLineDefines The #define directives made from the -D options, processed before the
///   source file (may be empty). It is borrowed: the macros refer to its text, so it must not
///   change until this function returns.
/// \return true on success, false if the file could not be read or errors were reported.
static bool
processFile(enum Mode mode, const char *sourcePath, const StringBuffer *cmdLineDefines) {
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

  if (cmdLineDefines->length) {
    // A view of the caller's text, which outlives the SourceMgr.
    BufferZ definesBuf;
    BufferZ_init(
        &definesBuf,
        cmdLineDefines->data,
        cmdLineDefines->data + cmdLineDefines->length,
        NULL,
        NULL);

    SourceBuffer *definesSb = xmalloc(sizeof(SourceBuffer));
    SourceBuffer_init(
        definesSb,
        &definesBuf,
        StringTable_getString(&st, StringRef_fromCString("<command-line>")),
        NULL);
    SourceMgr_addBuffer(&sm, definesSb);

    // The directives produce no tokens.
    PP_start(&pp, definesSb);
    while (PP_next(&pp)->kind != TOK_EOF) {
    }
    PP_stop(&pp);
  }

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

/// The driver: parse the options (see -h) and compile or preprocess the source file.
///
/// \return 0 on success, 1 on a bad command line, an unreadable source file or any error.
int main(int argc, char *argv[]) {
  const char *filename = NULL;
  enum Mode mode = MODE_COMPILER;

  // Use StringBuffer to collect command-line defines
  StringBuffer cmdLineDefines;
  StringBuffer_init(&cmdLineDefines);

  for (int arg = 1; arg < argc; ++arg) {
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf("Usage: %s [-c | -E] [-D<macro>[=<value>]] [--debug] <source-file>\n", argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only, to stdout\n");
      printf("  -D<macro>           Define a macro as 1\n");
      printf("  -D<macro>=<value>   Define a macro as <value> (empty if <value> is empty)\n");
      printf("  --debug             Print every token to stderr\n");
      StringBuffer_done(&cmdLineDefines);
      return 0;
    } else if (strcmp(argv[arg], "-c") == 0) {
      mode = MODE_COMPILER;
    } else if (strcmp(argv[arg], "-E") == 0) {
      mode = MODE_PREPROCESSOR;
    } else if (strcmp(argv[arg], "--debug") == 0) {
      g_debug = true;
    } else if (strncmp(argv[arg], "-D", 2) == 0) {
      // Parse -DMACRO or -DMACRO=VALUE
      const char *def = argv[arg] + 2;
      if (*def == '\0') {
        fprintf(stderr, "Error: -D requires an argument\n");
        StringBuffer_done(&cmdLineDefines);
        return 1;
      }

      // Append as #define directive
      StringBuffer_append(&cmdLineDefines, "#define ");

      const char *eq = strchr(def, '=');
      if (eq) {
        // -DMACRO=VALUE
        StringBuffer_appendSequence(&cmdLineDefines, def, eq);
        StringBuffer_append(&cmdLineDefines, " ");
        StringBuffer_append(&cmdLineDefines, eq + 1);
      } else {
        // -DMACRO defines it as 1, like other C compilers.
        StringBuffer_append(&cmdLineDefines, def);
        StringBuffer_append(&cmdLineDefines, " 1");
      }

      StringBuffer_append(&cmdLineDefines, "\n");
    } else if (argv[arg][0] == '-') {
      fprintf(stderr, "Unknown option %s\n", argv[arg]);
      fprintf(stderr, "Use -h for help\n");
      StringBuffer_done(&cmdLineDefines);
      return 1;
    } else {
      if (filename != NULL) {
        fprintf(stderr, "Error: multiple source files specified\n");
        StringBuffer_done(&cmdLineDefines);
        return 1;
      }
      filename = argv[arg];
    }
  }

  if (!filename) {
    fprintf(stderr, "Error: source file not specified\n");
    StringBuffer_done(&cmdLineDefines);
    return 1;
  }

  bool ok = processFile(mode, filename, &cmdLineDefines);
  StringBuffer_done(&cmdLineDefines);
  return ok ? 0 : 1;
}
