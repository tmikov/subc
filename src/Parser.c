/// \file Parser.c
/// The parser's state and its token layer: the one function every token goes through, the
/// application of a `#pragma pack` where the grammar allows one, the bracket limit, Clang's
/// `expected ...` diagnostics for brackets, and skipping as Clang's SkipUntil() and
/// SkipMalformedDecl() skip, without recursion.

#include "ParserInternal.h"

#include <assert.h>
#include <string.h>

/// PPIncludeObserver::entered of the parser, then of the observer before it: \p context is the
/// Parser.
static void includeEntered(void *context) {
  Parser *p = context;
  PragmaPack_includeEntered(&p->sema_->pack);
  if (p->outerIncludeObserver_.entered)
    p->outerIncludeObserver_.entered(p->outerIncludeObserver_.context);
}

/// PPIncludeObserver::left of the parser, then of the observer before it: \p context is the
/// Parser.
static void includeLeft(void *context, SMLoc includeLoc) {
  Parser *p = context;
  PragmaPack_includeLeft(&p->sema_->pack, p->sm_, includeLoc);
  if (p->outerIncludeObserver_.left)
    p->outerIncludeObserver_.left(p->outerIncludeObserver_.context, includeLoc);
}

void Parser_init(Parser *p, TokenStream *ts, Sema *sema) {
  memset(p, 0, sizeof(*p));
  p->ts_ = ts;
  p->sema_ = sema;
  p->sm_ = sema->sm;
  p->eof_.kind = TOK_EOF;
  TokenStream_setDeferNumbers(ts, true);
  // `#pragma pack` is compared around each #include; the observer before the parser is told too.
  PP *pp = TokenStream_getPP(ts);
  const PPIncludeObserver *outer = PP_getIncludeObserver(pp);
  if (outer)
    p->outerIncludeObserver_ = *outer;
  PP_setIncludeObserver(
      pp, &(PPIncludeObserver){.context = p, .entered = includeEntered, .left = includeLeft});
  GrowableBuffer_init(&p->chunks_, 16 * sizeof(DeclChunk));
  GrowableBuffer_init(&p->pointers_, 8 * sizeof(DeclChunk));
  GrowableBuffer_init(&p->params_, 16 * sizeof(Decl *));
  GrowableBuffer_init(&p->identNames_, 8 * sizeof(IdentListName));
  GrowableBuffer_init(&p->operands_, 256);
  GrowableBuffer_init(&p->operators_, 256);
  GrowableBuffer_init(&p->prefixes_, 256);
  GrowableBuffer_init(&p->skipFrames_, 256);
  GrowableBuffer_init(&p->skipBrackets_, 256);
  GrowableBuffer_init(&p->callArgs_, 16 * sizeof(Expr *));
  GrowableBuffer_init(&p->genericAssocs_, 4 * sizeof(GenericAssoc));
  GrowableBuffer_init(&p->offsetofParts_, 4 * sizeof(OffsetOfDesignator));
  GrowableBuffer_init(&p->initItems_, 16 * sizeof(InitItem));
  GrowableBuffer_init(&p->initDesigs_, 4 * sizeof(InitDesig));
  GrowableBuffer_init(&p->pendingStmts_, 256);
  GrowableBuffer_init(&p->stmtItems_, 256);
  GrowableBuffer_init(&p->groupDecls_, 64);
  FixedSizePool_init(&p->frames_, Parser_frameSize(), 16);
  BumpAlloc_init(&p->declArena_, 16384, 262144, 16384);
}

void Parser_done(Parser *p) {
  PP_setIncludeObserver(
      TokenStream_getPP(p->ts_),
      p->outerIncludeObserver_.entered ? &p->outerIncludeObserver_ : NULL);
  GrowableBuffer_done(&p->chunks_);
  GrowableBuffer_done(&p->pointers_);
  GrowableBuffer_done(&p->params_);
  GrowableBuffer_done(&p->identNames_);
  GrowableBuffer_done(&p->operands_);
  GrowableBuffer_done(&p->operators_);
  GrowableBuffer_done(&p->prefixes_);
  GrowableBuffer_done(&p->skipFrames_);
  GrowableBuffer_done(&p->skipBrackets_);
  GrowableBuffer_done(&p->callArgs_);
  GrowableBuffer_done(&p->genericAssocs_);
  GrowableBuffer_done(&p->offsetofParts_);
  GrowableBuffer_done(&p->initItems_);
  GrowableBuffer_done(&p->initDesigs_);
  GrowableBuffer_done(&p->pendingStmts_);
  GrowableBuffer_done(&p->stmtItems_);
  GrowableBuffer_done(&p->groupDecls_);
  FixedSizePool_done(&p->frames_);
  BumpAlloc_done(&p->declArena_);
}

void Parser_setTokenObserver(Parser *p, ParserTokenObserver observer, void *context) {
  p->observer_ = observer;
  p->observerContext_ = context;
}

void Parser_setParseBodies(Parser *p, bool parse) {
  p->parseBodies_ = parse;
}

void Parser_setBodyObserver(Parser *p, ParserBodyObserver observer, void *context) {
  p->bodyObserver_ = observer;
  p->bodyObserverContext_ = context;
}

bool Parser_atEnd(Parser *p) {
  return Parser_kind(p) == TOK_EOF;
}

// ---------------------------------------------------------------------------------------------
// Tokens

/// Consume the next token of the stream, whatever it is, and show it to the observer.
///
/// \param p The parser.
/// \return the token, valid until the next token is consumed.
static const CToken *consumeRaw(Parser *p) {
  const CToken *tok = TokenStream_next(p->ts_);
  if (p->observer_)
    p->observer_(p->observerContext_, tok);
  return tok;
}

const CToken *Parser_tok(Parser *p) {
  if (p->cutOff_)
    return &p->eof_;
  if (p->synthCount_)
    return &p->synth_;
  const CToken *tok = TokenStream_peek(p->ts_, 0);
  if ((tok->flags & CTOKEN_FLAG_UNCONVERTED) && !p->skipping_)
    tok = TokenStream_convertNumber(p->ts_);
  return tok;
}

void Parser_applyPragma(Parser *p) {
  const CToken *tok = Parser_tok(p);
  assert(tok->kind == CTOK_PRAGMA_PACK && "the current token is a #pragma pack");
  const UniqString *label = tok->u.pragmaPack.ident ? tok->u.pragmaPack.ident->name : NULL;
  PragmaPack_apply(
      &p->sema_->pack,
      p->sm_,
      tok->range.start,
      tok->u.pragmaPack.action,
      tok->u.pragmaPack.hasValue,
      tok->u.pragmaPack.value,
      label);
  consumeRaw(p);
}

Keyword Parser_keyword(Parser *p) {
  const CToken *tok = Parser_tok(p);
  return tok->kind == CTOK_KEYWORD ? tok->u.ident->canonical : KW_NONE;
}

const CToken *Parser_peekNext(Parser *p) {
  if (Parser_tok(p)->kind == TOK_EOF)
    return Parser_tok(p);
  if (p->synthCount_ == 2)
    return &p->synthNext_;
  return TokenStream_peek(p->ts_, 1 - p->synthCount_);
}

const CToken *Parser_peekSecond(Parser *p) {
  const CToken *next = Parser_peekNext(p);
  if (next->kind == TOK_EOF)
    return next;
  return TokenStream_peek(p->ts_, 2 - p->synthCount_);
}

/// Synthesize a token before the current one, as the current token. Its fields are those of the one
/// it is before, for the caller to change.
///
/// \param p The parser.
/// \return the token.
static CToken *synthesize(Parser *p) {
  assert(p->synthCount_ < 2 && "a token before two synthesized ones");
  p->synthNext_ = p->synth_;
  p->synth_ = *Parser_tok(p);
  ++p->synthCount_;
  return &p->synth_;
}

void Parser_synthesizeSemi(Parser *p) {
  if (p->cutOff_)
    return;
  synthesize(p)->kind = TOK_SEMI;
}

void Parser_putBack(Parser *p, TokenKind kind, SMRange range) {
  if (p->cutOff_)
    return;
  CToken *tok = synthesize(p);
  tok->kind = kind;
  tok->range = range;
}

void Parser_synthesizeWord(Parser *p, const char *name, SMRange range) {
  if (p->cutOff_)
    return;
  Ident *id = IdentTable_get(
      p->sema_->idents, StringTable_getString(p->sema_->strings, StringRef_fromCString(name)));
  CToken *tok = synthesize(p);
  tok->kind = id->keyword == KW_NONE ? (int)TOK_IDENT : (int)CTOK_KEYWORD;
  tok->range = range;
  tok->u.ident = id;
}

/// \param kind A closer: TOK_RPAREN, TOK_RBRACKET or TOK_RBRACE.
/// \return its opener.
static int openerOf(int kind) {
  return kind == TOK_RPAREN ? TOK_LPAREN : kind == TOK_RBRACKET ? TOK_LBRACKET : TOK_LBRACE;
}

/// \param tok A token.
/// \return the end of its text: for joined string literals, of the last one.
static SMLoc endOf(const CToken *tok) {
  size_t pieces = tok->kind == TOK_STRING ? tok->u.string.pieceCount : 0;
  return pieces ? tok->u.string.pieces[pieces - 1].end : tok->range.end;
}

SMRange Parser_consume(Parser *p) {
  const CToken *tok = Parser_tok(p);
  SMRange range = tok->range;
  SMLoc end = endOf(tok);
  if (tok->kind == TOK_EOF)
    return range;
  if (p->synthCount_) {
    if (--p->synthCount_)
      p->synth_ = p->synthNext_;
    p->prevEnd_ = end;
    return range;
  }
  int kind = consumeRaw(p)->kind;
  // A closer without an opener does not make the depth negative, as Clang's counts do not.
  if (kind == TOK_RPAREN || kind == TOK_RBRACKET || kind == TOK_RBRACE) {
    TokenKind opener = (TokenKind)openerOf(kind);
    if (TokenStream_depth(p->ts_, opener) < 0)
      TokenStream_setDepth(p->ts_, opener, 0);
  }
  p->prevEnd_ = end;
  return range;
}

bool Parser_tryConsume(Parser *p, int kind) {
  if (Parser_kind(p) != kind)
    return false;
  Parser_consume(p);
  return true;
}

void Parser_errorExpected(Parser *p, const char *what) {
  SourceMgr_reportError(p->sm_, Parser_tokLoc(p), "expected %s", what);
}

// ---------------------------------------------------------------------------------------------
// Brackets

/// \param kind A bracket kind.
/// \return its spelling, quoted as Clang quotes a token in a diagnostic: `'('`, `')'` ...
static const char *quotedBracket(int kind) {
  switch (kind) {
  case TOK_LPAREN:
    return "'('";
  case TOK_RPAREN:
    return "')'";
  case TOK_LBRACKET:
    return "'['";
  case TOK_RBRACKET:
    return "']'";
  case TOK_LBRACE:
    return "'{'";
  default:
    return "'}'";
  }
}

void Parser_cutOff(Parser *p, SMLoc loc) {
  p->cutOff_ = true;
  p->eof_.range.start = loc;
  p->eof_.range.end = loc;
}

bool Parser_openBracket(Parser *p, ParserBracket *br) {
  const CToken *tok = Parser_tok(p);
  int kind = tok->kind;
  assert(
      (kind == TOK_LPAREN || kind == TOK_LBRACKET || kind == TOK_LBRACE || p->cutOff_) &&
      "an opener");
  br->open = kind;
  br->close = kind == TOK_LPAREN ? TOK_RPAREN : kind == TOK_LBRACKET ? TOK_RBRACKET : TOK_RBRACE;
  br->openLoc = tok->range.start;
  br->depth = 0;
  if (p->cutOff_)
    return false;
  if (TokenStream_depth(p->ts_, (TokenKind)kind) >= PARSER_MAX_BRACKET_DEPTH) {
    SMLoc loc = tok->range.start;
    SourceMgr_reportFatal(
        p->sm_, loc, "bracket nesting level exceeded maximum of %d", PARSER_MAX_BRACKET_DEPTH);
    SourceMgr_reportNote(p->sm_, loc, "use -fbracket-depth=N to increase maximum nesting level");
    Parser_cutOff(p, loc);
    return false;
  }
  Parser_consume(p);
  br->depth = TokenStream_depth(p->ts_, (TokenKind)kind);
  return true;
}

bool Parser_closeBracket(Parser *p, const ParserBracket *br) {
  return Parser_endBracket(p, br) == BRACKET_CLOSED;
}

BracketEnd Parser_endBracket(Parser *p, const ParserBracket *br) {
  if (Parser_tryConsume(p, br->close))
    return BRACKET_CLOSED;
  if (p->cutOff_)
    return BRACKET_LEFT_OPEN;
  if (Parser_kind(p) == TOK_SEMI && Parser_peekNext(p)->kind == br->close) {
    SourceMgr_reportError(
        p->sm_, Parser_tokLoc(p), "unexpected ';' before %s", quotedBracket(br->close));
    Parser_consume(p);
    Parser_consume(p);
    return BRACKET_CLOSED_AFTER_SEMI;
  }
  Parser_errorExpected(p, quotedBracket(br->close));
  SourceMgr_reportNote(p->sm_, br->openLoc, "to match this %s", quotedBracket(br->open));
  int kind = Parser_kind(p);
  if (kind != TOK_RPAREN && kind != TOK_RBRACKET && kind != TOK_RBRACE &&
      Parser_skipUntil(p, br->close, 0, PARSER_SKIP_STOP_AT_SEMI | PARSER_SKIP_STOP_BEFORE_MATCH) &&
      Parser_tryConsume(p, br->close)) {
    return BRACKET_CLOSED_LATER;
  }
  Parser_abandonBracket(p, br);
  return BRACKET_LEFT_OPEN;
}

void Parser_abandonBracket(Parser *p, const ParserBracket *br) {
  if (p->sema_->function)
    return;
  if (!p->cutOff_ && TokenStream_depth(p->ts_, (TokenKind)br->open) >= br->depth)
    TokenStream_setDepth(p->ts_, (TokenKind)br->open, br->depth - 1);
}

// ---------------------------------------------------------------------------------------------
// Skipping

/// A level of Parser_skipUntil(): the call itself, or a bracket or `?` it skips, which Clang
/// skips with a recursive call.
typedef struct SkipFrame {
  /// The token kinds looked for.
  int kind1, kind2;
  /// PARSER_SKIP_* bits.
  unsigned flags;
  /// Whether no token has been skipped at this level yet.
  bool first;
} SkipFrame;

/// \param kind A closer.
/// \param p The parser.
/// \return whether an opener of its kind is open.
static bool isOpen(Parser *p, int kind) {
  return TokenStream_depth(p->ts_, (TokenKind)openerOf(kind)) > 0;
}

/// Parser_skipUntil(), the parser's skipping flag set.
///
/// \param p The parser.
/// \param kind1 A token kind.
/// \param kind2 Another token kind, or 0 for none.
/// \param flags PARSER_SKIP_* bits.
/// \return whether a token of kind \p kind1 or \p kind2 was found.
static bool skipUntil(Parser *p, int kind1, int kind2, unsigned flags);

bool Parser_skipUntil(Parser *p, int kind1, int kind2, unsigned flags) {
  if (flags & PARSER_SKIP_CONVERT_NUMBERS)
    return skipUntil(p, kind1, kind2, flags);
  ++p->skipping_;
  bool found = skipUntil(p, kind1, kind2, flags);
  --p->skipping_;
  return found;
}

static bool skipUntil(Parser *p, int kind1, int kind2, unsigned flags) {
  GrowableBuffer *frames = &p->skipFrames_;
  size_t base = ParserStack_count(frames, sizeof(SkipFrame));
  SkipFrame start = {kind1, kind2, flags, true};
  ParserStack_push(frames, &start, sizeof(start));
  for (;;) {
    size_t top = ParserStack_count(frames, sizeof(SkipFrame)) - 1;
    SkipFrame *f = &((SkipFrame *)frames->data)[top];
    int kind = Parser_kind(p);
    bool found = false;
    bool stop = false;
    if (kind == f->kind1 || (f->kind2 && kind == f->kind2)) {
      if (!(f->flags & PARSER_SKIP_STOP_BEFORE_MATCH))
        Parser_consume(p);
      found = stop = true;
    } else {
      SkipFrame nested = {0, 0, 0, true};
      switch (kind) {
      case TOK_EOF:
        stop = true;
        break;
      case TOK_LPAREN:
      case TOK_LBRACKET:
      case TOK_LBRACE:
        nested.kind1 = kind == TOK_LPAREN ? TOK_RPAREN
            : kind == TOK_LBRACKET        ? TOK_RBRACKET
                                          : TOK_RBRACE;
        break;
      case TOK_QUESTION:
        nested.kind1 = TOK_COLON;
        nested.flags = f->flags & PARSER_SKIP_STOP_AT_SEMI;
        break;
      case TOK_RPAREN:
      case TOK_RBRACKET:
      case TOK_RBRACE:
        stop = isOpen(p, kind) && !f->first;
        break;
      case TOK_SEMI:
        stop = (f->flags & PARSER_SKIP_STOP_AT_SEMI) != 0;
        break;
      default:
        break;
      }
      if (!stop) {
        Parser_consume(p);
        f->first = false;
        if (nested.kind1)
          ParserStack_push(frames, &nested, sizeof(nested));
        continue;
      }
    }
    // This level is done; the one that called it goes on after the bracket.
    ParserStack_truncate(frames, top, sizeof(SkipFrame));
    if (top == base)
      return found;
  }
}

/// Parser_skipMalformedDecl(), the parser's skipping flag set.
///
/// \param p The parser.
static void skipMalformedDecl(Parser *p);

void Parser_skipMalformedDecl(Parser *p) {
  ++p->skipping_;
  skipMalformedDecl(p);
  --p->skipping_;
}

static void skipMalformedDecl(Parser *p) {
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_LBRACE:
      // Probably a malformed definition: skip its body and stop.
      Parser_consume(p);
      Parser_skipUntil(p, TOK_RBRACE, 0, 0);
      if (Parser_kind(p) == TOK_COMMA || Parser_kind(p) == TOK_LBRACE)
        continue;
      Parser_tryConsume(p, TOK_SEMI);
      return;
    case TOK_LBRACKET:
      Parser_consume(p);
      Parser_skipUntil(p, TOK_RBRACKET, 0, 0);
      continue;
    case TOK_LPAREN:
      Parser_consume(p);
      Parser_skipUntil(p, TOK_RPAREN, 0, 0);
      continue;
    case TOK_RBRACE:
    case TOK_EOF:
      return;
    case TOK_SEMI:
      Parser_consume(p);
      return;
    default:
      Parser_consume(p);
      continue;
    }
  }
}

BracketDepths Parser_bracketDepths(Parser *p) {
  return (BracketDepths){
      TokenStream_depth(p->ts_, TOK_LPAREN),
      TokenStream_depth(p->ts_, TOK_LBRACKET),
      TokenStream_depth(p->ts_, TOK_LBRACE)};
}

void Parser_restoreDepths(Parser *p, BracketDepths depths) {
  if (p->cutOff_)
    return;
  TokenStream_setDepth(p->ts_, TOK_LPAREN, depths.parens);
  TokenStream_setDepth(p->ts_, TOK_LBRACKET, depths.squares);
  TokenStream_setDepth(p->ts_, TOK_LBRACE, depths.braces);
}

void Parser_skipFunctionBody(Parser *p) {
  BracketDepths outer = Parser_bracketDepths(p);
  ParserBracket body;
  if (!Parser_openBracket(p, &body))
    return;
  for (;;) {
    switch (Parser_kind(p)) {
    case TOK_RBRACE:
      if (TokenStream_depth(p->ts_, TOK_LBRACE) == body.depth) {
        Parser_consume(p);
        Parser_restoreDepths(p, outer);
        return;
      }
      Parser_consume(p);
      continue;
    case TOK_EOF:
      Parser_closeBracket(p, &body);
      Parser_restoreDepths(p, outer);
      return;
    case CTOK_PRAGMA_PACK:
      Parser_applyPragma(p);
      continue;
    case TOK_LPAREN:
    case TOK_LBRACKET:
    case TOK_LBRACE: {
      ParserBracket inner;
      if (!Parser_openBracket(p, &inner))
        return;
      continue;
    }
    default:
      Parser_consume(p);
      continue;
    }
  }
}
