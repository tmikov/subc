#ifndef HOSTTYPES_H
#define HOSTTYPES_H

#include "CompilerSupport.h"

/// \file HostTypes.h
/// Provides arithmetic operations with specific integer sizes regardless of host architecture
/// and without any undefined behavior.
///
/// This module defines wrapped integer types and operations that ensure consistent
/// behavior across different architectures by explicitly controlling integer sizes.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Wrapped 8-bit unsigned integer type.
typedef struct {
  uint8_t v;
} host8_t;

/// Wrapped 16-bit unsigned integer type.
typedef struct {
  uint16_t v;
} host16_t;

/// Wrapped 32-bit unsigned integer type.
typedef struct {
  uint32_t v;
} host32_t;

/// Wrapped 64-bit unsigned integer type.
typedef struct {
  uint64_t v;
} host64_t;

/// Maximum size host integer type (64-bit).
typedef host64_t hostmax_t;

#define HOSTMAX_WIDTH 64
#define HOSTMAX_MAX ((hostmax_t){UINT64_MAX})

/// Wrapped float.
typedef struct {
  float v;
} host_float_t;

/// Wrapped double.
typedef struct {
  double v;
} host_double_t;

/// Wrapped long double.
typedef struct {
  long double v;
} host_ldouble_t;

/// Convert an int value hostmax_t with sign extension.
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

/// Convert hostmax_t to int
/// \param a The value to convert.
/// \return The truncated int value.
static inline int hostmax_to_int(hostmax_t a) {
  return a.v;
}

/// Convert hostmax_t to unsigned
/// \param a The value to convert.
/// \return The truncated unsigned value.
static inline unsigned hostmax_to_unsigned(hostmax_t a) {
  return a.v;
}

/// Convert an uintmax_t value to hostmax_t with zero extension.
static inline hostmax_t hostmax_from_uintmax_t(uintmax_t a) {
  return (hostmax_t){.v = a};
}
/// Convert hostmax_t to uintmax_t.
static inline uintmax_t hostmax_to_uintmax_t(hostmax_t a) {
  return (uintmax_t)a.v;
}
/// Convert a size_t value to hostmax_t with zero extension.
static inline hostmax_t hostmax_from_size_t(size_t a) {
  return (hostmax_t){.v = a};
}
/// Truncate hostmax_t to size_t.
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

// Define symmetric comparison operations using macros
#define hostmax_ne(a, b) (!hostmax_eq(a, b))
#define hostmax_leu(a, b) (!hostmax_ltu(b, a))
#define hostmax_gtu(a, b) hostmax_ltu(b, a)
#define hostmax_geu(a, b) (!hostmax_ltu(a, b))
#define hostmax_les(a, b) (!hostmax_lts(b, a))
#define hostmax_gts(a, b) hostmax_lts(b, a)
#define hostmax_ges(a, b) (!hostmax_lts(a, b))

// Arithmetic operations

/// Add two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a + b.
static inline hostmax_t hostmax_add(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v + b.v};
}

/// Subtract two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a - b.
static inline hostmax_t hostmax_sub(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v - b.v};
}

/// Multiply two hostmax_t values.
/// \param a First operand.
/// \param b Second operand.
/// \return a * b.
static inline hostmax_t hostmax_mul(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v * b.v};
}

/// Division error codes.
typedef enum {
  HOSTMMAX_DIV_OK = 0,
  /// Division by zero.
  HOSTMAX_DIV_ZERO_ERROR = 1,
  /// INT_MIN division by -1 overflow.
  HOSTMAX_DIV_OVERFLOW = 2,
} hostmax_div_error_t;

/// Divide two hostmax_t values (signed division).
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code.
/// \return a / b (signed).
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
    *error = HOSTMMAX_DIV_OK;
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v / (int64_t)b.v)};
}

/// Divide two hostmax_t values (unsigned division).
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code.
/// \return a / b (unsigned).
static inline hostmax_t hostmax_divu(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (error)
    *error = HOSTMMAX_DIV_OK;
  return (hostmax_t){.v = a.v / b.v};
}

/// Compute remainder of signed division.
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code.
/// \return a % b (signed).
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
    *error = HOSTMMAX_DIV_OK;
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v % (int64_t)b.v)};
}

/// Compute remainder of unsigned division.
/// \param a Dividend.
/// \param b Divisor.
/// \param error (optional) Pointer to store division error code.
/// \return a % b (unsigned).
static inline hostmax_t hostmax_modu(hostmax_t a, hostmax_t b, hostmax_div_error_t *error) {
  if (UNLIKELY(b.v == 0)) {
    if (error)
      *error = HOSTMAX_DIV_ZERO_ERROR;
    return (hostmax_t){.v = 0}; // Return zero on division by zero
  }
  if (error)
    *error = HOSTMMAX_DIV_OK;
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
/// \param a Value to shift.
/// \param b Shift amount.
/// \return a << b.
static inline hostmax_t hostmax_shl(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v << (b.v & (HOSTMAX_WIDTH - 1))};
}

/// Logical right shift a hostmax_t value.
/// \param a Value to shift.
/// \param b Shift amount.
/// \return a >> b (zero-fill).
static inline hostmax_t hostmax_shru(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = a.v >> (b.v & (HOSTMAX_WIDTH - 1))};
}

/// Arithmetic right shift a hostmax_t value.
/// \param a Value to shift.
/// \param b Shift amount.
/// \return a >> b (sign-fill).
static inline hostmax_t hostmax_shrs(hostmax_t a, hostmax_t b) {
  return (hostmax_t){.v = (uint64_t)((int64_t)a.v >> (b.v & (HOSTMAX_WIDTH - 1)))};
}

/// Negate a hostmax_t value (unary minus).
/// \param a The operand.
/// \return -a.
static inline hostmax_t hostmax_neg(hostmax_t a) {
  return (hostmax_t){.v = -a.v};
}

/// Convert a float to host_float_t.
static inline host_float_t host_float_from_float(float f) {
  return (host_float_t){f};
}

/// Convert a host_float_t to float.
static inline float host_float_to_float(host_float_t f) {
  return f.v;
}

/// Convert a double to host_double_t.
static inline host_double_t host_double_from_double(double f) {
  return (host_double_t){f};
}

/// Convert a host_double_t to double.
static inline double host_double_to_double(host_double_t f) {
  return f.v;
}

/// Convert a long double to host_ldouble_t.
static inline host_ldouble_t host_ldouble_from_ldouble(long double f) {
  return (host_ldouble_t){f};
}

/// Convert a host_ldouble_t to long double.
static inline long double host_ldouble_to_ldouble(host_ldouble_t f) {
  return f.v;
}

#endif // HOSTTYPES_H
