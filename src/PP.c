#include "PP.h"

#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"

#define IS_AT_EOL(pp) ((pp)->lex.tok.kind == TOK_EOL || (pp)->lex.tok.kind == TOK_EOF)

#define MATCH_IDENT(pp, str, len) \
  (SMRange_size((pp)->lex.tok.range) == len && memcmp((pp)->lex.tok.range.start, str, len) == 0)

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, SourceBuffer *sb, StringTable *st) {
  PPLex_init(&pp->lex, alloc, sm);
  assert(st != NULL && "StringTable cannot be NULL");
  pp->st = st;

  PPLex_startBuffer(&pp->lex, sb);
}

void PP_done(PP *pp) {
  PPLex_done(&pp->lex);
  memset(pp, 0, sizeof(PP));
}

/// Parse a string literal from the given range and intern it.
bool PP_parseStringLiteral(PP *pp, SMRange range, uint8_t tokFlags, const UniqString **out) {
  assert(SMRange_size(range) != 0 && "String literal range cannot be empty");

  StringBuffer strBuf;
  StringBuffer_init(&strBuf);
  SMRange key = range;
  bool hasError = (tokFlags & TOKEN_FLAG_ERROR) != 0;

  if (*range.start == 'L') {
    // TODO: c99-fix.
    if (!hasError) {
      hasError = true;
      SourceMgr_reportError(pp->lex.sm, range.start, "wide string literals are not supported");
    }
    // Treat as a regular string literal: skip the L.
    ++key.start;
  }

  assert(*key.start == '"' && "String literal must start with a quote");
  assert(
      (hasError || key.end > key.start && *(key.end - 1) == '"') &&
      "Valid string literal must end with a quote");

  if (!hasError) {
    if (!(tokFlags & TOKEN_FLAG_HAS_ESCAPE)) {
      // No escape sequences or errors, just use the string as is.
      ++key.start;
      --key.end;
    } else {
      // If there are escape sequences, parse the string to decode the escapes and report
      // the errors.
      hasError = !parseCString(pp->lex.sm, key, false, &strBuf);
      key.start = strBuf.data;
      key.end = strBuf.data + strBuf.length;
    }
  } else {
    // The string has errors. Just use it as is, but strip the quotes.
    if (*key.start == '"')
      ++key.start;
    if (key.end > key.start && *(key.end - 1) == '"')
      --key.end;
  }

  *out = StringTable_getString(pp->st, (StringRef){.data = key.start, .length = SMRange_size(key)});
  StringBuffer_done(&strBuf);
  return !hasError;
}

static inline void skipWS(PP *pp) {
  if (pp->lex.tok.kind == TOK_WHITESPACE)
    PPLex_next(&pp->lex);
}

static void processLineDirective(PP *pp, bool gccLineMarker) {
  if (pp->lex.tok.kind != TOK_NUMBER) {
    SourceMgr_reportError(
        pp->lex.sm, pp->lex.tok.range.start, "invalid line directive: expected integer");
    goto skip;
  }

  if (pp->lex.tok.flags & TOKEN_FLAG_FLOATING) {
    SourceMgr_reportError(
        pp->lex.sm, pp->lex.tok.range.start, "invalid line directive: expected integer");
    goto skip;
  }

  // Get the line number.
  ParsedInt lineNo;
  if (!parseHostInt(pp->lex.sm, pp->lex.tok.range, &lineNo))
    goto skip;

  PPLex_next(&pp->lex);
  skipWS(pp);

  // Get the optional filename.
  const UniqString *str = NULL;
  if (!IS_AT_EOL(pp)) {
    if (pp->lex.tok.kind != TOK_STRING) {
      SourceMgr_reportError(
          pp->lex.sm, pp->lex.tok.range.start, "invalid filename in line directive");
      goto skip;
    }
    if (!PP_parseStringLiteral(pp, pp->lex.tok.range, pp->lex.tok.flags, &str)) {
      // Ignore directives with errors.
      goto skip;
    }
    PPLex_next(&pp->lex);
  }

  skipWS(pp);

  if (!IS_AT_EOL(pp)) {
    if (gccLineMarker) {
      SourceMgr_reportError(
          pp->lex.sm, pp->lex.tok.range.start, "extra tokens at end of line marker directive");
      goto skip;
    } else {
      // Additional tokens are ignored with a warning.
      SourceMgr_reportWarning(
          pp->lex.sm,
          pp->lex.tok.range.start,
          WARN_EXTRA_TOKENS,
          "extra tokens at end of line directive");
      PPLex_skipPastEOL(&pp->lex);
    }
  }

  PPLex_appendLogicalLineMapping(&pp->lex, hostmax_to_size_t(lineNo.value), str);
  return;

skip:
  PPLex_skipPastEOL(&pp->lex);
}

static void processDefineDirective(PP *pp) {
  assert(pp->lex.tok.kind == TOK_IDENT && MATCH_IDENT(pp, "define", 6));
  PPLex_next(&pp->lex);
  skipWS(pp);
  if (pp->lex.tok.kind != TOK_IDENT) {
    SourceMgr_reportError(pp->lex.sm, pp->lex.tok.range.start, "macro name must be an identifier");
    PPLex_skipPastEOL(&pp->lex);
    return;
  }
}

bool PP_scanLine(PP *pp) {
  PPLex_next(&pp->lex);
  if (pp->lex.tok.kind == TOK_EOF)
    return false;

  skipWS(pp);

  // A directive?
  if (pp->lex.tok.kind == TOK_POUND) {
    PPLex_next(&pp->lex);
    skipWS(pp);

    if (IS_AT_EOL(pp)) {
      // Null directive - do nothing.
      return true;
    } else if (pp->lex.tok.kind == TOK_NUMBER) {
      processLineDirective(pp, true);
      return true;
    } else if (pp->lex.tok.kind == TOK_IDENT) {
      if (MATCH_IDENT(pp, "include", 7)) {
      } else if (MATCH_IDENT(pp, "define", 6)) {
        processDefineDirective(pp);
      } else if (MATCH_IDENT(pp, "undef", 5)) {
      } else if (MATCH_IDENT(pp, "line", 4)) {
        PPLex_next(&pp->lex);
        skipWS(pp);
        processLineDirective(pp, false);
        return true;
      } else if (MATCH_IDENT(pp, "error", 5)) {
      } else if (MATCH_IDENT(pp, "pragma", 6)) {
      }
    }
    SourceMgr_reportError(pp->lex.sm, pp->lex.tok.range.start, "invalid preprocessing directive");
    PPLex_skipPastEOL(&pp->lex);
    return true;
  }

  while (!IS_AT_EOL(pp)) {
    // Parse some tokens just to generate errors for testing.
    if (pp->lex.tok.kind == TOK_STRING) {
      StringBuffer strBuf;
      StringBuffer_init(&strBuf);
      parseCString(pp->lex.sm, pp->lex.tok.range, false, &strBuf);
      StringBuffer_done(&strBuf);
    } else if (pp->lex.tok.kind == TOK_NUMBER) {
      if (pp->lex.tok.flags & TOKEN_FLAG_FLOATING) {
        ParsedFloat num;
        parseHostFloat(pp->lex.sm, pp->lex.tok.range, &num);
      } else {
        ParsedInt num;
        parseHostInt(pp->lex.sm, pp->lex.tok.range, &num);
      }
    }

    PPLex_next(&pp->lex);
  }
  return true;
}
