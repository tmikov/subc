/// \file PPExpr.c
/// The evaluator of #if and #elif expressions (C11 6.10.1p4).
///
/// The tokens of the directive are read through macro expansion (PP_expandNext()), with the end
/// of the line as the end of the input (PP_beginDirectiveTokens()); the operand of `defined` is
/// read without expansion (PP_readToken()). The parser is recursive descent with one token of
/// look-ahead, except for the chains of binary operators, which are parsed with an explicit stack
/// of pending operators; it stops at the first error. The functions that parse constants or
/// format and report diagnostics are not inlined, so that their locals stay out of the frames of
/// the recursive functions.
///
/// Values are 64-bit patterns with a signedness, and all the arithmetic is done on uint64_t, so
/// that no expression can make the evaluator execute a signed overflow, a division by zero or an
/// out-of-range shift. An "evaluated" flag is passed down: in the right operand of `&&` and `||`
/// and in the arm of `?:` that is not selected, the diagnostics about values are not reported.

#include "PPInternal.h"

#include "ParseHostInt.h"
#include "ParseString.h"
#include "StringBuffer.h"

#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <string.h>

/// The largest nesting of an expression. A level is a parenthesis, a unary operator or an arm of
/// `?:`. Each level is one recursive call of the parser and each counts, so this bounds the depth
/// of its recursion; nothing else in the parser recurses. A chain of binary operators is not
/// nesting: it is parsed in one call, with an explicit stack (see parseBinary()).
#define PP_EXPR_MAX_DEPTH 256

/// The sign bit of a 64-bit value.
#define PP_SIGN_BIT ((uint64_t)1 << 63)

/// A value of the expression.
typedef struct PPValue {
  /// The 64-bit pattern: the value modulo 2^64.
  uint64_t bits;
  /// True for uintmax_t, false for intmax_t.
  bool isUnsigned;
} PPValue;

/// The state of the evaluation of one expression.
typedef struct PPExprParser {
  /// The preprocessor.
  PP *pp;
  /// Its source manager.
  SourceMgr *sm;
  /// The current token (the look-ahead), never white space. TOK_EOF at the end of the directive.
  Token tok;
  /// The current nesting (see PP_EXPR_MAX_DEPTH).
  unsigned depth;
} PPExprParser;

/// \return true if \p v is a negative signed value.
static inline bool isNegative(PPValue v) {
  return !v.isUnsigned && (v.bits & PP_SIGN_BIT);
}

/// \return the absolute value of the signed value \p bits, as an unsigned number (2^63 for
///   INTMAX_MIN).
static inline uint64_t magnitude(uint64_t bits) {
  return bits & PP_SIGN_BIT ? 0 - bits : bits;
}

/// \return the range to highlight for a diagnostic at \p tok: none at the end of the directive.
static inline SMRange tokRange(const Token *tok) {
  return tok->kind == TOK_EOF ? (SMRange){NULL, NULL} : tok->range;
}

/// Report a diagnostic at \p tok, highlighting it, with an optional note at \p noteTok.
///
/// \param p The parser.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param id The warning ID of a warning, WARN_NONE for an error.
/// \param tok The token.
/// \param message The message.
/// \param noteTok The token of the note, or NULL for none.
/// \param noteMessage The message of the note.
static COMPILER_NEVER_INLINE void report(
    PPExprParser *p,
    DiagnosticKind kind,
    WarningID id,
    const Token *tok,
    const char *message,
    const Token *noteTok,
    const char *noteMessage) {
  DiagnosticInfo info = {
      .kind = kind,
      .warningId = id,
      .message = message,
      .primaryLoc = tok->range.start,
      .primaryRange = tokRange(tok)};
  DiagnosticInfo note;
  if (noteTok) {
    note = (DiagnosticInfo){
        .kind = DIAG_KIND_NOTE,
        .message = noteMessage,
        .primaryLoc = noteTok->range.start,
        .primaryRange = tokRange(noteTok)};
    DiagnosticInfo_addNote(&info, &note);
  }
  SourceMgr_reportDiagnostic(p->sm, &info);
}

/// Report an error at \p tok.
///
/// \param p The parser.
/// \param tok The token.
/// \param message The message.
/// \return false.
static bool error(PPExprParser *p, const Token *tok, const char *message) {
  report(p, DIAG_KIND_ERROR, WARN_NONE, tok, message, NULL, NULL);
  return false;
}

/// Report a warning at \p tok.
///
/// \param p The parser.
/// \param id The warning ID.
/// \param tok The token.
/// \param message The message.
static void warning(PPExprParser *p, WarningID id, const Token *tok, const char *message) {
  report(p, DIAG_KIND_WARNING, id, tok, message, NULL, NULL);
}

/// Report a signed overflow at the operator \p op.
///
/// \param p The parser.
/// \param op The operator.
static COMPILER_NEVER_INLINE void warnOverflow(PPExprParser *p, const Token *op) {
  warning(p, WARN_PP_OVERFLOW, op, "integer overflow in preprocessor expression");
}

/// Read the next token of the expression, macro-expanded, into PPExprParser::tok, skipping
/// white space.
///
/// \param p The parser.
/// \return false if the token is one the lexer reported as malformed (in the directive or in a
///   macro definition): the expression is invalid and nothing more is reported, such as a second
///   diagnostic about the same character constant.
static bool advance(PPExprParser *p) {
  do
    PP_expandNext(p->pp, &p->tok);
  while (p->tok.kind == TOK_WHITESPACE);
  return (p->tok.flags & TOKEN_FLAG_ERROR) == 0;
}

/// Read the next token without macro expansion, skipping white space.
///
/// \param p The parser.
/// \param out Receives the token.
/// \return false if the token is one the lexer reported as malformed.
static bool readRaw(PPExprParser *p, Token *out) {
  do
    *out = *PP_readToken(p->pp, false);
  while (out->kind == TOK_WHITESPACE);
  return (out->flags & TOKEN_FLAG_ERROR) == 0;
}

/// Enter a nested level of the expression (see PP_EXPR_MAX_DEPTH) at the current token.
///
/// \param p The parser.
/// \return false if it is too deep: the error has been reported.
static bool enter(PPExprParser *p) {
  if (p->depth == PP_EXPR_MAX_DEPTH)
    return error(p, &p->tok, "expression nested too deeply");
  ++p->depth;
  return true;
}

/// Leave a level entered with enter().
///
/// \param p The parser.
static inline void leave(PPExprParser *p) {
  --p->depth;
}

/// Parse the operand of `defined` (the current token) without macro expansion: `name` or
/// `( name )`.
///
/// \param p The parser.
/// \param out Receives 1 if the name is defined as a macro, 0 otherwise.
/// \return false on error.
static COMPILER_NEVER_INLINE bool parseDefined(PPExprParser *p, PPValue *out) {
  Token def = p->tok;
  Token tok;
  Token lparen = {.kind = TOK_EOF};
  if (!readRaw(p, &tok))
    return false;
  bool paren = tok.kind == TOK_LPAREN;
  if (paren) {
    lparen = tok;
    if (!readRaw(p, &tok))
      return false;
  }
  if (tok.kind == TOK_EOF)
    return error(p, &tok, "macro name missing");
  if (tok.kind != TOK_IDENT)
    return error(p, &tok, "macro name must be an identifier");
  bool defined = PP_findMacro(p->pp, tok.u.ident) != NULL;
  if (paren) {
    if (!readRaw(p, &tok))
      return false;
    if (tok.kind != TOK_RPAREN) {
      report(
          p,
          DIAG_KIND_ERROR,
          WARN_NONE,
          &tok,
          "missing ')' after 'defined'",
          &lparen,
          "to match this '('");
      return false;
    }
  }

  SourceExpansionInfo info;
  if (SourceMgr_getExpansionInfo(p->sm, def.range.start, &info)) {
    warning(
        p,
        WARN_EXPANSION_TO_DEFINED,
        &def,
        "macro expansion producing 'defined' has undefined behavior");
  }
  out->bits = defined;
  out->isUnsigned = false;
  return advance(p);
}

/// Parse the integer constant that is the current token.
///
/// \param p The parser.
/// \param evaluated Whether the operand is evaluated: if not, a value too large for any type
///   is accepted silently, and the implicitly-unsigned warning is not given.
/// \param out Receives the value.
/// \return false on error.
static COMPILER_NEVER_INLINE bool parseNumber(PPExprParser *p, bool evaluated, PPValue *out) {
  const Token *tok = &p->tok;
  if (tok->flags & TOKEN_FLAG_FLOATING)
    return error(p, tok, "floating point literal in preprocessor expression");

  ParsedInt pi;
  bool tooLarge = false;
  if (evaluated ? !ParseHostInt_parse(p->sm, tok->range, &pi)
                : !ParseHostInt_parseAllowTooLarge(p->sm, tok->range, &pi, &tooLarge))
    return false;

  out->bits = tooLarge ? 0 : hostmax_to_uintmax_t(pi.value);
  bool big = !tooLarge && (out->bits & PP_SIGN_BIT);
  out->isUnsigned = pi.u || tooLarge || big;
  if (evaluated && big && !pi.u && pi.radix == 10) {
    warning(
        p,
        WARN_IMPLICITLY_UNSIGNED_LITERAL,
        tok,
        "integer literal is too large to be represented in a signed integer type, interpreting "
        "as unsigned");
  }
  return advance(p);
}

/// Count the characters of a character constant that has been parsed without error: an escape
/// sequence is one character, and so is a multi-byte UTF-8 character.
///
/// \param range The range of the constant, including the quotes.
/// \return the number of characters between the quotes.
static size_t countChars(SMRange range) {
  const char *cur = range.start;
  while (*cur != '\'')
    ++cur;
  ++cur;
  const char *end = range.end - 1;
  size_t count = 0;
  while (cur < end) {
    ++count;
    unsigned char c = (unsigned char)*cur++;
    if (c == '\\') {
      c = (unsigned char)*cur++;
      if (c >= '0' && c <= '7') {
        for (int i = 1; i < 3 && cur < end && *cur >= '0' && *cur <= '7'; ++i)
          ++cur;
      } else if (c == 'x' || c == 'u' || c == 'U') {
        size_t max = c == 'x' ? SIZE_MAX : c == 'u' ? 4 : 8;
        for (size_t i = 0; i < max && cur < end &&
             ((*cur >= '0' && *cur <= '9') || ((*cur | 0x20) >= 'a' && (*cur | 0x20) <= 'f'));
             ++i)
          ++cur;
      }
    } else if (c >= 0xC0) {
      // A UTF-8 lead byte: its continuation bytes belong to the same character.
      while (cur < end && ((unsigned char)*cur & 0xC0) == 0x80)
        ++cur;
    }
  }
  return count;
}

/// Parse the `L`, `u` or `U` character constant that is the current token: its one code unit, as
/// a wchar_t of the target (sign-extended from its width and a signed operand if it is signed),
/// a char16_t or a char32_t (zero-extended, an unsigned operand).
///
/// \param p The parser.
/// \param encoding The encoding of the constant: LITERAL_ENCODING_WIDE, LITERAL_ENCODING_UTF16
///   or LITERAL_ENCODING_UTF32.
/// \param out Receives the value.
/// \return false on error.
static COMPILER_NEVER_INLINE bool
parseWideChar(PPExprParser *p, LiteralEncoding encoding, PPValue *out) {
  const Token *tok = &p->tok;
  unsigned unitSize = p->pp->unitSizes_[encoding];
  bool isSigned = encoding == LITERAL_ENCODING_WIDE && !p->pp->wcharUnsigned_;
  StringBuffer units;
  StringBuffer_init(&units);
  if (!ParseString_parseWideLiteral(p->sm, tok->range, true, encoding, unitSize, &units)) {
    StringBuffer_done(&units);
    return false;
  }
  assert(units.length == sizeof(uint32_t) && "a valid character constant has one code unit");
  uint32_t unit = 0;
  memcpy(&unit, units.data, sizeof(unit));
  StringBuffer_done(&units);

  out->bits = unit;
  uint64_t signBit = (uint64_t)1 << (unitSize * 8 - 1);
  if (isSigned && (out->bits & signBit))
    out->bits |= ~(signBit - 1);
  out->isUnsigned = !isSigned;
  return advance(p);
}

/// Parse the character constant that is the current token. An unprefixed one with one character
/// is a plain char; with several, they are the digits of a base-256 number, truncated to 32 bits.
/// With a signed char, the value is that of an int, sign-extended from 8 or 32 bits. With an
/// unsigned char, as in Clang, it is not sign-extended and the operand is unsigned. A prefixed
/// one is parsed by parseWideChar().
///
/// \param p The parser.
/// \param out Receives the value.
/// \return false on error.
static COMPILER_NEVER_INLINE bool parseChar(PPExprParser *p, PPValue *out) {
  const Token *tok = &p->tok;
  LiteralEncoding encoding = ParseString_getEncoding(tok->range, NULL);
  if (encoding != LITERAL_ENCODING_ORDINARY)
    return parseWideChar(p, encoding, out);

  StringBuffer bytes;
  StringBuffer_init(&bytes);
  if (!ParseString_parseLiteral(p->sm, tok->range, true, encoding, &bytes)) {
    StringBuffer_done(&bytes);
    return false;
  }
  size_t chars = countChars(tok->range);
  if (bytes.length > chars) {
    StringBuffer_done(&bytes);
    return error(p, tok, "character too large for enclosing character literal type");
  }

  uint32_t value = 0;
  for (size_t i = 0; i != bytes.length; ++i)
    value = (value << 8) | (unsigned char)bytes.data[i];
  StringBuffer_done(&bytes);
  bool charSigned = !p->pp->charUnsigned_;
  if (chars == 1) {
    out->bits = charSigned && (value & 0x80) ? value | ~(uint64_t)0xFF : value;
  } else {
    out->bits = charSigned && (value & 0x80000000u) ? value | ~(uint64_t)0xFFFFFFFF : value;
    if (chars != 4)
      warning(p, WARN_MULTICHAR, tok, "multi-character character constant");
    if (chars > 4)
      warning(p, WARN_MULTICHAR, tok, "character constant too long for its type");
  }
  out->isUnsigned = !charSigned;
  return advance(p);
}

/// Report an identifier followed by `(`, which would be the invocation of a function-like macro
/// if it were defined.
///
/// \param p The parser.
/// \param ident The identifier.
/// \return false.
static COMPILER_NEVER_INLINE bool errorFunctionLike(PPExprParser *p, const Token *ident) {
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_sprintf(&msg, "function-like macro '%s' is not defined", ident->u.ident->data);
  error(p, ident, msg.data);
  StringBuffer_done(&msg);
  return false;
}

static bool parseComma(PPExprParser *p, bool evaluated, PPValue *out);
static bool parseCond(PPExprParser *p, bool evaluated, PPValue *out);

/// Parse a primary expression: a parenthesized expression, a constant, `defined` or an
/// identifier.
///
/// \param p The parser.
/// \param evaluated Whether the operand is evaluated.
/// \param out Receives the value.
/// \return false on error.
static bool parsePrimary(PPExprParser *p, bool evaluated, PPValue *out) {
  switch (p->tok.kind) {
  case TOK_LPAREN: {
    Token lparen = p->tok;
    if (!enter(p) || !advance(p) || !parseComma(p, evaluated, out))
      return false;
    leave(p);
    if (p->tok.kind != TOK_RPAREN) {
      report(
          p,
          DIAG_KIND_ERROR,
          WARN_NONE,
          &p->tok,
          "expected ')' in preprocessor expression",
          &lparen,
          "to match this '('");
      return false;
    }
    return advance(p);
  }
  case TOK_NUMBER:
    return parseNumber(p, evaluated, out);
  case TOK_CHAR_CONST:
    return parseChar(p, out);
  case TOK_IDENT: {
    if (p->tok.u.ident == p->pp->pp_defined_)
      return parseDefined(p, out);
    // Any other identifier, a keyword included, is 0.
    Token ident = p->tok;
    out->bits = 0;
    out->isUnsigned = false;
    if (!advance(p))
      return false;
    if (p->tok.kind == TOK_LPAREN)
      return errorFunctionLike(p, &ident);
    return true;
  }
  case TOK_EOF:
  case TOK_RPAREN:
    return error(p, &p->tok, "expected value in expression");
  default:
    return error(p, &p->tok, "invalid token at start of a preprocessor expression");
  }
}

/// Parse a unary expression: a primary expression after any number of `+ - ~ !`.
///
/// \param p The parser.
/// \param evaluated Whether the operand is evaluated.
/// \param out Receives the value.
/// \return false on error.
static bool parseUnary(PPExprParser *p, bool evaluated, PPValue *out) {
  TokenKind kind = p->tok.kind;
  if (kind != TOK_PLUS && kind != TOK_MINUS && kind != TOK_TILDE && kind != TOK_BANG)
    return parsePrimary(p, evaluated, out);

  Token op = p->tok;
  if (!enter(p) || !advance(p) || !parseUnary(p, evaluated, out))
    return false;
  leave(p);
  switch (kind) {
  case TOK_MINUS:
    if (evaluated && !out->isUnsigned && out->bits == PP_SIGN_BIT)
      warnOverflow(p, &op);
    out->bits = 0 - out->bits;
    break;
  case TOK_TILDE:
    out->bits = ~out->bits;
    break;
  case TOK_BANG:
    out->bits = out->bits == 0;
    out->isUnsigned = false;
    break;
  default:
    break;
  }
  return true;
}

/// The number of precedences of the binary operators.
#define PP_BINARY_PRECEDENCES 10

/// \return the precedence of the binary operator \p kind, from 1 (`||`) to
///   PP_BINARY_PRECEDENCES (`* / %`), or 0 if it is not one.
static unsigned binaryPrecedence(TokenKind kind) {
  switch (kind) {
  case TOK_STAR:
  case TOK_DIV:
  case TOK_PERCENT:
    return 10;
  case TOK_PLUS:
  case TOK_MINUS:
    return 9;
  case TOK_LTLT:
  case TOK_GTGT:
    return 8;
  case TOK_LT:
  case TOK_GT:
  case TOK_LTEQ:
  case TOK_GTEQ:
    return 7;
  case TOK_EQEQ:
  case TOK_BANGEQ:
    return 6;
  case TOK_AMP:
    return 5;
  case TOK_CARET:
    return 4;
  case TOK_PIPE:
    return 3;
  case TOK_AMPAMP:
    return 2;
  case TOK_PIPEPIPE:
    return 1;
  default:
    return 0;
  }
}

/// Apply a shift operator. The count is the right operand taken as an unsigned number; the result
/// has the type of the left operand.
///
/// \param p The parser.
/// \param op The operator, TOK_LTLT or TOK_GTGT.
/// \param lhs The left operand; receives the result.
/// \param count The count.
/// \param evaluated Whether to report an overflow.
static void shift(PPExprParser *p, const Token *op, PPValue *lhs, uint64_t count, bool evaluated) {
  uint64_t a = lhs->bits;
  bool overflow;
  if (op->kind == TOK_LTLT) {
    if (count >= 64) {
      overflow = true;
      lhs->bits = 0;
    } else {
      if (count == 0)
        overflow = false;
      else if (lhs->isUnsigned)
        overflow = (a >> (64 - count)) != 0; // A 1 bit is shifted out.
      else if (a & PP_SIGN_BIT)
        overflow = (~a >> (63 - count)) != 0; // a * 2^count < INTMAX_MIN.
      else
        overflow = (a >> (63 - count)) != 0; // a * 2^count > INTMAX_MAX.
      lhs->bits = a << count;
    }
  } else {
    overflow = count >= 64;
    if (overflow)
      count = 63;
    lhs->bits = isNegative(*lhs) ? ~(~a >> count) : a >> count;
  }
  if (overflow && evaluated)
    warnOverflow(p, op);
}

/// Report the conversion of a negative operand to unsigned.
///
/// \param p The parser.
/// \param op The operator.
/// \param side "left" or "right".
/// \param bits The value of the operand.
static void warnSignConversion(PPExprParser *p, const Token *op, const char *side, uint64_t bits) {
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_sprintf(
      &msg,
      "%s side of operator converted from negative value to unsigned: -%" PRIu64 " to %" PRIu64,
      side,
      magnitude(bits),
      bits);
  warning(p, WARN_PP_SIGN_CONVERSION, op, msg.data);
  StringBuffer_done(&msg);
}

/// Apply a binary operator other than `&&` and `||`.
///
/// \param p The parser.
/// \param op The operator.
/// \param lhs The left operand; receives the result.
/// \param rhs The right operand.
/// \param evaluated Whether the operation is evaluated: if not, nothing is reported.
/// \return false on a division or remainder by zero in an evaluated operation (reported).
static bool
applyBinary(PPExprParser *p, const Token *op, PPValue *lhs, PPValue rhs, bool evaluated) {
  TokenKind kind = op->kind;
  if (kind == TOK_LTLT || kind == TOK_GTGT) {
    shift(p, op, lhs, rhs.bits, evaluated);
    return true;
  }

  // The usual arithmetic conversions.
  bool isUnsigned = lhs->isUnsigned || rhs.isUnsigned;
  if (isUnsigned && evaluated) {
    if (isNegative(*lhs))
      warnSignConversion(p, op, "left", lhs->bits);
    if (isNegative(rhs))
      warnSignConversion(p, op, "right", rhs.bits);
  }
  uint64_t a = lhs->bits, b = rhs.bits;
  bool overflow = false;
  uint64_t r;
  switch (kind) {
  case TOK_STAR:
    r = a * b;
    if (!isUnsigned && a != 0 && b != 0) {
      uint64_t ma = magnitude(a), mb = magnitude(b);
      uint64_t limit = ((a ^ b) & PP_SIGN_BIT) ? PP_SIGN_BIT : PP_SIGN_BIT - 1;
      overflow = ma > limit / mb;
    }
    break;
  case TOK_DIV:
  case TOK_PERCENT:
    if (b == 0) {
      if (evaluated) {
        return error(
            p,
            op,
            kind == TOK_DIV ? "division by zero in preprocessor expression"
                            : "remainder by zero in preprocessor expression");
      }
      r = 0;
    } else if (isUnsigned) {
      r = kind == TOK_DIV ? a / b : a % b;
    } else {
      // Truncation toward zero; the remainder has the sign of the dividend.
      uint64_t ma = magnitude(a), mb = magnitude(b);
      if (kind == TOK_DIV) {
        r = ma / mb;
        if ((a ^ b) & PP_SIGN_BIT)
          r = 0 - r;
        overflow = a == PP_SIGN_BIT && b == UINT64_MAX; // INTMAX_MIN / -1 is INTMAX_MIN.
      } else {
        r = ma % mb;
        if (a & PP_SIGN_BIT)
          r = 0 - r;
      }
    }
    break;
  case TOK_PLUS:
    r = a + b;
    overflow = !isUnsigned && (~(a ^ b) & (a ^ r) & PP_SIGN_BIT);
    break;
  case TOK_MINUS:
    r = a - b;
    overflow = !isUnsigned && ((a ^ b) & (a ^ r) & PP_SIGN_BIT);
    break;
  case TOK_LT:
  case TOK_GT:
  case TOK_LTEQ:
  case TOK_GTEQ: {
    if (!isUnsigned) {
      // Flipping the sign bit maps the signed order onto the unsigned one.
      a ^= PP_SIGN_BIT;
      b ^= PP_SIGN_BIT;
    }
    r = kind == TOK_LT ? a < b : kind == TOK_GT ? a > b : kind == TOK_LTEQ ? a <= b : a >= b;
    isUnsigned = false;
    break;
  }
  case TOK_EQEQ:
    r = a == b;
    isUnsigned = false;
    break;
  case TOK_BANGEQ:
    r = a != b;
    isUnsigned = false;
    break;
  case TOK_AMP:
    r = a & b;
    break;
  case TOK_CARET:
    r = a ^ b;
    break;
  case TOK_PIPE:
    r = a | b;
    break;
  default:
    assert(false && "not a binary operator");
    r = 0;
    break;
  }
  if (overflow && evaluated)
    warnOverflow(p, op);
  lhs->bits = r;
  lhs->isUnsigned = isUnsigned;
  return true;
}

/// A binary operator whose right operand is being parsed: an entry of the stack of parseBinary().
typedef struct PPPendingOp {
  /// The bits of the left operand.
  uint64_t lhsBits;
  /// The range of the operator, for its diagnostics.
  SMRange range;
  /// The operator.
  TokenKind kind;
  /// The precedence of the operator (see binaryPrecedence()).
  unsigned char prec;
  /// Whether the left operand is unsigned.
  bool lhsUnsigned;
  /// Whether the right operand is evaluated.
  bool rhsEvaluated;
} PPPendingOp;

/// Apply the pending operator \p pending to its left operand and to \p out, its right operand.
///
/// \param p The parser.
/// \param pending The operator and its left operand.
/// \param evaluated Whether the operation is evaluated.
/// \param out The right operand; receives the result.
/// \return false on a division or remainder by zero in an evaluated operation (reported).
static COMPILER_NEVER_INLINE bool
applyPending(PPExprParser *p, const PPPendingOp *pending, bool evaluated, PPValue *out) {
  PPValue rhs = *out;
  out->bits = pending->lhsBits;
  out->isUnsigned = pending->lhsUnsigned;
  if (pending->kind == TOK_AMPAMP || pending->kind == TOK_PIPEPIPE) {
    out->bits = pending->kind == TOK_AMPAMP ? out->bits != 0 && rhs.bits != 0
                                            : out->bits != 0 || rhs.bits != 0;
    out->isUnsigned = false;
    return true;
  }
  Token op = {.kind = pending->kind, .range = pending->range};
  return applyBinary(p, &op, out, rhs, evaluated);
}

/// Report a token after an operand that is not a binary operator and does not end the operand.
///
/// \param p The parser.
/// \return false.
static COMPILER_NEVER_INLINE bool errorNotBinary(PPExprParser *p) {
  return error(p, &p->tok, "token is not a valid binary operator in a preprocessor subexpression");
}

/// Parse a chain of binary operators, without recursion: the operators whose right operand is
/// being parsed wait on a stack, with their left operands, and an operator is applied as soon as
/// the next operator does not bind more tightly (or the chain ends), so the operators of one
/// precedence associate to the left. The precedences on the stack rise strictly, so it never
/// holds more than one operator per precedence.
///
/// \param p The parser.
/// \param evaluated Whether the chain is evaluated.
/// \param out Receives the value.
/// \return false on error.
static bool parseBinary(PPExprParser *p, bool evaluated, PPValue *out) {
  PPPendingOp stack[PP_BINARY_PRECEDENCES];
  size_t size = 0;
  // Whether the operand being parsed is evaluated: the right operand of the operator on the top
  // of the stack, or the first operand of the chain.
  bool operandEvaluated = evaluated;
  for (;;) {
    if (!parseUnary(p, operandEvaluated, out))
      return false;
    TokenKind kind = p->tok.kind;
    unsigned prec = binaryPrecedence(kind);
    // Anything but these ends the chain; the caller checks that they are expected.
    if (prec == 0 && kind != TOK_EOF && kind != TOK_RPAREN && kind != TOK_COLON &&
        kind != TOK_COMMA && kind != TOK_QUESTION)
      return errorNotBinary(p);

    while (size != 0 && stack[size - 1].prec >= prec) {
      --size;
      operandEvaluated = size != 0 ? stack[size - 1].rhsEvaluated : evaluated;
      if (!applyPending(p, &stack[size], operandEvaluated, out))
        return false;
    }
    if (prec == 0)
      return true;

    assert(size < PP_BINARY_PRECEDENCES && "one pending operator per precedence");
    PPPendingOp *pending = &stack[size++];
    pending->lhsBits = out->bits;
    pending->lhsUnsigned = out->isUnsigned;
    pending->range = p->tok.range;
    pending->kind = kind;
    pending->prec = (unsigned char)prec;
    if (kind == TOK_AMPAMP)
      operandEvaluated = operandEvaluated && out->bits != 0;
    else if (kind == TOK_PIPEPIPE)
      operandEvaluated = operandEvaluated && out->bits == 0;
    pending->rhsEvaluated = operandEvaluated;
    if (!advance(p))
      return false;
  }
}

/// Parse a conditional expression: a chain of binary operators, optionally followed by
/// `? expression : conditional-expression`.
///
/// \param p The parser.
/// \param evaluated Whether the operand is evaluated.
/// \param out Receives the value.
/// \return false on error.
static bool parseCond(PPExprParser *p, bool evaluated, PPValue *out) {
  if (!parseBinary(p, evaluated, out))
    return false;
  if (p->tok.kind != TOK_QUESTION)
    return true;

  Token question = p->tok;
  bool cond = out->bits != 0;
  PPValue second, third;
  if (!enter(p) || !advance(p) || !parseComma(p, evaluated && cond, &second))
    return false;
  leave(p);
  if (p->tok.kind != TOK_COLON) {
    report(p, DIAG_KIND_ERROR, WARN_NONE, &p->tok, "expected ':'", &question, "to match this '?'");
    return false;
  }
  if (!enter(p) || !advance(p) || !parseCond(p, evaluated && !cond, &third))
    return false;
  leave(p);
  *out = cond ? second : third;
  // The usual arithmetic conversions, without a warning.
  out->isUnsigned = second.isUnsigned || third.isUnsigned;
  return true;
}

/// Parse an expression with the comma operator, accepted inside parentheses and in the middle
/// operand of `?:`. The left operand is evaluated and discarded.
///
/// \param p The parser.
/// \param evaluated Whether the operand is evaluated.
/// \param out Receives the value.
/// \return false on error.
static bool parseComma(PPExprParser *p, bool evaluated, PPValue *out) {
  if (!parseCond(p, evaluated, out))
    return false;
  while (p->tok.kind == TOK_COMMA) {
    if (!advance(p) || !parseCond(p, evaluated, out))
      return false;
  }
  return true;
}

bool PP_evalCondition(PP *pp, bool *value) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(value != NULL && "value cannot be NULL");

  PPExprParser p = {.pp = pp, .sm = PP_getSourceMgr(pp), .depth = 0};
  PP_beginDirectiveTokens(pp);
  pp->condExpr_ = true;
  PPValue v = {0, false};
  bool ok = advance(&p) && parseCond(&p, true, &v);
  if (ok && p.tok.kind != TOK_EOF) {
    // A complete expression can only be followed by these, the others are reported above.
    assert(
        (p.tok.kind == TOK_RPAREN || p.tok.kind == TOK_COLON || p.tok.kind == TOK_COMMA) &&
        "unexpected token after the expression");
    ok = error(&p, &p.tok, "expected end of line in preprocessor expression");
  }
  // An error of macro expansion while the tokens were read makes the expression invalid, and so
  // does a malformed token, also one that macro expansion dropped.
  if (!PP_endDirectiveTokens(pp))
    ok = false;
  pp->condExpr_ = false;
  *value = ok && v.bits != 0;
  return ok;
}
