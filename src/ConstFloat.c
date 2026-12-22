/// \file ConstFloat.c
/// Floating values decoded into integers: their encodings, and the operations on them as
/// Clang's APFloat computes them. What IEEE 754 leaves open, or what the host would get wrong,
/// is decided here in integer code: the NaN results (Clang's rules: an invalid operation gives a
/// positive quiet NaN with payload 0, a NaN operand is passed on quieted, the left one of two;
/// the x86 hosts give a negative NaN and may pick either operand), conversions of NaNs, and the
/// saturating conversion to integers. Everything else is computed by the host (see
/// ConstFloatHost.h), in the environment FloatEnv_enter() sets, entered around each host
/// operation and left before anything else is done.
///
/// binary16 (`_Float16`), which no host type has, is computed where the host has binary32: an
/// arithmetic operation widens its operands to binary32 exactly, computes there and rounds the
/// result once to binary16 in integer code, which gives the correctly rounded binary16 result
/// of `+ - * /` because binary32's precision, 24, is at least 2 * 11 + 2 (no double rounding);
/// a conversion into binary16 rounds once from the source value in integer code, never through
/// binary32, and one out of it is exact.

#include "ConstValue.h"

#include "ConstFloatHost.h"
#include "FloatEnv.h"
#include "ParseHostFloat.h"

#include <assert.h>
#include <limits.h>
#include <string.h>

/// The encoding of a format.
typedef struct FormatInfo {
  /// The precision: the bits of the significand, the integer bit included.
  unsigned precision;
  /// The bits of the biased exponent.
  unsigned expBits;
  /// The bias of the exponent; also the largest unbiased exponent.
  int32_t bias;
  /// Whether the integer bit is stored (x87), else it is implied by the exponent.
  bool explicitInt;
} FormatInfo;

/// The encodings, indexed by TargetFloatFormat.
static const FormatInfo kFormats[] = {
    [TARGET_FLOAT_IEEE_SINGLE] = {24, 8, 127, false},
    [TARGET_FLOAT_IEEE_DOUBLE] = {53, 11, 1023, false},
    [TARGET_FLOAT_X87_EXTENDED] = {64, 15, 16383, true},
    [TARGET_FLOAT_IEEE_QUAD] = {113, 15, 16383, false},
    [TARGET_FLOAT_IEEE_HALF] = {11, 5, 15, false},
};

/// \param format A format.
/// \return its encoding.
static const FormatInfo *formatInfo(TargetFloatFormat format) {
  assert((unsigned)format < sizeof(kFormats) / sizeof(kFormats[0]) && "a format");
  return &kFormats[format];
}

/// \param n A number of bits, 0 to 127.
/// \return 2^n - 1.
static Int128 lowMask(unsigned n) {
  return Int128_sub(Int128_shl(Int128_fromU64(1), n), Int128_fromU64(1));
}

/// Set \p out to a value of class \p cls, its other fields zero.
///
/// \param out The value.
/// \param format Its format.
/// \param cls Its class.
/// \param negative Its sign.
static void
makeClass(ConstFloat *out, TargetFloatFormat format, ConstFloatClass cls, bool negative) {
  memset(out, 0, sizeof(*out));
  out->format = format;
  out->cls = cls;
  out->negative = negative;
}

/// Set \p out to a finite value or a zero: (-1)^negative * significand * 2^exponent, its
/// significand made odd.
///
/// \param out The value.
/// \param format Its format.
/// \param negative Its sign.
/// \param significand The significand.
/// \param exponent The exponent of its least significant bit.
static void makeFinite(
    ConstFloat *out,
    TargetFloatFormat format,
    bool negative,
    Int128 significand,
    int32_t exponent) {
  if (Int128_isZero(significand)) {
    makeClass(out, format, CONST_FLOAT_ZERO, negative);
    return;
  }
  makeClass(out, format, CONST_FLOAT_FINITE, negative);
  while (!(significand.lo & 1)) {
    significand = Int128_lshr(significand, 1);
    ++exponent;
  }
  out->significand = significand;
  out->exponent = exponent;
}

/// Set \p out to Clang's NaN of an invalid operation: positive, quiet, payload 0.
///
/// \param out The value.
/// \param format Its format.
static void makeDefaultNaN(ConstFloat *out, TargetFloatFormat format) {
  makeClass(out, format, CONST_FLOAT_NAN, false);
  out->quiet = true;
}

/// \param format A format.
/// \return whether values in it are computed: the host has a type of exactly that format, or it
///   is binary16 and the host has binary32, which computes it.
static bool hasFormat(TargetFloatFormat format) {
  if (format == TARGET_FLOAT_IEEE_HALF)
    format = TARGET_FLOAT_IEEE_SINGLE;
  return ConstFloatHost_hasFormat(format);
}

/// \param a A known binary16 value, not a NaN.
/// \return the same value in binary32, which holds it exactly.
static ConstFloat halfToSingle(const ConstFloat *a) {
  assert(a->format == TARGET_FLOAT_IEEE_HALF && a->cls != CONST_FLOAT_NAN && "a binary16 number");
  ConstFloat r = *a;
  r.format = TARGET_FLOAT_IEEE_SINGLE;
  return r;
}

/// Round a value once into binary16 in integer code (see ConstFloat_round()), its sign kept.
///
/// \param a A known value, not a NaN.
/// \param out Receives the value in binary16 (may be \p a).
static void roundToHalf(const ConstFloat *a, ConstFloat *out) {
  ConstFloat v = *a;
  assert(v.cls != CONST_FLOAT_NAN && v.cls != CONST_FLOAT_UNKNOWN && "a known number");
  if (v.cls == CONST_FLOAT_FINITE)
    ConstFloat_round(TARGET_FLOAT_IEEE_HALF, v.significand, false, v.exponent, out);
  else
    makeClass(out, TARGET_FLOAT_IEEE_HALF, v.cls, false);
  out->negative = v.negative;
}

bool ConstFloat_canFold(TargetFloatFormat format) {
  return hasFormat(format);
}

void ConstFloat_round(
    TargetFloatFormat format,
    Int128 significand,
    bool sticky,
    int64_t exponent,
    ConstFloat *out) {
  const FormatInfo *fi = formatInfo(format);
  unsigned len = Int128_bitLength(significand);
  assert((!sticky || len > 124) && "a sticky bit only below more than 124 bits");
  if (len == 0) {
    makeClass(out, format, CONST_FLOAT_ZERO, false);
    return;
  }
  int64_t emax = fi->bias, emin = 1 - fi->bias, p = fi->precision;
  // The exponent of the most significant bit; well above the largest finite value or well below
  // the smallest subnormal one the result is known without rounding (and the shifts below stay
  // small). The exponent alone decides first, so that adding the length cannot overflow.
  if (exponent > emax + 1) {
    makeClass(out, format, CONST_FLOAT_INF, false);
    return;
  }
  if (exponent < emin - p - 1 - 128) {
    makeClass(out, format, CONST_FLOAT_ZERO, false);
    return;
  }
  int64_t top = exponent + (int64_t)len - 1;
  if (top > emax + 1) {
    makeClass(out, format, CONST_FLOAT_INF, false);
    return;
  }
  if (top < emin - p - 1) {
    makeClass(out, format, CONST_FLOAT_ZERO, false);
    return;
  }
  // The exponent of the least significant bit the result keeps: of a normal value, precision
  // bits down from the top; of a subnormal one, that of the smallest subnormal value.
  int64_t lsb = top - (p - 1) > emin - (p - 1) ? top - (p - 1) : emin - (p - 1);
  int64_t shift = lsb - exponent;
  Int128 kept = significand;
  if (shift > 0) {
    // At most 129 after the checks above. The bit below the kept ones decides, with the bits
    // below it and the sticky bit to tell a tie apart.
    unsigned n = (unsigned)shift;
    kept = n >= 128 ? Int128_fromU64(0) : Int128_lshr(significand, n);
    bool half = false, below = sticky;
    if (n <= 128) {
      half = (Int128_lshr(significand, n - 1).lo & 1) != 0;
      if (n > 1)
        below = below || !Int128_isZero(Int128_and(significand, lowMask(n - 1)));
    }
    // Rounding up may carry into a bit above the precision: the value is then a power of two.
    if (half && (below || (kept.lo & 1)))
      kept = Int128_add(kept, Int128_fromU64(1));
  } else {
    // Exact: every bit is kept.
    assert(!sticky && "a sticky bit below the kept bits");
    lsb = exponent;
  }
  if (Int128_isZero(kept)) {
    makeClass(out, format, CONST_FLOAT_ZERO, false);
    return;
  }
  if (lsb + (int64_t)Int128_bitLength(kept) - 1 > emax) {
    makeClass(out, format, CONST_FLOAT_INF, false);
    return;
  }
  makeFinite(out, format, false, kept, (int32_t)lsb);
}

unsigned ConstFloat_precision(TargetFloatFormat format) {
  return formatInfo(format)->precision;
}

void ConstFloat_fromBits(TargetFloatFormat format, Int128 bits, ConstFloat *out) {
  const FormatInfo *fi = formatInfo(format);
  unsigned fracBits = fi->explicitInt ? fi->precision : fi->precision - 1;
  Int128 frac = Int128_and(bits, lowMask(fracBits));
  uint32_t biased = (uint32_t)Int128_lshr(bits, fracBits).lo & ((1u << fi->expBits) - 1);
  bool negative = (Int128_lshr(bits, fracBits + fi->expBits).lo & 1) != 0;
  bool maxExponent = biased == (1u << fi->expBits) - 1;
  // x87's integer bit must be set but in a zero or a subnormal (a pseudo-denormal, with it set,
  // has its value); APFloat makes the encodings without it NaNs: the pseudo-infinity, the
  // pseudo-NaNs and the unnormals.
  bool intBitClear =
      fi->explicitInt && biased != 0 && Int128_isZero(Int128_lshr(frac, fi->precision - 1));
  if (maxExponent || intBitClear) {
    // Below x87's integer bit, as in the IEEE formats: zero for an infinity.
    Int128 nanBits = Int128_and(frac, lowMask(fi->precision - 1));
    if (Int128_isZero(nanBits) && !intBitClear) {
      makeClass(out, format, CONST_FLOAT_INF, negative);
      return;
    }
    makeClass(out, format, CONST_FLOAT_NAN, negative);
    out->quiet = (Int128_lshr(nanBits, fi->precision - 2).lo & 1) != 0;
    out->payload = Int128_and(nanBits, lowMask(fi->precision - 2));
    return;
  }
  Int128 sig = frac;
  int32_t exponent = 1 - fi->bias - (int32_t)(fi->precision - 1);
  if (biased != 0) {
    if (!fi->explicitInt)
      sig = Int128_or(sig, Int128_shl(Int128_fromU64(1), fi->precision - 1));
    exponent = (int32_t)biased - fi->bias - (int32_t)(fi->precision - 1);
  }
  makeFinite(out, format, negative, sig, exponent);
}

Int128 ConstFloat_toBits(const ConstFloat *f) {
  const FormatInfo *fi = formatInfo(f->format);
  unsigned fracBits = fi->explicitInt ? fi->precision : fi->precision - 1;
  uint32_t maxBiased = (1u << fi->expBits) - 1;
  Int128 intBit = Int128_shl(Int128_fromU64(1), fi->precision - 1);
  uint32_t biased = 0;
  Int128 frac = Int128_fromU64(0);
  switch (f->cls) {
  case CONST_FLOAT_ZERO:
    break;
  case CONST_FLOAT_INF:
    biased = maxBiased;
    if (fi->explicitInt)
      frac = intBit;
    break;
  case CONST_FLOAT_NAN:
    assert((f->quiet || !Int128_isZero(f->payload) || fi->explicitInt) && "a NaN, not an infinity");
    biased = maxBiased;
    frac = Int128_and(f->payload, lowMask(fi->precision - 2));
    if (f->quiet)
      frac = Int128_or(frac, Int128_shl(Int128_fromU64(1), fi->precision - 2));
    // x87's signaling NaN of payload 0, the decoded pseudo-infinity, is the pseudo-infinity
    // again, as APFloat encodes it; with the integer bit it would be an infinity.
    if (fi->explicitInt && !Int128_isZero(frac))
      frac = Int128_or(frac, intBit);
    break;
  case CONST_FLOAT_FINITE: {
    unsigned len = Int128_bitLength(f->significand);
    assert(len <= fi->precision && "a significand within the precision");
    int32_t top = f->exponent + (int32_t)len - 1;
    int32_t emin = 1 - fi->bias;
    assert(top <= fi->bias && "a finite value of the format");
    if (top >= emin) {
      biased = (uint32_t)(top + fi->bias);
      frac = Int128_shl(f->significand, fi->precision - len);
      if (!fi->explicitInt)
        frac = Int128_and(frac, lowMask(fi->precision - 1));
    } else {
      int32_t shift = f->exponent - (emin - (int32_t)(fi->precision - 1));
      assert(shift >= 0 && "a subnormal value of the format");
      frac = Int128_shl(f->significand, (unsigned)shift);
    }
    break;
  }
  case CONST_FLOAT_UNKNOWN:
    assert(false && "a known value");
    break;
  }
  Int128 bits = Int128_or(frac, Int128_shl(Int128_fromU64(biased), fracBits));
  if (f->negative)
    bits = Int128_or(bits, Int128_shl(Int128_fromU64(1), fracBits + fi->expBits));
  return bits;
}

bool ConstFloat_isZero(const ConstFloat *f) {
  return f->cls == CONST_FLOAT_ZERO;
}

bool ConstFloat_isNormal(const ConstFloat *f) {
  assert(f->cls != CONST_FLOAT_UNKNOWN && "a known value");
  return f->cls == CONST_FLOAT_FINITE && ConstFloat_ilogb(f) >= 1 - formatInfo(f->format)->bias;
}

/// \param f A value.
/// \return whether this host computes it: it is not unknown, and the host has its format.
static bool isFoldable(const ConstFloat *f) {
  return f->cls != CONST_FLOAT_UNKNOWN && hasFormat(f->format);
}

/// Apply Clang's rule for NaN operands: if either operand is a NaN, the result is the left NaN
/// operand, or else the right one, quieted, its sign and payload kept.
///
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result if an operand is a NaN.
/// \return whether an operand is a NaN.
static bool passNaN(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  const ConstFloat *nan = a->cls == CONST_FLOAT_NAN ? a : b->cls == CONST_FLOAT_NAN ? b : NULL;
  if (!nan)
    return false;
  *out = *nan;
  out->quiet = true;
  return true;
}

/// The arithmetic operators.
typedef enum ArithOp {
  /// `+`.
  ARITH_ADD,
  /// `-`.
  ARITH_SUB,
  /// `*`.
  ARITH_MUL,
  /// `/`.
  ARITH_DIV,
} ArithOp;

/// Apply an arithmetic operator in the host type of the operands' format.
///
/// \param op The operator.
/// \param a The left operand, of a format the host has, not a NaN.
/// \param b The right operand, of the same format, not a NaN.
/// \param out Receives the result.
static void hostArith(ArithOp op, const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  switch (op) {
  case ARITH_ADD:
    ConstFloatHost_add(a, b, out);
    break;
  case ARITH_SUB:
    ConstFloatHost_sub(a, b, out);
    break;
  case ARITH_MUL:
    ConstFloatHost_mul(a, b, out);
    break;
  case ARITH_DIV:
    ConstFloatHost_div(a, b, out);
    break;
  }
}

/// \param a The left operand, foldable, not a NaN.
/// \param b The right operand, of the same format, likewise.
/// \return ConstFloatHost_compare() of the two, binary16 ones compared in binary32.
static int hostCompare(const ConstFloat *a, const ConstFloat *b) {
  if (a->format != TARGET_FLOAT_IEEE_HALF)
    return ConstFloatHost_compare(a, b);
  ConstFloat x = halfToSingle(a), y = halfToSingle(b);
  return ConstFloatHost_compare(&x, &y);
}

/// Apply an arithmetic operator in the environment FloatEnv_enter() set, with Clang's NaN
/// results.
///
/// \param op The operator.
/// \param a The left operand, foldable.
/// \param b The right operand, of the same format, foldable.
/// \param out Receives the result (may be \p a or \p b).
static void arithInEnv(ArithOp op, const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  if (passNaN(a, b, out))
    return;
  ConstFloat r;
  if (a->format == TARGET_FLOAT_IEEE_HALF) {
    ConstFloat x = halfToSingle(a), y = halfToSingle(b);
    hostArith(op, &x, &y, &r);
    if (r.cls != CONST_FLOAT_NAN)
      roundToHalf(&r, &r);
  } else {
    hostArith(op, a, b, &r);
  }
  // The host's NaN is never kept: without a NaN operand, a NaN comes of an invalid operation.
  if (r.cls == CONST_FLOAT_NAN)
    makeDefaultNaN(&r, a->format);
  *out = r;
}

/// Apply an arithmetic operator (see ConstFloat_add()).
///
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand, of the same format.
/// \param out Receives the result (may be \p a or \p b).
static void arith(ArithOp op, const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  assert(a->format == b->format && "operands of one format");
  if (!isFoldable(a) || !isFoldable(b)) {
    makeClass(out, a->format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  arithInEnv(op, a, b, out);
  FloatEnv_leave(&saved);
}

void ConstFloat_add(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(ARITH_ADD, a, b, out);
}

void ConstFloat_sub(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(ARITH_SUB, a, b, out);
}

void ConstFloat_mul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(ARITH_MUL, a, b, out);
}

void ConstFloat_div(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(ARITH_DIV, a, b, out);
}

void ConstFloat_neg(const ConstFloat *a, ConstFloat *out) {
  *out = *a;
  if (out->cls != CONST_FLOAT_UNKNOWN)
    out->negative = !out->negative;
}

ConstFloatCmp ConstFloat_compare(const ConstFloat *a, const ConstFloat *b) {
  assert(a->format == b->format && "operands of one format");
  if (!isFoldable(a) || !isFoldable(b))
    return CONST_FLOAT_NOT_COMPARED;
  if (a->cls == CONST_FLOAT_NAN || b->cls == CONST_FLOAT_NAN)
    return CONST_FLOAT_UNORDERED;
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  int c = hostCompare(a, b);
  FloatEnv_leave(&saved);
  return c < 0 ? CONST_FLOAT_LESS : c > 0 ? CONST_FLOAT_GREATER : CONST_FLOAT_EQUAL;
}

void ConstFloat_convert(const ConstFloat *a, TargetFloatFormat to, ConstFloat *out) {
  if (!isFoldable(a) || !hasFormat(to)) {
    makeClass(out, to, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  if (a->format == to) {
    *out = *a;
    return;
  }
  if (a->cls == CONST_FLOAT_NAN) {
    // The payload keeps its top bits: it is shifted by the difference of the precisions.
    int shift = (int)ConstFloat_precision(to) - (int)ConstFloat_precision(a->format);
    Int128 payload = shift >= 0 ? Int128_shl(a->payload, (unsigned)shift)
                                : Int128_lshr(a->payload, (unsigned)-shift);
    makeClass(out, to, CONST_FLOAT_NAN, a->negative);
    out->quiet = true;
    out->payload = Int128_and(payload, lowMask(ConstFloat_precision(to) - 2));
    return;
  }
  if (to == TARGET_FLOAT_IEEE_HALF) {
    roundToHalf(a, out);
    return;
  }
  if (a->format == TARGET_FLOAT_IEEE_HALF) {
    // Every format holds binary16 exactly.
    *out = *a;
    out->format = to;
    return;
  }
  ConstFloat r;
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  ConstFloatHost_convert(a, to, &r);
  FloatEnv_leave(&saved);
  *out = r;
}

void ConstFloat_fromInt(Int128 v, bool isSigned, TargetFloatFormat to, ConstFloat *out) {
  if (!hasFormat(to)) {
    makeClass(out, to, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  if (Int128_isZero(v)) {
    makeClass(out, to, CONST_FLOAT_ZERO, false);
    return;
  }
  bool negative = isSigned && Int128_isNegative(v);
  Int128 magnitude = negative ? Int128_neg(v) : v;
  if (to == TARGET_FLOAT_IEEE_HALF) {
    ConstFloat_round(to, magnitude, false, 0, out);
    out->negative = negative;
    return;
  }
  ConstFloat r;
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  ConstFloatHost_fromInt(magnitude, negative, to, &r);
  FloatEnv_leave(&saved);
  *out = r;
}

bool ConstFloat_toInt(const ConstFloat *a, unsigned width, bool isSigned, Int128 *out) {
  assert(a->cls != CONST_FLOAT_UNKNOWN && "a known value");
  assert(width >= 1 && width <= 128 && "a width");
  Int128 max = width - isSigned == 128 ? Int128_not(Int128_fromU64(0)) : lowMask(width - isSigned);
  // The magnitude of the smallest value: 2^(width-1) if signed, 0 if unsigned.
  Int128 minMagnitude = isSigned ? Int128_shl(Int128_fromU64(1), width - 1) : Int128_fromU64(0);

  bool inRange = true;
  Int128 magnitude = Int128_fromU64(0);
  switch (a->cls) {
  case CONST_FLOAT_ZERO:
    break;
  case CONST_FLOAT_NAN:
    *out = Int128_fromU64(0);
    return false;
  case CONST_FLOAT_INF:
    inRange = false;
    break;
  case CONST_FLOAT_FINITE:
    if (a->exponent >= 0) {
      if (Int128_bitLength(a->significand) + (unsigned)a->exponent > 128)
        inRange = false;
      else
        magnitude = Int128_shl(a->significand, (unsigned)a->exponent);
    } else if (a->exponent > -128) {
      magnitude = Int128_lshr(a->significand, (unsigned)-a->exponent);
    }
    break;
  case CONST_FLOAT_UNKNOWN:
    break;
  }
  if (inRange)
    inRange = Int128_ucmp(magnitude, a->negative ? minMagnitude : max) <= 0;
  if (!inRange) {
    *out = a->negative ? Int128_neg(minMagnitude) : max;
  } else {
    *out = a->negative ? Int128_neg(magnitude) : magnitude;
  }
  if (isSigned)
    *out = Int128_truncate(*out, width, true);
  return inRange;
}

/// a * 2^n in the environment FloatEnv_enter() set (see ConstFloat_scalbn()).
///
/// \param a The value, foldable.
/// \param n The power of two.
/// \param out Receives the result (may be \p a).
static void scalbnInEnv(const ConstFloat *a, int n, ConstFloat *out) {
  if (a->cls != CONST_FLOAT_FINITE) {
    *out = *a;
    if (out->cls == CONST_FLOAT_NAN)
      out->quiet = true;
    return;
  }
  ConstFloat r;
  if (a->format == TARGET_FLOAT_IEEE_HALF) {
    // Rounded once in integer code: binary32 could round a subnormal result first.
    ConstFloat_round(a->format, a->significand, false, (int64_t)a->exponent + n, &r);
    r.negative = a->negative;
  } else {
    ConstFloatHost_scalbn(a, n, &r);
  }
  *out = r;
}

void ConstFloat_scalbn(const ConstFloat *a, int n, ConstFloat *out) {
  if (!isFoldable(a)) {
    makeClass(out, a->format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  if (a->cls != CONST_FLOAT_FINITE) {
    scalbnInEnv(a, n, out);
    return;
  }
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  scalbnInEnv(a, n, out);
  FloatEnv_leave(&saved);
}

int ConstFloat_ilogb(const ConstFloat *a) {
  switch (a->cls) {
  case CONST_FLOAT_ZERO:
    return INT_MIN + 1;
  case CONST_FLOAT_INF:
    return INT_MAX;
  case CONST_FLOAT_FINITE:
    return a->exponent + (int)Int128_bitLength(a->significand) - 1;
  case CONST_FLOAT_NAN:
    return INT_MIN;
  case CONST_FLOAT_UNKNOWN:
    break;
  }
  assert(false && "a known value");
  return INT_MIN;
}

void ConstFloat_copySign(const ConstFloat *a, const ConstFloat *sign, ConstFloat *out) {
  assert(
      a->cls != CONST_FLOAT_UNKNOWN && sign->cls != CONST_FLOAT_UNKNOWN &&
      a->format == sign->format && "known operands of one format");
  bool negative = sign->negative;
  *out = *a;
  out->negative = negative;
}

void ConstFloat_abs(const ConstFloat *a, ConstFloat *out) {
  assert(a->cls != CONST_FLOAT_UNKNOWN && "a known value");
  *out = *a;
  out->negative = false;
}

/// \param a A value, finite and not zero.
/// \param b A value of the same format and sign, likewise.
/// \return the sign of |a| - |b|, computed exactly in integer code.
static int compareMagnitudes(const ConstFloat *a, const ConstFloat *b) {
  int ea = ConstFloat_ilogb(a), eb = ConstFloat_ilogb(b);
  if (ea != eb)
    return ea < eb ? -1 : 1;
  // The same leading bit: align the least significant ones (the shift keeps the length of the
  // longer significand).
  Int128 sa = a->significand, sb = b->significand;
  if (a->exponent > b->exponent)
    sa = Int128_shl(sa, (unsigned)(a->exponent - b->exponent));
  else
    sb = Int128_shl(sb, (unsigned)(b->exponent - a->exponent));
  return Int128_ucmp(sa, sb);
}

/// \param a A value, not a NaN, nor of class CONST_FLOAT_UNKNOWN.
/// \param b A value of the same format, likewise.
/// \return whether \p a < \p b, computed exactly in integer code (`-0.0 < 0.0` is false).
static bool lessThan(const ConstFloat *a, const ConstFloat *b) {
  bool za = a->cls == CONST_FLOAT_ZERO, zb = b->cls == CONST_FLOAT_ZERO;
  if (za && zb)
    return false;
  // The values in order: -inf, -finite, zero, +finite, +inf.
  int ra = za ? 0 : a->negative ? -1 : 1, rb = zb ? 0 : b->negative ? -1 : 1;
  if (ra != rb)
    return ra < rb;
  bool ia = a->cls == CONST_FLOAT_INF, ib = b->cls == CONST_FLOAT_INF;
  if (ia || ib)
    return ia != ib && (a->negative ? ia : ib);
  int c = compareMagnitudes(a, b);
  return a->negative ? c > 0 : c < 0;
}

/// Clang 18's `maxnum` or `minnum` (see ConstFloat_maxnum()), both operands foldable.
///
/// \param a The left operand.
/// \param b The right operand, of the same format.
/// \param max Whether it is `maxnum`.
/// \param out Receives the result (may be \p a or \p b).
static void minMaxNum(const ConstFloat *a, const ConstFloat *b, bool max, ConstFloat *out) {
  if (a->cls == CONST_FLOAT_NAN) {
    *out = *b;
    return;
  }
  if (b->cls == CONST_FLOAT_NAN) {
    *out = *a;
    return;
  }
  if (a->cls == CONST_FLOAT_ZERO && b->cls == CONST_FLOAT_ZERO && a->negative != b->negative) {
    *out = a->negative == max ? *b : *a;
    return;
  }
  bool takeB = max ? lessThan(a, b) : lessThan(b, a);
  *out = takeB ? *b : *a;
}

void ConstFloat_maxnum(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  assert(a->format == b->format && "operands of one format");
  if (!isFoldable(a) || !isFoldable(b)) {
    makeClass(out, a->format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  minMaxNum(a, b, true, out);
}

void ConstFloat_minnum(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  assert(a->format == b->format && "operands of one format");
  if (!isFoldable(a) || !isFoldable(b)) {
    makeClass(out, a->format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  minMaxNum(a, b, false, out);
}

// Clang's complex multiplication and division (`ExprConstant.cpp`, the complex evaluator's
// binary operators), written with the real operations of the environment FloatEnv_enter() set,
// entered once around each.

/// \param op The operator.
/// \param a The left operand, foldable.
/// \param b The right operand, of the same format, foldable.
/// \return a op b, with Clang's NaN results.
static ConstFloat arithE(ArithOp op, ConstFloat a, ConstFloat b) {
  ConstFloat r;
  arithInEnv(op, &a, &b, &r);
  return r;
}

/// \param f A value.
/// \return whether it is an infinity.
static bool isInf(const ConstFloat *f) {
  return f->cls == CONST_FLOAT_INF;
}

/// \param f A value.
/// \return whether it is a NaN.
static bool isNaN(const ConstFloat *f) {
  return f->cls == CONST_FLOAT_NAN;
}

/// \param f A value.
/// \return whether it is finite, a zero included (APFloat's `isFinite`).
static bool isFiniteOrZero(const ConstFloat *f) {
  return f->cls == CONST_FLOAT_ZERO || f->cls == CONST_FLOAT_FINITE;
}

/// \param format A format.
/// \param negative The sign.
/// \param one Whether the value is 1, else 0.
/// \return +-1 or +-0 in the format.
static ConstFloat signedUnitOrZero(TargetFloatFormat format, bool negative, bool one) {
  ConstFloat r;
  if (one)
    makeFinite(&r, format, negative, Int128_fromU64(1), 0);
  else
    makeClass(&r, format, CONST_FLOAT_ZERO, negative);
  return r;
}

/// Clang's boxing of an operand part in the recoveries: `copysign(isinf(x) ? 1 : 0, x)`.
///
/// \param x The part.
/// \return the boxed part.
static ConstFloat box(const ConstFloat *x) {
  return signedUnitOrZero(x->format, x->negative, isInf(x));
}

/// Make a NaN part a zero of its sign, as the recoveries do; any other part is kept.
///
/// \param x The part.
static void nanToZero(ConstFloat *x) {
  if (isNaN(x))
    *x = signedUnitOrZero(x->format, x->negative, false);
}

/// \param a An operand's parts.
/// \param b The other operand's parts.
/// \return whether every part is foldable, all of one format.
static bool complexFoldable(const ConstFloat *a, const ConstFloat *b) {
  assert(
      a[0].format == a[1].format && a[0].format == b[0].format && a[0].format == b[1].format &&
      "operands of one format");
  return isFoldable(&a[0]) && isFoldable(&a[1]) && isFoldable(&b[0]) && isFoldable(&b[1]);
}

void ConstFloat_complexMul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  TargetFloatFormat format = a[0].format;
  if (!complexFoldable(a, b)) {
    makeClass(&out[0], format, CONST_FLOAT_UNKNOWN, false);
    makeClass(&out[1], format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  ConstFloat A = a[0], B = a[1], C = b[0], D = b[1];
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  ConstFloat ac = arithE(ARITH_MUL, A, C), bd = arithE(ARITH_MUL, B, D);
  ConstFloat ad = arithE(ARITH_MUL, A, D), bc = arithE(ARITH_MUL, B, C);
  ConstFloat r = arithE(ARITH_SUB, ac, bd), i = arithE(ARITH_ADD, ad, bc);
  if (isNaN(&r) && isNaN(&i)) {
    bool recalc = false;
    if (isInf(&A) || isInf(&B)) {
      A = box(&A);
      B = box(&B);
      nanToZero(&C);
      nanToZero(&D);
      recalc = true;
    }
    if (isInf(&C) || isInf(&D)) {
      C = box(&C);
      D = box(&D);
      nanToZero(&A);
      nanToZero(&B);
      recalc = true;
    }
    if (!recalc && (isInf(&ac) || isInf(&bd) || isInf(&ad) || isInf(&bc))) {
      nanToZero(&A);
      nanToZero(&B);
      nanToZero(&C);
      nanToZero(&D);
      recalc = true;
    }
    if (recalc) {
      ConstFloat inf;
      makeClass(&inf, format, CONST_FLOAT_INF, false);
      r = arithE(
          ARITH_MUL, inf, arithE(ARITH_SUB, arithE(ARITH_MUL, A, C), arithE(ARITH_MUL, B, D)));
      i = arithE(
          ARITH_MUL, inf, arithE(ARITH_ADD, arithE(ARITH_MUL, A, D), arithE(ARITH_MUL, B, C)));
    }
  }
  FloatEnv_leave(&saved);
  out[0] = r;
  out[1] = i;
}

/// The numerators of the complex division, `A*C + B*D` and `B*C - A*D`.
///
/// \param A The dividend's real part.
/// \param B The dividend's imaginary part.
/// \param C The divisor's real part.
/// \param D The divisor's imaginary part.
/// \param re Receives the real numerator.
/// \param im Receives the imaginary numerator.
static void divNumerators(
    ConstFloat A,
    ConstFloat B,
    ConstFloat C,
    ConstFloat D,
    ConstFloat *re,
    ConstFloat *im) {
  *re = arithE(ARITH_ADD, arithE(ARITH_MUL, A, C), arithE(ARITH_MUL, B, D));
  *im = arithE(ARITH_SUB, arithE(ARITH_MUL, B, C), arithE(ARITH_MUL, A, D));
}

void ConstFloat_complexDiv(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  TargetFloatFormat format = a[0].format;
  if (!complexFoldable(a, b)) {
    makeClass(&out[0], format, CONST_FLOAT_UNKNOWN, false);
    makeClass(&out[1], format, CONST_FLOAT_UNKNOWN, false);
    return;
  }
  ConstFloat A = a[0], B = a[1], C = b[0], D = b[1];
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  ConstFloat absC, absD, maxCD;
  ConstFloat_abs(&C, &absC);
  ConstFloat_abs(&D, &absD);
  minMaxNum(&absC, &absD, true, &maxCD);
  int logb = 0;
  // Clang scales by ilogb(0) = INT_MIN + 1 too, but the scaled zeros and the quotients by a
  // zero denominator, infinities and NaNs, are the same unscaled.
  if (maxCD.cls == CONST_FLOAT_FINITE) {
    logb = ConstFloat_ilogb(&maxCD);
    scalbnInEnv(&C, -logb, &C);
    scalbnInEnv(&D, -logb, &D);
  }
  ConstFloat denom = arithE(ARITH_ADD, arithE(ARITH_MUL, C, C), arithE(ARITH_MUL, D, D));
  ConstFloat r, i;
  divNumerators(A, B, C, D, &r, &i);
  r = arithE(ARITH_DIV, r, denom);
  i = arithE(ARITH_DIV, i, denom);
  scalbnInEnv(&r, -logb, &r);
  scalbnInEnv(&i, -logb, &i);
  if (isNaN(&r) && isNaN(&i)) {
    if (denom.cls == CONST_FLOAT_ZERO && !denom.negative && (!isNaN(&A) || !isNaN(&B))) {
      ConstFloat inf;
      makeClass(&inf, format, CONST_FLOAT_INF, C.negative);
      r = arithE(ARITH_MUL, inf, A);
      i = arithE(ARITH_MUL, inf, B);
    } else if ((isInf(&A) || isInf(&B)) && isFiniteOrZero(&C) && isFiniteOrZero(&D)) {
      A = box(&A);
      B = box(&B);
      ConstFloat inf;
      makeClass(&inf, format, CONST_FLOAT_INF, false);
      divNumerators(A, B, C, D, &r, &i);
      r = arithE(ARITH_MUL, inf, r);
      i = arithE(ARITH_MUL, inf, i);
    } else if (isInf(&maxCD) && isFiniteOrZero(&A) && isFiniteOrZero(&B)) {
      C = box(&C);
      D = box(&D);
      ConstFloat zero;
      makeClass(&zero, format, CONST_FLOAT_ZERO, false);
      divNumerators(A, B, C, D, &r, &i);
      r = arithE(ARITH_MUL, zero, r);
      i = arithE(ARITH_MUL, zero, i);
    }
  }
  FloatEnv_leave(&saved);
  out[0] = r;
  out[1] = i;
}

void ConstValue_fromFloatLiteral(TypeTable *tt, SMRange range, QualType type, ConstValue *out) {
  ConstFloat f;
  // A malformed literal gives +0.
  ParseHostFloat_parseAs(NULL, range, ConstValue_floatFormat(tt, type), NULL, false, &f);
  ConstValue_initFloat(out, tt, type, &f);
}
