#include "FileReader.h"
#include "PP.h"
#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum Mode {
  MODE_COMPILER,
  MODE_PREPROCESSOR,
};

static bool g_debug = false;

static void debugToken(SourceMgr *sm, const Token *tok) {
  if (!g_debug)
    return;
  SourceBufferLineInfo lineInfo;

  if (SourceMgr_getLineInfo(sm, NULL, tok->range.start, &lineInfo)) {
    fprintf(
        stderr,
        "tok %-8s at %s:%3zu:%3zu: '%.*s'\n",
        TokenKind_str(tok->kind),
        lineInfo.physicalFileName->data,
        lineInfo.logicalLineNo,
        lineInfo.loc - lineInfo.lineContents.data,
        (int)SMRange_size(tok->range),
        tok->range.start);
    if (tok->macroInvocation) {
      if (SourceMgr_getLineInfo(sm, NULL, tok->macroInvocation, &lineInfo)) {
        fprintf(
            stderr,
            "  macro invocation at %s:%3zu:%3zu\n",
            lineInfo.physicalFileName->data,
            lineInfo.logicalLineNo,
            lineInfo.loc - lineInfo.lineContents.data);
      }
    }
  } else {
    printf("tok %s at unknown location\n", TokenKind_str(tok->kind));
  }
}

static void compile(PP *pp) {
  const Token *tok;
  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    // Skip whitespace tokens in compiler mode.
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL)
      continue;

    debugToken(PPLex_getSourceMgr(&pp->lex), tok);

    // Parse some tokens just to generate errors for testing.
    if (tok->kind == TOK_STRING) {
      StringBuffer strBuf;
      StringBuffer_init(&strBuf);
      parseCString(PPLex_getSourceMgr(&pp->lex), tok->range, false, &strBuf);
      StringBuffer_done(&strBuf);
    } else if (tok->kind == TOK_NUMBER) {
      if (tok->flags & TOKEN_FLAG_FLOATING) {
        ParsedFloat num;
        parseHostFloat(PPLex_getSourceMgr(&pp->lex), tok->range, &num);
      } else {
        ParsedInt num;
        parseHostInt(PPLex_getSourceMgr(&pp->lex), tok->range, &num);
      }
    } else if (tok->kind == TOK_OTHER) {
      // Valid as a pp-token, but not as a token (C11 6.4p2).
      SourceMgr_reportErrorWithRange(
          PPLex_getSourceMgr(&pp->lex),
          tok->range,
          "stray '%.*s' in program",
          (int)SMRange_size(tok->range),
          tok->range.start);
    }
  }
}

static void preprocess(PP *pp) {
  const Token *tok;

  UniqString *filename = NULL;
  size_t logicalLine = 0;
  // Whether to print the first whitespace in its full width.
  bool newLine = true;

  for (; (tok = PP_next(pp))->kind != TOK_EOF; newLine = false) {
    debugToken(PPLex_getSourceMgr(&pp->lex), tok);
    if (tok->kind == TOK_EOL) {
      newLine = true;
      continue;
    }

    SourceBufferLineInfo info;
    if (SourceMgr_getLineInfo(
            PPLex_getSourceMgr(&pp->lex),
            NULL,
            tok->macroInvocation ? tok->macroInvocation : tok->range.start,
            &info)) {
      if (info.logicalFileName && info.logicalFileName != filename) {
        // New logical file, reset logical line number.
        if (!newLine)
          printf("\n");
        filename = info.logicalFileName;
        logicalLine = info.logicalLineNo;
        printf("# %zu \"%s\"\n", logicalLine, filename->data);
        newLine = true;
      } else if (info.logicalLineNo != logicalLine) {
        // Same file, but different logical line number.
        if (!newLine) {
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
      }
      newLine = true;
    }

    if (tok->kind != TOK_WHITESPACE) {
      printf("%.*s", (int)SMRange_size(tok->range), tok->range.start);
      continue;
    }

    if (!newLine) {
      printf(" "); // Replace all whitespace with a single space.
      continue;
    }

    const char *p = tok->range.start;
    while (p < tok->range.end && *p != '\n' && *p != '\r')
      ++p;
    printf("%*s", (int)(p - tok->range.start), "");
  }
}

static bool processFile(enum Mode mode, const char *sourcePath, StringBuffer *cmdLineDefines) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16384);

  StringTable identTable;
  StringTable_init(&identTable, &alloc);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Read the source file
  BufferZ source;
  if (!FileReader_readPath(sourcePath, FILE_READER_DEFAULT, &source)) {
    fprintf(stderr, "Error: cannot read file '%s'\n", sourcePath);
    return 1;
  }

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &source, StringTable_getString(&st, StringRef_fromCString(sourcePath)), NULL);
  SourceMgr_addBuffer(&sm, sb);

  PP pp;
  PP_init(&pp, &alloc, &sm, &identTable, &st);

  // Process command-line defines first if any
  if (cmdLineDefines && cmdLineDefines->length) {
    size_t length;
    char *data = StringBuffer_steal(cmdLineDefines, &length);

    BufferZ definesBuf;
    BufferZ_init(&definesBuf, data, data + length, BufferZ_standardMallocDestructor, NULL);

    SourceBuffer *definesSb = xmalloc(sizeof(SourceBuffer));
    SourceBuffer_init(
        definesSb,
        &definesBuf,
        StringTable_getString(&st, StringRef_fromCString("<command-line>")),
        NULL);
    SourceMgr_addBuffer(&sm, definesSb);

    PP_start(&pp, definesSb);

    // Process all the command-line defines
    const Token *tok;
    while ((tok = PP_next(&pp))->kind != TOK_EOF) {
      // Just consume all tokens from command-line defines
    }

    PP_stop(&pp);
  }

  PP_start(&pp, sb);

  if (mode == MODE_COMPILER)
    compile(&pp);
  else
    preprocess(&pp);

  int errors = SourceMgr_hasErrors(&sm);

  PP_done(&pp);
  SourceMgr_done(&sm);
  StringTable_done(&st);
  StringTable_done(&identTable);
  BumpAlloc_done(&alloc);

  return errors == 0;
}

int main(int argc, char *argv[]) {
  const char *filename = NULL;
  enum Mode mode = MODE_COMPILER;

  // Use StringBuffer to collect command-line defines
  StringBuffer cmdLineDefines;
  StringBuffer_init(&cmdLineDefines);

  for (int arg = 1; arg < argc; ++arg) {
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf("Usage: %s [-c/-E] [-D<macro>=<value>] <source-file>\n", argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only\n");
      printf("  -D<macro>=<value>   Define a macro\n");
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

      // Find the '=' if present
      const char *eq = strchr(def, '=');
      if (eq) {
        // -DMACRO=VALUE
        StringBuffer_appendSequence(&cmdLineDefines, def, eq);
        StringBuffer_append(&cmdLineDefines, " ");
        StringBuffer_append(&cmdLineDefines, eq + 1);
      } else {
        // -DMACRO.
        StringBuffer_append(&cmdLineDefines, def);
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

  bool result = processFile(mode, filename, &cmdLineDefines);

  // Clean up
  StringBuffer_done(&cmdLineDefines);

  return !result;
}
