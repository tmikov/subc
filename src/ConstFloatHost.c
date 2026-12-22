/// \file ConstFloatHost.c
/// The host's floating arithmetic on decoded floating values (see ConstFloatHost.h).
///
/// Every result must be the one IEEE 754 gives in the environment FloatEnv_enter() sets, as
/// Clang's APFloat computes it, so this file is compiled apart from the code that switches the
/// environment, called out of line, and kept from the optimizations that would change a result
/// or move it across the switch:
/// - `#pragma STDC FENV_ACCESS ON` (Clang) and `-frounding-math` (GCC, which ignores the
///   pragma): the rounding mode is not assumed to be the default;
/// - `#pragma STDC FP_CONTRACT OFF` and `-ffp-contract=off` for every compiler: no fused
///   multiply-add (Clang contracts within an expression by default, GCC across statements in its
///   GNU modes);
/// - `-fno-lto`, and never interprocedural optimization: inlined into its caller, GCC sinks a
///   division past the restoring `fesetenv` and merges two operations made under different
///   rounding modes;
/// - no excess precision (`FLT_EVAL_METHOD` must be 0) and no fast-math option.
///
/// Operands are built exactly from their decoded form (the significand's halves and `ldexp`),
/// and results taken apart with `frexp`.

#include "ConstFloatHost.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

// GCC does not implement these pragmas and warns about them; it gets the command line options
// instead (see src/CMakeLists.txt).
#if !defined(__GNUC__) || defined(__clang__)
#pragma STDC FENV_ACCESS ON
#pragma STDC FP_CONTRACT OFF
#endif

#if FLT_EVAL_METHOD != 0
#error "floating constants are folded only where FLT_EVAL_METHOD is 0"
#endif
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || \
    defined(__ASSOCIATIVE_MATH__) || defined(__NO_SIGNED_ZEROS__)
#error "floating constants must not be folded by code compiled with fast-math options"
#endif

// The formats are recognized by the C11 macros of <float.h>; without the `*_HAS_SUBNORM` ones
// every `#if` below would be false, and every format silently unfoldable.
#if !defined(FLT_HAS_SUBNORM) || !defined(DBL_HAS_SUBNORM) || !defined(LDBL_HAS_SUBNORM)
#error "<float.h> must define the C11 macros FLT_HAS_SUBNORM, DBL_HAS_SUBNORM and LDBL_HAS_SUBNORM"
#endif

#if FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128 && FLT_MIN_EXP == -125 && \
    FLT_HAS_SUBNORM == 1
/// Whether `float` is binary32.
#define HOST_FLOAT_IS_BINARY32 1
#else
#define HOST_FLOAT_IS_BINARY32 0
#endif

#if FLT_RADIX == 2 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024 && DBL_MIN_EXP == -1021 && \
    DBL_HAS_SUBNORM == 1
/// Whether `double` is binary64.
#define HOST_DOUBLE_IS_BINARY64 1
#else
#define HOST_DOUBLE_IS_BINARY64 0
#endif

#if FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 16384 && LDBL_MIN_EXP == -16381 && \
    LDBL_MANT_DIG == 64 && (defined(__x86_64__) || defined(__i386__))
/// Whether `long double` is x87's 80-bit format.
#define HOST_LDOUBLE_IS_X87 1
#else
#define HOST_LDOUBLE_IS_X87 0
#endif

#if FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 16384 && LDBL_MIN_EXP == -16381 && \
    LDBL_MANT_DIG == 113
/// Whether `long double` is binary128.
#define HOST_LDOUBLE_IS_BINARY128 1
#else
#define HOST_LDOUBLE_IS_BINARY128 0
#endif

#if FLT_RADIX == 2 && LDBL_HAS_SUBNORM == 1 && LDBL_MAX_EXP == 1024 && LDBL_MIN_EXP == -1021 && \
    LDBL_MANT_DIG == 53
/// Whether `long double` is binary64.
#define HOST_LDOUBLE_IS_BINARY64 1
#else
#define HOST_LDOUBLE_IS_BINARY64 0
#endif

/// The host type that computes in a format.
typedef enum HostType {
  /// None: the host has no type of the format.
  HOST_NONE,
  /// `float`.
  HOST_FLOAT,
  /// `double`.
  HOST_DOUBLE,
  /// `long double`.
  HOST_LDOUBLE,
} HostType;

/// \param format A format.
/// \return the host type of exactly that format, or HOST_NONE.
static HostType hostType(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return HOST_FLOAT_IS_BINARY32 ? HOST_FLOAT : HOST_NONE;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return HOST_DOUBLE_IS_BINARY64 ? HOST_DOUBLE
        : HOST_LDOUBLE_IS_BINARY64 ? HOST_LDOUBLE
                                   : HOST_NONE;
  case TARGET_FLOAT_X87_EXTENDED:
    return HOST_LDOUBLE_IS_X87 ? HOST_LDOUBLE : HOST_NONE;
  case TARGET_FLOAT_IEEE_QUAD:
    return HOST_LDOUBLE_IS_BINARY128 ? HOST_LDOUBLE : HOST_NONE;
  case TARGET_FLOAT_IEEE_HALF:
    // No host type: binary16 is computed in binary32 by ConstFloat.c.
    return HOST_NONE;
  }
  return HOST_NONE;
}

/// Make the significand of a finite value odd, adjusting its exponent; a zero significand makes
/// the value a zero.
///
/// \param f The value.
static void canonicalize(ConstFloat *f) {
  if (Int128_isZero(f->significand)) {
    f->cls = CONST_FLOAT_ZERO;
    f->exponent = 0;
    return;
  }
  while (!(f->significand.lo & 1)) {
    f->significand = Int128_lshr(f->significand, 1);
    ++f->exponent;
  }
}

/// Define the conversions of decoded values to and from a host type, exact both ways:
/// `NAME_from()` builds the host value of a decoded one of the type's format, `NAME_to()`
/// decodes a host value.
///
/// \param T The host type.
/// \param NAME The prefix of the two functions.
/// \param MANT The precision of \p T, its `*_MANT_DIG`.
/// \param LDEXP The `ldexp` of \p T.
/// \param FREXP The `frexp` of \p T.
#define DEFINE_HOST_CONVERSIONS(T, NAME, MANT, LDEXP, FREXP)                         \
  static T NAME##_from(const ConstFloat *a) {                                        \
    T v = 0;                                                                         \
    if (a->cls == CONST_FLOAT_INF) {                                                 \
      v = (T)INFINITY;                                                               \
    } else if (a->cls == CONST_FLOAT_FINITE) {                                       \
      /* Each half fits the precision, and so does their sum. */                     \
      T sig = LDEXP((T)a->significand.hi, 64) + (T)a->significand.lo;                \
      v = LDEXP(sig, a->exponent);                                                   \
    } else {                                                                         \
      assert(a->cls == CONST_FLOAT_ZERO && "a zero, a finite value or an infinity"); \
    }                                                                                \
    return a->negative ? -v : v;                                                     \
  }                                                                                  \
  static void NAME##_to(T x, TargetFloatFormat format, ConstFloat *out) {            \
    memset(out, 0, sizeof(*out));                                                    \
    out->format = format;                                                            \
    if (isnan(x)) {                                                                  \
      out->cls = CONST_FLOAT_NAN;                                                    \
      out->quiet = true;                                                             \
      return;                                                                        \
    }                                                                                \
    out->negative = signbit(x) != 0;                                                 \
    if (isinf(x)) {                                                                  \
      out->cls = CONST_FLOAT_INF;                                                    \
      return;                                                                        \
    }                                                                                \
    if (x == 0) {                                                                    \
      out->cls = CONST_FLOAT_ZERO;                                                   \
      return;                                                                        \
    }                                                                                \
    int e;                                                                           \
    /* The magnitude is m * 2^e, m in [0.5, 1): m * 2^MANT is an integer. */         \
    T m = LDEXP(FREXP(out->negative ? -x : x, &e), MANT);                            \
    uint64_t hi = 0;                                                                 \
    if (MANT > 64) {                                                                 \
      hi = (uint64_t)LDEXP(m, -64);                                                  \
      m -= LDEXP((T)hi, 64);                                                         \
    }                                                                                \
    out->cls = CONST_FLOAT_FINITE;                                                   \
    out->significand.hi = hi;                                                        \
    out->significand.lo = (uint64_t)m;                                               \
    out->exponent = e - MANT;                                                        \
    canonicalize(out);                                                               \
  }

#if HOST_FLOAT_IS_BINARY32
DEFINE_HOST_CONVERSIONS(float, hostFloat, FLT_MANT_DIG, ldexpf, frexpf)
#endif
#if HOST_DOUBLE_IS_BINARY64
DEFINE_HOST_CONVERSIONS(double, hostDouble, DBL_MANT_DIG, ldexp, frexp)
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
DEFINE_HOST_CONVERSIONS(long double, hostLdouble, LDBL_MANT_DIG, ldexpl, frexpl)
#endif

bool ConstFloatHost_hasFormat(TargetFloatFormat format) {
  return hostType(format) != HOST_NONE;
}

bool ConstFloatHost_parsedKind(TargetFloatFormat format, ParsedFloatKind *kind) {
  switch (hostType(format)) {
  case HOST_FLOAT:
    *kind = PARSED_FLOAT;
    return true;
  case HOST_DOUBLE:
    *kind = PARSED_DOUBLE;
    return true;
  case HOST_LDOUBLE:
    *kind = PARSED_LDOUBLE;
    return true;
  case HOST_NONE:
    break;
  }
  return false;
}

void ConstFloatHost_fromParsed(const ParsedFloat *pf, TargetFloatFormat format, ConstFloat *out) {
  ParsedFloatKind kind = PARSED_DOUBLE;
  bool has = ConstFloatHost_parsedKind(format, &kind);
  assert(has && kind == pf->kind && "the host type of the format");
  (void)has;
  switch (kind) {
#if HOST_FLOAT_IS_BINARY32
  case PARSED_FLOAT:
    hostFloat_to(host_float_to_float(pf->u.floatValue), format, out);
    return;
#endif
#if HOST_DOUBLE_IS_BINARY64
  case PARSED_DOUBLE:
    hostDouble_to(host_double_to_double(pf->u.doubleValue), format, out);
    return;
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case PARSED_LDOUBLE:
    hostLdouble_to(host_ldouble_to_ldouble(pf->u.ldoubleValue), format, out);
    return;
#endif
  default:
    break;
  }
  assert(false && "a host type of the format");
}

/// The arithmetic operators.
typedef enum HostOp {
  /// `+`.
  HOST_ADD,
  /// `-`.
  HOST_SUB,
  /// `*`.
  HOST_MUL,
  /// `/`.
  HOST_DIV,
} HostOp;

/// Define the arithmetic of a host type: `NAME_arith()` applies an operator to two decoded values
/// in the type.
///
/// \param T The host type.
/// \param NAME The prefix of the conversions of the type (see DEFINE_HOST_CONVERSIONS).
#define DEFINE_HOST_ARITH(T, NAME)                                                                 \
  static void NAME##_arith(HostOp op, const ConstFloat *a, const ConstFloat *b, ConstFloat *out) { \
    T x = NAME##_from(a);                                                                          \
    T y = NAME##_from(b);                                                                          \
    T r;                                                                                           \
    switch (op) {                                                                                  \
    case HOST_ADD:                                                                                 \
      r = x + y;                                                                                   \
      break;                                                                                       \
    case HOST_SUB:                                                                                 \
      r = x - y;                                                                                   \
      break;                                                                                       \
    case HOST_MUL:                                                                                 \
      r = x * y;                                                                                   \
      break;                                                                                       \
    default:                                                                                       \
      r = x / y;                                                                                   \
      break;                                                                                       \
    }                                                                                              \
    NAME##_to(r, a->format, out);                                                                  \
  }

#if HOST_FLOAT_IS_BINARY32
DEFINE_HOST_ARITH(float, hostFloat)
#endif
#if HOST_DOUBLE_IS_BINARY64
DEFINE_HOST_ARITH(double, hostDouble)
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
DEFINE_HOST_ARITH(long double, hostLdouble)
#endif

/// Apply an arithmetic operator in the host type of the operands' format.
///
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand, of the same format.
/// \param out Receives the result.
static void arith(HostOp op, const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  assert(a->format == b->format && "operands of one format");
  switch (hostType(a->format)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT:
    hostFloat_arith(op, a, b, out);
    return;
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE:
    hostDouble_arith(op, a, b, out);
    return;
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE:
    hostLdouble_arith(op, a, b, out);
    return;
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
}

void ConstFloatHost_add(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(HOST_ADD, a, b, out);
}

void ConstFloatHost_sub(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(HOST_SUB, a, b, out);
}

void ConstFloatHost_mul(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(HOST_MUL, a, b, out);
}

void ConstFloatHost_div(const ConstFloat *a, const ConstFloat *b, ConstFloat *out) {
  arith(HOST_DIV, a, b, out);
}

int ConstFloatHost_compare(const ConstFloat *a, const ConstFloat *b) {
  assert(a->format == b->format && "operands of one format");
  switch (hostType(a->format)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT: {
    float x = hostFloat_from(a), y = hostFloat_from(b);
    return x < y ? -1 : x > y ? 1 : 0;
  }
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE: {
    double x = hostDouble_from(a), y = hostDouble_from(b);
    return x < y ? -1 : x > y ? 1 : 0;
  }
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE: {
    long double x = hostLdouble_from(a), y = hostLdouble_from(b);
    return x < y ? -1 : x > y ? 1 : 0;
  }
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
  return 0;
}

/// Decode a `long double` into the format \p to, converting it to the host type of \p to: one
/// rounding where that type is narrower.
///
/// \param x The value.
/// \param to A format the host has.
/// \param out Receives the result.
static void ldoubleTo(long double x, TargetFloatFormat to, ConstFloat *out) {
  switch (hostType(to)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT:
    hostFloat_to((float)x, to, out);
    return;
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE:
    hostDouble_to((double)x, to, out);
    return;
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE:
    hostLdouble_to(x, to, out);
    return;
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
}

void ConstFloatHost_convert(const ConstFloat *a, TargetFloatFormat to, ConstFloat *out) {
  // A `long double` holds every `float` and `double` exactly on the hosts whose formats are
  // recognized, so widening to it first and narrowing once gives the one rounding of a direct
  // conversion.
  switch (hostType(a->format)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT:
    ldoubleTo((long double)hostFloat_from(a), to, out);
    return;
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE:
    ldoubleTo((long double)hostDouble_from(a), to, out);
    return;
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE:
    ldoubleTo(hostLdouble_from(a), to, out);
    return;
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
}

/// Shift an unsigned magnitude right so that it fits in 63 bits, rounding to odd: the bits
/// shifted out, if any is set, set the least significant bit. Rounding the result to a
/// precision of at most 61 bits then gives the rounding of the magnitude itself.
///
/// \param magnitude The magnitude.
/// \param shift Receives the number of bits shifted out.
/// \return the shifted magnitude, below 2^63.
static uint64_t roundToOdd63(Int128 magnitude, int *shift) {
  unsigned bits = Int128_bitLength(magnitude);
  if (bits <= 63) {
    *shift = 0;
    return magnitude.lo;
  }
  unsigned n = bits - 63;
  Int128 dropped = Int128_shl(magnitude, 128 - n);
  uint64_t kept = Int128_lshr(magnitude, n).lo;
  *shift = (int)n;
  return kept | !Int128_isZero(dropped);
}

void ConstFloatHost_fromInt(
    Int128 magnitude,
    bool negative,
    TargetFloatFormat to,
    ConstFloat *out) {
  switch (hostType(to)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT: {
    int shift;
    int64_t odd = (int64_t)roundToOdd63(magnitude, &shift);
    float v = ldexpf((float)odd, shift);
    hostFloat_to(negative ? -v : v, to, out);
    return;
  }
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE: {
    int shift;
    int64_t odd = (int64_t)roundToOdd63(magnitude, &shift);
    double v = ldexp((double)odd, shift);
    hostDouble_to(negative ? -v : v, to, out);
    return;
  }
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128
  case HOST_LDOUBLE: {
    // Each half is exact in a precision of 64 bits or more, so the sum rounds once.
    long double v = ldexpl((long double)magnitude.hi, 64) + (long double)magnitude.lo;
    hostLdouble_to(negative ? -v : v, to, out);
    return;
  }
#elif HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE: {
    int shift;
    int64_t odd = (int64_t)roundToOdd63(magnitude, &shift);
    long double v = ldexpl((long double)odd, shift);
    hostLdouble_to(negative ? -v : v, to, out);
    return;
  }
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
}

void ConstFloatHost_scalbn(const ConstFloat *a, int n, ConstFloat *out) {
  switch (hostType(a->format)) {
#if HOST_FLOAT_IS_BINARY32
  case HOST_FLOAT:
    hostFloat_to(scalbnf(hostFloat_from(a), n), a->format, out);
    return;
#endif
#if HOST_DOUBLE_IS_BINARY64
  case HOST_DOUBLE:
    hostDouble_to(scalbn(hostDouble_from(a), n), a->format, out);
    return;
#endif
#if HOST_LDOUBLE_IS_X87 || HOST_LDOUBLE_IS_BINARY128 || HOST_LDOUBLE_IS_BINARY64
  case HOST_LDOUBLE:
    hostLdouble_to(scalbnl(hostLdouble_from(a), n), a->format, out);
    return;
#endif
  default:
    break;
  }
  assert(false && "a format the host has");
}
