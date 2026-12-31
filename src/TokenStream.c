/// \file TokenStream.c
/// The token stream: the conversion of the preprocessor's tokens into C tokens, the
/// concatenation of string literals, pragma runs and #pragma pack, the ring of lookahead slots
/// and the bracket depths.

#include "TokenStream.h"

#include "ParseHostFloat.h"
#include "ParseHostInt.h"

#include <assert.h>
#include <string.h>

/// The number of slots of the ring: the consumed token and the lookahead.
#define TOKEN_STREAM_SLOTS (TOKEN_STREAM_LOOKAHEAD + 1)

/// The names of the floating types, indexed by ParsedFloatKind.
static const char *const kFloatTypeNames[] = {
    [PARSED_FLOAT] = "float",
    [PARSED_DOUBLE] = "double",
    [PARSED_LDOUBLE] = "long double",
    [PARSED_FLOAT16] = "_Float16",
};

/// Check a floating constant, reporting its errors. Its value is computed in the target's
/// format of its type, as ConstValue_fromFloatLiteral() computes it, so that one too large or
/// too small for the type is diagnosed; a decimal one only where this host has a type of that
/// format (see ParseHostFloat_parseAs()), elsewhere only its form is checked.
///
/// \param ts The stream.
/// \param range The constant: a pp-number.
/// \param kind Receives the type its suffix gives (PARSED_DOUBLE on error).
/// \return false if an error was reported.
static bool checkFloatingConstant(TokenStream *ts, SMRange range, ParsedFloatKind *kind) {
  if (!ParseHostFloat_validate(ts->sm_, range, kind))
    return false;
  ConstFloat value;
  return ParseHostFloat_parseAs(
      ts->sm_, range, ts->floatFormats_[*kind], kFloatTypeNames[*kind], true, &value);
}

const char *CToken_kindName(int kind) {
  switch (kind) {
  case CTOK_KEYWORD:
    return "KEYWORD";
  case CTOK_INT_CONST:
    return "INT_CONST";
  case CTOK_FLOAT_CONST:
    return "FLOAT_CONST";
  case CTOK_PRAGMA_PACK:
    return "PRAGMA_PACK";
  default:
    return TokenKind_str((TokenKind)kind);
  }
}

void TokenStream_registerPragmas(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  PP_setExpandedPragma(
      pp, StringTable_getString(PP_getIdentTable(pp), StringRef_fromCString("pack")));
}

void TokenStream_init(TokenStream *ts, PP *pp, IdentTable *idents, const Target *target) {
  assert(ts && pp && idents);
  ts->pp_ = pp;
  ts->sm_ = PP_getSourceMgr(pp);
  ts->idents_ = idents;
  ts->charSigned_ = !target || target->charSigned;
  const Target *formats = target ? target : Target_getHost();
  ts->floatFormats_[PARSED_FLOAT] = formats ? formats->floatFormat : TARGET_FLOAT_IEEE_SINGLE;
  ts->floatFormats_[PARSED_DOUBLE] = formats ? formats->doubleFormat : TARGET_FLOAT_IEEE_DOUBLE;
  ts->floatFormats_[PARSED_LDOUBLE] =
      formats ? formats->longDoubleFormat : TARGET_FLOAT_IEEE_DOUBLE;
  ts->floatFormats_[PARSED_FLOAT16] = TARGET_FLOAT_IEEE_HALF;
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
    GrowableBuffer_init(&slot->pieces_, 4 * sizeof(SMRange));
  }
  ts->head_ = 0;
  ts->count_ = 0;
  memset(ts->depths_, 0, sizeof(ts->depths_));
  ts->afterNewLine_ = true;
  ts->lineStart_ = false;
  ts->pendingLineStart_ = false;
  ts->hasPending_ = false;
  ts->deferNumbers_ = false;
  memset(&ts->pending_, 0, sizeof(ts->pending_));
  StringBuffer_init(&ts->piece_);
  GrowableBuffer_init(&ts->run_, 16 * sizeof(Token));
  memset(&ts->pack_, 0, sizeof(ts->pack_));
  ts->sawDeclarationPragma_ = false;
}

void TokenStream_done(TokenStream *ts) {
  for (unsigned i = 0; i != TOKEN_STREAM_SLOTS; ++i) {
    StringBuffer_done(&ts->slots_[i].data_);
    GrowableBuffer_done(&ts->slots_[i].pieces_);
  }
  StringBuffer_done(&ts->piece_);
  GrowableBuffer_done(&ts->run_);
}

/// Parse an integer constant: report its errors, and Clang's warning for a decimal constant
/// without `u` too large for every signed type (C11 6.4.4.1p5 gives it no type; Clang takes it as
/// unsigned long long). One above 2^64-1 is Clang's error `integer literal is too large to be
/// represented in any integer type`, after which it keeps its low 64 bits, as in Clang.
///
/// \param ts The stream.
/// \param range The pp-number.
/// \param pi Receives the constant as ParseHostInt_parseAllowTooLarge() gives it.
/// \param tooLarge Receives whether it is above 2^64-1 (reported).
/// \return false if an error was reported, but that of a constant too large.
static bool parseInt(TokenStream *ts, SMRange range, ParsedInt *pi, bool *tooLarge) {
  bool ok = ParseHostInt_parseAllowTooLarge(ts->sm_, range, pi, tooLarge);
  if (ok && *tooLarge) {
    SourceMgr_reportErrorWithRange(
        ts->sm_, range, "integer literal is too large to be represented in any integer type");
    return true;
  }
  if (pi->radix == 10 && !pi->u && hostmax_to_uintmax_t(pi->value) > ts->llongMax_) {
    SourceMgr_reportWarningWithRange(
        ts->sm_,
        range,
        WARN_IMPLICITLY_UNSIGNED_LITERAL,
        "integer literal is too large to be represented in a signed integer type, interpreting "
        "as unsigned");
  }
  return ok;
}

/// Convert an integer constant into \p out (see parseInt()).
///
/// \param ts The stream.
/// \param range The pp-number.
/// \param out The token being converted.
static void convertInt(TokenStream *ts, SMRange range, CToken *out) {
  ParsedInt pi;
  bool tooLarge = false;
  if (!parseInt(ts, range, &pi, &tooLarge))
    out->flags |= CTOKEN_FLAG_ERROR | CTOKEN_FLAG_UNUSABLE;
  out->u.intConst.tooLarge = tooLarge;
  out->u.intConst.value = pi.value;
  out->u.intConst.radix = pi.radix;
  out->u.intConst.u = pi.u;
  out->u.intConst.lc = pi.lc;
}

/// Convert a floating constant into \p out: check it (see checkFloatingConstant())
/// and record its suffix.
///
/// \param ts The stream.
/// \param range The pp-number.
/// \param out The token being converted.
static void convertFloat(TokenStream *ts, SMRange range, CToken *out) {
  ParsedFloatKind kind = PARSED_DOUBLE;
  if (!checkFloatingConstant(ts, range, &kind)) {
    out->flags |= CTOKEN_FLAG_ERROR | CTOKEN_FLAG_UNUSABLE;
    kind = PARSED_DOUBLE;
  }
  static const char suffixes[] = {
      [PARSED_FLOAT] = 'f', [PARSED_DOUBLE] = 0, [PARSED_LDOUBLE] = 'L', [PARSED_FLOAT16] = 'h'};
  out->u.floatConst.suffix = suffixes[kind];
}

/// Convert the numeric constant \p out, whose kind and range are set (see convertInt() and
/// convertFloat()).
///
/// \param ts The stream.
/// \param out The token being converted.
static void convertNumber(TokenStream *ts, CToken *out) {
  if (out->kind == CTOK_FLOAT_CONST)
    convertFloat(ts, out->range, out);
  else
    convertInt(ts, out->range, out);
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
  bool unusable = false;
  if (encoding != LITERAL_ENCODING_ORDINARY) {
    if (!ParseString_parseWideLiteral(
            ts->sm_, tok->range, true, encoding, ts->unitSizes_[encoding], &unusable, buf)) {
      out->flags |= CTOKEN_FLAG_ERROR | (unusable ? CTOKEN_FLAG_UNUSABLE : 0);
      return;
    }
    assert(buf->length == sizeof(uint32_t) && "a valid character constant has one code unit");
    memcpy(&out->u.charConst.value, buf->data, sizeof(uint32_t));
    return;
  }

  size_t chars = 0;
  if (!ParseString_parseCharConstant(ts->sm_, tok->range, &unusable, buf, &chars)) {
    out->flags |= CTOKEN_FLAG_ERROR | (unusable ? CTOKEN_FLAG_UNUSABLE : 0);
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

/// The mark nextSignificant() returns for a `pack` run: the token is TokenStream::pack_.
static const Token s_packMark = {.kind = TOK_PRAGMA};

/// \param tok A token.
/// \param name A NUL-terminated name.
/// \return true if \p tok is the identifier \p name.
static bool isNamed(const Token *tok, const char *name) {
  return tok->kind == TOK_IDENT && strcmp(tok->u.ident->data, name) == 0;
}

/// \param ts The stream.
/// \param tok A token of a run.
/// \return the record of \p tok if it is an identifier that is not a keyword (as Clang reads a
///   pragma, a keyword is not an identifier), otherwise NULL.
static Ident *plainIdent(TokenStream *ts, const Token *tok) {
  if (tok->kind != TOK_IDENT)
    return NULL;
  Ident *ident = IdentTable_get(ts->idents_, tok->u.ident);
  return ident->keyword == KW_NONE ? ident : NULL;
}

/// \param pragma The TOK_PRAGMA of a run.
/// \return true if the run was made by the _Pragma operator: its TOK_PRAGMA is the `_Pragma`
///   token, while that of a #pragma line is the word `pragma`.
static bool isOperatorRun(const Token *pragma) {
  return *pragma->range.start == '_';
}

/// \param pragma The TOK_PRAGMA of a run.
/// \param tok A token of the run.
/// \return where a diagnostic about \p tok goes: \p tok itself in a #pragma line; `_Pragma` in a
///   run of the operator.
static SMLoc runDiagLoc(const Token *pragma, const Token *tok) {
  return isOperatorRun(pragma) ? pragma->range.start : tok->range.start;
}

/// Warn about a malformed #pragma pack (with Clang's texts).
///
/// \param ts The stream.
/// \param pragma The TOK_PRAGMA of the run.
/// \param tok The offending token.
/// \param msg The text.
static void warnPack(TokenStream *ts, const Token *pragma, const Token *tok, const char *msg) {
  SourceMgr_reportWarning(ts->sm_, runDiagLoc(pragma, tok), WARN_NONE, "%s", msg);
}

/// Read the value N of a #pragma pack: an integer constant 0, 1, 2, 4, 8 or 16. The constant is
/// checked as one outside a pragma is, with its errors and warnings (see parseInt() and
/// checkFloatingConstant()); after an error it is dropped without another word, as in Clang.
///
/// \param ts The stream.
/// \param pragma The TOK_PRAGMA of the run.
/// \param name The token `pack`, where an invalid value is reported.
/// \param tok The pp-number.
/// \param value Receives the value.
/// \return false if an error of the constant, or the warning that the value is invalid, was
///   reported.
static bool packValue(
    TokenStream *ts,
    const Token *pragma,
    const Token *name,
    const Token *tok,
    unsigned *value) {
  if (tok->flags & TOKEN_FLAG_FLOATING) {
    ParsedFloatKind kind = PARSED_DOUBLE;
    if (!checkFloatingConstant(ts, tok->range, &kind))
      return false;
  } else {
    ParsedInt pi;
    bool tooLarge = false;
    if (!parseInt(ts, tok->range, &pi, &tooLarge) || tooLarge)
      return false;
    uintmax_t v = hostmax_to_uintmax_t(pi.value);
    if (v <= 16 && (v & (v - 1)) == 0) {
      *value = (unsigned)v;
      return true;
    }
  }
  warnPack(ts, pragma, name, "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'");
  return false;
}

/// Interpret the `pack` run in TokenStream::run_ into TokenStream::pack_, as Clang reads it.
///
/// \param ts The stream.
/// \param pragma The TOK_PRAGMA of the run.
/// \return true if it is well-formed; otherwise it has been warned about.
static bool interpretPack(TokenStream *ts, const Token *pragma) {
  // The run ends with its TOK_PRAGMA_END, which no rule reads past.
  const Token *toks = (const Token *)ts->run_.data;
  const Token *name = toks;
  const Token *tok = toks + 1;
  if (tok->kind != TOK_LPAREN) {
    warnPack(ts, pragma, tok, "missing '(' after '#pragma pack' - ignoring");
    return false;
  }
  ++tok;
  CToken *out = &ts->pack_;
  memset(out, 0, sizeof(*out));
  out->kind = CTOK_PRAGMA_PACK;
  out->range = isOperatorRun(pragma) ? pragma->range : name->range;
  out->u.pragmaPack.action = PRAGMA_PACK_RESET;
  const Token *value = NULL;
  if (tok->kind == TOK_NUMBER) {
    out->u.pragmaPack.action = PRAGMA_PACK_SET;
    value = tok++;
  } else if (plainIdent(ts, tok)) {
    if (isNamed(tok, "show")) {
      out->u.pragmaPack.action = PRAGMA_PACK_SHOW;
      ++tok;
    } else {
      if (isNamed(tok, "push")) {
        out->u.pragmaPack.action = PRAGMA_PACK_PUSH;
      } else if (isNamed(tok, "pop")) {
        out->u.pragmaPack.action = PRAGMA_PACK_POP;
      } else {
        warnPack(ts, pragma, tok, "unknown action for '#pragma pack' - ignored");
        return false;
      }
      if ((++tok)->kind == TOK_COMMA) {
        ++tok;
        if (tok->kind == TOK_NUMBER) {
          value = tok++;
        } else if ((out->u.pragmaPack.ident = plainIdent(ts, tok)) != NULL) {
          if ((++tok)->kind == TOK_COMMA) {
            if ((++tok)->kind != TOK_NUMBER) {
              warnPack(
                  ts, pragma, tok, "expected integer or identifier in '#pragma pack' - ignored");
              return false;
            }
            value = tok++;
          }
        } else {
          warnPack(ts, pragma, tok, "expected integer or identifier in '#pragma pack' - ignored");
          return false;
        }
      }
    }
  }
  if (tok->kind != TOK_RPAREN) {
    warnPack(ts, pragma, tok, "missing ')' after '#pragma pack' - ignoring");
    return false;
  }
  if ((++tok)->kind != TOK_PRAGMA_END) {
    warnPack(ts, pragma, tok, "extra tokens at end of '#pragma pack' - ignored");
    return false;
  }
  if (value) {
    out->u.pragmaPack.hasValue = true;
    if (!packValue(ts, pragma, name, value, &out->u.pragmaPack.value))
      return false;
  }
  return true;
}

/// \param first The first token of a run, followed by at least its TOK_PRAGMA_END.
/// \return true if the run is one of a pragma Clang's parser takes as a declaration (see
///   TokenStream_sawDeclarationPragma()).
static bool isDeclarationPragma(const Token *first) {
  if (isNamed(first, "weak") || isNamed(first, "redefine_extname") || isNamed(first, "unused") ||
      isNamed(first, "float_control"))
    return true;
  const Token *second = first->kind == TOK_PRAGMA_END ? first : first + 1;
  if (isNamed(first, "GCC"))
    return isNamed(second, "visibility");
  if (isNamed(first, "clang"))
    return isNamed(second, "fp") || isNamed(second, "attribute");
  return isNamed(first, "STDC") &&
      (isNamed(second, "FP_CONTRACT") || isNamed(second, "FENV_ACCESS") ||
       isNamed(second, "FENV_ROUND") || isNamed(second, "CX_LIMITED_RANGE"));
}

/// Consume a pragma run whole, before any of its tokens is converted or counted, and interpret
/// it (see the file comment of TokenStream.h).
///
/// \param ts The stream.
/// \param pragma The TOK_PRAGMA of the run, just read.
/// \return true if the run is a well-formed #pragma pack: its token is TokenStream::pack_.
static bool consumeRun(TokenStream *ts, const Token *pragma) {
  Token start = *pragma;
  GrowableBuffer_clear(&ts->run_);
  const Token *tok;
  do {
    tok = PP_next(ts->pp_);
    if (tok->kind != TOK_WHITESPACE)
      GrowableBuffer_append(&ts->run_, tok, sizeof(Token));
  } while (tok->kind != TOK_PRAGMA_END);

  // The run ends with its TOK_PRAGMA_END, which no test reads past.
  const Token *first = (const Token *)ts->run_.data;
  if (isNamed(first, "pack"))
    return interpretPack(ts, &start);
  if (isDeclarationPragma(first))
    ts->sawDeclarationPragma_ = true;
  if (isNamed(first, "ms_struct"))
    SourceMgr_reportError(ts->sm_, runDiagLoc(&start, first), "#pragma ms_struct is not supported");
  else if (isNamed(first, "options") && isNamed(first + 1, "align"))
    SourceMgr_reportError(
        ts->sm_, runDiagLoc(&start, first), "#pragma options align is not supported");
  return false;
}

/// Read the next significant token: the pending token if there is one, otherwise the next token
/// of the preprocessor that is not white space, a new-line or part of a pragma run. Each pragma
/// run on the way is consumed whole and interpreted (see consumeRun()), before any of its tokens
/// is converted or counted; a well-formed `pack` run is returned as s_packMark. Whether a
/// new-line came before it is left in TokenStream::lineStart_.
///
/// \param ts The stream.
/// \return the token, valid until the next call.
static const Token *nextSignificant(TokenStream *ts) {
  if (ts->hasPending_) {
    ts->hasPending_ = false;
    ts->lineStart_ = ts->pendingLineStart_;
    return &ts->pending_;
  }
  for (;;) {
    const Token *tok = PP_next(ts->pp_);
    if (tok->kind == TOK_EOL)
      ts->afterNewLine_ = true;
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL)
      continue;
    // The run's tokens replace the token read: its kind is looked at before.
    bool pack = tok->kind == TOK_PRAGMA;
    if (pack && !consumeRun(ts, tok))
      continue;
    ts->lineStart_ = ts->afterNewLine_;
    ts->afterNewLine_ = false;
    return pack ? &s_packMark : tok;
  }
}

/// Collect the pieces of a string into the slot: \p first and the string literals that follow
/// it. The token after them is kept as the pending token (s_packMark if it is a #pragma pack,
/// which separates two strings).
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
  ts->pendingLineStart_ = ts->lineStart_;
  ts->hasPending_ = true;
  return lexError;
}

/// Decode one piece of a string in \p encoding into \p out (see ParseString_parsePiece()).
///
/// \param ts The stream.
/// \param range The piece.
/// \param encoding The encoding of the whole string.
/// \param groupError See ParseString_parsePiece().
/// \param out Receives the bytes or units (cleared first).
/// \return false if the piece has an error.
static bool decodePiece(
    TokenStream *ts,
    SMRange range,
    LiteralEncoding encoding,
    bool *groupError,
    StringBuffer *out) {
  return ParseString_parsePiece(
      ts->sm_, range, encoding, ts->unitSizes_[encoding], groupError, out);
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
  bool lexError = collectPieces(ts, first, slot);
  bool failed = lexError;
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

  // One piece is decoded in place; several one by one, each appended. A piece that fails does
  // not stop the others: each reports its own error, but for the errors Clang does not report
  // after some others (see ParseString_parsePiece()).
  bool groupError = (out->flags & CTOKEN_FLAG_ERROR) != 0;
  StringBuffer_clear(&slot->data_);
  for (size_t i = 0; i != count && !lexError; ++i) {
    LiteralEncoding e = ParseString_getEncoding(pieces[i], NULL);
    if (e != LITERAL_ENCODING_ORDINARY && e != encoding)
      continue;
    if (count == 1) {
      failed = !decodePiece(ts, pieces[i], encoding, &groupError, &slot->data_);
    } else if (decodePiece(ts, pieces[i], encoding, &groupError, &ts->piece_)) {
      StringBuffer_appendStringBuffer(&slot->data_, &ts->piece_);
    } else {
      failed = true;
    }
  }
  if (failed) {
    out->flags |= CTOKEN_FLAG_ERROR;
    StringBuffer_clear(&slot->data_);
  }
  if (lexError || groupError)
    out->flags |= CTOKEN_FLAG_UNUSABLE;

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
/// diagnostics. White space, new-lines, pragma runs other than a #pragma pack, and TOK_OTHER
/// (reported) are dropped.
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

  if (tok->kind == TOK_PRAGMA) {
    // s_packMark, or its copy as the pending token.
    *out = ts->pack_;
    return;
  }

  memset(out, 0, sizeof(*out));
  out->kind = tok->kind;
  out->range = tok->range;
  // The lexer has reported the error of a malformed token: it is not decoded again.
  if (tok->flags & TOKEN_FLAG_ERROR)
    out->flags |= CTOKEN_FLAG_ERROR | CTOKEN_FLAG_UNUSABLE;
  if (ts->lineStart_)
    out->flags |= CTOKEN_FLAG_LINE_START;
  if (tok->flags & TOKEN_FLAG_AFTER_EMPTY_MACRO)
    out->flags |= CTOKEN_FLAG_AFTER_EMPTY_MACRO;

  switch (tok->kind) {
  case TOK_IDENT:
    out->u.ident = IdentTable_get(ts->idents_, tok->u.ident);
    if (out->u.ident->keyword != KW_NONE)
      out->kind = CTOK_KEYWORD;
    break;
  case TOK_NUMBER:
    out->kind = tok->flags & TOKEN_FLAG_FLOATING ? CTOK_FLOAT_CONST : CTOK_INT_CONST;
    if (out->flags & CTOKEN_FLAG_ERROR)
      break;
    if (ts->deferNumbers_)
      out->flags |= CTOKEN_FLAG_UNCONVERTED;
    else
      convertNumber(ts, out);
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
    // Nothing after a #pragma pack is read until it is consumed: it is the last token filled.
    if (ts->count_ && slotAt(ts, ts->count_ - 1)->tok_.kind == CTOK_PRAGMA_PACK)
      return &slotAt(ts, ts->count_ - 1)->tok_;
    fill(ts, slotAt(ts, ts->count_));
    ++ts->count_;
  }
  return &slotAt(ts, n)->tok_;
}

void TokenStream_setDeferNumbers(TokenStream *ts, bool defer) {
  assert(!ts->count_ && "no token read yet");
  ts->deferNumbers_ = defer;
}

const CToken *TokenStream_convertNumber(TokenStream *ts) {
  TokenStream_peek(ts, 0);
  CToken *tok = &slotAt(ts, 0)->tok_;
  if (tok->flags & CTOKEN_FLAG_UNCONVERTED) {
    tok->flags &= ~(unsigned)CTOKEN_FLAG_UNCONVERTED;
    convertNumber(ts, tok);
  }
  return tok;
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

bool TokenStream_sawDeclarationPragma(const TokenStream *ts) {
  return ts->sawDeclarationPragma_;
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
