/// \file Int128.c
/// Portable 128-bit and 256-bit integers, on 64-bit halves and 32-bit digits.

#include "Int128.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

/// The low 32 bits of a 64-bit word.
#define LOW32 UINT64_C(0xFFFFFFFF)

Int128 Int128_fromU64(uint64_t v) {
  Int128 r = {v, 0};
  return r;
}

Int128 Int128_fromS64(int64_t v) {
  Int128 r = {(uint64_t)v, v < 0 ? UINT64_MAX : 0};
  return r;
}

Int128 Int128_add(Int128 a, Int128 b) {
  Int128 r;
  r.lo = a.lo + b.lo;
  r.hi = a.hi + b.hi + (r.lo < a.lo);
  return r;
}

Int128 Int128_sub(Int128 a, Int128 b) {
  Int128 r;
  r.lo = a.lo - b.lo;
  r.hi = a.hi - b.hi - (a.lo < b.lo);
  return r;
}

Int128 Int128_neg(Int128 a) {
  return Int128_sub(Int128_fromU64(0), a);
}

/// \param a A value.
/// \param b A value.
/// \return the exact 128-bit product of \p a and \p b.
static Int128 mul64(uint64_t a, uint64_t b) {
  uint64_t a0 = a & LOW32, a1 = a >> 32;
  uint64_t b0 = b & LOW32, b1 = b >> 32;
  uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
  // The middle column: at most 3 * (2^32 - 1), no overflow.
  uint64_t mid = (p00 >> 32) + (p01 & LOW32) + (p10 & LOW32);
  Int128 r;
  r.lo = (mid << 32) | (p00 & LOW32);
  r.hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
  return r;
}

Int128 Int128_mul(Int128 a, Int128 b) {
  Int128 r = mul64(a.lo, b.lo);
  r.hi += a.lo * b.hi + a.hi * b.lo;
  return r;
}

/// Add \p v to the words of \p r from \p index up, carrying.
///
/// \param r The value to add to.
/// \param index The index of the word \p v is added to.
/// \param v The value.
static void addAt(Int256 *r, unsigned index, uint64_t v) {
  for (unsigned i = index; i < 4 && v; ++i) {
    r->w[i] += v;
    v = r->w[i] < v;
  }
}

/// \param a A value, unsigned.
/// \param b A value, unsigned.
/// \return the exact 256-bit product of \p a and \p b.
static Int256 umulWide(Int128 a, Int128 b) {
  Int256 r = {{0, 0, 0, 0}};
  uint64_t aw[2] = {a.lo, a.hi};
  uint64_t bw[2] = {b.lo, b.hi};
  for (unsigned i = 0; i < 2; ++i) {
    for (unsigned j = 0; j < 2; ++j) {
      Int128 p = mul64(aw[i], bw[j]);
      addAt(&r, i + j, p.lo);
      addAt(&r, i + j + 1, p.hi);
    }
  }
  return r;
}

Int256 Int256_neg(Int256 v) {
  Int256 r;
  uint64_t borrow = 0;
  for (unsigned i = 0; i < 4; ++i) {
    r.w[i] = 0 - v.w[i] - borrow;
    borrow = (v.w[i] | borrow) != 0;
  }
  return r;
}

Int256 Int128_mulWide(Int128 a, Int128 b, bool isSigned) {
  if (!isSigned)
    return umulWide(a, b);
  bool aNeg = Int128_isNegative(a), bNeg = Int128_isNegative(b);
  // The magnitude of -2^127 is 2^127, which an unsigned 128-bit value holds.
  Int256 r = umulWide(aNeg ? Int128_neg(a) : a, bNeg ? Int128_neg(b) : b);
  return aNeg != bNeg ? Int256_neg(r) : r;
}

Int256 Int256_fromInt128(Int128 v, bool isSigned) {
  uint64_t ext = isSigned && Int128_isNegative(v) ? UINT64_MAX : 0;
  Int256 r = {{v.lo, v.hi, ext, ext}};
  return r;
}

Int128 Int256_low128(Int256 v) {
  Int128 r = {v.w[0], v.w[1]};
  return r;
}

Int256 Int256_add(Int256 a, Int256 b) {
  Int256 r;
  uint64_t carry = 0;
  for (unsigned i = 0; i < 4; ++i) {
    uint64_t sum = a.w[i] + carry;
    carry = sum < carry;
    r.w[i] = sum + b.w[i];
    carry += r.w[i] < sum;
  }
  return r;
}

Int256 Int256_sub(Int256 a, Int256 b) {
  return Int256_add(a, Int256_neg(b));
}

Int256 Int256_shl(Int256 v, unsigned count) {
  assert(count < 256 && "shift count out of range");
  unsigned words = count / 64, bits = count % 64;
  Int256 r = {{0, 0, 0, 0}};
  for (unsigned i = words; i < 4; ++i) {
    uint64_t w = v.w[i - words] << bits;
    if (bits && i > words)
      w |= v.w[i - words - 1] >> (64 - bits);
    r.w[i] = w;
  }
  return r;
}

bool Int256_equals(Int256 a, Int256 b) {
  return a.w[0] == b.w[0] && a.w[1] == b.w[1] && a.w[2] == b.w[2] && a.w[3] == b.w[3];
}

unsigned Int256_significantBits(Int256 v) {
  // The bits that differ from the sign, then the sign bit.
  uint64_t sign = (v.w[3] >> 63) ? UINT64_MAX : 0;
  for (int i = 3; i >= 0; --i) {
    uint64_t w = v.w[i] ^ sign;
    if (!w)
      continue;
    unsigned top = 63;
    while (!(w >> top))
      --top;
    return (unsigned)i * 64 + top + 2;
  }
  return 1;
}

void Int128_udivmod(Int128 a, Int128 b, Int128 *quot, Int128 *rem) {
  assert(!Int128_isZero(b) && "division by zero");
  if (a.hi == 0 && b.hi == 0) {
    *quot = Int128_fromU64(a.lo / b.lo);
    *rem = Int128_fromU64(a.lo % b.lo);
    return;
  }
  // Long division, one bit at a time; only constant folding needs it.
  Int128 q = {0, 0}, r = {0, 0};
  for (int i = 127; i >= 0; --i) {
    r = Int128_shl(r, 1);
    r.lo |= (i >= 64 ? a.hi >> (i - 64) : a.lo >> i) & 1;
    q = Int128_shl(q, 1);
    if (Int128_ucmp(r, b) >= 0) {
      r = Int128_sub(r, b);
      q.lo |= 1;
    }
  }
  *quot = q;
  *rem = r;
}

void Int128_sdivmod(Int128 a, Int128 b, Int128 *quot, Int128 *rem) {
  bool aNeg = Int128_isNegative(a), bNeg = Int128_isNegative(b);
  assert(
      !(a.hi == UINT64_C(0x8000000000000000) && a.lo == 0 && b.hi == UINT64_MAX &&
        b.lo == UINT64_MAX) &&
      "-2^127 / -1 overflows");
  Int128 q, r;
  Int128_udivmod(aNeg ? Int128_neg(a) : a, bNeg ? Int128_neg(b) : b, &q, &r);
  *quot = aNeg != bNeg ? Int128_neg(q) : q;
  *rem = aNeg ? Int128_neg(r) : r;
}

Int128 Int128_shl(Int128 a, unsigned count) {
  assert(count < 128 && "shift count out of range");
  Int128 r;
  if (count == 0)
    return a;
  if (count >= 64) {
    r.hi = a.lo << (count - 64);
    r.lo = 0;
  } else {
    r.hi = (a.hi << count) | (a.lo >> (64 - count));
    r.lo = a.lo << count;
  }
  return r;
}

Int128 Int128_lshr(Int128 a, unsigned count) {
  assert(count < 128 && "shift count out of range");
  Int128 r;
  if (count == 0)
    return a;
  if (count >= 64) {
    r.lo = a.hi >> (count - 64);
    r.hi = 0;
  } else {
    r.lo = (a.lo >> count) | (a.hi << (64 - count));
    r.hi = a.hi >> count;
  }
  return r;
}

Int128 Int128_ashr(Int128 a, unsigned count) {
  Int128 r = Int128_lshr(a, count);
  if (Int128_isNegative(a) && count != 0)
    r = Int128_or(r, Int128_not(Int128_lshr(Int128_fromS64(-1), count)));
  return r;
}

Int128 Int128_and(Int128 a, Int128 b) {
  Int128 r = {a.lo & b.lo, a.hi & b.hi};
  return r;
}

Int128 Int128_or(Int128 a, Int128 b) {
  Int128 r = {a.lo | b.lo, a.hi | b.hi};
  return r;
}

Int128 Int128_xor(Int128 a, Int128 b) {
  Int128 r = {a.lo ^ b.lo, a.hi ^ b.hi};
  return r;
}

Int128 Int128_not(Int128 a) {
  Int128 r = {~a.lo, ~a.hi};
  return r;
}

int Int128_ucmp(Int128 a, Int128 b) {
  if (a.hi != b.hi)
    return a.hi < b.hi ? -1 : 1;
  if (a.lo != b.lo)
    return a.lo < b.lo ? -1 : 1;
  return 0;
}

int Int128_scmp(Int128 a, Int128 b) {
  bool aNeg = Int128_isNegative(a), bNeg = Int128_isNegative(b);
  if (aNeg != bNeg)
    return aNeg ? -1 : 1;
  // Of the same sign, two's complement orders as unsigned.
  return Int128_ucmp(a, b);
}

bool Int128_isZero(Int128 a) {
  return (a.lo | a.hi) == 0;
}

bool Int128_isNegative(Int128 a) {
  return (a.hi >> 63) != 0;
}

unsigned Int128_bitLength(Int128 a) {
  unsigned n = 0;
  uint64_t top = a.lo;
  if (a.hi) {
    n = 64;
    top = a.hi;
  }
  while (top) {
    ++n;
    top >>= 1;
  }
  return n;
}

Int128 Int128_truncate(Int128 v, unsigned width, bool isSigned) {
  assert(width >= 1 && width <= 128 && "width out of range");
  if (width == 128)
    return v;
  unsigned shift = 128 - width;
  Int128 up = Int128_shl(v, shift);
  return isSigned ? Int128_ashr(up, shift) : Int128_lshr(up, shift);
}

bool Int128_fitsWidth(Int128 v, bool vSigned, unsigned width, bool isSigned) {
  assert(width >= 1 && width <= 128 && "width out of range");
  if (vSigned && Int128_isNegative(v)) {
    // Bits width-1 to 127 must all be copies of the sign.
    return isSigned && Int128_ucmp(Int128_ashr(v, width - 1), Int128_fromS64(-1)) == 0;
  }
  // A value that is not negative: below 2^(width-1) for a signed type, 2^width for an unsigned.
  unsigned valueBits = isSigned ? width - 1 : width;
  return valueBits == 128 || Int128_isZero(Int128_lshr(v, valueBits));
}

/// Divide the unsigned number in \p w by \p d in place.
///
/// \param w The words, least significant first.
/// \param n The number of words.
/// \param d The divisor, from 1 to 2^32 - 1.
/// \return the remainder.
static uint32_t divSmall(uint64_t *w, size_t n, uint32_t d) {
  uint64_t r = 0;
  for (size_t i = n; i-- > 0;) {
    // r < d < 2^32, so each partial dividend fits 64 bits.
    uint64_t cur = (r << 32) | (w[i] >> 32);
    uint64_t qHi = cur / d;
    r = cur % d;
    cur = (r << 32) | (w[i] & LOW32);
    uint64_t qLo = cur / d;
    r = cur % d;
    w[i] = (qHi << 32) | qLo;
  }
  return (uint32_t)r;
}

/// \param w The words, least significant first.
/// \param n The number of words.
/// \return whether they are all 0.
static bool allZero(const uint64_t *w, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    if (w[i])
      return false;
  }
  return true;
}

/// Write the unsigned number in \p w in decimal, with a '-' before it if \p negative.
///
/// \param w The words, least significant first; destroyed.
/// \param n The number of words, at most 4.
/// \param negative Whether to write a '-'.
/// \param buf Receives the text and a NUL; room for the digits of 2^(64*n), a sign and a NUL.
static void wordsToDecimal(uint64_t *w, size_t n, bool negative, char *buf) {
  // Built from its end, the least significant digit first, then copied whole.
  char text[INT256_DECIMAL_SIZE];
  char *first = text + sizeof(text);
  *--first = '\0';
  do {
    *--first = (char)('0' + divSmall(w, n, 10));
  } while (!allZero(w, n));
  if (negative)
    *--first = '-';
  memcpy(buf, first, (size_t)(text + sizeof(text) - first));
}

void Int128_toDecimal(Int128 v, bool isSigned, char buf[INT128_DECIMAL_SIZE]) {
  bool negative = isSigned && Int128_isNegative(v);
  if (negative)
    v = Int128_neg(v);
  uint64_t w[2] = {v.lo, v.hi};
  wordsToDecimal(w, 2, negative, buf);
}

void Int256_toDecimal(Int256 v, bool isSigned, char buf[INT256_DECIMAL_SIZE]) {
  bool negative = isSigned && (v.w[3] >> 63) != 0;
  if (negative)
    v = Int256_neg(v);
  wordsToDecimal(v.w, 4, negative, buf);
}

void Int256_toHex(Int256 v, char buf[INT256_HEX_SIZE]) {
  static const char kDigits[] = "0123456789ABCDEF";
  char *out = buf;
  bool started = false;
  for (int i = 63; i >= 0; --i) {
    unsigned nibble = (unsigned)(v.w[i / 16] >> (4 * (i % 16))) & 0xF;
    if (!nibble && !started && i != 0)
      continue;
    started = true;
    *out++ = kDigits[nibble];
  }
  *out = '\0';
}
