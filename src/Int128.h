#ifndef INT128_H
#define INT128_H

/// \file Int128.h
/// Portable 128-bit integers, in two's complement in two 64-bit halves, for the constant
/// evaluator, which must compute in every integer type of a target without the host's
/// `__int128`; and 256-bit integers, for the exact results of 128-bit operations that
/// diagnostics print.
///
/// The signedness belongs to the operation, not to the value: Int128_add() serves both, the
/// signed and unsigned forms of division, right shift and comparison are separate functions, and
/// the functions that need it take the signedness of their operand.

#include <stdbool.h>
#include <stdint.h>

/// A 128-bit integer in two's complement: as a signed value, negative if bit 127 is set.
typedef struct Int128 {
  /// Bits 0 to 63.
  uint64_t lo;
  /// Bits 64 to 127.
  uint64_t hi;
} Int128;

/// A 256-bit integer in two's complement: as a signed value, negative if bit 255 is set.
typedef struct Int256 {
  /// The bits, 64 at a time, the least significant word first: w[0] holds bits 0 to 63.
  uint64_t w[4];
} Int256;

/// The size of the buffer Int128_toDecimal() writes: up to 39 digits, a sign and a NUL.
#define INT128_DECIMAL_SIZE 41
/// The size of the buffer Int256_toDecimal() writes: up to 78 digits, a sign and a NUL.
#define INT256_DECIMAL_SIZE 80
/// The size of the buffer Int256_toHex() writes: up to 64 digits and a NUL.
#define INT256_HEX_SIZE 65

/// \param v A value.
/// \return \p v zero-extended to 128 bits.
Int128 Int128_fromU64(uint64_t v);

/// \param v A value.
/// \return \p v sign-extended to 128 bits.
Int128 Int128_fromS64(int64_t v);

/// \param a A value.
/// \param b A value.
/// \return a + b modulo 2^128.
Int128 Int128_add(Int128 a, Int128 b);

/// \param a A value.
/// \param b A value.
/// \return a - b modulo 2^128.
Int128 Int128_sub(Int128 a, Int128 b);

/// \param a A value.
/// \return -a modulo 2^128 (-2^127 stays -2^127).
Int128 Int128_neg(Int128 a);

/// \param a A value.
/// \param b A value.
/// \return the low 128 bits of a * b, which are the same for signed and unsigned operands.
Int128 Int128_mul(Int128 a, Int128 b);

/// \param a A value.
/// \param b A value.
/// \param isSigned Whether \p a and \p b are signed (else both are unsigned).
/// \return the exact product a * b: signed in two's complement if \p isSigned, else unsigned
///   (2^128 - 1 squared fills all 256 bits).
Int256 Int128_mulWide(Int128 a, Int128 b, bool isSigned);

/// Unsigned division.
///
/// \param a The dividend.
/// \param b The divisor, not zero.
/// \param quot Receives a / b (must not be NULL).
/// \param rem Receives a % b (must not be NULL).
void Int128_udivmod(Int128 a, Int128 b, Int128 *quot, Int128 *rem);

/// Signed division, truncating toward zero: the remainder has the sign of the dividend.
///
/// \param a The dividend.
/// \param b The divisor, not zero, and not -1 if \p a is -2^127.
/// \param quot Receives a / b (must not be NULL).
/// \param rem Receives a % b (must not be NULL).
void Int128_sdivmod(Int128 a, Int128 b, Int128 *quot, Int128 *rem);

/// \param a A value.
/// \param count A count from 0 to 127.
/// \return a shifted left by \p count bits, the bits shifted out of bit 127 lost.
Int128 Int128_shl(Int128 a, unsigned count);

/// \param a A value.
/// \param count A count from 0 to 127.
/// \return a shifted right by \p count bits, zeros shifted in.
Int128 Int128_lshr(Int128 a, unsigned count);

/// \param a A value.
/// \param count A count from 0 to 127.
/// \return a shifted right by \p count bits, copies of bit 127 shifted in.
Int128 Int128_ashr(Int128 a, unsigned count);

/// \param a A value.
/// \param b A value.
/// \return a & b.
Int128 Int128_and(Int128 a, Int128 b);

/// \param a A value.
/// \param b A value.
/// \return a | b.
Int128 Int128_or(Int128 a, Int128 b);

/// \param a A value.
/// \param b A value.
/// \return a ^ b.
Int128 Int128_xor(Int128 a, Int128 b);

/// \param a A value.
/// \return ~a.
Int128 Int128_not(Int128 a);

/// \param a A value, unsigned.
/// \param b A value, unsigned.
/// \return -1, 0 or 1 as \p a is less than, equal to or greater than \p b.
int Int128_ucmp(Int128 a, Int128 b);

/// \param a A value, signed.
/// \param b A value, signed.
/// \return -1, 0 or 1 as \p a is less than, equal to or greater than \p b.
int Int128_scmp(Int128 a, Int128 b);

/// \param a A value.
/// \return whether \p a is 0.
bool Int128_isZero(Int128 a);

/// \param a A value.
/// \return whether bit 127 of \p a is set: whether it is negative as a signed value.
bool Int128_isNegative(Int128 a);

/// \param a A value, unsigned.
/// \return the number of its significant bits: 0 for 0, 128 if bit 127 is set.
unsigned Int128_bitLength(Int128 a);

/// Convert \p v to an integer type of \p width bits: keep its low \p width bits, then sign- or
/// zero-extend them back to 128 bits.
///
/// \param v A value.
/// \param width The width of the type, from 1 to 128.
/// \param isSigned Whether the type is signed.
/// \return the converted value.
Int128 Int128_truncate(Int128 v, unsigned width, bool isSigned);

/// \param v A value.
/// \param vSigned Whether \p v is signed.
/// \param width The width of a type, from 1 to 128.
/// \param isSigned Whether the type is signed.
/// \return whether the type can represent the value of \p v.
bool Int128_fitsWidth(Int128 v, bool vSigned, unsigned width, bool isSigned);

/// \param v A value.
/// \param isSigned Whether \p v is signed.
/// \return \p v sign-extended (if \p isSigned) or zero-extended to 256 bits.
Int256 Int256_fromInt128(Int128 v, bool isSigned);

/// \param v A value.
/// \return the low 128 bits of \p v.
Int128 Int256_low128(Int256 v);

/// \param a A value.
/// \param b A value.
/// \return a + b modulo 2^256.
Int256 Int256_add(Int256 a, Int256 b);

/// \param a A value.
/// \param b A value.
/// \return a - b modulo 2^256.
Int256 Int256_sub(Int256 a, Int256 b);

/// \param v A value.
/// \return -v modulo 2^256.
Int256 Int256_neg(Int256 v);

/// \param v A value.
/// \param count A count from 0 to 255.
/// \return v shifted left by \p count bits, the bits shifted out of bit 255 lost.
Int256 Int256_shl(Int256 v, unsigned count);

/// \param a A value.
/// \param b A value.
/// \return whether \p a and \p b have the same bits.
bool Int256_equals(Int256 a, Int256 b);

/// \param v A value, signed.
/// \return the number of bits of the shortest two's complement form of \p v, its sign bit
///   included: 1 for 0 and -1, 2 for 1, 34 for 2^32 (Clang's "requires 34 bits to represent").
unsigned Int256_significantBits(Int256 v);

/// Write \p v in decimal, with a '-' if it is negative, without leading zeros.
///
/// \param v A value.
/// \param isSigned Whether \p v is signed.
/// \param buf Receives the text and a NUL (must not be NULL).
void Int128_toDecimal(Int128 v, bool isSigned, char buf[INT128_DECIMAL_SIZE]);

/// Write \p v in decimal, with a '-' if it is negative, without leading zeros.
///
/// \param v A value.
/// \param isSigned Whether \p v is signed.
/// \param buf Receives the text and a NUL (must not be NULL).
void Int256_toDecimal(Int256 v, bool isSigned, char buf[INT256_DECIMAL_SIZE]);

/// Write \p v, unsigned, in hexadecimal as Clang writes the result in `signed shift result
/// (0x2AC0000000) requires 39 bits to represent`: upper case digits, without leading zeros
/// ("0" for 0), without the "0x".
///
/// \param v A value.
/// \param buf Receives the text and a NUL (must not be NULL).
void Int256_toHex(Int256 v, char buf[INT256_HEX_SIZE]);

#endif // INT128_H
