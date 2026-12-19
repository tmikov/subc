/// \file TokenStream.c
/// The token stream: the conversion of the preprocessor's tokens into C tokens, the
/// concatenation of string literals, the ring of lookahead slots and the bracket depths.

#include "TokenStream.h"

#include "ParseHostInt.h"

#include <assert.h>
#include <float.h>
#include <string.h>

/// The number of slots of the ring: the consumed token and the lookahead.
#define TOKEN_STREAM_SLOTS (TOKEN_STREAM_LOOKAHEAD + 1)

/// \param format A floating-point format.
/// \return true if long double has the format \p format on the machine subc runs on.
static bool isHostLongDoubleFormat(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return LDBL_MANT_DIG == 24 && LDBL_MAX_EXP == 128;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return LDBL_MANT_DIG == 53 && LDBL_MAX_EXP == 1024;
  case TARGET_FLOAT_X87_EXTENDED:
    return LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384;
  case TARGET_FLOAT_IEEE_QUAD:
    return LDBL_MANT_DIG == 113 && LDBL_MAX_EXP == 16384;
  }
  return false;
}

bool TokenStream_canCheckLongDoubleRange(const Target *target) {
  return !target || isHostLongDoubleFormat(target->longDoubleFormat);
}

bool TokenStream_checkFloatingConstant(
    SourceMgr *sm,
    SMRange range,
    bool checkLongDoubleRange,
    ParsedFloatKind *kind) {
  if (!checkLongDoubleRange) {
    if (!ParseHostFloat_validate(sm, range, kind))
      return false;
    if (*kind == PARSED_LDOUBLE)
      return true;
  }
  ParsedFloat num;
  bool ok = ParseHostFloat_parse(sm, range, &num);
  *kind = num.kind;
  return ok;
}

void TokenStream_init(TokenStream *ts, PP *pp, IdentTable *idents, const Target *target) {
  assert(ts && pp && idents);
  ts->pp_ = pp;
  ts->sm_ = PP_getSourceMgr(pp);
  ts->idents_ = idents;
  ts->charSigned_ = !target || target->charSigned;
  ts->checkLongDoubleRange_ = TokenStream_canCheckLongDoubleRange(target);
  // ParseHostInt_parse() accepts up to 2^64-1, the largest value of unsigned long long, which
  // has 64 bits on every target: no constant it accepts is too large for every type.
  assert((!target || target->longLongSize == 8) && "long long has 64 bits");
  ts->llongMax_ = INT64_MAX;
  for (int e = LITERAL_ENCODING_ORDINARY; e <= LITERAL_ENCODING_UTF32; ++e)
    ts->unitSizes_[e] = ParseString_getUnitSize((LiteralEncoding)e, target);
  for (unsigned i = 0; i != TOKEN_STREAM_SLOTS; ++i) {
    TokenStreamSlot *slot = &ts->slots_[i];
    memset(&slot->tok_, 0, sizeof(slot->tok_));
    slot->tok_.kind = TOK_EOF;
    StringBuffer_init(&slot->data_);
    slot->pieces_ = (GrowableBuffer){NULL, 0, 0};
  }
  ts->head_ = 0;
  ts->count_ = 0;
  memset(ts->depths_, 0, sizeof(ts->depths_));
  ts->hasPending_ = false;
  memset(&ts->pending_, 0, sizeof(ts->pending_));
  StringBuffer_init(&ts->piece_);
}

void TokenStream_done(TokenStream *ts) {
  for (unsigned i = 0; i != TOKEN_STREAM_SLOTS; ++i) {
    StringBuffer_done(&ts->slots_[i].data_);
    GrowableBuffer_done(&ts->slots_[i].pieces_);
  }
  StringBuffer_done(&ts->piece_);
}

/// Convert an integer constant into \p out: report its errors, and Clang's warning for a decimal
/// constant without `u` too large for every signed type (C11 6.4.4.1p5 gives it no type; Clang
/// takes it as unsigned long long).
///
/// \param ts The stream.
/// \param tok The pp-number.
/// \param out The token being converted.
static void convertInt(TokenStream *ts, const Token *tok, CToken *out) {
  ParsedInt pi;
  if (!ParseHostInt_parse(ts->sm_, tok->range, &pi))
    out->flags |= CTOKEN_FLAG_ERROR;
  out->u.intConst.value = pi.value;
  out->u.intConst.radix = pi.radix;
  out->u.intConst.u = pi.u;
  out->u.intConst.lc = pi.lc;
  if (pi.radix == 10 && !pi.u && hostmax_to_uintmax_t(pi.value) > ts->llongMax_) {
    SourceMgr_reportWarningWithRange(
        ts->sm_,
        tok->range,
        WARN_IMPLICITLY_UNSIGNED_LITERAL,
        "integer literal is too large to be represented in a signed integer type, interpreting "
        "as unsigned");
  }
}

/// Convert a floating constant into \p out: check it (see TokenStream_checkFloatingConstant())
/// and record its suffix.
///
/// \param ts The stream.
/// \param tok The pp-number.
/// \param out The token being converted.
static void convertFloat(TokenStream *ts, const Token *tok, CToken *out) {
  ParsedFloatKind kind = PARSED_DOUBLE;
  if (!TokenStream_checkFloatingConstant(ts->sm_, tok->range, ts->checkLongDoubleRange_, &kind)) {
    out->flags |= CTOKEN_FLAG_ERROR;
    kind = PARSED_DOUBLE;
  }
  out->u.floatConst.suffix = kind == PARSED_FLOAT ? 'f' : kind == PARSED_LDOUBLE ? 'L' : 0;
}

/// Convert a character constant into \p out (see CToken::u.charConst).
///
/// \param ts The stream.
/// \param tok The constant, without TOKEN_FLAG_ERROR.
/// \param buf A buffer for the decoding.
/// \param out The token being converted.
static void convertChar(TokenStream *ts, const Token *tok, StringBuffer *buf, CToken *out) {
  LiteralEncoding encoding = ParseString_getEncoding(tok->range, NULL);
  out->u.charConst.encoding = encoding;
  if (encoding != LITERAL_ENCODING_ORDINARY) {
    if (!ParseString_parseWideLiteral(
            ts->sm_, tok->range, true, encoding, ts->unitSizes_[encoding], buf)) {
      out->flags |= CTOKEN_FLAG_ERROR;
      return;
    }
    assert(buf->length == sizeof(uint32_t) && "a valid character constant has one code unit");
    memcpy(&out->u.charConst.value, buf->data, sizeof(uint32_t));
    return;
  }

  size_t chars = 0;
  if (!ParseString_parseCharConstant(ts->sm_, tok->range, buf, &chars)) {
    out->flags |= CTOKEN_FLAG_ERROR;
    return;
  }
  uint32_t value = 0;
  for (size_t i = 0; i != buf->length; ++i)
    value = (value << 8) | (unsigned char)buf->data[i];
  // One character is a plain char converted to int; several are an int already.
  if (chars == 1 && ts->charSigned_ && (value & 0x80))
    value |= 0xFFFFFF00u;
  out->u.charConst.value = value;
  out->u.charConst.multiChar = chars > 1;
}

/// \param ts The stream.
/// \return the next token of the preprocessor that is not white space, a new-line or part of a
///   pragma run (skipped whole, before any of its tokens is converted or counted): the pending
///   token if there is one. It stays valid until the next call.
static const Token *nextSignificant(TokenStream *ts) {
  if (ts->hasPending_) {
    ts->hasPending_ = false;
    return &ts->pending_;
  }
  for (;;) {
    const Token *tok = PP_next(ts->pp_);
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL)
      continue;
    if (tok->kind == TOK_PRAGMA) {
      while (PP_next(ts->pp_)->kind != TOK_PRAGMA_END) {
      }
      continue;
    }
    return tok;
  }
}

/// Collect the pieces of a string into the slot: \p first and the string literals that follow
/// it. The token after them is kept as the pending token.
///
/// \param ts The stream; it has no pending token.
/// \param first The first string literal.
/// \param slot The slot being filled.
/// \return true if a piece was malformed in the lexer (TOKEN_FLAG_ERROR).
static bool collectPieces(TokenStream *ts, const Token *first, TokenStreamSlot *slot) {
  bool lexError = first->flags & TOKEN_FLAG_ERROR;
  GrowableBuffer_clear(&slot->pieces_);
  GrowableBuffer_append(&slot->pieces_, &first->range, sizeof(SMRange));
  const Token *tok;
  while ((tok = nextSignificant(ts))->kind == TOK_STRING) {
    lexError |= (tok->flags & TOKEN_FLAG_ERROR) != 0;
    GrowableBuffer_append(&slot->pieces_, &tok->range, sizeof(SMRange));
  }
  ts->pending_ = *tok;
  ts->hasPending_ = true;
  return lexError;
}

/// Decode one piece of a string in \p encoding into \p out.
///
/// \param ts The stream.
/// \param range The piece.
/// \param encoding The encoding of the whole string.
/// \param out Receives the bytes or units (cleared first).
/// \return false if an error was reported.
static bool
decodePiece(TokenStream *ts, SMRange range, LiteralEncoding encoding, StringBuffer *out) {
  if (encoding == LITERAL_ENCODING_ORDINARY || encoding == LITERAL_ENCODING_UTF8)
    return ParseString_parseLiteral(ts->sm_, range, false, encoding, out);
  return ParseString_parseWideLiteral(
      ts->sm_, range, false, encoding, ts->unitSizes_[encoding], out);
}

/// Convert a string literal and the ones that follow it into \p slot (see CToken::u.string):
/// choose the encoding from their prefixes, then decode each in it, into the slot's storage.
///
/// \param ts The stream; it has no pending token.
/// \param first The first string literal.
/// \param slot The slot being filled.
static void convertString(TokenStream *ts, const Token *first, TokenStreamSlot *slot) {
  CToken *out = &slot->tok_;
  // A piece malformed in the lexer has been reported: nothing is decoded.
  bool failed = collectPieces(ts, first, slot);
  const SMRange *pieces = (const SMRange *)slot->pieces_.data;
  size_t count = slot->pieces_.used / sizeof(SMRange);

  LiteralEncoding encoding = LITERAL_ENCODING_ORDINARY;
  for (size_t i = 0; i != count; ++i) {
    LiteralEncoding e = ParseString_getEncoding(pieces[i], NULL);
    if (e == LITERAL_ENCODING_ORDINARY || e == encoding)
      continue;
    if (encoding == LITERAL_ENCODING_ORDINARY) {
      encoding = e;
      continue;
    }
    SourceMgr_reportError(
        ts->sm_, pieces[i].start, "unsupported non-standard concatenation of string literals");
    out->flags |= CTOKEN_FLAG_ERROR;
  }

  // One piece is decoded in place; several one by one, each appended.
  StringBuffer_clear(&slot->data_);
  for (size_t i = 0; i != count && !failed; ++i) {
    LiteralEncoding e = ParseString_getEncoding(pieces[i], NULL);
    if (e != LITERAL_ENCODING_ORDINARY && e != encoding)
      continue;
    if (count == 1) {
      failed = !decodePiece(ts, pieces[i], encoding, &slot->data_);
    } else {
      failed = !decodePiece(ts, pieces[i], encoding, &ts->piece_);
      StringBuffer_appendStringBuffer(&slot->data_, &ts->piece_);
    }
  }
  if (failed) {
    out->flags |= CTOKEN_FLAG_ERROR;
    StringBuffer_clear(&slot->data_);
  }

  out->u.string.data = slot->data_.data;
  out->u.string.length = encoding == LITERAL_ENCODING_ORDINARY || encoding == LITERAL_ENCODING_UTF8
      ? slot->data_.length
      : slot->data_.length / sizeof(uint32_t);
  out->u.string.encoding = encoding;
  out->u.string.unitSize = ts->unitSizes_[encoding];
  out->u.string.pieces = pieces;
  out->u.string.pieceCount = count;
}

/// Read the next C token from the preprocessor and convert it into \p slot, reporting its
/// diagnostics. White space, new-lines, pragma runs and TOK_OTHER (reported) are dropped.
///
/// \param ts The stream.
/// \param slot The slot to fill.
static void fill(TokenStream *ts, TokenStreamSlot *slot) {
  CToken *out = &slot->tok_;
  const Token *tok;
  while ((tok = nextSignificant(ts))->kind == TOK_OTHER) {
    SourceMgr_reportErrorWithRange(
        ts->sm_,
        tok->range,
        "stray '%.*s' in program",
        (int)SMRange_size(tok->range),
        tok->range.start);
  }

  memset(out, 0, sizeof(*out));
  out->kind = tok->kind;
  out->range = tok->range;
  // The lexer has reported the error of a malformed token: it is not decoded again.
  if (tok->flags & TOKEN_FLAG_ERROR)
    out->flags |= CTOKEN_FLAG_ERROR;

  switch (tok->kind) {
  case TOK_IDENT:
    out->u.ident = IdentTable_get(ts->idents_, tok->u.ident);
    if (out->u.ident->keyword != KW_NONE)
      out->kind = CTOK_KEYWORD;
    break;
  case TOK_NUMBER:
    if (tok->flags & TOKEN_FLAG_FLOATING) {
      out->kind = CTOK_FLOAT_CONST;
      if (!(out->flags & CTOKEN_FLAG_ERROR))
        convertFloat(ts, tok, out);
    } else {
      out->kind = CTOK_INT_CONST;
      if (!(out->flags & CTOKEN_FLAG_ERROR))
        convertInt(ts, tok, out);
    }
    break;
  case TOK_CHAR_CONST:
    if (out->flags & CTOKEN_FLAG_ERROR)
      out->u.charConst.encoding = ParseString_getEncoding(tok->range, NULL);
    else
      convertChar(ts, tok, &slot->data_, out);
    break;
  case TOK_STRING:
    convertString(ts, tok, slot);
    break;
  default:
    break;
  }
}

/// \param ts The stream.
/// \param n A position in the lookahead.
/// \return the slot of the token \p n positions ahead.
static inline TokenStreamSlot *slotAt(TokenStream *ts, unsigned n) {
  return &ts->slots_[(ts->head_ + n) % TOKEN_STREAM_SLOTS];
}

const CToken *TokenStream_peek(TokenStream *ts, unsigned n) {
  assert(n < TOKEN_STREAM_LOOKAHEAD && "the lookahead holds TOKEN_STREAM_LOOKAHEAD tokens");
  while (ts->count_ <= n) {
    fill(ts, slotAt(ts, ts->count_));
    ++ts->count_;
  }
  return &slotAt(ts, n)->tok_;
}

/// \param opener TOK_LPAREN, TOK_LBRACKET or TOK_LBRACE.
/// \return the index of its depth in TokenStream::depths_.
static unsigned depthIndex(TokenKind opener) {
  switch (opener) {
  case TOK_LPAREN:
    return 0;
  case TOK_LBRACKET:
    return 1;
  case TOK_LBRACE:
    return 2;
  default:
    assert(false && "the opener is (, [ or {");
    return 0;
  }
}

const CToken *TokenStream_next(TokenStream *ts) {
  const CToken *tok = TokenStream_peek(ts, 0);
  ts->head_ = (ts->head_ + 1) % TOKEN_STREAM_SLOTS;
  --ts->count_;
  switch (tok->kind) {
  case TOK_LPAREN:
    ++ts->depths_[0];
    break;
  case TOK_RPAREN:
    --ts->depths_[0];
    break;
  case TOK_LBRACKET:
    ++ts->depths_[1];
    break;
  case TOK_RBRACKET:
    --ts->depths_[1];
    break;
  case TOK_LBRACE:
    ++ts->depths_[2];
    break;
  case TOK_RBRACE:
    --ts->depths_[2];
    break;
  default:
    break;
  }
  return tok;
}

int TokenStream_depth(const TokenStream *ts, TokenKind opener) {
  return ts->depths_[depthIndex(opener)];
}

void TokenStream_setDepth(TokenStream *ts, TokenKind opener, int depth) {
  ts->depths_[depthIndex(opener)] = depth;
}
