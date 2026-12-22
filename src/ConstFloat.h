#ifndef CONSTFLOAT_H
#define CONSTFLOAT_H

/// \file ConstFloat.h
/// The floating values of the constant evaluator, independent of the host's floating types: a
/// value in a target's format decoded into integers (ConstFloat) and the operations on it, exact
/// for the target, implemented in `ConstFloat.c` (with the host's arithmetic of
/// `ConstFloatHost.c` where the host has the format). ConstValue.h holds them in its values.

#include "Int128.h"
#include "StringBuffer.h"
#include "Target.h"

#include <stdbool.h>
#include <stdint.h>

/// The class of a floating value.
typedef enum ConstFloatClass {
  /// Zero, of either sign.
  CONST_FLOAT_ZERO,
  /// A finite value other than zero, normal or subnormal.
  CONST_FLOAT_FINITE,
  /// An infinity.
  CONST_FLOAT_INF,
  /// A NaN.
  CONST_FLOAT_NAN,
  /// A valid value that this host cannot compute: its format is not one of the host's (see
  /// ConstFloat_canFold()), or it came from such a value.
  CONST_FLOAT_UNKNOWN,
} ConstFloatClass;

/// A floating value in a target's format, decoded into integers, independent of the host's
/// floating types. The fields a class does not use are zero.
typedef struct ConstFloat {
  /// The format of the value.
  TargetFloatFormat format;
  /// The class of the value.
  ConstFloatClass cls;
  /// The sign.
  bool negative;
  /// For CONST_FLOAT_FINITE: the significand, odd, so that the magnitude is
  /// significand * 2^exponent.
  Int128 significand;
  /// For CONST_FLOAT_FINITE: the exponent of the least significant bit of the significand.
  int32_t exponent;
  /// For CONST_FLOAT_NAN: the payload, the bits of the significand below the quiet bit (bit
  /// precision - 2, where precision counts the integer bit: x87's explicit one is not part of
  /// the payload).
  Int128 payload;
  /// For CONST_FLOAT_NAN: whether it is a quiet NaN.
  bool quiet;
} ConstFloat;

/// The result of ConstFloat_compare().
typedef enum ConstFloatCmp {
  /// The left operand is less than the right one.
  CONST_FLOAT_LESS,
  /// The operands are equal (`-0.0 == 0.0`).
  CONST_FLOAT_EQUAL,
  /// The left operand is greater than the right one.
  CONST_FLOAT_GREATER,
  /// An operand is a NaN.
  CONST_FLOAT_UNORDERED,
  /// Not compared: an operand is of class CONST_FLOAT_UNKNOWN or of a format this host cannot
  /// fold.
  CONST_FLOAT_NOT_COMPARED,
} ConstFloatCmp;

/// \param format A format.
/// \return whether values in the format are computed (see ConstValue::known): this host has a
///   floating type of exactly that format, or the format is binary16 and this host has binary32,
///   in which binary16 values are computed and rounded once to binary16 in integer code.
bool ConstFloat_canFold(TargetFloatFormat format);

/// \param format A format.
/// \return the precision of the format: the bits of its significand, the integer bit included
///   (11, 24, 53, 64, 113).
unsigned ConstFloat_precision(TargetFloatFormat format);

/// Round a positive value once into a format, to nearest, ties to even, in integer code, for
/// every format whether this host has it or not: a value below the smallest subnormal one but
/// above half of it gives the smallest subnormal value, one no greater than half of it +0, and
/// one that rounds above the largest finite value +infinity.
///
/// \param format The format.
/// \param significand The significand of the value; 0 gives +0.
/// \param sticky Whether the value exceeds significand * 2^exponent by less than 2^exponent: it
///   breaks a tie. Only with a significand of more than 124 bits.
/// \param exponent The exponent of the least significant bit of \p significand.
/// \param out Receives the value (must not be NULL).
void ConstFloat_round(
    TargetFloatFormat format,
    Int128 significand,
    bool sticky,
    int64_t exponent,
    ConstFloat *out);

/// Decode the encoding of a value. Any encoding is accepted, signaling NaNs included. x87's
/// pseudo-denormals are decoded by their value; its encodings that lack the integer bit outside
/// the zeros and subnormals are NaNs, as APFloat decodes them: the pseudo-infinity (the signaling
/// NaN of payload 0, which no IEEE format can encode), the pseudo-NaNs and the unnormals, their
/// quiet bit and payload those of the significand. Unlike APFloat, which keeps the integer bit
/// clear in the NaN an operation makes of them, subc does not keep it: the pseudo-infinity plus
/// 1 encodes as 7fffc000000000000000, where Clang gives 7fff4000000000000000 (only
/// `__builtin_bit_cast` makes such an encoding).
///
/// \param format The format.
/// \param bits The encoding, in the low bits (16, 32, 64, 80 or 128).
/// \param out Receives the value (must not be NULL).
void ConstFloat_fromBits(TargetFloatFormat format, Int128 bits, ConstFloat *out);

/// \param f A value, not of class CONST_FLOAT_UNKNOWN, representable in its format.
/// \return its encoding in its format, in the low bits; an x87 value has its integer bit set
///   when it is normal, infinite or a NaN, but for the signaling NaN of payload 0, which encodes
///   as the pseudo-infinity (exponent all ones, significand 0).
Int128 ConstFloat_toBits(const ConstFloat *f);

/// \param f A value.
/// \return whether it is a zero of either sign.
bool ConstFloat_isZero(const ConstFloat *f);

/// \param f A value, not of class CONST_FLOAT_UNKNOWN.
/// \return whether it is a normal value of its format: finite, not zero, not subnormal.
bool ConstFloat_isNormal(const ConstFloat *f);

/// The arithmetic operations below round to nearest, ties to even, as Clang's do whatever the
/// caller's floating-point environment. Their NaN results are Clang's: an invalid operation
/// (`0.0 / 0.0`, `inf - inf`, `0.0 * inf`) gives a positive quiet NaN with payload 0, and a NaN
/// operand gives that NaN quieted, its sign and payload kept, the left one of two. An operand of
/// class CONST_FLOAT_UNKNOWN, or of a format this host cannot fold, gives a result of that
/// class. Operands of a binary operation have the same format, and the result has it.
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_add(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a - b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_sub(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a * b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_mul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a / b; see ConstFloat_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_div(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// -a: the sign flipped, a NaN's too.
///
/// \param a The operand (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_neg(const ConstFloat *a, ConstFloat *out);

/// \param a The left operand (must not be NULL).
/// \param b The right operand, of the same format (must not be NULL).
/// \return how \p a compares with \p b; CONST_FLOAT_NOT_COMPARED if an operand is of class
///   CONST_FLOAT_UNKNOWN or of a format this host cannot fold.
ConstFloatCmp ConstFloat_compare(const ConstFloat *a, const ConstFloat *b);

/// Convert \p a to the format \p to, rounding to nearest, ties to even. A NaN keeps its sign
/// and the top bits of its payload (shifted by the difference of the precisions), quieted. To
/// its own format \p a is unchanged, as Clang leaves it (even a signaling NaN, `long double` to
/// `double` on arm64 macOS). The result is of class CONST_FLOAT_UNKNOWN if \p a is, or if this
/// host cannot fold either format.
///
/// \param a The value (must not be NULL).
/// \param to The destination format.
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_convert(const ConstFloat *a, TargetFloatFormat to, ConstFloat *out);

/// Convert an integer to the format \p to with one rounding, to nearest, ties to even, from all
/// its bits; a value beyond the format's range becomes an infinity. 0 gives +0. The result is
/// of class CONST_FLOAT_UNKNOWN if this host cannot fold \p to.
///
/// \param v The integer.
/// \param isSigned Whether \p v is signed (else unsigned).
/// \param to The destination format.
/// \param out Receives the result (must not be NULL).
void ConstFloat_fromInt(Int128 v, bool isSigned, TargetFloatFormat to, ConstFloat *out);

/// Convert \p a to an integer type, truncating toward zero, saturating as Clang does when the
/// result is out of the type's range (see CONST_PROBLEM_FLOAT_RANGE).
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param width The width of the integer type, 1 to 128.
/// \param isSigned Whether the integer type is signed.
/// \param out Receives the result, sign- or zero-extended to 128 bits (must not be NULL).
/// \return whether the truncated value was in range (false for an infinity and a NaN).
bool ConstFloat_toInt(const ConstFloat *a, unsigned width, bool isSigned, Int128 *out);

/// Clang's multiplication of complex floating values (C11 Annex G): `(A+Bi)*(C+Di)` is
/// `(AC-BD, AD+BC)`, and if both parts are NaNs, an infinite operand part, or else an infinite
/// product, makes the NaN parts of the operands signed zeros and the infinite ones signed ones,
/// and the parts are computed again times infinity. Every real operation is ConstFloat_mul() and
/// the others', with their NaN rules, so the NaN parts are Clang's to the bit. Operands of a
/// format this host cannot fold, or of class CONST_FLOAT_UNKNOWN, give unknown parts.
///
/// \param a The left operand, its real and imaginary part (must not be NULL).
/// \param b The right operand, likewise, of the same format (must not be NULL).
/// \param out Receives the result's parts (must not be NULL; may be \p a or \p b).
void ConstFloat_complexMul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// Clang's division of complex floating values (C11 Annex G): the divisor scaled by
/// 2^-ilogb(max(|C|,|D|)) when that is finite and not zero, the quotient `((AC+BD)/(CC+DD),
/// (BC-AD)/(CC+DD))` scaled back, and if both parts are NaNs, Clang's recoveries: a denominator
/// CC+DD of +0, with a dividend part that is not a NaN, gives the dividend times an infinity of
/// the sign of C; an infinite dividend by a finite divisor gives infinities, a finite dividend by
/// an infinite divisor zeros. A real dividend is the
/// complex value with an imaginary part of +0. See ConstFloat_complexMul().
///
/// \param a The dividend, its real and imaginary part (must not be NULL).
/// \param b The divisor, likewise, of the same format (must not be NULL).
/// \param out Receives the result's parts (must not be NULL; may be \p a or \p b).
void ConstFloat_complexDiv(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a * 2^n, rounded to nearest, ties to even, as Clang's `scalbn`: a NaN is quieted.
///
/// \param a The value (must not be NULL).
/// \param n The power of two.
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_scalbn(const ConstFloat *a, int n, ConstFloat *out);

/// The exponent of \p a as Clang's `ilogb` gives it: that of its most significant bit for a
/// finite non-zero value (subnormals included), INT_MIN + 1 for a zero, INT_MIN for a NaN,
/// INT_MAX for an infinity.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \return the exponent.
int ConstFloat_ilogb(const ConstFloat *a);

/// \p a with the sign of \p sign, a NaN's included.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param sign The value whose sign is taken, of the same format, likewise (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p sign).
void ConstFloat_copySign(const ConstFloat *a, const ConstFloat *sign, ConstFloat *out);

/// |a|: \p a positive, a NaN's included.
///
/// \param a The value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a).
void ConstFloat_abs(const ConstFloat *a, ConstFloat *out);

/// Clang 18's `maxnum` (`__builtin_fmax`): the other operand if one is a NaN (\p b if both
/// are), +0 of two zeros of different signs, else \p b if \p a < \p b, else \p a; compared
/// exactly in integer code. As for ConstFloat_add(), an operand of class CONST_FLOAT_UNKNOWN, or
/// of a format this host cannot fold, gives a result of that class.
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand, of the same format (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_maxnum(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// Clang 18's `minnum` (`__builtin_fmin`): as ConstFloat_maxnum(), but -0 of two zeros of
/// different signs, and \p b if \p b < \p a.
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand, of the same format (must not be NULL).
/// \param out Receives the result (must not be NULL; may be \p a or \p b).
void ConstFloat_minnum(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// Append \p f to \p out as Clang 18's `APFloat::toString` prints it with \p digits
/// significant digits (and its other arguments' defaults): rounded half up, trailing zeros
/// dropped, in scientific notation beyond three zeros of padding or when the zeros would show
/// more digits than \p digits: `1.0E+10`, `1.5`, `123456789012`, `0.001`, `1.0E-4`, `+Inf`,
/// `-Inf`, `NaN`, `-0`. Computed exactly, independently of the host's floating types and locale.
///
/// \param f A value, not of class CONST_FLOAT_UNKNOWN (must not be NULL).
/// \param digits The significant digits, up to 56; 0 for as many as the format needs to be read
///   back,
///   `2 + precision * 59 / 196` (17 for a double), as Clang prints the limits of a format in
///   its literal-range warnings (`1.7976931348623157E+308`). Clang's notes print a value with
///   ConstFloat_noteDigits() of its format (ConstValue_format() does).
/// \param out Receives the text (initialized, must not be NULL).
void ConstFloat_format(const ConstFloat *f, unsigned digits, StringBuffer *out);

/// \param format A format.
/// \return the significant digits of a value of the format in Clang's notes,
///   `(precision * 59 + 195) / 196` (16 for a double: `value 9.999999999999999E+38 is outside
///   the range of representable values of type 'int'`).
unsigned ConstFloat_noteDigits(TargetFloatFormat format);

#endif // CONSTFLOAT_H
