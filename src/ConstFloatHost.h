#ifndef CONSTFLOATHOST_H
#define CONSTFLOATHOST_H

/// \file ConstFloatHost.h
/// The host's floating arithmetic on decoded floating values: one function per real operation,
/// each converting its operands to the host type of exactly their format (exactly), computing
/// in it, and decoding the result. The host types are found from `<float.h>`: binary32 is
/// `float`, binary64 `double` (or `long double` where that is binary64), x87's format `long
/// double` on an x86 host whose `long double` has it, binary128 `long double` where that is
/// binary128.
///
/// The functions are the only floating arithmetic of `c99core` besides `ParseHostFloat.c`, in a
/// translation unit of their own, compiled so that the compiler can neither contract, reorder
/// nor fold it (see the file). The ones that compute must be called in the environment
/// FloatEnv_enter() sets, out of line, with operands and results in memory; the queries of the
/// host's types, ConstFloatHost_hasFormat() and ConstFloatHost_parsedKind(), compute nothing and
/// may be called anywhere. They do not handle NaN operands or results:
/// subc decides those itself (see `ConstFloat.c`); a NaN result is decoded as a positive quiet
/// NaN with payload 0.

#include "ConstValue.h"
#include "HostTypes.h"
#include "ParseHostFloat.h"

#include <stdbool.h>

/// A decimal literal converted by the C library into a host type (see ParseHostFloat.c).
typedef struct ParsedFloat {
  /// The value; \c kind selects the valid member.
  union {
    /// Value for PARSED_FLOAT
    host_float_t floatValue;
    /// Value for PARSED_DOUBLE
    host_double_t doubleValue;
    /// Value for PARSED_LDOUBLE
    host_ldouble_t ldoubleValue;
  } u;
  /// The host type of the value, the member of \c u that holds it.
  ParsedFloatKind kind;
} ParsedFloat;

/// \param format A format.
/// \return whether this host has a floating type of exactly that format.
bool ConstFloatHost_hasFormat(TargetFloatFormat format);

/// \param format A format.
/// \param kind Receives the host type of exactly that format, which a decimal literal is
///   converted in (see ParseHostFloat_parseAs()): binary64 is `double` even where `long double`
///   is binary64 too. Must not be NULL.
/// \return whether this host has a floating type of exactly that format.
bool ConstFloatHost_parsedKind(TargetFloatFormat format, ParsedFloatKind *kind);

/// Decode a decimal literal converted by the C library.
///
/// \param pf The value, of the host type ConstFloatHost_parsedKind() gives for \p format, not
///   a NaN (must not be NULL).
/// \param format The format of the value.
/// \param out Receives the value (must not be NULL).
void ConstFloatHost_fromParsed(const ParsedFloat *pf, TargetFloatFormat format, ConstFloat *out);

/// a + b in the host type of their format.
///
/// \param a The left operand, not a NaN, of a format the host has (must not be NULL).
/// \param b The right operand, of the same format, not a NaN (must not be NULL).
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_add(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a - b in the host type of their format; see ConstFloatHost_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_sub(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a * b in the host type of their format; see ConstFloatHost_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_mul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// a / b in the host type of their format; see ConstFloatHost_add().
///
/// \param a The left operand (must not be NULL).
/// \param b The right operand (must not be NULL).
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_div(const ConstFloat *a, const ConstFloat *b, ConstFloat *out);

/// \param a The left operand, not a NaN, of a format the host has (must not be NULL).
/// \param b The right operand, of the same format, not a NaN (must not be NULL).
/// \return -1, 0 or 1 as \p a is less than, equal to or greater than \p b.
int ConstFloatHost_compare(const ConstFloat *a, const ConstFloat *b);

/// Convert \p a to the format \p to with the host's conversion between the two types.
///
/// \param a The value, not a NaN, of a format the host has (must not be NULL).
/// \param to A format the host has.
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_convert(const ConstFloat *a, TargetFloatFormat to, ConstFloat *out);

/// Convert an integer to the format \p to, with one rounding from all its bits.
///
/// \param magnitude The magnitude of the integer, unsigned.
/// \param negative Whether the integer is negative.
/// \param to A format the host has.
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_fromInt(Int128 magnitude, bool negative, TargetFloatFormat to, ConstFloat *out);

/// a * 2^n, with the host's `scalbn` of the type.
///
/// \param a The value, not a NaN, of a format the host has (must not be NULL).
/// \param n The power of two.
/// \param out Receives the result (must not be NULL).
void ConstFloatHost_scalbn(const ConstFloat *a, int n, ConstFloat *out);

#endif // CONSTFLOATHOST_H
