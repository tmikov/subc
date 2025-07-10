#include "PP.h"

#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"

#define IS_AT_EOL(pp) ((pp)->lex.tok.kind == TOK_EOL || (pp)->lex.tok.kind == TOK_EOF)

#define MATCH_IDENT(pp, name) (pp->lex.tok.u.ident == pp->name)

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st) {
  PPLex_init(&pp->lex, alloc, sm, identTable);
  assert(st != NULL && "StringTable cannot be NULL");
  pp->st = st;

  VarSizeVector_initCapacity(&pp->allReplacements, sizeof(Token), 128);
  FixedSizePool_init(&pp->macroPool, sizeof(PPMacro), 32);
  UintptrVoidTable_initWithCapacity(&pp->macroMap, NULL, 32);
  UintptrVoidTable_initWithCapacity(&pp->macroParams, NULL, 16);

  pp->lineStarted = false;
  memset(&pp->tokenWhitespace, 0, sizeof(pp->tokenWhitespace));

#define PP_KW(name, str) \
  pp->name = StringTable_getString(identTable, (StringRef){.data = str, .length = sizeof(str) - 1});
#include "pp-kw.def"
}

void PP_done(PP *pp) {
  UintptrVoidTable_done(&pp->macroParams);
  UintptrVoidTable_done(&pp->macroMap);
  FixedSizePool_done(&pp->macroPool);
  VarSizeVector_done(&pp->allReplacements);
  PPLex_done(&pp->lex);
  memset(pp, 0, sizeof(PP));
}

/// Parse a string literal from the given range and intern it.
static bool
PP_internStringLiteral(PP *pp, SMRange range, uint8_t tokFlags, const UniqString **out) {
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
    if (!PP_internStringLiteral(pp, pp->lex.tok.range, pp->lex.tok.flags, &str)) {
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

static bool parseMacroParameterList(PP *pp, PPMacro *minfo) {
  assert(pp->lex.tok.kind == TOK_LPAREN);
  minfo->paramCount = 0;
  minfo->variadic = false;

  UintptrVoidTable_clear(&pp->macroParams);

  PPLex_next(&pp->lex);
  skipWS(pp);
  if (pp->lex.tok.kind == TOK_RPAREN) {
    PPLex_next(&pp->lex);
    return true;
  }

  for (;;) {
    if (pp->lex.tok.kind == TOK_IDENT) {
      bool inserted;
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_insertKey(&pp->macroParams, (uintptr_t)pp->lex.tok.u.ident, &inserted);
      if (!inserted) {
        SourceMgr_reportError(
            pp->lex.sm,
            pp->lex.tok.range.start,
            "duplicated macro parameter name '%s'",
            pp->lex.tok.u.ident->data);
        goto skip;
      }
      entry->value = (void *)(uintptr_t)minfo->paramCount++;
      PPLex_next(&pp->lex);
      skipWS(pp);
    } else if (pp->lex.tok.kind == TOK_DOTDOTDOT) {
      minfo->variadic = true;
      PPLex_next(&pp->lex);
      skipWS(pp);
      if (pp->lex.tok.kind == TOK_RPAREN) {
        PPLex_next(&pp->lex);
        break;
      } else {
        SourceMgr_reportError(
            pp->lex.sm,
            pp->lex.tok.range.start,
            "expected ')' after '...' in macro parameter list");
        goto skip;
      }
    } else {
      SourceMgr_reportError(
          pp->lex.sm,
          pp->lex.tok.range.start,
          "expected identifier or '...' in macro parameter list");
      goto skip;
    }

    if (pp->lex.tok.kind == TOK_COMMA) {
      PPLex_next(&pp->lex);
      skipWS(pp);
    } else if (pp->lex.tok.kind == TOK_RPAREN) {
      PPLex_next(&pp->lex);
      break;
    } else {
      SourceMgr_reportError(
          pp->lex.sm, pp->lex.tok.range.start, "expected ',' or ')' in macro parameter list");
      goto skip;
    }
  }

  return true;

skip:
  PPLex_skipPastEOL(&pp->lex);
  return false;
}

static bool collectReplacementList(PP *pp, PPMacro *minfo) {
  const bool funcLike = minfo->funcLike;
  minfo->startReplIndex = pp->allReplacements.size;
  minfo->endReplIndex = 0;

  skipWS(pp);

  if (pp->lex.tok.kind == TOK_POUNDPOUND) {
    SourceMgr_reportError(
        pp->lex.sm, pp->lex.tok.range.start, "'##' cannot appear at start of macro expansion");
    PPLex_skipPastEOL(&pp->lex);
    goto fail;
  }

  while (!IS_AT_EOL(pp)) {
    // Copy the current token to the vector.
    Token *tok = VarSizeVector_pushBack(&pp->allReplacements);
    *tok = pp->lex.tok;

    if (funcLike && tok->kind == TOK_IDENT) {
      // Replace macro parameters with TOK_PP_MACRO_PARAM.
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_find(&pp->macroParams, (uintptr_t)tok->u.ident);
      if (entry) {
        tok->kind = TOK_PP_MACRO_PARAM;
        tok->u.ppParamIndex = (size_t)entry->value;
      } else if (tok->u.ident == pp->pp_va_args) {
        // Handle __VA_ARGS__.
        if (minfo->variadic) {
          tok->kind = TOK_PP_MACRO_VA_ARGS;
          tok->u.ppParamIndex = minfo->paramCount;
        } else {
          SourceMgr_reportWarning(
              pp->lex.sm,
              tok->range.start,
              WARN_NONE,
              "'__VA_ARGS__' is not allowed in non-variadic macros");
        }
      }
    } else if (tok->kind == TOK_POUNDPOUND) {
      // '##' in a replacement list is special, different from "normal" '##'
      tok->kind = TOK_PP_POUNDPOUND;
    }

    PPLex_next(&pp->lex);
  }

  // Trim trailing whitespace.
  if (pp->allReplacements.size > minfo->startReplIndex &&
      ((Token *)VarSizeVector_back(&pp->allReplacements))->kind == TOK_WHITESPACE)
    VarSizeVector_popBack(&pp->allReplacements);

  // '##' at the end of a macro expansion is not allowed.
  if (pp->allReplacements.size > minfo->startReplIndex) {
    Token *last = VarSizeVector_back(&pp->allReplacements);
    if (last->kind == TOK_PP_POUNDPOUND) {
      SourceMgr_reportError(
          pp->lex.sm, last->range.start, "'##' cannot appear at end of macro expansion");
      goto fail;
    }
  }

  minfo->endReplIndex = pp->allReplacements.size;
  return true;

fail:
  // Pop the new elements that were added
  VarSizeVector_resize(&pp->allReplacements, minfo->startReplIndex, NULL);
  return false;
}

/// Compare two macros for equality. They must have the same number of parameters, the same
/// replacement lists, except any whitespace is equal to any other whitespace.
static bool equalMacros(PP *pp, const PPMacro *a, const PPMacro *b) {
  if (a->funcLike != b->funcLike)
    return false;
  if (a->variadic != b->variadic)
    return false;
  if (a->paramCount != b->paramCount)
    return false;
  if (a->endReplIndex - a->startReplIndex != b->endReplIndex - b->startReplIndex)
    return false;

  // Compare the replacement lists.
  for (size_t i = a->startReplIndex, j = b->startReplIndex; i < a->endReplIndex; ++i, ++j) {
    const Token *tokA = VarSizeVector_at(&pp->allReplacements, i);
    const Token *tokB = VarSizeVector_at(&pp->allReplacements, j);

    if (tokA->kind != tokB->kind)
      return false;
    // Any whitespace is equivalent to any other whitespace, so we ignore it.
    if (tokA->kind == TOK_WHITESPACE)
      continue;
    // Macro parameters indexes must match.
    if (tokA->kind == TOK_PP_MACRO_PARAM || tokA->kind == TOK_PP_MACRO_VA_ARGS) {
      if (tokA->u.ppParamIndex != tokB->u.ppParamIndex)
        return false;
    }
    if (SMRange_size(tokA->range) != SMRange_size(tokB->range))
      return false;

    // The text must match.
    if (memcmp(tokA->range.start, tokB->range.start, SMRange_size(tokA->range)) != 0)
      return false;
  }

  return true;
}

/// Define a macro in the preprocessor, issuing a warning if it is redefined with a different
/// kind, number of parameters or replacement list.
static void defineMacro(PP *pp, UniqString *name, PPMacro *minfo) {
  PPMacro *savedMacro;
  bool inserted;
  UintptrVoidTableEntry *entry =
      UintptrVoidTable_insertKey(&pp->macroMap, (uintptr_t)name, &inserted);
  if (!inserted) {
    savedMacro = entry->value;
    if (!equalMacros(pp, savedMacro, minfo)) {
      StringBuffer msgBuf;
      StringBuffer_init(&msgBuf);
      StringBuffer_sprintf(&msgBuf, "'%s' macro redefined", name->data);

      SourceMgr_reportDiagnostic(
          pp->lex.sm,
          &(DiagnosticInfo){
              .kind = DIAG_KIND_WARNING,
              .primaryLoc = minfo->nameLoc,
              .message = msgBuf.data,
              .secondaryLocs[0] =
                  {.loc = savedMacro->nameLoc, .message = "previous definition is here"},
              .secondaryCount = 1,
          });

      StringBuffer_done(&msgBuf);
    }
  } else {
    savedMacro = FixedSizePool_alloc(&pp->macroPool);
  }

  *savedMacro = *minfo;
  entry->value = savedMacro;
}

static void functionLikeMacro(PP *pp, const Token *identTok) {
  assert(pp->lex.tok.kind == TOK_LPAREN);

  PPMacro minfo = {.funcLike = true, .nameLoc = identTok->range.start};
  if (!parseMacroParameterList(pp, &minfo))
    return;

  if (!collectReplacementList(pp, &minfo))
    goto done;

  // Validate that '#' is always followed by a macro parameter.
  for (Token *tok = VarSizeVector_at(&pp->allReplacements, minfo.startReplIndex),
             *end = VarSizeVector_atEnd(&pp->allReplacements, minfo.endReplIndex);
       tok != end;
       ++tok) {
    if (tok->kind != TOK_POUND)
      continue;
    Token *next = tok + 1;
    if (next != end && next->kind == TOK_WHITESPACE)
      ++next;
    if (next != end && (next->kind == TOK_PP_MACRO_VA_ARGS || next->kind == TOK_PP_MACRO_PARAM)) {
      tok = next;
      continue;
    }

    SourceMgr_reportErrorWithRange(
        pp->lex.sm,
        (SMRange){
            .start = tok->range.start, .end = next != end ? next->range.start : tok->range.end},
        "'#' must be followed by a macro parameter");
    goto done;
  }

  defineMacro(pp, identTok->u.ident, &minfo);

done:;
}

static void objectLikeMacro(PP *pp, const Token *identTok) {
  if (!IS_AT_EOL(pp) && pp->lex.tok.kind != TOK_WHITESPACE) {
    SourceMgr_reportWarning(
        pp->lex.sm,
        pp->lex.tok.range.start,
        WARN_OBJMACRO_NO_SPACE,
        "ISO C99 requires whitespace after the macro name");
  }

  PPMacro minfo = {.funcLike = false, .nameLoc = identTok->range.start};
  if (!collectReplacementList(pp, &minfo))
    goto done;

  defineMacro(pp, identTok->u.ident, &minfo);
done:;
}

static void processDefineDirective(PP *pp) {
  assert(pp->lex.tok.kind == TOK_IDENT && MATCH_IDENT(pp, pp_define));

  PPLex_next(&pp->lex);
  skipWS(pp);
  if (pp->lex.tok.kind != TOK_IDENT) {
    SourceMgr_reportError(pp->lex.sm, pp->lex.tok.range.start, "macro name must be an identifier");
    PPLex_skipPastEOL(&pp->lex);
    return;
  }

  Token identTok = pp->lex.tok;

  PPLex_next(&pp->lex);
  if (pp->lex.tok.kind == TOK_LPAREN)
    functionLikeMacro(pp, &identTok);
  else
    objectLikeMacro(pp, &identTok);
}

void PP_start(PP *pp, SourceBuffer *sb) {
  PPLex_startBuffer(&pp->lex, sb);
  pp->lineStarted = false;
  memset(&pp->tokenWhitespace, 0, sizeof(pp->tokenWhitespace));
}

void PP_stop(PP *pp) {
  PPLex_stopBuffer(&pp->lex);
  pp->lineStarted = false;
  memset(&pp->tokenWhitespace, 0, sizeof(pp->tokenWhitespace));
}

static void PP_processDirective(PP *pp) {
  assert(pp->lex.tok.kind == TOK_POUND);

  PPLex_next(&pp->lex);
  skipWS(pp);

  if (IS_AT_EOL(pp)) {
    // Null directive - do nothing.
    return;
  } else if (pp->lex.tok.kind == TOK_NUMBER) {
    processLineDirective(pp, true);
    return;
  } else if (pp->lex.tok.kind == TOK_IDENT) {
    if (MATCH_IDENT(pp, pp_include)) {
    } else if (MATCH_IDENT(pp, pp_define)) {
      processDefineDirective(pp);
      return;
    } else if (MATCH_IDENT(pp, pp_undef)) {
    } else if (MATCH_IDENT(pp, pp_line)) {
      PPLex_next(&pp->lex);
      skipWS(pp);
      processLineDirective(pp, false);
      return;
    } else if (MATCH_IDENT(pp, pp_error)) {
    } else if (MATCH_IDENT(pp, pp_pragma)) {
    }
  }
  SourceMgr_reportError(pp->lex.sm, pp->lex.tok.range.start, "invalid preprocessing directive");
  PPLex_skipPastEOL(&pp->lex);
}

const Token *PP_next(PP *pp) {
  while (!pp->lineStarted) {
    // Keep lineStarted as false for now.

    PPLex_next(&pp->lex);
    if (pp->lex.tok.kind == TOK_EOF)
      return &pp->lex.tok;

    pp->tokenWhitespace.kind = TOK_INVALID;
    // Skip the whitespace, but record it.
    if (pp->lex.tok.kind == TOK_WHITESPACE) {
      pp->tokenWhitespace = pp->lex.tok;
      PPLex_next(&pp->lex);
    }

    // A directive?
    if (pp->lex.tok.kind == TOK_POUND)
      PP_processDirective(pp);
    else if (pp->lex.tok.kind == TOK_EOF)
      return &pp->lex.tok;
    else if (pp->lex.tok.kind != TOK_EOL) {
      pp->lineStarted = true;

      // If the line started with whitespace, we need to return it.
      if (pp->tokenWhitespace.kind != TOK_INVALID)
        return &pp->tokenWhitespace;

      return &pp->lex.tok;
    }

    // If we reached here, it means we have a new line. Keep looping.
  }

  // If the whitespace token was set, we returned when we already had the next token in
  // the lexer.
  if (UNLIKELY(pp->tokenWhitespace.kind != TOK_INVALID))
    pp->tokenWhitespace.kind = TOK_INVALID;
  else
    PPLex_next(&pp->lex);

  if (IS_AT_EOL(pp))
    pp->lineStarted = false;

  return &pp->lex.tok;
}
