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

  PPLex_start(&pp->lex, sb);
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

  if (!hasError) {
    if (!(tokFlags & TOKEN_FLAG_HAS_ESCAPE)) {
      // No escape sequences, just use the string as is.
      ++key.start;
      --key.end;
    } else {
      hasError = parseCString(pp->lex.sm, key, false, &strBuf);
    }
  } else {
    // Use erroneous strings literally without parsing them.
    // Skip the opening quote.
    if (key.start < key.end && *key.start == '"')
      ++key.start;
    // Skip the closing quote.
    if (key.end > key.start && *(key.end - 1) == '"')
      --key.end;
  }

  *out = StringTable_getString(pp->st, (StringRef){.data = strBuf.data, .length = strBuf.length});
  StringBuffer_done(&strBuf);
  return !hasError;
}

static inline void skipWS(PP *pp) {
  if (pp->lex.tok.kind == TOK_WHITESPACE)
    PPLex_next(&pp->lex);
}

static void processLineMarkerDirective(PP *pp) {
  assert(pp->lex.tok.kind == TOK_NUMBER);

  // If the token is already marked as an error, we don't need to process it further.
  if (pp->lex.tok.flags & TOKEN_FLAG_ERROR)
    goto skip;
  if (pp->lex.tok.flags & TOKEN_FLAG_FLOATING) {
    SourceMgr_reportError(
        pp->lex.sm, pp->lex.tok.range.start, "invalid line marker directive: expected integer");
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
          pp->lex.sm, pp->lex.tok.range.start, "invalid filename in line marker directive");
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
    SourceMgr_reportError(
        pp->lex.sm, pp->lex.tok.range.start, "extra tokens at end of line marker directive");
    goto skip;
    // // Additional tokens are ignored with a warning.
    // SourceMgr_reportWarning(pp->lex.sm, pp->lex.tok.range.start, WARN_EXTRA_TOKENS,
    //   "extra tokens at end of line directive");
    // do
    //   PPLex_next(&pp->lex);
    // while (!IS_AT_EOL(pp));
  }

skip:
  PPLex_skipPastEOL(&pp->lex);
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
      processLineMarkerDirective(pp);
      return true;
    } else if (pp->lex.tok.kind == TOK_IDENT) {
      if (MATCH_IDENT(pp, "include", 7)) {
      } else if (MATCH_IDENT(pp, "define", 6)) {
      } else if (MATCH_IDENT(pp, "undef", 5)) {
      } else if (MATCH_IDENT(pp, "line", 4)) {
      } else if (MATCH_IDENT(pp, "error", 5)) {
      } else if (MATCH_IDENT(pp, "pragma", 6)) {
      }
    }
    SourceMgr_reportError(pp->lex.sm, pp->lex.tok.range.start, "invalid preprocessing directive");
    PPLex_skipPastEOL(&pp->lex);
    return true;
  }

  while (!IS_AT_EOL(pp)) {
    PPLex_next(&pp->lex);
  }
  return true;
}
