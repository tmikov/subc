#include "PP.h"

#include "CompilerSupport.h"
#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"

#include <stdlib.h>

#define IS_AT_EOL(pp) ((pp)->lex.tok.kind == TOK_EOL || (pp)->lex.tok.kind == TOK_EOF)

#define MATCH_IDENT(pp, name) (pp->curTok->u.ident == pp->name)

static void functionLikeNextArg(PP *pp);

static void PPExpansionFrame_init(PPExpansionFrame *frame, PPFrameKind kind) {
  memset(frame, 0, sizeof(*frame));
  frame->kind = kind;
  if (kind == PP_FRAME_FUNC_MACRO) {
    VarSizeVector_initInline(
        &frame->func.tokens,
        sizeof(Token),
        &frame->func._tokens_inlineStorage,
        COUNT_OF(frame->func._tokens_inlineStorage));
    VarSizeVector_initInline(
        &frame->func.args,
        sizeof(size_t),
        &frame->func._args_inlineStorage,
        COUNT_OF(frame->func._args_inlineStorage));
    VarSizeVector_initInline(
        &frame->func.expandedArgs,
        sizeof(size_t),
        &frame->func._expandedArgs_inlineStorage,
        COUNT_OF(frame->func._expandedArgs_inlineStorage));
  }
}

static void PPExpansionFrame_done(PPExpansionFrame *frame) {
  if (frame->kind == PP_FRAME_FUNC_MACRO) {
    VarSizeVector_done(&frame->func.expandedArgs);
    VarSizeVector_done(&frame->func.args);
    VarSizeVector_done(&frame->func.tokens);
  }
}

static PPExpansionFrame *PP_newFrame(PP *pp, PPFrameKind kind, SMLoc invocationLoc) {
  PPExpansionFrame *frame = FixedSizePool_zalloc(&pp->framePool_);
  PPExpansionFrame_init(frame, kind);
  frame->invocationLoc = invocationLoc;
  return frame;
}

static void PP_freeFrame(PP *pp, PPExpansionFrame *frame) {
  PPExpansionFrame_done(frame);
  FixedSizePool_free(&pp->framePool_, frame);
}

static PPExpansionFrame *PP_pushFrame(PP *pp, PPExpansionFrame *frame) {
  frame->parent = pp->curFrame_;
  if (frame->kind == PP_FRAME_ARG) {
    frame->arg.prevArgFrame = pp->curArgFrame_;
    pp->curArgFrame_ = frame;
  } else if (frame->kind != PP_FRAME_SOURCE) {
    assert(frame->invocationLoc && "Invocation location must be set for macro frames");
    if (!pp->outerMacroFrame_) {
      pp->outerMacroFrame_ = frame;
      pp->outerMacroInvocation_ = frame->invocationLoc;
    }
  }
  return pp->curFrame_ = frame;
}

static PPExpansionFrame *PP_pushNewFrame(PP *pp, PPFrameKind kind, SMLoc invocationLoc) {
  PPExpansionFrame *frame = PP_newFrame(pp, kind, invocationLoc);
  return PP_pushFrame(pp, frame);
}

static void PP_popFrame(PP *pp) {
  PPExpansionFrame *frame = pp->curFrame_;
  if (frame->kind == PP_FRAME_ARG) {
    pp->curArgFrame_ = frame->arg.prevArgFrame;
  } else if (frame->kind != PP_FRAME_SOURCE) {
    // If we are popping a macro frame, we must clear the outer macro frame if it matches.
    if (pp->outerMacroFrame_ == frame) {
      pp->outerMacroFrame_ = NULL;
      pp->outerMacroInvocation_ = NULL;
    }
  }
  pp->curFrame_ = frame->parent;

  PP_freeFrame(pp, frame);
}

/// Push a lookahead token in current expansion frame.
static void pushLookahead(PP *pp, const Token *tok, unsigned *pushCount) {
  // We must always leave one extra space for the just consumed head.
  assert(pp->laCount + *pushCount < PP_LOOKAHEAD_SIZE - 1);

  pp->laBuf[(pp->laHead + pp->laCount + *pushCount) & (PP_LOOKAHEAD_SIZE - 1)] = *tok;
  ++*pushCount;
}

static void commitLookahead(PP *pp, unsigned pushCount) {
  assert(pp->laCount + pushCount < PP_LOOKAHEAD_SIZE - 1);
  pp->laCount += pushCount;
}

static const Token *consumeLookahead(PP *pp) {
  assert(pp->laCount && "Lookahead must not be empty");
  --pp->laCount;
  const Token *tok = &pp->laBuf[pp->laHead];
  pp->laHead = (pp->laHead + 1) & (PP_LOOKAHEAD_SIZE - 1);
  return pp->curTok = tok;
}

static const Token *nextToken(PP *pp) {
  // Exhaust the lookahead first.
  if (pp->laCount)
    return consumeLookahead(pp);

tryNextToken:;
  PPExpansionFrame *frame = pp->curFrame_;

  const Token *tok;
  switch (frame->kind) {
  case PP_FRAME_SOURCE:
    PPLex_next(&pp->lex);
    tok = &pp->lex.tok;
    break;

  case PP_FRAME_OBJ_MACRO:
    if (frame->obj.curTokenIndex < frame->obj.endTokenIndex) {
      frame->tokenCopy =
          *(const Token *)VarSizeVector_at(&pp->allReplacements_, frame->obj.curTokenIndex++);
      frame->tokenCopy.macroInvocation = pp->outerMacroInvocation_;
      tok = &frame->tokenCopy;
    } else {
      frame->obj.macro->beingExpanded = false;
      PP_popFrame(pp);
      goto tryNextToken;
    }
    break;

  case PP_FRAME_FUNC_MACRO:
    if (frame->func.curTokenIndex < frame->func.endTokenIndex) {
      frame->tokenCopy =
          *(const Token *)VarSizeVector_at(&frame->func.tokens, frame->func.curTokenIndex++);
      frame->tokenCopy.macroInvocation = pp->outerMacroInvocation_;
      tok = &frame->tokenCopy;
    } else {
      frame->func.macro->beingExpanded = false;
      PP_popFrame(pp);
      goto tryNextToken;
    }
    break;

  case PP_FRAME_ARG:
    if (frame->arg.curTokenIndex < frame->arg.endTokenIndex) {
      tok = VarSizeVector_at(&frame->parent->func.tokens, frame->arg.curTokenIndex++);
    } else {
      functionLikeNextArg(pp);
      goto tryNextToken;
    }
    break;

  default:
    abort();
  }

  return pp->curTok = tok;
}

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st) {
  PPLex_init(&pp->lex, alloc, sm, identTable);
  assert(st != NULL && "StringTable cannot be NULL");
  pp->st = st;

  pp->curTok = NULL;
  pp->curFrame_ = NULL;
  pp->curArgFrame_ = NULL;
  pp->outerMacroFrame_ = NULL;
  pp->outerMacroInvocation_ = NULL;

  FixedSizePool_init(&pp->framePool_, sizeof(PPExpansionFrame), 8);
  VarSizeVector_initCapacity(&pp->allReplacements_, sizeof(Token), 128);
  FixedSizePool_init(&pp->macroPool_, sizeof(PPMacro), 32);
  UintptrVoidTable_initWithCapacity(&pp->macroMap_, NULL, 32);
  UintptrVoidTable_initWithCapacity(&pp->macroParams_, NULL, 16);

  pp->lineStarted_ = false;
  pp->laHead = 0;
  pp->laCount = 0;

#define PP_KW(name, str) \
  pp->name = StringTable_getString(identTable, (StringRef){.data = str, .length = sizeof(str) - 1});
#include "pp-kw.def"
}

void PP_done(PP *pp) {
  UintptrVoidTable_done(&pp->macroParams_);
  UintptrVoidTable_done(&pp->macroMap_);
  FixedSizePool_done(&pp->macroPool_);
  VarSizeVector_done(&pp->allReplacements_);
  FixedSizePool_done(&pp->framePool_);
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
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex), range.start, "wide string literals are not supported");
    }
    // Treat as a regular string literal: skip the L.
    ++key.start;
  }

  assert(*key.start == '"' && "String literal must start with a quote");
  assert(
      (hasError || (key.end > key.start && *(key.end - 1) == '"')) &&
      "Valid string literal must end with a quote");

  if (!hasError) {
    if (!(tokFlags & TOKEN_FLAG_HAS_ESCAPE)) {
      // No escape sequences or errors, just use the string as is.
      ++key.start;
      --key.end;
    } else {
      // If there are escape sequences, parse the string to decode the escapes and report
      // the errors.
      hasError = !parseCString(PPLex_getSourceMgr(&pp->lex), key, false, &strBuf);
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

static inline const Token *skipUnexpandedWS(PP *pp) {
  if (pp->curTok->kind == TOK_WHITESPACE)
    return nextToken(pp);
  else
    return pp->curTok;
}

static void processLineDirective(PP *pp, bool gccLineMarker) {
  if (pp->curTok->kind != TOK_NUMBER) {
    SourceMgr_reportError(
        PPLex_getSourceMgr(&pp->lex),
        pp->curTok->range.start,
        "invalid line directive: expected integer");
    goto skip;
  }

  if (pp->curTok->flags & TOKEN_FLAG_FLOATING) {
    SourceMgr_reportError(
        PPLex_getSourceMgr(&pp->lex),
        pp->curTok->range.start,
        "invalid line directive: expected integer");
    goto skip;
  }

  // Get the line number.
  ParsedInt lineNo;
  if (!parseHostInt(PPLex_getSourceMgr(&pp->lex), pp->curTok->range, &lineNo))
    goto skip;

  nextToken(pp);
  skipUnexpandedWS(pp);

  // Get the optional filename.
  const UniqString *str = NULL;
  if (!IS_AT_EOL(pp)) {
    if (pp->curTok->kind != TOK_STRING) {
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex),
          pp->curTok->range.start,
          "invalid filename in line directive");
      goto skip;
    }
    if (!PP_internStringLiteral(pp, pp->curTok->range, pp->curTok->flags, &str)) {
      // Ignore directives with errors.
      goto skip;
    }
    nextToken(pp);
  }

  skipUnexpandedWS(pp);

  if (!IS_AT_EOL(pp)) {
    if (gccLineMarker) {
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex),
          pp->curTok->range.start,
          "extra tokens at end of line marker directive");
      goto skip;
    } else {
      // Additional tokens are ignored with a warning.
      SourceMgr_reportWarning(
          PPLex_getSourceMgr(&pp->lex),
          pp->curTok->range.start,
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
  assert(pp->curTok->kind == TOK_LPAREN);
  minfo->paramCount = 0;
  minfo->variadic = false;

  UintptrVoidTable_clear(&pp->macroParams_);

  nextToken(pp);
  skipUnexpandedWS(pp);
  if (pp->curTok->kind == TOK_RPAREN) {
    nextToken(pp);
    return true;
  }

  for (;;) {
    if (pp->curTok->kind == TOK_IDENT) {
      bool inserted;
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_insertKey(&pp->macroParams_, (uintptr_t)pp->curTok->u.ident, &inserted);
      if (!inserted) {
        SourceMgr_reportError(
            PPLex_getSourceMgr(&pp->lex),
            pp->curTok->range.start,
            "duplicated macro parameter name '%s'",
            pp->curTok->u.ident->data);
        goto skip;
      }
      entry->value = (void *)(uintptr_t)minfo->paramCount++;
      nextToken(pp);
      skipUnexpandedWS(pp);
    } else if (pp->curTok->kind == TOK_DOTDOTDOT) {
      minfo->variadic = true;
      nextToken(pp);
      skipUnexpandedWS(pp);
      if (pp->curTok->kind == TOK_RPAREN) {
        nextToken(pp);
        break;
      } else {
        SourceMgr_reportError(
            PPLex_getSourceMgr(&pp->lex),
            pp->curTok->range.start,
            "expected ')' after '...' in macro parameter list");
        goto skip;
      }
    } else {
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex),
          pp->curTok->range.start,
          "expected identifier or '...' in macro parameter list");
      goto skip;
    }

    if (pp->curTok->kind == TOK_COMMA) {
      nextToken(pp);
      skipUnexpandedWS(pp);
    } else if (pp->curTok->kind == TOK_RPAREN) {
      nextToken(pp);
      break;
    } else {
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex),
          pp->curTok->range.start,
          "expected ',' or ')' in macro parameter list");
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
  minfo->startReplIndex = pp->allReplacements_.size;
  minfo->endReplIndex = 0;

  skipUnexpandedWS(pp);

  if (pp->curTok->kind == TOK_POUNDPOUND) {
    SourceMgr_reportError(
        PPLex_getSourceMgr(&pp->lex),
        pp->curTok->range.start,
        "'##' cannot appear at start of macro expansion");
    PPLex_skipPastEOL(&pp->lex);
    goto fail;
  }

  while (!IS_AT_EOL(pp)) {
    // Copy the current token to the vector.
    Token *tok = VarSizeVector_pushBack(&pp->allReplacements_);
    *tok = *pp->curTok;

    if (funcLike && tok->kind == TOK_IDENT) {
      // Replace macro parameters with TOK_PP_MACRO_PARAM.
      UintptrVoidTableEntry *entry =
          UintptrVoidTable_find(&pp->macroParams_, (uintptr_t)tok->u.ident);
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
              PPLex_getSourceMgr(&pp->lex),
              tok->range.start,
              WARN_NONE,
              "'__VA_ARGS__' is not allowed in non-variadic macros");
        }
      }
    } else if (tok->kind == TOK_POUNDPOUND) {
      // '##' in a replacement list is special, different from "normal" '##'
      tok->kind = TOK_PP_POUNDPOUND;
    }

    nextToken(pp);
  }

  // Trim trailing whitespace.
  if (pp->allReplacements_.size > minfo->startReplIndex &&
      ((Token *)VarSizeVector_back(&pp->allReplacements_))->kind == TOK_WHITESPACE)
    VarSizeVector_popBack(&pp->allReplacements_);

  // '##' at the end of a macro expansion is not allowed.
  if (pp->allReplacements_.size > minfo->startReplIndex) {
    Token *last = VarSizeVector_back(&pp->allReplacements_);
    if (last->kind == TOK_PP_POUNDPOUND) {
      SourceMgr_reportError(
          PPLex_getSourceMgr(&pp->lex),
          last->range.start,
          "'##' cannot appear at end of macro expansion");
      goto fail;
    }
  }

  minfo->endReplIndex = pp->allReplacements_.size;
  return true;

fail:
  // Pop the new elements that were added
  VarSizeVector_resize(&pp->allReplacements_, minfo->startReplIndex, NULL);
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
    const Token *tokA = VarSizeVector_at(&pp->allReplacements_, i);
    const Token *tokB = VarSizeVector_at(&pp->allReplacements_, j);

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
      UintptrVoidTable_insertKey(&pp->macroMap_, (uintptr_t)name, &inserted);
  if (!inserted) {
    savedMacro = entry->value;
    if (!equalMacros(pp, savedMacro, minfo)) {
      StringBuffer msgBuf;
      StringBuffer_init(&msgBuf);
      StringBuffer_sprintf(&msgBuf, "'%s' macro redefined", name->data);

      DiagnosticInfo info = {
          .kind = DIAG_KIND_WARNING,
          .primaryLoc = minfo->nameLoc,
          .message = msgBuf.data,
      };
      DiagnosticInfo_addSecondaryLoc(&info, savedMacro->nameLoc, "previous definition is here");
      SourceMgr_reportDiagnostic(PPLex_getSourceMgr(&pp->lex), &info);

      StringBuffer_done(&msgBuf);
    }
  } else {
    savedMacro = FixedSizePool_alloc(&pp->macroPool_);
  }

  *savedMacro = *minfo;
  entry->value = savedMacro;
}

static void functionLikeMacro(PP *pp, const Token *identTok) {
  assert(pp->curTok->kind == TOK_LPAREN);

  PPMacro minfo = {.funcLike = true, .name = identTok->u.ident, .nameLoc = identTok->range.start};
  if (!parseMacroParameterList(pp, &minfo))
    return;

  if (!collectReplacementList(pp, &minfo))
    goto done;

  // Validate that '#' is always followed by a macro parameter.
  for (Token *tok = VarSizeVector_at(&pp->allReplacements_, minfo.startReplIndex),
             *end = VarSizeVector_atEnd(&pp->allReplacements_, minfo.endReplIndex);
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
        PPLex_getSourceMgr(&pp->lex),
        (SMRange){
            .start = tok->range.start, .end = next != end ? next->range.start : tok->range.end},
        "'#' must be followed by a macro parameter");
    goto done;
  }

  defineMacro(pp, identTok->u.ident, &minfo);

done:;
}

static void objectLikeMacro(PP *pp, const Token *identTok) {
  if (!IS_AT_EOL(pp) && pp->curTok->kind != TOK_WHITESPACE) {
    SourceMgr_reportWarning(
        PPLex_getSourceMgr(&pp->lex),
        pp->curTok->range.start,
        WARN_OBJMACRO_NO_SPACE,
        "ISO C99 requires whitespace after the macro name");
  }

  PPMacro minfo = {.funcLike = false, .name = identTok->u.ident, .nameLoc = identTok->range.start};
  if (!collectReplacementList(pp, &minfo))
    goto done;

  defineMacro(pp, identTok->u.ident, &minfo);
done:;
}

static void processDefineDirective(PP *pp) {
  assert(pp->curTok->kind == TOK_IDENT && MATCH_IDENT(pp, pp_define));

  nextToken(pp);
  skipUnexpandedWS(pp);
  if (pp->curTok->kind != TOK_IDENT) {
    SourceMgr_reportError(
        PPLex_getSourceMgr(&pp->lex), pp->curTok->range.start, "macro name must be an identifier");
    PPLex_skipPastEOL(&pp->lex);
    return;
  }

  Token identTok = *pp->curTok;

  nextToken(pp);
  if (pp->curTok->kind == TOK_LPAREN)
    functionLikeMacro(pp, &identTok);
  else
    objectLikeMacro(pp, &identTok);
}

/// Report the specified macro error at the current token location.
static void reportMacroError(PP *pp, const PPMacro *macro, const char *message) {
  StringBuffer errMsg;
  StringBuffer_init(&errMsg);
  StringBuffer_sprintf(&errMsg, "macro `%s` defined here", macro->name->data);

  DiagnosticInfo info = {
      .kind = DIAG_KIND_ERROR,
      .message = message,
      .primaryLoc = pp->curTok->range.start,
  };
  DiagnosticInfo_addSecondaryLoc(&info, macro->nameLoc, errMsg.data);
  SourceMgr_reportDiagnostic(PPLex_getSourceMgr(&pp->lex), &info);

  StringBuffer_done(&errMsg);
}

static bool collectArgumentLists(PP *pp, PPExpansionFrame *funcFrame) {
  assert(pp->curTok->kind == TOK_LPAREN);

  nextToken(pp);
  skipUnexpandedWS(pp);

  size_t openParens = 0;
  bool error = false;
  // Whether the argument is just starting.
  bool argStart = true;
  for (;;) {
    if (pp->curTok->kind == TOK_EOF) {
      SourceMgr_reportErrorWithRange(
          PPLex_getSourceMgr(&pp->lex),
          (SMRange){.start = funcFrame->invocationLoc, .end = pp->curTok->range.end},
          "unterminated function-like macro invocation");
      error = true;
      break;
    } else if (pp->curTok->kind == TOK_RPAREN) {
      if (openParens == 0) {
        // Strip space at end of last argument.
        if (funcFrame->func.tokens.size &&
            ((Token *)VarSizeVector_back(&funcFrame->func.tokens))->kind == TOK_WHITESPACE)
          --funcFrame->func.tokens.size;
        // Record the end token of the last arg.
        *(size_t *)VarSizeVector_pushBack(&funcFrame->func.args) = funcFrame->func.tokens.size;

        if (funcFrame->func.args.size < funcFrame->func.macro->paramCount && !error) {
          error = true;
          reportMacroError(
              pp,
              funcFrame->func.macro,
              "too few arguments provided to function-like macro invocation");
        }

        break; // Closing paren of macro invocation.
      }
      --openParens;
    }

    // Check for too many arguments.
    if (argStart) {
      argStart = false;

      if (!error && !funcFrame->func.macro->variadic &&
          funcFrame->func.args.size >= funcFrame->func.macro->paramCount) {
        error = true;
        reportMacroError(
            pp,
            funcFrame->func.macro,
            "too many arguments provided to function-like macro invocation");
      }
    }

    if (pp->curTok->kind == TOK_LPAREN) {
      ++openParens;
    } else if (openParens == 0 && pp->curTok->kind == TOK_COMMA) {
      // Strip space at end of previous argument.
      if (funcFrame->func.tokens.size &&
          ((Token *)VarSizeVector_back(&funcFrame->func.tokens))->kind == TOK_WHITESPACE)
        --funcFrame->func.tokens.size;
      // Record the end token of the previous arg.
      *(size_t *)VarSizeVector_pushBack(&funcFrame->func.args) = funcFrame->func.tokens.size;

      // Skip over the comma and following space.
      nextToken(pp);
      skipUnexpandedWS(pp);
      argStart = true;
      continue;
    }

    *(Token *)VarSizeVector_pushBack(&funcFrame->func.tokens) = *pp->curTok;
    nextToken(pp);
  }

  return !error;
}

static void functionLikeAppendReplacement(PP *pp) {
  PPExpansionFrame *funcFrame = pp->curFrame_;
  assert(funcFrame->kind == PP_FRAME_FUNC_MACRO);

  funcFrame->func.firstReplToken = funcFrame->func.tokens.size;

  PPMacro *macro = funcFrame->func.macro;
  const Token *curTok = VarSizeVector_at(&pp->allReplacements_, macro->startReplIndex);
  const Token *endTok = VarSizeVector_atEnd(&pp->allReplacements_, macro->endReplIndex);

  for (; curTok != endTok; ++curTok) {
    if (curTok->kind == TOK_POUND) {
      abort();
    } else if (curTok->kind == TOK_PP_MACRO_PARAM) {
      size_t start = curTok->u.ppParamIndex > 0
          ? *(size_t *)VarSizeVector_at(&funcFrame->func.expandedArgs, curTok->u.ppParamIndex - 1)
          : funcFrame->func.firstExpandedArgToken;
      size_t end =
          *(size_t *)VarSizeVector_at(&funcFrame->func.expandedArgs, curTok->u.ppParamIndex);

      for (; start != end; ++start) {
        // NOTE: we have to be careful as we are pushing and reading from the same vector.
        Token *newTok = VarSizeVector_pushBack(&funcFrame->func.tokens);
        *newTok = *(Token *)VarSizeVector_at(&funcFrame->func.tokens, start);
      }
      continue;
    } else if (curTok->kind == TOK_PP_MACRO_VA_ARGS) {
      abort();
    } else if (curTok->kind == TOK_PP_POUNDPOUND) {
      abort();
    }

    *(Token *)VarSizeVector_pushBack(&funcFrame->func.tokens) = *curTok;
  }

  funcFrame->func.endTokenIndex = funcFrame->func.tokens.size;
  funcFrame->func.curTokenIndex = funcFrame->func.firstReplToken;
}

/// Invoked to expand a function-like macro. The current token is the '(' following the macro
/// identifier.
static void functionLikeExpand(PP *pp, SMLoc identLoc, PPMacro *macro) {
  assert(pp->curTok->kind == TOK_LPAREN);

  // 1. Need to collect the unexpanded sequence of tokens of each argument. It is used in the
  // replacement list of the parameter is preceded by '#'.
  // 2. Additionally, must expand each such saved sequence into an expanded sequence and save that
  // as well. This cannot happen incrementally.
  // 3. Finally, these are used to replace in the replacement list.
  // 4. The replacement list is then processed once again with the rest of the file tokens.

  PPExpansionFrame *funcFrame = PP_newFrame(pp, PP_FRAME_FUNC_MACRO, identLoc);
  funcFrame->func.macro = macro;

  if (!collectArgumentLists(pp, funcFrame)) {
    PP_freeFrame(pp, funcFrame);
    return;
  }

  PP_pushFrame(pp, funcFrame);
  macro->beingExpanded = true;

  // Expanded tokens start at the end of unexpanded ones.
  funcFrame->func.firstExpandedArgToken = funcFrame->func.tokens.size;

  if (funcFrame->func.args.size == 0) {
    functionLikeAppendReplacement(pp);
  } else {
    PPExpansionFrame *argFrame = PP_pushNewFrame(pp, PP_FRAME_ARG, NULL);
    argFrame->arg.argIndex = 0;
    argFrame->arg.endTokenIndex = *(size_t *)VarSizeVector_at(&funcFrame->func.args, 0);
    argFrame->arg.curTokenIndex = 0;
  }
}

static void functionLikeNextArg(PP *pp) {
  PPExpansionFrame *argFrame = pp->curFrame_;
  assert(argFrame->kind == PP_FRAME_ARG);
  PPExpansionFrame *funcFrame = argFrame->parent;
  assert(funcFrame->kind == PP_FRAME_FUNC_MACRO);

  // Record the last expanded token of the argument.
  *(size_t *)VarSizeVector_pushBack(&funcFrame->func.expandedArgs) = funcFrame->func.tokens.size;

  if (++argFrame->arg.argIndex == funcFrame->func.args.size) {
    PP_popFrame(pp);
    functionLikeAppendReplacement(pp);
  } else {
    argFrame->arg.curTokenIndex = argFrame->arg.endTokenIndex;
    argFrame->arg.endTokenIndex =
        *(size_t *)VarSizeVector_at(&funcFrame->func.args, argFrame->arg.argIndex);
  }
}

void PP_start(PP *pp, SourceBuffer *sb) {
  PPLex_startBuffer(&pp->lex, sb);
  pp->lineStarted_ = false;

  PP_pushNewFrame(pp, PP_FRAME_SOURCE, NULL);
}

void PP_stop(PP *pp) {
  assert(pp->curFrame_->kind == PP_FRAME_SOURCE);
  PP_popFrame(pp);

  PPLex_stopBuffer(&pp->lex);
  pp->lineStarted_ = false;
}

static void PP_processDirective(PP *pp) {
  assert(pp->curTok->kind == TOK_POUND);

  nextToken(pp);
  skipUnexpandedWS(pp);

  if (IS_AT_EOL(pp)) {
    // Null directive - do nothing.
    return;
  } else if (pp->curTok->kind == TOK_NUMBER) {
    processLineDirective(pp, true);
    return;
  } else if (pp->curTok->kind == TOK_IDENT) {
    if (MATCH_IDENT(pp, pp_include)) {
    } else if (MATCH_IDENT(pp, pp_define)) {
      processDefineDirective(pp);
      return;
    } else if (MATCH_IDENT(pp, pp_undef)) {
    } else if (MATCH_IDENT(pp, pp_line)) {
      nextToken(pp);
      skipUnexpandedWS(pp);
      processLineDirective(pp, false);
      return;
    } else if (MATCH_IDENT(pp, pp_error)) {
    } else if (MATCH_IDENT(pp, pp_pragma)) {
    }
  }
  SourceMgr_reportError(
      PPLex_getSourceMgr(&pp->lex), pp->curTok->range.start, "invalid preprocessing directive");
  PPLex_skipPastEOL(&pp->lex);
}

static const Token *expandToken(PP *pp) {
  for (;;) {
    const Token *tok = pp->curTok;

    if (tok->kind == TOK_IDENT) {
      UintptrVoidTableEntry *entry;
      // Macro?
      if ((entry = UintptrVoidTable_find(&pp->macroMap_, (uintptr_t)pp->curTok->u.ident))) {
        // If it is an object-like macro, no need to look for arguments.
        PPMacro *macro = (PPMacro *)entry->value;
        if (!macro->beingExpanded) {
          SMLoc identLoc = pp->curTok->range.start;

          if (!macro->funcLike) {
            macro->beingExpanded = true;
            PPExpansionFrame *frame = PP_pushNewFrame(pp, PP_FRAME_OBJ_MACRO, identLoc);
            frame->obj.macro = macro;
            frame->obj.endTokenIndex = macro->endReplIndex;
            frame->obj.curTokenIndex = macro->startReplIndex;

            nextToken(pp);
            continue;
          }

          // Possible func-like macro, but only if followed by '('.

          unsigned pushCount = 0;
          // Save the identifier.
          pushLookahead(pp, pp->curTok, &pushCount);
          tok = nextToken(pp);
          if (tok->kind == TOK_WHITESPACE) {
            // Save the whitespace.
            pushLookahead(pp, tok, &pushCount);
            tok = nextToken(pp);
          }

          // If not a followed by '(', this is a regular identifier. Continue lexing from the
          // lookahead.
          if (tok->kind != TOK_LPAREN) {
            // Save the current token, which wasn't '('.
            pushLookahead(pp, tok, &pushCount);
            commitLookahead(pp, pushCount);
            // Use the identifier token.
            tok = consumeLookahead(pp);
            assert(tok->kind == TOK_IDENT);
          } else {
            // We don't need the lookahead anymore.
            assert(pp->curTok->kind == TOK_LPAREN);

            functionLikeExpand(pp, identLoc, entry->value);
            nextToken(pp);
            continue;
          }
        }
      }
    }

    if (pp->curArgFrame_) {
      PPExpansionFrame *funcFrame = pp->curArgFrame_->parent;
      assert(funcFrame->kind == PP_FRAME_FUNC_MACRO);

      *(Token *)VarSizeVector_pushBack(&funcFrame->func.tokens) = *tok;
      nextToken(pp);
      continue;
    }

    return tok;
  }
}

const Token *PP_next(PP *pp) {
  nextToken(pp);
  while (!pp->lineStarted_) {
    // Keep lineStarted as false for now.

    if (pp->curTok->kind == TOK_EOF)
      return pp->curTok;

    Token ws = {.kind = TOK_INVALID};
    // Skip the whitespace, but record it.
    if (pp->curTok->kind == TOK_WHITESPACE) {
      ws = *pp->curTok;
      nextToken(pp);
    }

    // A directive?
    if (pp->curTok->kind == TOK_POUND) {
      PP_processDirective(pp);
      nextToken(pp);
    } else if (pp->curTok->kind == TOK_EOF)
      return pp->curTok;
    else if (pp->curTok->kind == TOK_EOL) {
      nextToken(pp);
    } else {
      pp->lineStarted_ = true;

      // If the line started with whitespace, we need to return it so preprocessor output
      // can look good.
      if (ws.kind != TOK_INVALID) {
        unsigned pushCount = 0;
        pushLookahead(pp, &ws, &pushCount);
        pushLookahead(pp, pp->curTok, &pushCount);
        commitLookahead(pp, pushCount);
        return consumeLookahead(pp);
      }

      break;
    }
  }

  expandToken(pp);

  if (IS_AT_EOL(pp))
    pp->lineStarted_ = false;

  return pp->curTok;
}
