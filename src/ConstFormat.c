/// \file ConstFormat.c
/// The texts of constant values and of the problems of operations on them, as Clang 18 writes
/// them in its diagnostics. A floating value is printed as Clang's `APFloat::toString` prints
/// it, step by step, in exact integer arithmetic on a natural number of up to about 38,500 bits
/// (the significand of binary128's smallest subnormal times 5^16494).

#include "ConstValueInternal.h"

#include <assert.h>
#include <string.h>

/// The 32-bit words of a BigNat: enough for 2^16497 and for 2^113 * 5^16494.
#define BIG_NAT_WORDS 1216

/// A natural number of up to BIG_NAT_WORDS 32-bit words.
typedef struct BigNat {
  /// The words, the least significant first.
  uint32_t w[BIG_NAT_WORDS];
  /// The number of words in use; the most significant one is not zero, and 0 is no word.
  unsigned n;
} BigNat;

/// Set \p b to \p v.
///
/// \param b The number.
/// \param v The value, unsigned.
static void BigNat_init(BigNat *b, Int128 v) {
  b->w[0] = (uint32_t)v.lo;
  b->w[1] = (uint32_t)(v.lo >> 32);
  b->w[2] = (uint32_t)v.hi;
  b->w[3] = (uint32_t)(v.hi >> 32);
  b->n = 4;
  while (b->n && !b->w[b->n - 1])
    --b->n;
}

/// Multiply \p b by \p m.
///
/// \param b The number.
/// \param m The factor, not zero.
static void BigNat_mulSmall(BigNat *b, uint32_t m) {
  uint64_t carry = 0;
  for (unsigned i = 0; i < b->n; ++i) {
    uint64_t t = (uint64_t)b->w[i] * m + carry;
    b->w[i] = (uint32_t)t;
    carry = t >> 32;
  }
  if (carry) {
    assert(b->n < BIG_NAT_WORDS && "the number fits");
    b->w[b->n++] = (uint32_t)carry;
  }
}

/// Divide \p b by \p d, truncating.
///
/// \param b The number.
/// \param d The divisor, not zero.
/// \return the remainder.
static uint32_t BigNat_divSmall(BigNat *b, uint32_t d) {
  uint64_t rem = 0;
  for (unsigned i = b->n; i-- > 0;) {
    uint64_t t = (rem << 32) | b->w[i];
    b->w[i] = (uint32_t)(t / d);
    rem = t % d;
  }
  while (b->n && !b->w[b->n - 1])
    --b->n;
  return (uint32_t)rem;
}

/// Shift \p b left by \p count bits.
///
/// \param b The number.
/// \param count The count.
static void BigNat_shl(BigNat *b, unsigned count) {
  if (!b->n)
    return;
  unsigned words = count / 32, bits = count % 32;
  assert(b->n + words + 1 <= BIG_NAT_WORDS && "the number fits");
  b->w[b->n + words] = 0;
  for (unsigned i = b->n; i-- > 0;) {
    uint64_t t = (uint64_t)b->w[i] << bits;
    b->w[i + words + 1] |= (uint32_t)(t >> 32);
    b->w[i + words] = (uint32_t)t;
  }
  for (unsigned i = 0; i < words; ++i)
    b->w[i] = 0;
  b->n += words + 1;
  while (b->n && !b->w[b->n - 1])
    --b->n;
}

/// \param b The number.
/// \return the number of its significant bits.
static unsigned BigNat_bitLength(const BigNat *b) {
  if (!b->n)
    return 0;
  unsigned bits = (b->n - 1) * 32;
  for (uint32_t top = b->w[b->n - 1]; top; top >>= 1)
    ++bits;
  return bits;
}

/// The largest power of 5 that fits in 32 bits: 5^13.
#define POW5_13 UINT32_C(1220703125)
/// The largest power of 10 that fits in 32 bits: 10^9.
#define POW10_9 UINT32_C(1000000000)

/// The most significant decimal digits ConstFloat_format() computes before rounding them.
#define FORMAT_MAX_DIGITS 64

/// Round the decimal digits of a value to \p precision significant digits, half up, and drop
/// the trailing zeros, as Clang's `AdjustToPrecision` does with its digits.
///
/// \param digits The digits, the least significant first.
/// \param count The number of digits; updated.
/// \param exp The power of ten of the least significant digit; updated.
/// \param precision The number of significant digits wanted.
static void roundDigits(char *digits, unsigned *count, int *exp, unsigned precision) {
  unsigned n = *count;
  if (n <= precision)
    return;
  unsigned first = n - precision;
  if (digits[first - 1] < '5') {
    while (first < n && digits[first] == '0')
      ++first;
  } else {
    // Add one with carry; the zeros the carry leaves are dropped with the digits below.
    unsigned i = first;
    for (; i != n; ++i) {
      if (digits[i] != '9') {
        ++digits[i];
        break;
      }
      ++first;
    }
    if (first == n) {
      *exp += (int)first;
      digits[0] = '1';
      *count = 1;
      return;
    }
  }
  *exp += (int)first;
  memmove(digits, digits + first, n - first);
  *count = n - first;
}

unsigned ConstFloat_noteDigits(TargetFloatFormat format) {
  return (ConstFloat_precision(format) * 59 + 195) / 196;
}

void ConstFloat_format(const ConstFloat *f, unsigned digits, StringBuffer *out) {
  switch (f->cls) {
  case CONST_FLOAT_INF:
    StringBuffer_append(out, f->negative ? "-Inf" : "+Inf");
    return;
  case CONST_FLOAT_NAN:
    StringBuffer_append(out, "NaN");
    return;
  case CONST_FLOAT_ZERO:
    StringBuffer_append(out, f->negative ? "-0" : "0");
    return;
  case CONST_FLOAT_UNKNOWN:
    assert(false && "a known value");
    return;
  case CONST_FLOAT_FINITE:
    break;
  }
  if (f->negative)
    StringBuffer_append(out, "-");

  // By default enough digits to read the value back: 2 + floor(precision / log2(10)).
  unsigned precision = digits ? digits : 2 + ConstFloat_precision(f->format) * 59 / 196;
  assert(precision <= FORMAT_MAX_DIGITS - 8 && "few enough digits");

  // The value is n * 10^exp: the significand shifted left, or times 5^-exponent.
  BigNat n;
  BigNat_init(&n, f->significand);
  int exp = f->exponent;
  if (exp > 0) {
    BigNat_shl(&n, (unsigned)exp);
    exp = 0;
  } else if (exp < 0) {
    unsigned texp = (unsigned)-exp;
    for (; texp >= 13; texp -= 13)
      BigNat_mulSmall(&n, POW5_13);
    uint32_t rest = 1;
    for (; texp; --texp)
      rest *= 5;
    BigNat_mulSmall(&n, rest);
  }

  // Drop the digits beyond what the precision needs, truncating, as `AdjustToPrecision` does
  // with the significand (196 / 59 slightly overestimates log2(10)).
  unsigned bits = BigNat_bitLength(&n);
  unsigned bitsRequired = (precision * 196 + 58) / 59;
  if (bits > bitsRequired) {
    unsigned tens = (bits - bitsRequired) * 59 / 196;
    exp += (int)tens;
    for (; tens >= 9; tens -= 9)
      BigNat_divSmall(&n, POW10_9);
    uint32_t rest = 1;
    for (; tens; --tens)
      rest *= 10;
    BigNat_divSmall(&n, rest);
  }

  // The decimal digits, the least significant first, without trailing zeros.
  char decimal[FORMAT_MAX_DIGITS];
  unsigned count = 0;
  bool inTrail = true;
  while (n.n) {
    unsigned d = BigNat_divSmall(&n, 10);
    if (inTrail && !d) {
      ++exp;
      continue;
    }
    assert(count < FORMAT_MAX_DIGITS && "few digits remain");
    decimal[count++] = (char)('0' + d);
    inTrail = false;
  }
  roundDigits(decimal, &count, &exp, precision);

  // Scientific notation beyond three zeros of padding, or when the zeros would look like
  // precision the value does not have.
  enum { MAX_PADDING = 3 };
  bool scientific;
  if (exp >= 0) {
    scientific = exp > MAX_PADDING || count + (unsigned)exp > precision;
  } else {
    int msd = exp + (int)count - 1;
    scientific = msd < 0 && -msd > MAX_PADDING;
  }

  char text[FORMAT_MAX_DIGITS + 32];
  unsigned len = 0;
  if (scientific) {
    exp += (int)count - 1;
    text[len++] = decimal[count - 1];
    text[len++] = '.';
    if (count == 1)
      text[len++] = '0';
    for (unsigned i = 1; i < count; ++i)
      text[len++] = decimal[count - 1 - i];
    text[len] = '\0';
    StringBuffer_append(out, text);
    StringBuffer_appendSprintf(out, "E%c%d", exp >= 0 ? '+' : '-', exp >= 0 ? exp : -exp);
    return;
  }
  if (exp >= 0) {
    for (unsigned i = 0; i < count; ++i)
      text[len++] = decimal[count - 1 - i];
    for (int i = 0; i < exp; ++i)
      text[len++] = '0';
    text[len] = '\0';
    StringBuffer_append(out, text);
    return;
  }
  int whole = exp + (int)count;
  unsigned i = 0;
  if (whole > 0) {
    for (; i < (unsigned)whole; ++i)
      text[len++] = decimal[count - 1 - i];
    text[len++] = '.';
  } else {
    text[len++] = '0';
    text[len++] = '.';
    for (int z = 0; z < -whole; ++z)
      text[len++] = '0';
  }
  for (; i < count; ++i)
    text[len++] = decimal[count - 1 - i];
  text[len] = '\0';
  StringBuffer_append(out, text);
}

void ConstValue_format(TypeTable *tt, const ConstValue *v, StringBuffer *out) {
  assert(v->known && "a known value");
  if (v->kind == CONST_VALUE_FLOAT) {
    ConstFloat_format(&v->u.f, ConstFloat_noteDigits(v->u.f.format), out);
    return;
  }
  assert(v->kind == CONST_VALUE_INT && "complex values are not formatted");
  char buf[INT128_DECIMAL_SIZE];
  Int128_toDecimal(v->u.i, TypeTable_isSignedInteger(tt, v->type), buf);
  StringBuffer_append(out, buf);
}

void ConstProblem_formatNote(ConstProblem p, const ConstDetail *d, StringBuffer *out) {
  char buf[INT256_DECIMAL_SIZE];
  switch (p) {
  case CONST_PROBLEM_OVERFLOW:
  case CONST_PROBLEM_DIV_OVERFLOW:
    Int256_toDecimal(d->exact, true, buf);
    StringBuffer_appendSprintf(
        out, "value %s is outside the range of representable values of type ", buf);
    QualType_printQuoted(d->type, out);
    return;
  case CONST_PROBLEM_DIV_BY_ZERO:
    StringBuffer_append(out, "division by zero");
    return;
  case CONST_PROBLEM_SHIFT_NEGATIVE_COUNT:
    Int128_toDecimal(d->operand, d->operandSigned, buf);
    StringBuffer_appendSprintf(out, "negative shift count %s", buf);
    return;
  case CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE:
    Int128_toDecimal(d->operand, d->operandSigned, buf);
    StringBuffer_appendSprintf(out, "shift count %s >= width of type ", buf);
    QualType_printQuoted(d->type, out);
    StringBuffer_appendSprintf(out, " (%u bits)", d->width);
    return;
  case CONST_PROBLEM_SHIFT_NEGATIVE_VALUE:
    Int128_toDecimal(d->operand, d->operandSigned, buf);
    StringBuffer_appendSprintf(out, "left shift of negative value %s", buf);
    return;
  case CONST_PROBLEM_SHIFT_DISCARDS_BITS:
    StringBuffer_append(out, "signed left shift discards bits");
    return;
  case CONST_PROBLEM_FLOAT_RANGE:
    StringBuffer_append(out, "value ");
    ConstFloat_format(&d->floatValue, ConstFloat_noteDigits(d->floatValue.format), out);
    StringBuffer_append(out, " is outside the range of representable values of type ");
    QualType_printQuoted(d->type, out);
    return;
  case CONST_PROBLEM_FLOAT_DIV_BY_ZERO:
    StringBuffer_append(out, "division by zero");
    return;
  case CONST_PROBLEM_FLOAT_NAN:
    StringBuffer_append(out, "floating point arithmetic produces a NaN");
    return;
  case CONST_PROBLEM_NOT_EVALUABLE:
    StringBuffer_append(out, "cannot compute a value of type ");
    QualType_printQuoted(d->floatType, out);
    StringBuffer_append(out, " on this host, whose format for it differs from the target's");
    return;
  case CONST_PROBLEM_NONE:
    break;
  default:
    ConstAddress_formatProblem(p, d, out);
    return;
  }
  assert(false && "a problem");
}

void ConstProblem_formatShiftOverflowWarning(const ConstDetail *d, StringBuffer *out) {
  assert(d->problem == CONST_PROBLEM_SHIFT_DISCARDS_BITS && "a shift that discards bits");
  char hex[INT256_HEX_SIZE];
  Int256_toHex(d->exact, hex);
  StringBuffer_appendSprintf(
      out, "signed shift result (0x%s) requires %u bits to represent, but ", hex, d->exactBits);
  QualType_printQuoted(d->type, out);
  StringBuffer_appendSprintf(out, " only has %u bits", d->width);
}
