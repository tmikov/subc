#ifndef HOSTTYPES_H
#define HOSTTYPES_H

/// \file HostTypes.h
/// Provides arithmetic operations with specific integer sizes regardless of host architecture
/// and without any undefined behavior.
///
/// This module defines wrapped integer types and operations that ensure consistent
/// behavior across different architectures by explicitly controlling integer sizes.
///
/// The values are stored unsigned; the signed operations reinterpret them as two's complement.
/// Arithmetic wraps modulo 2^64, division reports errors instead of trapping, and shift amounts
/// are reduced modulo the width. Converting an out-of-range unsigned value to a signed type and
/// right-shifting a negative value are implementation-defined in C (not undefined); the code
/// relies on the two's complement behavior that GCC, Clang and subc implement.

#include "CompilerSupport.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Wrapped 8-bit unsigned integer type.
typedef struct {
  /// The value.
  uint8_t v;
} host8_t;

/// Wrapped 16-bit unsigned integer type.
typedef struct {
  /// The value.
  uint16_t v;
} host16_t;

/// Wrapped 32-bit unsigned integer type.
typedef struct {
  /// The value.
  uint32_t v;
} host32_t;

/// Wrapped 64-bit unsigned integer type.
typedef struct {
  /// The value.
  uint64_t v;
} host64_t;

/// Maximum size host integer type (64-bit).
typedef host64_t hostmax_t;

/// Width of hostmax_t in bits.
#define HOSTMAX_WIDTH 64
/// The largest hostmax_t value as unsigned: all bits set (-1 as signed).
#define HOSTMAX_MAX ((hostmax_t){UINT64_MAX})

/// Wrapped float.
typedef struct {
  /// The value.
  float v;
} host_float_t;

/// Wrapped double.
typedef struct {
  /// The value.
  double v;
} host_double_t;

/// Wrapped long double.
typedef struct {
  /// The value.
  long double v;
} host_ldouble_t;

/// Convert an int value to hostmax_t with sign extension.
/// \param a The int
/// \return The sign-extended value.
static inline hostmax_t hostmax_from_int(int a) {
  return (hostmax_t){.v = (uint64_t)(int64_t)a};
}

/// Convert an unsigned value to hostmax_t with zero extension.
/// \param a The unsigned value to convert.
/// \return The zero-extended value.
static inline hostmax_t hostmax_from_unsigned(unsigned a) {
  return (hostmax_t){.v = a};
}

/// Convert hostmax_t to int, keeping the low bits.
/// \param a The value to convert.
/// \return The value truncated to the width of int, as two's complement.
static inline int hostmax_to_int(hostmax_t a) {
  return (int)(unsigned)a.v;
}

/// Convert hostmax_t to unsigned, keeping the low bits.
/// \param a The value to convert.
/// \return The value truncated to the width of unsigned.
static inline unsigned hostmax_to_unsigned(hostmax_t a) {
  return (unsigned)a.v;
}

/// Convert an uintmax_t value to hostmax_t with zero extension. If uintmax_t is wider than
/// hostmax_t, the value is truncated.
/// \param a The value to convert.
/// \return The converted value.
static inline hostmax_t hostmax_from_uintmax_t(uintmax_t a) {
  return (hostmax_t){.v = (uint64_t)a};
}

/// Convert hostmax_t to uintmax_t with zero extension.
/// \param a The value to convert.
/// \return The converted value.
static inline uintmax_t hostmax_to_uintmax_t(hostmax_t a) {
  return (uintmax_t)a.v;
}

/// Convert a size_t value to hostmax_t with zero extension.
/// \param a The value to convert.
/// \return The converted value.
static inline hostmax_t hostmax_from_size_t(size_t a) {
  return (hostmax_t){.v = a};
}

/// Convert hostmax_t to size_t, truncating if size_t is narrower.
/// \param a The value to convert.
/// \return The value truncated to the width of size_t.
static inline size_t hostmax_to_size_t(hostmax_t a) {
  return (size_t)a.v;
}

/// Convert 8-bit value to hostmax_t with sign extension.
/// \param a The 8-bit value to convert.
/// \return The sign-extended value.
static inline hostmax_t hostmax_from_8s(host8_t a) {
  return (hostmax_t){.v = (uint64_t)(int64_t)(int8_t)a.v};
}

/// Convert 8-bit value to hostmax_t with zero extension.
/// \param a The 8-bit value to convert.
/// \return The zero-extended value.
static inline hostmax_t hostmax_from_8u(host8_t a) {
  return (hostmax_t){.v = a.v};
}

/// Convert 16-bit value to hostmax_t with sign extension.
/// \param a The 16-bit value to convert.
/// \return The sign-extended value.
static inline hostmax_t hostmax_from_16s(host16_t a) {
  return (hostmax_t){.v = (uint64_t)(int64_t)(int16_t)a.v};
}

/// Convert 16-bit value to hostmax_t with zero extension.
/// \param a The 16-bit value to convert.
/// \return The zero-extended value.
static inline hostmax_t hostmax_from_16u(host16_t a) {
  return (hostmax_t){.v = a.v};
}

/// Convert 32-bit value to hostmax_t with sign extension.
/// \param a The 32-bit value to convert.
/// \return The sign-extended value.
static inline hostmax_t hostmax_from_32s(host32_t a) {
  return (hostmax_t){.v = (uint64_t)(int64_t)(int32_t)a.v};
}

/// Convert 32-bit value to hostmax_t with zero extension.
/// \param a The 32-bit value to convert.
/// \return The zero-extended value.
static inline hostmax_t hostmax_from_32u(host32_t a) {
  return (hostmax_t){.v = a.v};
}

/// Convert 64-bit value to hostmax_t with sign extension.
/// \param a The 64-bit value to convert.
/// \return The sign-extended value.
static inline hostmax_t hostmax_from_64s(host64_t a) {
  return (hostmax_t){.v = a.v};
}

/// Convert 64-bit value to hostmax_t with zero extension.
/// \param a The 64-bit value to convert.
/// \return The zero-extended value.
static inline hostmax_t hostmax_from_64u(host64_t a) {
  return (hostmax_t){.v = a.v};
}

/// Convert hostmax_t to 8-bit value (truncates).
/// \param a The value to convert.
/// \return The truncated 8-bit value.
static inline host8_t host8_from_max(hostmax_t a) {
  return (host8_t){.v = (uint8_t)a.v};
}

/// Convert hostmax_t to 16-bit value (truncates).
/// \param a The value to convert.
/// \return The truncated 16-bit value.
static inline host16_t host16_from_max(hostmax_t a) {
  return (host16_t){.v = (uint16_t)a.v};
}

/// Convert hostmax_t to 32-bit value (truncates).
/// \param a The value to convert.
/// \return The truncated 32-bit value.
static inline host32_t host32_from_max(hostmax_t a) {
  return (host32_t){.v = (uint32_t)a.v};
}

/// Convert hostmax_t to 64-bit value.
/// \param a The value to convert.
/// \return The 64-bit value.
static inline host64_t host64_from_max(hostmax_t a) {
  return (host64_t){.v = a.v};
}

// Comparison operations

/// Test equality of two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return True if a == b.
static inline bool hostmax_eq(hostmax_t a, hostmax_t b) {
  return a.v == b.v;
}

/// Test if a < b (unsigned comparison).
/// \param a First operand.
/// \param b Second operand.
/// \return True if a < b (unsigned).
static inline bool hostmax_ltu(hostmax_t a, hostmax_t b) {
  return a.v < b.v;
}

/// Test if a < b (signed comparison).
/// \param a First operand.
/// \param b Second operand.
/// \return True if a < b (signed).
static inline bool hostmax_lts(hostmax_t a, hostmax_t b) {
  return (int64_t)a.v < (int64_t)b.v;
}

// The remaining comparisons are derived from eq, ltu and lts. Each argument is evaluated once.

/// True if a != b.
#define hostmax_ne(a, b) (!hostmax_eq(a, b))
/// True if a <= b (unsigned comparison).
#define hostmax_leu(a, b) (!hostmax_ltu(b, a))
/// True if a > b (unsigned comparison).
#define hostmax_gtu(a, b) hostmax_ltu(b, a)
/// True if a >= b (unsigned comparison).
#define hostmax_geu(a, b) (!hostmax_ltu(a, b))
/// True if a <= b (signed comparison).
#define hostmax_les(a, b) (!hostmax_lts(b, a))
/// True if a > b (signed comparison).
#define hostmax_gts(a, b) hostmax_lts(b, a)
/// True if a >= b (signed comparison).
#define hostmax_ges(a, b) (!hostmax_lts(a, b))

// Arithmetic operations

/// Add two hostmax_t values. The result wraps modulo 2^64, which is also the correct two's
/// complement result for signed operands.
/// \param a First operand.
/// \param b Second operand.
/// \return a + b, wrapped.
static inline hostmax_t hostmax_add(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v + b.v};
}

/// Subtract two hostmax_t values. The result wraps modulo 2^64.
/// \param a First operand.
/// \param b Second operand.
/// \return a - b, wrapped.
static inline hostmax_t hostmax_sub(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v - b.v};
}

/// Multiply two hostmax_t values. The result wraps modulo 2^64, which is also the correct low
/// half of the product for signed operands.
/// \param a First operand.
/// \param b Second operand.
/// \return a * b, wrapped.
static inline hostmax_t hostmax_mul(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v * b.v};
}

/// Division error codes.
typedef enum {
  /// No error.
  HOSTMAX_DIV_OK = 0,
  /// Division by zero.
  HOSTMAX_DIV_ZERO_ERROR = 1,
  /// Overflow: INT64_MIN divided by -1 (or its remainder).
  HOSTMAX_DIV_OVERFLOW = 2,
} hostmax_div_error_t;

/// Divide two hostmax_t values (signed division, truncating toward zero).
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code. HOSTMAX_DIV_ZERO_ERROR if b is
///   0, HOSTMAX_DIV_OVERFLOW if a is INT64_MIN and b is -1, otherwise HOSTMAX_DIV_OK.
/// \return a / b (signed), or 0 on error.
static inline hostmax_t hostmax_divs(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (UNLIKELY((int64_t)b.v == -1 && (int64_t)a.v == INT64_MIN)) {
    if (error)
      *error = HOSTMAX_DIV_OVERFLOW;
    return (hostmax_t){.v = 0}; // Return zero on overflow
  }
  if (error)
    *error = HOSTMAX_DIV_OK;
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v / (int64_t)b.v)};
}

/// Divide two hostmax_t values (unsigned division).
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code. HOSTMAX_DIV_ZERO_ERROR if b is
///   0, otherwise HOSTMAX_DIV_OK.
/// \return a / b (unsigned), or 0 on error.
static inline hostmax_t hostmax_divu(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (error)
    *error = HOSTMAX_DIV_OK;
  return (hostmax_t){.v = a.v / b.v};
}

/// Compute remainder of signed division. The result has the sign of the dividend.
///
/// INT64_MIN % -1 is reported as an overflow, as in C, where it is undefined because
/// INT64_MIN / -1 overflows.
///
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code. HOSTMAX_DIV_ZERO_ERROR if b is
///   0, HOSTMAX_DIV_OVERFLOW if a is INT64_MIN and b is -1, otherwise HOSTMAX_DIV_OK.
/// \return a % b (signed), or 0 on error.
static inline hostmax_t hostmax_mods(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (UNLIKELY((int64_t)b.v == -1 && (int64_t)a.v == INT64_MIN)) {
    if (error)
      *error = HOSTMAX_DIV_OVERFLOW;
    return (hostmax_t){.v = 0}; // Return zero on overflow
  }
  if (error)
    *error = HOSTMAX_DIV_OK;
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v % (int64_t)b.v)};
}

/// Compute remainder of unsigned division.
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code. HOSTMAX_DIV_ZERO_ERROR if b is
///   0, otherwise HOSTMAX_DIV_OK.
/// \return a % b (unsigned), or 0 on error.
static inline hostmax_t hostmax_modu(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (error)
    *error = HOSTMAX_DIV_OK;
  return (hostmax_t){.v = a.v % b.v};
}

// Bitwise operations

/// Bitwise AND of two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a & b.
static inline hostmax_t hostmax_and(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v & b.v};
}

/// Bitwise OR of two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a | b.
static inline hostmax_t hostmax_or(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v | b.v};
}

/// Bitwise XOR of two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a ^ b.
static inline hostmax_t hostmax_xor(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v ^ b.v};
}

/// Bitwise NOT of a hostmax_t value.
/// \param a The operand.
/// \return ~a.
static inline hostmax_t hostmax_not(hostmax_t a) {
  return (hostmax_t){.v = ~a.v};
}

/// Left shift a hostmax_t value.
///
/// Only the low 6 bits of the shift amount are used (it is masked with HOSTMAX_WIDTH - 1), so the
/// shift is never undefined: shifting by 64 shifts by 0, by 65 shifts by 1. Callers that need C
/// semantics must check the amount themselves.
///
/// \param a Value to shift.
/// \param b Shift amount, taken modulo HOSTMAX_WIDTH.
/// \return a << (b % 64).
static inline hostmax_t hostmax_shl(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v << (b.v & (HOSTMAX_WIDTH - 1))};
}

/// Logical right shift a hostmax_t value. The shift amount is masked like in hostmax_shl().
/// \param a Value to shift.
/// \param b Shift amount, taken modulo HOSTMAX_WIDTH.
/// \return a >> (b % 64) (zero-fill).
static inline hostmax_t hostmax_shru(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v >> (b.v & (HOSTMAX_WIDTH - 1))};
}

/// Arithmetic right shift a hostmax_t value. The shift amount is masked like in hostmax_shl().
/// \param a Value to shift.
/// \param b Shift amount, taken modulo HOSTMAX_WIDTH.
/// \return a >> (b % 64) (sign-fill).
static inline hostmax_t hostmax_shrs(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v >> (b.v & (HOSTMAX_WIDTH - 1)))};
}

/// Negate a hostmax_t value (unary minus). Wraps modulo 2^64, so -INT64_MIN is INT64_MIN.
/// \param a The operand.
/// \return -a, wrapped.
static inline hostmax_t hostmax_neg(hostmax_t a) {
  return (hostmax_t){.v = -a.v};
}

/// Convert a float to host_float_t.
/// \param f The value to wrap.
/// \return The wrapped value.
static inline host_float_t host_float_from_float(float f) {
  return (host_float_t){f};
}

/// Convert a host_float_t to float.
/// \param f The wrapped value.
/// \return The unwrapped value.
static inline float host_float_to_float(host_float_t f) {
  return f.v;
}

/// Convert a double to host_double_t.
/// \param f The value to wrap.
/// \return The wrapped value.
static inline host_double_t host_double_from_double(double f) {
  return (host_double_t){f};
}

/// Convert a host_double_t to double.
/// \param f The wrapped value.
/// \return The unwrapped value.
static inline double host_double_to_double(host_double_t f) {
  return f.v;
}

/// Convert a long double to host_ldouble_t.
/// \param f The value to wrap.
/// \return The wrapped value.
static inline host_ldouble_t host_ldouble_from_ldouble(long double f) {
  return (host_ldouble_t){f};
}

/// Convert a host_ldouble_t to long double.
/// \param f The wrapped value.
/// \return The unwrapped value.
static inline long double host_ldouble_to_ldouble(host_ldouble_t f) {
  return f.v;
}

#endif // HOSTTYPES_H
