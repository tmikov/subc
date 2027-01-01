#ifndef TOKENSTREAM_H
#define TOKENSTREAM_H

/// \file TokenStream.h
/// TokenStream - the C tokens of a translation unit, between the preprocessor and the parser.
///
/// The stream reads the preprocessor's tokens with PP_next() and turns them into C tokens
/// (CToken): white space and new-lines are dropped; every pragma run (TOK_PRAGMA ...
/// TOK_PRAGMA_END) is consumed whole, before any of its tokens is converted or counted, and
/// interpreted at once (see "Pragmas" below); an identifier that is a keyword becomes
/// CTOK_KEYWORD (after macro expansion, so a keyword spelled by a macro or by `##` is one);
/// adjacent string literals are joined into one TOK_STRING (C11 6.4.5p5, see CToken::u.string);
/// pp-numbers, character constants and string literals are converted, their errors reported
/// through the preprocessor's SourceMgr; a TOK_OTHER is reported and dropped (it is a pp-token but
/// not a token, C11 6.4p2).
///
/// A token is converted, and its diagnostics reported, once: when it enters the lookahead, which
/// holds up to TOKEN_STREAM_LOOKAHEAD tokens. Converting a string literal reads the next
/// significant preprocessor token too, to see whether another piece follows: the directives
/// after the last piece run then, and the preprocessor's diagnostics about that token come before
/// those of the string. A pragma run between two pieces does not separate them, a malformed or
/// unsupported one included; only a well-formed `pack` run does. The stream also counts the depth
/// of `(`, `[` and `{` among the consumed tokens, for the parser's error recovery.
///
/// Pragmas. A run whose first token is the identifier `pack` (`#pragma pack` or
/// `_Pragma("pack ...")`) becomes one CTOK_PRAGMA_PACK token at the place of the run, also in
/// the middle of a construct or between two string literals, which it separates. Its operand is
/// macro-expanded if the preprocessor has been told to (TokenStream_registerPragmas(), before it
/// was started); otherwise it is taken as written. Its forms are Clang's:
///
///     pack(N)  pack()  pack(show)  pack(push[, id][, N])  pack(pop[, id][, N])
///
/// where N is an integer constant: 0 (the default), 1, 2, 4, 8 or 16; and id an identifier that is
/// not a keyword. A malformed one is a warning, with Clang's text, and produces no token: "missing
/// '(' after '#pragma pack' - ignoring", "unknown action for '#pragma pack' - ignored", "expected
/// integer or identifier in '#pragma pack' - ignored", "missing ')' after '#pragma pack' -
/// ignoring", "extra tokens at end of '#pragma pack' - ignored", or, for any other value of N
/// (a floating constant included), "expected #pragma pack parameter to be '1', '2', '4', '8', or
/// '16'". The constant is checked as one outside a pragma is, with its errors and warnings; one
/// with an error reports that error only. A run whose first token is `ms_struct` is the error
/// "#pragma ms_struct is not supported": subc does not lay out structures as Microsoft does, and
/// ignoring it would change the layout silently. For the same reason a run that begins with
/// `options align` is the error "#pragma options align is not supported" (Clang lays out
/// structures by it, on Linux too). Every other run is dropped without a diagnostic; whether one
/// of the pragmas Clang takes as a declaration was among them is recorded for the parser (see
/// TokenStream_sawDeclarationPragma()). The diagnostics of a #pragma line are located at the token
/// they are about; those of a _Pragma operator at `_Pragma`, as Clang does.
///
/// The lookahead stops at a CTOK_PRAGMA_PACK: until it is consumed, nothing after it is read
/// from the preprocessor, converted or reported, so that the parser acts on it before what
/// follows it is seen.

#include "GrowableBuffer.h"
#include "HostTypes.h"
#include "IdentTable.h"
#include "PP.h"
#include "ParseHostFloat.h"
#include "ParseString.h"
#include "StringBuffer.h"
#include "Target.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// The number of tokens TokenStream_peek() can see ahead.
#define TOKEN_STREAM_LOOKAHEAD 4

/// The kinds of C tokens that the preprocessor does not have. They follow the values of
/// TokenKind, so that CToken::kind holds either.
typedef enum CTokenKind {
  /// A keyword: Ident::keyword of CToken::u.ident tells which.
  CTOK_KEYWORD = TOK_NUM_KINDS,
  /// An integer constant: a pp-number without TOKEN_FLAG_FLOATING.
  CTOK_INT_CONST,
  /// A floating constant: a pp-number with TOKEN_FLAG_FLOATING, also when it is malformed.
  CTOK_FLOAT_CONST,
  /// A well-formed `#pragma pack` (see the file comment): CToken::u.pragmaPack.
  CTOK_PRAGMA_PACK,
} CTokenKind;

/// What a #pragma pack does.
typedef enum PragmaPackAction {
  PRAGMA_PACK_SET, ///< pack(N): the current alignment is N
  PRAGMA_PACK_RESET, ///< pack(): the default
  PRAGMA_PACK_PUSH, ///< pack(push[, id][, N]): push the current one, then set N if given
  PRAGMA_PACK_POP, ///< pack(pop[, id][, N]): pop (to id if given), then set N if given
  PRAGMA_PACK_SHOW, ///< pack(show): report the current alignment (sema acts on it)
} PragmaPackAction;

/// Bits of CToken::flags.
enum CTokenFlag {
  /// An error was reported for the token, by the lexer or by the stream (a warning does not set
  /// it, nor the error of an integer constant too large, see CToken::u.intConst): its value is
  /// not meaningful (0, or an empty string; for the contents of a string
  /// whose pieces have different prefixes, see CToken::u.string).
  CTOKEN_FLAG_ERROR = 1,
  /// The token is the first of its line, as Clang's Token::isAtStartOfLine() says: a new-line
  /// separates it from the token before it in the preprocessor's output (or it is the first).
  CTOKEN_FLAG_LINE_START = 2,
  /// A numeric constant not converted yet (see TokenStream_setDeferNumbers()): its value is not
  /// meaningful, and its errors are not reported yet.
  CTOKEN_FLAG_UNCONVERTED = 4,
  /// The error of a constant or a string flagged CTOKEN_FLAG_ERROR is one after which Clang makes
  /// no expression of it: any error of the lexer or of a number, prefixes that cannot be joined, a
  /// character constant whose character does not fit, and every bad escape sequence but `\x`
  /// without digits, an octal one out of range and an unknown one.
  CTOKEN_FLAG_UNUSABLE = 8,
  /// The token is right after a macro that expands to nothing (see TOKEN_FLAG_AFTER_EMPTY_MACRO).
  CTOKEN_FLAG_AFTER_EMPTY_MACRO = 16,
};

/// A C token.
typedef struct CToken {
  /// A TokenKind (a punctuator, TOK_IDENT, TOK_CHAR_CONST, TOK_STRING or TOK_EOF) or a
  /// CTokenKind. An int rather than either enum, so that both kinds of values can be compared
  /// with it and switched on without warnings.
  int kind;
  /// A combination of CTokenFlag bits.
  uint8_t flags;
  /// The spelling of the token, as the preprocessor gives it (in a source buffer or a buffer of
  /// the preprocessor, see Token::range). For a TOK_STRING of several string literals, that of
  /// the first: they may be in different buffers, so no range spans them. For a
  /// CTOK_PRAGMA_PACK, where the diagnostics about the pragma go: the word `pack` of a #pragma
  /// line, the `_Pragma` of an operator.
  SMRange range;

  /// The value of the token, by kind.
  union {
    /// TOK_IDENT and CTOK_KEYWORD: the record of the identifier.
    Ident *ident;
    /// CTOK_INT_CONST: the constant as ParseHostInt_parse() gives it (all 0 on error). The type
    /// is chosen from it later.
    struct {
      /// The value.
      hostmax_t value;
      /// 10, 8 or 16 (0 on error).
      uint8_t radix;
      /// Whether the suffix has `u` or `U`.
      bool u;
      /// The number of `l` or `L` of the suffix: 0, 1 or 2.
      uint8_t lc;
      /// Whether the value is above 2^64-1: Clang's error `integer literal is too large to be
      /// represented in any integer type` was reported, and, as in Clang, the constant is the
      /// low 64 bits of its value, of type `unsigned long long` (CTOKEN_FLAG_ERROR is not set).
      bool tooLarge;
    } intConst;
    /// CTOK_FLOAT_CONST. The value is computed later, from CToken::range.
    struct {
      /// The suffix: 0 (double), 'f' (float), 'L' (long double) or 'h' (`_Float16`, the suffix
      /// `f16` or `F16`); 0 on error.
      char suffix;
    } floatConst;
    /// TOK_CHAR_CONST (0 on error).
    struct {
      /// For an ordinary constant, the 32 bits of its value as an int (C11 6.4.4.4p10): one
      /// character is its byte converted to the target's plain char, then to int; several are
      /// the base-256 number of their bytes, truncated to 32 bits. For a prefixed one, its code
      /// unit.
      uint32_t value;
      /// The encoding its prefix names.
      LiteralEncoding encoding;
      /// Whether an ordinary constant has more than one character.
      bool multiChar;
    } charConst;
    /// TOK_STRING: adjacent string literal tokens (the pieces), with nothing but white space,
    /// new-lines, directives and ignored pragma runs between them, joined. Their encoding is
    /// that of their prefixes: ordinary if none has one, otherwise the prefix the prefixed pieces
    /// share. Prefixed pieces with different prefixes are an error, `unsupported non-standard
    /// concatenation of string literals`, reported at each piece whose prefix is not that of the
    /// first prefixed piece; the token is then flagged, and its contents are those of the other
    /// pieces. Each piece is decoded in the encoding of the whole (an escape sequence never spans
    /// two pieces, and the characters of an unprefixed piece are converted to the encoding), and
    /// the contents are their concatenation. If a piece was malformed in the lexer, none is
    /// decoded; otherwise each is, also after one whose decoding fails, and reports its own
    /// error, except an out-of-range hex escape after the errors that Clang does not report it
    /// after (see ParseString_parsePiece()); the contents are empty if one fails.
    /// The contents are owned by the stream and valid as long as the token.
    struct {
      /// The contents, without a terminating NUL: for LITERAL_ENCODING_ORDINARY and
      /// LITERAL_ENCODING_UTF8 \c length bytes; for the other encodings \c length code units,
      /// each stored as a uint32_t in host byte order.
      const char *data;
      /// The number of bytes or code units of \c data.
      size_t length;
      /// The encoding.
      LiteralEncoding encoding;
      /// The size in bytes of a code unit of \c encoding on the target (see
      /// ParseString_getUnitSize()).
      unsigned unitSize;
      /// The ranges of the string literal tokens that make the string, in order.
      const SMRange *pieces;
      /// The number of \c pieces.
      size_t pieceCount;
    } string;
    /// CTOK_PRAGMA_PACK: the action, whether a value was written and the value N (an explicit 0
    /// is a value: pack(0) and pack(push, 0) reset to the default, as in Clang), and the
    /// identifier (NULL if none).
    struct {
      /// The action.
      PragmaPackAction action;
      /// Whether N was written (always for PRAGMA_PACK_SET, never for PRAGMA_PACK_RESET and
      /// PRAGMA_PACK_SHOW).
      bool hasValue;
      /// N: 0, 1, 2, 4, 8 or 16; 0 if not written.
      unsigned value;
      /// The record of the identifier of push or pop, or NULL.
      Ident *ident;
    } pragmaPack;
  } u;
} CToken;

/// A token of the lookahead, with the storage of its value. Private to TokenStream.
typedef struct TokenStreamSlot {
  /// The token.
  CToken tok_;
  /// The contents of a TOK_STRING token (CToken::u.string.data).
  StringBuffer data_;
  /// SMRange[]: the pieces of a TOK_STRING token (CToken::u.string.pieces).
  GrowableBuffer pieces_;
} TokenStreamSlot;

/// The C tokens of one translation unit. All fields private.
typedef struct TokenStream {
  /// The preprocessor the tokens come from.
  PP *pp_;
  /// Its source manager, which reports the diagnostics.
  SourceMgr *sm_;
  /// The records of the identifiers.
  IdentTable *idents_;
  /// Whether plain char is signed on the target.
  bool charSigned_;
  /// Indexed by ParsedFloatKind, the type of a floating constant: the format of that type,
  /// which the constant is checked in.
  TargetFloatFormat floatFormats_[PARSED_FLOAT16 + 1];
  /// The largest value of long long on the target.
  uint64_t llongMax_;
  /// Indexed by LiteralEncoding: the size in bytes of a code unit on the target.
  unsigned unitSizes_[LITERAL_ENCODING_UTF32 + 1];
  /// A ring: the last consumed token, then up to TOKEN_STREAM_LOOKAHEAD converted ones. The
  /// consumed token keeps its slot while the lookahead fills the others.
  TokenStreamSlot slots_[TOKEN_STREAM_LOOKAHEAD + 1];
  /// The slot of the next token (the first of the lookahead).
  unsigned head_;
  /// The number of converted tokens not consumed yet.
  unsigned count_;
  /// The depths of `(`, `[` and `{` among the consumed tokens.
  int depths_[3];
  /// Whether a new-line came after the last token nextSignificant() returned (or no token was
  /// returned yet).
  bool afterNewLine_;
  /// Whether a new-line came before the token nextSignificant() returned last.
  bool lineStart_;
  /// Whether a new-line came before \c pending_.
  bool pendingLineStart_;
  /// Whether \c pending_ holds a token.
  bool hasPending_;
  /// The token read after a string literal by nextSignificant(), to see whether another one
  /// follows, when it was not one: the next token to convert. Never white space, a new-line or
  /// a token of a pragma run, but it may be the copy of the mark of a `pack` run (a TOK_PRAGMA:
  /// the token is then \c pack_).
  Token pending_;
  /// The decoding of one piece of a string of several pieces, before it is appended.
  StringBuffer piece_;
  /// Token[]: the tokens of the pragma run being interpreted, without white space, its
  /// TOK_PRAGMA_END last.
  GrowableBuffer run_;
  /// Whether numeric constants are converted only when asked (TokenStream_convertNumber()).
  bool deferNumbers_;
  /// The CTOK_PRAGMA_PACK of the last `pack` run interpreted, until it is converted: it is the
  /// next token when the pending token or the next significant one is a TOK_PRAGMA (the mark of
  /// such a run, see nextSignificant()).
  CToken pack_;
  /// Whether a run of a pragma Clang takes as a declaration has been consumed (see
  /// TokenStream_sawDeclarationPragma()).
  bool sawDeclarationPragma_;
} TokenStream;

/// \param kind A value of CToken::kind.
/// \return the name of \p kind: TokenKind_str() of a TokenKind ("IDENT", "SEMI"...), otherwise
///   "KEYWORD", "INT_CONST", "FLOAT_CONST" or "PRAGMA_PACK".
const char *CToken_kindName(int kind);

/// Name to the preprocessor the pragmas whose operand the stream reads macro-expanded (see
/// PP_setExpandedPragma()): `pack`. Called before the preprocessor is started, by whoever runs
/// the stream; without it the operand is taken as written.
///
/// \param pp The preprocessor (must not be NULL), never started.
void TokenStream_registerPragmas(PP *pp);

/// Start a stream on \p pp, which must have been started on the source.
///
/// \param ts The stream to initialize (must not be NULL).
/// \param pp The preprocessor (must not be NULL); it must outlive the stream.
/// \param idents The identifier table over the preprocessor's identifiers (must not be NULL); it
///   must outlive the stream.
/// \param target The target, or NULL: plain char is then signed, long long has 64 bits, the
///   floating types have the formats of the host's target (see Target_getHost()), else binary32,
///   binary64 and binary64, and the code units have the sizes
///   ParseString_getUnitSize() gives without a target. It is read during the call and need not
///   outlive it.
void TokenStream_init(TokenStream *ts, PP *pp, IdentTable *idents, const Target *target);

/// \param ts The stream (must not be NULL).
/// \return the preprocessor it reads.
static inline PP *TokenStream_getPP(const TokenStream *ts) {
  return ts->pp_;
}

/// Release the storage of the stream. The preprocessor is left as it is.
///
/// \param ts The stream (must not be NULL).
void TokenStream_done(TokenStream *ts);

/// Whether a run of a pragma Clang's parser takes at file scope as a declaration, other than
/// `pack`, has been consumed: `weak`, `redefine_extname`, `unused`, `float_control`, `GCC
/// visibility`, `clang fp`, `clang attribute`, or `STDC` with `FP_CONTRACT`, `FENV_ACCESS`,
/// `FENV_ROUND` or `CX_LIMITED_RANGE`. They are dropped (see "Pragmas" above), but they make a
/// translation unit not empty, as in Clang, where only a well-formed one does.
///
/// \param ts The stream (must not be NULL).
/// \return true if such a run has been consumed.
bool TokenStream_sawDeclarationPragma(const TokenStream *ts);

/// Consume the next token.
///
/// \param ts The stream (must not be NULL).
/// \return the token, valid until the next call of TokenStream_next(). At the end, TOK_EOF, on
///   every call.
const CToken *TokenStream_next(TokenStream *ts);

/// Look ahead without consuming.
///
/// \param ts The stream (must not be NULL).
/// \param n The position of the token: 0 is the one the next TokenStream_next() returns. Must be
///   less than TOKEN_STREAM_LOOKAHEAD (a debug build asserts it).
/// \return the token, valid until it is consumed and then until the next TokenStream_next(). Past
///   the end, TOK_EOF. Past a CTOK_PRAGMA_PACK, that token: nothing after it is read until it is
///   consumed.
const CToken *TokenStream_peek(TokenStream *ts, unsigned n);

/// Convert the numeric constants only when asked, as Clang converts one only when the parser
/// takes it as a constant: a numeric constant (CTOK_INT_CONST, CTOK_FLOAT_CONST) enters the
/// lookahead flagged CTOKEN_FLAG_UNCONVERTED, its errors not reported, until
/// TokenStream_convertNumber() converts it. One consumed so is never diagnosed: Clang's
/// skipping, which never converts, is silent about a malformed one (a version `10.12.1` in
/// `availability`). By default each is converted, and diagnosed, when it enters the lookahead.
///
/// \param ts The stream (must not be NULL), before any token is read.
/// \param defer Whether to convert them only when asked.
void TokenStream_setDeferNumbers(TokenStream *ts, bool defer);

/// Convert the next token if it is a numeric constant not converted yet (see
/// TokenStream_setDeferNumbers()), reporting its errors and warnings as the conversion does when
/// it enters the lookahead.
///
/// \param ts The stream (must not be NULL).
/// \return the next token (see TokenStream_peek()).
const CToken *TokenStream_convertNumber(TokenStream *ts);

/// \param ts The stream (must not be NULL).
/// \param opener TOK_LPAREN, TOK_LBRACKET or TOK_LBRACE.
/// \return the number of \p opener among the consumed tokens minus the number of its closers. A
///   closer is counted whether or not it matches, so the depth goes below zero after an
///   unmatched closer; the stream does not diagnose that.
int TokenStream_depth(const TokenStream *ts, TokenKind opener);

/// Set a depth, as error recovery does to restore it.
///
/// \param ts The stream (must not be NULL).
/// \param opener TOK_LPAREN, TOK_LBRACKET or TOK_LBRACE.
/// \param depth The new depth of \p opener.
void TokenStream_setDepth(TokenStream *ts, TokenKind opener, int depth);

#endif // TOKENSTREAM_H
