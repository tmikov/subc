/// \file ConstCases.c
/// The reader of the measured constant cases.

#include "ConstCases.h"

#include "xmalloc.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const kConstCaseTargets[CONST_CASE_TARGET_COUNT] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// A type token of the case format.
typedef struct TypeToken {
  /// The token: the C spelling with `_` for each blank.
  const char *token;
  /// The type.
  ConstCaseType type;
  /// For an integer type, its width in bits (the same on the four targets).
  unsigned width;
  /// For an integer type: 1 if signed, 0 if unsigned, -1 for plain `char`, whose operands
  /// are limited to the range common to the targets, 0 to 127.
  int sign;
} TypeToken;

/// The type tokens.
static const TypeToken kTypes[] = {
    {"_Bool", {TY_BOOL, false}, 1, 0},
    {"char", {TY_CHAR, false}, 8, -1},
    {"signed_char", {TY_SCHAR, false}, 8, 1},
    {"unsigned_char", {TY_UCHAR, false}, 8, 0},
    {"short", {TY_SHORT, false}, 16, 1},
    {"unsigned_short", {TY_USHORT, false}, 16, 0},
    {"int", {TY_INT, false}, 32, 1},
    {"unsigned", {TY_UINT, false}, 32, 0},
    {"long", {TY_LONG, false}, 64, 1},
    {"unsigned_long", {TY_ULONG, false}, 64, 0},
    {"long_long", {TY_LLONG, false}, 64, 1},
    {"unsigned_long_long", {TY_ULLONG, false}, 64, 0},
    {"__int128", {TY_INT128, false}, 128, 1},
    {"unsigned___int128", {TY_UINT128, false}, 128, 0},
    {"float", {TY_FLOAT, false}, 0, 0},
    {"double", {TY_DOUBLE, false}, 0, 0},
    {"long_double", {TY_LDOUBLE, false}, 0, 0},
    {"_Complex_float", {TY_FLOAT, true}, 0, 0},
    {"_Complex_double", {TY_DOUBLE, true}, 0, 0},
    {"_Complex_long_double", {TY_LDOUBLE, true}, 0, 0},
    {"_Complex_int", {TY_INT, true}, 32, 1},
};

/// An operator token of the case format.
typedef struct OpToken {
  /// The token.
  const char *token;
  /// The operator.
  ConstOp op;
  /// The number of operands.
  unsigned arity;
} OpToken;

/// The operator tokens, besides `conv:TYPE`.
static const OpToken kOps[] = {
    {"neg", CONST_OP_NEG, 1},   {"not", CONST_OP_NOT, 1},   {"lnot", CONST_OP_LNOT, 1},
    {"add", CONST_OP_ADD, 2},   {"sub", CONST_OP_SUB, 2},   {"mul", CONST_OP_MUL, 2},
    {"div", CONST_OP_DIV, 2},   {"rem", CONST_OP_REM, 2},   {"shl", CONST_OP_SHL, 2},
    {"shr", CONST_OP_SHR, 2},   {"lt", CONST_OP_LT, 2},     {"gt", CONST_OP_GT, 2},
    {"le", CONST_OP_LE, 2},     {"ge", CONST_OP_GE, 2},     {"eq", CONST_OP_EQ, 2},
    {"ne", CONST_OP_NE, 2},     {"and", CONST_OP_AND, 2},   {"or", CONST_OP_OR, 2},
    {"xor", CONST_OP_XOR, 2},   {"real", CONST_OP_REAL, 1}, {"imag", CONST_OP_IMAG, 1},
    {"conj", CONST_OP_CONJ, 1},
};

/// The names of the problems.
static const char *const kProblems[] = {
    "overflow",
    "div-overflow",
    "div-by-zero",
    "shift-negative-count",
    "shift-count-too-large",
    "shift-negative-value",
    "shift-discards-bits",
    "float-range",
    "float-div-by-zero",
    "float-nan",
};

/// The most tokens a line may have.
#define MAX_TOKENS 16

void ConstCaseFile_init(ConstCaseFile *f) {
  f->cases = NULL;
  f->count = 0;
  f->caseLines = 0;
  f->expectLines = 0;
  f->errorCount = 0;
  StringBuffer_init(&f->errors);
  f->capacity_ = 0;
  f->text_ = NULL;
}

void ConstCaseFile_done(ConstCaseFile *f) {
  free(f->cases);
  free(f->text_);
  StringBuffer_done(&f->errors);
}

/// Report an error on a line.
///
/// \param f The file.
/// \param line The line, from 1.
/// \param fmt The message, a printf format.
static void error(ConstCaseFile *f, unsigned line, const char *fmt, ...) COMPILER_FORMAT(3, 4);

static void error(ConstCaseFile *f, unsigned line, const char *fmt, ...) {
  ++f->errorCount;
  StringBuffer_appendSprintf(&f->errors, "line %u: ", line);
  va_list args;
  va_start(args, fmt);
  StringBuffer_appendVsprintf(&f->errors, fmt, args);
  va_end(args);
  StringBuffer_pushBack(&f->errors, '\n');
}

/// \param token A type token.
/// \return its entry, or NULL if there is none.
static const TypeToken *findType(const char *token) {
  for (size_t i = 0; i < COUNT_OF(kTypes); ++i) {
    if (strcmp(kTypes[i].token, token) == 0)
      return &kTypes[i];
  }
  return NULL;
}

/// \param t A type of the case format.
/// \return its entry.
static const TypeToken *typeEntry(ConstCaseType t) {
  for (size_t i = 0; i < COUNT_OF(kTypes); ++i) {
    if (kTypes[i].type.kind == t.kind && kTypes[i].type.complex == t.complex)
      return &kTypes[i];
  }
  return NULL;
}

/// \param token A problem name.
/// \return the entry of kProblems with that name, or NULL if there is none.
static const char *findProblem(const char *token) {
  for (size_t i = 0; i < COUNT_OF(kProblems); ++i) {
    if (strcmp(kProblems[i], token) == 0)
      return kProblems[i];
  }
  return NULL;
}

/// Parse an unsigned decimal or hexadecimal number.
///
/// \param begin The first digit.
/// \param end Past the last digit.
/// \param base 10 or 16 (lower case digits).
/// \param out Receives the value (must not be NULL).
/// \return false if the text is empty, has another character or is 2^128 or more.
static bool parseUnsigned(const char *begin, const char *end, unsigned base, Int128 *out) {
  if (begin == end)
    return false;
  Int128 v = {0, 0};
  for (const char *p = begin; p != end; ++p) {
    unsigned d;
    if (*p >= '0' && *p <= '9')
      d = (unsigned)(*p - '0');
    else if (base == 16 && *p >= 'a' && *p <= 'f')
      d = (unsigned)(*p - 'a' + 10);
    else
      return false;
    Int256 wide = Int128_mulWide(v, Int128_fromU64(base), false);
    if (wide.w[2] || wide.w[3])
      return false;
    Int128 next = Int128_add(Int256_low128(wide), Int128_fromU64(d));
    if (Int128_ucmp(next, Int256_low128(wide)) < 0)
      return false;
    v = next;
  }
  *out = v;
  return true;
}

/// Parse a decimal integer with an optional `-`.
///
/// \param begin The first character.
/// \param end Past the last character.
/// \param negative Receives whether there is a `-` (must not be NULL).
/// \param magnitude Receives the magnitude (must not be NULL).
/// \return whether the text is such an integer, of magnitude below 2^128.
static bool parseDecimal(const char *begin, const char *end, bool *negative, Int128 *magnitude) {
  *negative = begin != end && *begin == '-';
  return parseUnsigned(begin + *negative, end, 10, magnitude);
}

bool ConstCase_parseInteger(const char *begin, const char *end, Int128 *out) {
  bool negative;
  Int128 magnitude;
  if (!parseDecimal(begin, end, &negative, &magnitude))
    return false;
  *out = negative ? Int128_neg(magnitude) : magnitude;
  return true;
}

/// Parse an integer operand of type \p t, checking that it is a value of the type.
///
/// \param text The text, NUL-terminated.
/// \param t The entry of an integer type.
/// \param out Receives the value (must not be NULL).
/// \return whether the text is a value of the type.
static bool parseIntOperand(const char *text, const TypeToken *t, Int128 *out) {
  bool negative;
  Int128 magnitude;
  if (!parseDecimal(text, text + strlen(text), &negative, &magnitude))
    return false;
  bool zero = Int128_isZero(magnitude);
  if (t->sign == -1) {
    if (negative && !zero)
      return false;
    if (Int128_ucmp(magnitude, Int128_fromU64(127)) > 0)
      return false;
  } else if (t->sign == 0) {
    if (negative && !zero)
      return false;
    if (t->width < 128 && !Int128_isZero(Int128_lshr(magnitude, t->width)))
      return false;
  } else {
    Int128 limit = Int128_shl(Int128_fromU64(1), t->width - 1);
    int c = Int128_ucmp(magnitude, limit);
    if (negative ? c > 0 : c >= 0)
      return false;
  }
  *out = negative ? Int128_neg(magnitude) : magnitude;
  return true;
}

/// Parse a hexadecimal floating literal without sign: `0x1.8p+1`, `0x0p+0`.
///
/// \param text The text, NUL-terminated.
/// \param s Receives the significand and the exponent (must not be NULL).
/// \return whether the text is such a literal with a significand below 2^128.
static bool parseHexFloat(const char *text, ConstCaseScalar *s) {
  if (strncmp(text, "0x", 2) != 0)
    return false;
  const char *p = text + 2;
  Int128 sig = {0, 0};
  long fracDigits = 0;
  bool seenPoint = false, seenDigit = false;
  for (; *p && *p != 'p'; ++p) {
    if (*p == '.' && !seenPoint) {
      seenPoint = true;
      continue;
    }
    Int128 digit;
    if (!parseUnsigned(p, p + 1, 16, &digit))
      return false;
    if (sig.hi >> 60)
      return false;
    sig = Int128_or(Int128_shl(sig, 4), digit);
    seenDigit = true;
    fracDigits += seenPoint;
  }
  if (!seenDigit || *p != 'p')
    return false;
  ++p;
  bool negExp = *p == '-';
  if (*p == '+' || *p == '-')
    ++p;
  Int128 exp;
  if (!parseUnsigned(p, p + strlen(p), 10, &exp) || exp.hi || exp.lo > 100000)
    return false;
  long e = (negExp ? -(long)exp.lo : (long)exp.lo) - 4 * fracDigits;
  if (Int128_isZero(sig)) {
    e = 0;
  } else {
    while (!(sig.lo & 1)) {
      sig = Int128_lshr(sig, 1);
      ++e;
    }
  }
  s->floatKind = CONST_CASE_FLOAT_NUMBER;
  s->significand = sig;
  s->exponent = (int32_t)e;
  return true;
}

/// Parse a floating operand: a hexadecimal literal, `inf`, `nan`, `nan:0xPAYLOAD`, `max`,
/// `min` or `true_min`, each with an optional `-`.
///
/// \param text The text, NUL-terminated.
/// \param s Receives the operand (must not be NULL).
/// \return whether the text is such an operand.
static bool parseFloatOperand(const char *text, ConstCaseScalar *s) {
  s->isFloat = true;
  s->negative = *text == '-';
  const char *mag = text + s->negative;
  s->significand = Int128_fromU64(0);
  s->exponent = 0;
  s->payload = 0;
  if (strcmp(mag, "inf") == 0) {
    s->floatKind = CONST_CASE_FLOAT_INF;
  } else if (strcmp(mag, "max") == 0) {
    s->floatKind = CONST_CASE_FLOAT_MAX;
  } else if (strcmp(mag, "min") == 0) {
    s->floatKind = CONST_CASE_FLOAT_MIN;
  } else if (strcmp(mag, "true_min") == 0) {
    s->floatKind = CONST_CASE_FLOAT_TRUE_MIN;
  } else if (strncmp(mag, "nan", 3) == 0) {
    s->floatKind = CONST_CASE_FLOAT_NAN;
    if (mag[3] == '\0')
      return true;
    Int128 payload;
    if (strncmp(mag + 3, ":0x", 3) != 0 ||
        !parseUnsigned(mag + 6, mag + strlen(mag), 16, &payload) || payload.hi)
      return false;
    s->payload = payload.lo;
  } else {
    return parseHexFloat(mag, s);
  }
  return true;
}

/// Parse a real operand of type \p t.
///
/// \param text The text, NUL-terminated.
/// \param t The entry of a real type.
/// \param s Receives the operand (must not be NULL).
/// \return whether the text is an operand of the type.
static bool parseScalar(const char *text, const TypeToken *t, ConstCaseScalar *s) {
  memset(s, 0, sizeof(*s));
  if (ConstCaseType_isInteger(t->type))
    return parseIntOperand(text, t, &s->i);
  return parseFloatOperand(text, s);
}

/// Split `(RE,IM)` in place.
///
/// \param text The text, NUL-terminated; its comma and parentheses are overwritten.
/// \param re Receives the real part.
/// \param im Receives the imaginary part.
/// \return whether the text has that form.
static bool splitComplex(char *text, char **re, char **im) {
  size_t len = strlen(text);
  if (len < 5 || text[0] != '(' || text[len - 1] != ')')
    return false;
  char *comma = strchr(text, ',');
  if (!comma || strchr(comma + 1, ','))
    return false;
  text[len - 1] = '\0';
  *comma = '\0';
  *re = text + 1;
  *im = comma + 1;
  return **re && **im;
}

/// Parse an operand of type \p t.
///
/// \param text The text, NUL-terminated; it may be overwritten.
/// \param t The entry of the type.
/// \param o Receives the operand (must not be NULL).
/// \return whether the text is an operand of the type.
static bool parseOperand(char *text, const TypeToken *t, ConstCaseOperand *o) {
  memset(o, 0, sizeof(*o));
  o->type = t->type;
  o->complex = t->type.complex;
  if (!t->type.complex)
    return parseScalar(text, t, &o->part[0]);
  char *re, *im;
  ConstCaseType elemType = {t->type.kind, false};
  const TypeToken *elem = typeEntry(elemType);
  return splitComplex(text, &re, &im) && parseScalar(re, elem, &o->part[0]) &&
      parseScalar(im, elem, &o->part[1]);
}

/// \param t A type of the case format.
/// \return whether it is a type narrower than `int`, which only conversions take.
static bool isNarrow(ConstCaseType t) {
  return !t.complex && t.kind >= TY_BOOL && t.kind <= TY_USHORT;
}

/// \param op An operator.
/// \return whether it is a comparison.
static bool isComparison(ConstOp op) {
  return op >= CONST_OP_LT && op <= CONST_OP_NE;
}

/// \param op An operator.
/// \return whether a complex floating operator of this kind may take one real operand.
static bool isMixedOp(ConstOp op) {
  return op == CONST_OP_ADD || op == CONST_OP_SUB || op == CONST_OP_MUL || op == CONST_OP_DIV ||
      op == CONST_OP_EQ || op == CONST_OP_NE;
}

/// Parse a `case` line into a new case.
///
/// \param f The file.
/// \param line The line number.
/// \param toks The tokens, NUL-terminated.
/// \param n The number of tokens.
/// \return whether the line is a well-formed case.
static bool parseCase(ConstCaseFile *f, unsigned line, char **toks, unsigned n) {
  if (n < 4) {
    error(f, line, "case NAME TYPE OP OPERAND... expected");
    return false;
  }
  ConstCase c;
  memset(&c, 0, sizeof(c));
  c.name = toks[1];
  c.line = line;
  const TypeToken *type = findType(toks[2]);
  if (!type) {
    error(f, line, "unknown type '%s'", toks[2]);
    return false;
  }
  c.type = type->type;
  unsigned arity;
  if (strncmp(toks[3], "conv:", 5) == 0) {
    const TypeToken *to = findType(toks[3] + 5);
    if (!to) {
      error(f, line, "unknown type '%s'", toks[3] + 5);
      return false;
    }
    c.isConv = true;
    c.convTo = to->type;
    arity = 1;
  } else {
    const OpToken *op = NULL;
    for (size_t i = 0; i < COUNT_OF(kOps) && !op; ++i) {
      if (strcmp(kOps[i].token, toks[3]) == 0)
        op = &kOps[i];
    }
    if (!op) {
      error(f, line, "unknown operator '%s'", toks[3]);
      return false;
    }
    if (isNarrow(c.type)) {
      error(f, line, "%s does not take operands of type %s", toks[3], toks[2]);
      return false;
    }
    c.op = op->op;
    arity = op->arity;
  }
  if (n - 4 != arity) {
    error(f, line, "%s takes %u operands, not %u", toks[3], arity, n - 4);
    return false;
  }
  c.operandCount = arity;
  unsigned realOperands = 0;
  for (unsigned i = 0; i < arity; ++i) {
    char *text = toks[4 + i];
    const TypeToken *t = type;
    char *colon = strchr(text, ':');
    if (i == 1 && (c.op == CONST_OP_SHL || c.op == CONST_OP_SHR) && colon) {
      *colon = '\0';
      t = findType(text);
      if (!t || !ConstCaseType_isInteger(t->type) || isNarrow(t->type)) {
        error(f, line, "a shift count of type '%s'", text);
        return false;
      }
      text = colon + 1;
    } else if (!c.isConv && isMixedOp(c.op) && colon) {
      // ELEM:VALUE, a real operand of a complex floating operator; a NaN's payload has a colon
      // too, after `nan`, which is not a type.
      *colon = '\0';
      const TypeToken *real = findType(text);
      if (real) {
        ConstCaseType elem = {c.type.kind, false};
        if (!c.type.complex || c.type.kind < TY_FLOAT || real->type.complex ||
            real->type.kind != elem.kind) {
          error(f, line, "a real operand of type '%s'", text);
          return false;
        }
        if (++realOperands > 1) {
          error(f, line, "only one operand may be real");
          return false;
        }
        t = real;
        text = colon + 1;
      } else {
        *colon = ':';
      }
    }
    if (!parseOperand(text, t, &c.operands[i])) {
      error(f, line, "'%s' is not an operand of type %s", text, t->token);
      return false;
    }
  }
  ConstCaseType intType = {TY_INT, false};
  if (c.isConv)
    c.result = c.convTo;
  else if (isComparison(c.op) || c.op == CONST_OP_LNOT)
    c.result = intType;
  else if (c.op == CONST_OP_REAL || c.op == CONST_OP_IMAG)
    c.result.kind = c.type.kind;
  else
    c.result = c.type;

  if (f->count == f->capacity_) {
    f->capacity_ = f->capacity_ ? f->capacity_ * 2 : 256;
    f->cases = xrealloc(f->cases, f->capacity_ * sizeof(ConstCase));
  }
  f->cases[f->count++] = c;
  return true;
}

/// Parse a part of an expected value: an integer, or `f:HEX`.
///
/// \param text The text, NUL-terminated.
/// \param part Receives the part (must not be NULL).
/// \return whether the text is such a part.
static bool parseValuePart(const char *text, ConstCaseValuePart *part) {
  part->isFloat = strncmp(text, "f:", 2) == 0;
  if (part->isFloat)
    return parseUnsigned(text + 2, text + strlen(text), 16, &part->bits);
  return ConstCase_parseInteger(text, text + strlen(text), &part->bits);
}

/// Parse an `expect` line into the expectations of the last case.
///
/// \param f The file.
/// \param line The line number.
/// \param toks The tokens, NUL-terminated.
/// \param n The number of tokens.
/// \return whether the line is a well-formed expectation.
static bool parseExpect(ConstCaseFile *f, unsigned line, char **toks, unsigned n) {
  if (f->count == 0) {
    error(f, line, "an expectation before the first case");
    return false;
  }
  if (n < 3) {
    error(f, line, "expect TARGET[,TARGET...] value=V|novalue [problem=P] [ub] expected");
    return false;
  }
  ConstCaseExpect e;
  memset(&e, 0, sizeof(e));
  e.present = true;
  bool seenValue = false;
  for (unsigned i = 2; i < n; ++i) {
    char *tok = toks[i];
    if (strncmp(tok, "value=", 6) == 0 && !seenValue) {
      seenValue = true;
      e.hasValue = true;
      char *re, *im;
      char *text = tok + 6;
      if (*text == '(') {
        e.complex = true;
        if (!splitComplex(text, &re, &im) || !parseValuePart(re, &e.part[0]) ||
            !parseValuePart(im, &e.part[1])) {
          error(f, line, "a malformed complex value");
          return false;
        }
      } else if (!parseValuePart(text, &e.part[0])) {
        error(f, line, "a malformed value '%s'", text);
        return false;
      }
    } else if (strcmp(tok, "novalue") == 0 && !seenValue) {
      seenValue = true;
    } else if (strncmp(tok, "problem=", 8) == 0 && !e.problem) {
      e.problem = findProblem(tok + 8);
      if (!e.problem) {
        error(f, line, "unknown problem '%s'", tok + 8);
        return false;
      }
    } else if (strcmp(tok, "ub") == 0 && !e.undefined) {
      e.undefined = true;
    } else {
      error(f, line, "unexpected '%s'", tok);
      return false;
    }
  }
  if (!seenValue || (!e.hasValue && !e.problem)) {
    error(f, line, "a value, or novalue with a problem, expected");
    return false;
  }
  ConstCase *c = &f->cases[f->count - 1];
  for (char *target = toks[1]; target;) {
    char *comma = strchr(target, ',');
    if (comma)
      *comma = '\0';
    unsigned t = 0;
    while (t < CONST_CASE_TARGET_COUNT && strcmp(kConstCaseTargets[t], target) != 0)
      ++t;
    if (t == CONST_CASE_TARGET_COUNT) {
      error(f, line, "unknown target '%s'", target);
      return false;
    }
    if (c->expect[t].present) {
      error(f, line, "a second expectation for %s", target);
      return false;
    }
    c->expect[t] = e;
    target = comma ? comma + 1 : NULL;
  }
  return true;
}

/// Report the targets the last case has no expectation for.
///
/// \param f The file.
static void checkLastCase(ConstCaseFile *f) {
  if (f->count == 0)
    return;
  const ConstCase *c = &f->cases[f->count - 1];
  for (unsigned t = 0; t < CONST_CASE_TARGET_COUNT; ++t) {
    if (!c->expect[t].present)
      error(f, c->line, "case %s has no expectation for %s", c->name, kConstCaseTargets[t]);
  }
}

/// \param line The start of a line.
/// \param word A word.
/// \return whether the line starts with \p word followed by a blank.
static bool startsWithWord(const char *line, const char *word) {
  size_t len = strlen(word);
  return strncmp(line, word, len) == 0 && (line[len] == ' ' || line[len] == '\t');
}

bool ConstCaseFile_parse(ConstCaseFile *f, const char *text) {
  // Count the lines independently of the parse below.
  for (const char *p = text; *p;) {
    if (startsWithWord(p, "case"))
      ++f->caseLines;
    else if (startsWithWord(p, "expect"))
      ++f->expectLines;
    const char *nl = strchr(p, '\n');
    if (!nl)
      break;
    p = nl + 1;
  }

  f->text_ = xstrdup(text);
  size_t expects = 0;
  unsigned errorsBefore = f->errorCount;
  unsigned line = 0;
  for (char *p = f->text_; p;) {
    ++line;
    char *nl = strchr(p, '\n');
    if (nl)
      *nl = '\0';
    char *next = nl ? nl + 1 : NULL;
    char *hash = strchr(p, '#');
    if (hash)
      *hash = '\0';
    char *toks[MAX_TOKENS];
    unsigned n = 0;
    for (char *q = p; *q;) {
      while (*q == ' ' || *q == '\t' || *q == '\r')
        *q++ = '\0';
      if (!*q)
        break;
      if (n == MAX_TOKENS) {
        n = MAX_TOKENS + 1;
        break;
      }
      toks[n++] = q;
      while (*q && *q != ' ' && *q != '\t' && *q != '\r')
        ++q;
    }
    p = next;
    if (n == 0)
      continue;
    if (n > MAX_TOKENS) {
      error(f, line, "too many tokens");
    } else if (strcmp(toks[0], "case") == 0) {
      checkLastCase(f);
      parseCase(f, line, toks, n);
    } else if (strcmp(toks[0], "expect") == 0) {
      if (parseExpect(f, line, toks, n))
        ++expects;
    } else {
      error(f, line, "unknown line '%s'", toks[0]);
    }
  }
  checkLastCase(f);
  if (f->count != f->caseLines)
    error(f, line, "%zu cases read of %zu case lines", f->count, f->caseLines);
  if (expects != f->expectLines)
    error(f, line, "%zu expectations read of %zu expect lines", expects, f->expectLines);
  return f->errorCount == errorsBefore;
}

bool ConstCaseFile_readFile(const char *path, StringBuffer *out) {
  FILE *file = fopen(path, "rb");
  if (!file)
    return false;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), file)) > 0)
    StringBuffer_appendSequence(out, buf, buf + n);
  bool ok = !ferror(file);
  fclose(file);
  return ok;
}

QualType ConstCaseType_get(TypeTable *tt, ConstCaseType t) {
  return t.complex ? TypeTable_complex(tt, t.kind) : TypeTable_builtin(tt, t.kind);
}

bool ConstCaseType_isInteger(ConstCaseType t) {
  return !t.complex && t.kind >= TY_BOOL && t.kind <= TY_UINT128;
}

/// \param format A format.
/// \return the bias of its exponent, which is also its largest exponent.
static int32_t formatBias(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return 127;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return 1023;
  case TARGET_FLOAT_X87_EXTENDED:
  case TARGET_FLOAT_IEEE_QUAD:
    return 16383;
  }
  return 0;
}

/// \param v A value.
/// \return the number of its significant bits.
static unsigned bitLength(Int128 v) {
  unsigned n = 0;
  while (!Int128_isZero(v)) {
    v = Int128_lshr(v, 1);
    ++n;
  }
  return n;
}

void ConstCaseScalar_toFloat(const ConstCaseScalar *s, TargetFloatFormat format, ConstFloat *out) {
  memset(out, 0, sizeof(*out));
  out->format = format;
  out->negative = s->negative;
  unsigned p = ConstFloat_precision(format);
  int32_t emin = 1 - formatBias(format);
  switch (s->floatKind) {
  case CONST_CASE_FLOAT_INF:
    out->cls = CONST_FLOAT_INF;
    return;
  case CONST_CASE_FLOAT_NAN:
    out->cls = CONST_FLOAT_NAN;
    out->quiet = true;
    out->payload = Int128_fromU64(s->payload);
    return;
  case CONST_CASE_FLOAT_MAX:
    // (2^p - 1) * 2^(emax - p + 1).
    out->cls = CONST_FLOAT_FINITE;
    out->significand = Int128_sub(Int128_shl(Int128_fromU64(1), p), Int128_fromU64(1));
    out->exponent = formatBias(format) - (int32_t)p + 1;
    return;
  case CONST_CASE_FLOAT_MIN:
    out->cls = CONST_FLOAT_FINITE;
    out->significand = Int128_fromU64(1);
    out->exponent = emin;
    return;
  case CONST_CASE_FLOAT_TRUE_MIN:
    out->cls = CONST_FLOAT_FINITE;
    out->significand = Int128_fromU64(1);
    out->exponent = emin - (int32_t)p + 1;
    return;
  case CONST_CASE_FLOAT_NUMBER:
    break;
  }
  if (Int128_isZero(s->significand)) {
    out->cls = CONST_FLOAT_ZERO;
    return;
  }
  // The exponent of the last bit the format keeps: p bits below the top one, or the subnormal
  // limit.
  Int128 sig = s->significand;
  int32_t exp = s->exponent;
  int32_t top = exp + (int32_t)bitLength(sig) - 1;
  int32_t lsb = (top < emin ? emin : top) - (int32_t)p + 1;
  if (lsb > exp) {
    int32_t shift = lsb - exp;
    Int128 kept = shift >= 128 ? Int128_fromU64(0) : Int128_lshr(sig, (unsigned)shift);
    Int128 rest = shift >= 128
        ? sig
        : Int128_and(
              sig, Int128_sub(Int128_shl(Int128_fromU64(1), (unsigned)shift), Int128_fromU64(1)));
    int c =
        shift > 128 ? -1 : Int128_ucmp(rest, Int128_shl(Int128_fromU64(1), (unsigned)shift - 1));
    if (c > 0 || (c == 0 && (kept.lo & 1)))
      kept = Int128_add(kept, Int128_fromU64(1));
    sig = kept;
    exp = lsb;
  }
  if (Int128_isZero(sig)) {
    out->cls = CONST_FLOAT_ZERO;
    return;
  }
  while (!(sig.lo & 1)) {
    sig = Int128_lshr(sig, 1);
    ++exp;
  }
  out->cls = CONST_FLOAT_FINITE;
  out->significand = sig;
  out->exponent = exp;
}
