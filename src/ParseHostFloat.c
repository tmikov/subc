/// \file ParseHostFloat.c
/// Implementation of C11 floating-point literal parsing.
///
/// The syntax of the literal is validated here according to C11 6.4.4.2. The value of a
/// hexadecimal literal is then computed in integer code: its digits as an integer significand
/// with a sticky bit for the digits beyond 128 bits, and its binary exponent, rounded once by
/// ConstFloat_round(). That of a decimal literal is computed by the C library
/// (strtof_l/strtod_l/strtold_l in the "C" locale), in the floating-point environment
/// FloatEnv_enter() sets: rounding to nearest, subnormals kept; a decimal `_Float16` literal is
/// converted in binary32, and a binary16 midpoint there decided by an exact comparison of the
/// digits in integer code.

// glibc only declares the *_l parsing functions with _GNU_SOURCE. It must be defined before the
// first system header is included, so it goes ahead of everything.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "ParseHostFloat.h"

#include "ConstFloatHost.h"
#include "FloatEnv.h"
#include "xmalloc.h"

#include <assert.h>
#include <locale.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif

// This file runs in the floating-point environment FloatEnv_enter() sets, which C11 7.6.1 allows
// only with FENV_ACCESS on. GCC does not implement the pragma; it gets -frounding-math instead
// (see CMakeLists.txt).
#if !defined(__GNUC__) || defined(__clang__)
#pragma STDC FENV_ACCESS ON
#endif

/// Return the "C" locale. Thread-safe. On Apple it is the predefined LC_C_LOCALE. Elsewhere the
/// first call creates it (aborting on failure) and publishes it for later calls; if several threads
/// race to create it, one locale is kept until the process exits and the others are freed.
static locale_t getCLocale(void) {
#ifdef __APPLE__
  return LC_C_LOCALE;
#else
  static _Atomic(locale_t) cached;
  locale_t loc = atomic_load(&cached);
  if (loc)
    return loc;

  loc = newlocale(LC_ALL_MASK, "C", (locale_t)0);
  if (!loc) {
    perror("ParseHostFloat: newlocale");
    abort();
  }
  locale_t expected = (locale_t)0;
  if (!atomic_compare_exchange_strong(&cached, &expected, loc)) {
    // Another thread was first; use its locale.
    freelocale(loc);
    loc = expected;
  }
  return loc;
#endif
}

/// \return true if \p ch is a decimal digit.
static bool isDecDigit(char ch) {
  return ch >= '0' && ch <= '9';
}

/// \return true if \p ch is a hexadecimal digit.
static bool isHexDigit(char ch) {
  char lower = (char)(ch | 0x20);
  return isDecDigit(ch) || (lower >= 'a' && lower <= 'f');
}

/// \param r A literal.
/// \return whether it starts as a hexadecimal one, with `0x` or `0X`.
static bool isHexLiteral(SMRange r) {
  return SMRange_size(r) >= 2 && r.start[0] == '0' && (r.start[1] | 0x20) == 'x';
}

/// Report an "invalid floating-point constant" error for the literal \p r, with the range ending
/// just after \p bad, the first invalid character (or at the end of the literal if \p bad is its
/// end).
///
/// \param sm the source manager, or NULL to report nothing
/// \param r the literal
/// \param bad the first invalid character, within [r.start, r.end]
static void reportInvalid(SourceMgr *sm, SMRange r, const char *bad) {
  if (!sm)
    return;
  SourceMgr_reportErrorWithRange(
      sm, (SMRange){r.start, bad < r.end ? bad + 1 : r.end}, "invalid floating-point constant");
}

/// Validate the syntax of a C11 floating constant (6.4.4.2) and report an error if it is invalid.
///
/// \param sm the source manager for error reporting, or NULL to report nothing
/// \param r the literal
/// \param suffix receives the lowercased suffix character ('f' or 'l', 'h' for f16/F16), or 0 if
///   there is none
/// \return true if the literal is valid
static bool validateFloat(SourceMgr *sm, SMRange r, char *suffix) {
  const char *p = r.start;
  const char *end = r.end;
  // Whether the significand has at least one digit.
  bool hasDigits = false;
  // The exponent letter: 'p' for hex, 'e' for decimal.
  char expChar;

  *suffix = 0;
  if (isHexLiteral(r)) {
    // Hexadecimal: the binary exponent is mandatory.
    expChar = 'p';
    p += 2;
    for (; p != end && isHexDigit(*p); ++p)
      hasDigits = true;
    if (p != end && *p == '.') {
      for (++p; p != end && isHexDigit(*p); ++p)
        hasDigits = true;
    }
    if (!hasDigits) {
      reportInvalid(sm, r, p);
      return false;
    }
    if (p == end || (*p | 0x20) != expChar) {
      if (p == end || (*p | 0x20) == 'f' || (*p | 0x20) == 'l') {
        if (sm)
          SourceMgr_reportErrorWithRange(
              sm, r, "hexadecimal floating constant requires an exponent");
      } else {
        reportInvalid(sm, r, p);
      }
      return false;
    }
  } else {
    // Decimal: a decimal point or an exponent is mandatory.
    expChar = 'e';
    for (; p != end && isDecDigit(*p); ++p)
      hasDigits = true;
    bool hasDot = false;
    if (p != end && *p == '.') {
      hasDot = true;
      for (++p; p != end && isDecDigit(*p); ++p)
        hasDigits = true;
    }
    if (!hasDigits || (!hasDot && (p == end || (*p | 0x20) != expChar))) {
      reportInvalid(sm, r, p);
      return false;
    }
  }

  // Optional for decimal, mandatory for hex: the exponent.
  if (p != end && (*p | 0x20) == expChar) {
    ++p;
    if (p != end && (*p == '+' || *p == '-'))
      ++p;
    if (p == end || !isDecDigit(*p)) {
      reportInvalid(sm, r, p);
      return false;
    }
    while (p != end && isDecDigit(*p))
      ++p;
  }

  if (end - p >= 3 && (*p | 0x20) == 'f' && p[1] == '1' && p[2] == '6') {
    *suffix = 'h';
    p += 3;
  } else if (p != end && ((*p | 0x20) == 'f' || (*p | 0x20) == 'l')) {
    *suffix = (char)(*p | 0x20);
    ++p;
  }

  if (p != end) {
    reportInvalid(sm, r, p);
    return false;
  }
  return true;
}

bool ParseHostFloat_validate(SourceMgr *sm, SMRange range, ParsedFloatKind *kind) {
  assert(sm != NULL && "sm must not be NULL");
  assert(kind != NULL && "kind must not be NULL");

  char suffix;
  *kind = PARSED_DOUBLE;
  if (!validateFloat(sm, range, &suffix))
    return false;
  if (suffix == 'f')
    *kind = PARSED_FLOAT;
  else if (suffix == 'l')
    *kind = PARSED_LDOUBLE;
  else if (suffix == 'h')
    *kind = PARSED_FLOAT16;
  return true;
}

/// \param suffix A suffix character from validateFloat().
/// \return the length of the suffix it stands for.
static size_t suffixLength(char suffix) {
  return suffix == 'h' ? 3 : suffix != 0;
}

/// The limits of the formats in Clang's literal-range warnings, indexed by TargetFloatFormat:
/// the largest finite value, then the smallest subnormal one, with `2 + precision * 59 / 196`
/// significant digits (ConstFloat_format() prints them so; a unit test checks them).
static const char *const kRangeLimits[][2] = {
    [TARGET_FLOAT_IEEE_SINGLE] = {"3.40282347E+38", "1.40129846E-45"},
    [TARGET_FLOAT_IEEE_DOUBLE] = {"1.7976931348623157E+308", "4.9406564584124654E-324"},
    [TARGET_FLOAT_X87_EXTENDED] = {"1.18973149535723176502E+4932", "3.64519953188247460253E-4951"},
    [TARGET_FLOAT_IEEE_QUAD] =
        {"1.18973149535723176508575932662800702E+4932",
         "6.47517511943802511092443895822764655E-4966"},
    [TARGET_FLOAT_IEEE_HALF] = {"65504", "5.9605E-8"},
};

const char *ParseHostFloat_rangeLimit(TargetFloatFormat format, bool largest) {
  assert((unsigned)format < sizeof(kRangeLimits) / sizeof(kRangeLimits[0]) && "a format");
  return kRangeLimits[format][largest ? 0 : 1];
}

/// \param ch A hexadecimal digit.
/// \return its value.
static unsigned hexDigitValue(char ch) {
  return isDecDigit(ch) ? (unsigned)(ch - '0') : (unsigned)((ch | 0x20) - 'a' + 10);
}

/// The largest magnitude of a binary exponent that is read: any larger one gives an infinity or
/// a zero just the same, whatever the digits.
#define MAX_HEX_EXPONENT 0x40000000

/// Compute the value of a well-formed hexadecimal literal, rounded once into \p format.
///
/// \param r The literal, validated.
/// \param format The format.
/// \param out Receives the value.
static void parseHex(SMRange r, TargetFloatFormat format, ConstFloat *out) {
  const char *p = r.start + 2;
  // The value is significand * 2^exponent, plus less than 2^exponent if sticky.
  Int128 significand = Int128_fromU64(0);
  bool sticky = false;
  int64_t exponent = 0;
  bool point = false;
  for (;; ++p) {
    if (*p == '.') {
      point = true;
      continue;
    }
    if ((*p | 0x20) == 'p')
      break;
    unsigned digit = hexDigitValue(*p);
    if (Int128_isZero(significand) && digit == 0) {
      // A leading zero adds no significant bit.
      if (point)
        exponent -= 4;
    } else if (!(significand.hi >> 60)) {
      significand = Int128_or(Int128_shl(significand, 4), Int128_fromU64(digit));
      if (point)
        exponent -= 4;
    } else {
      // Beyond 124 bits the digits only break ties.
      sticky = sticky || digit != 0;
      if (!point)
        exponent += 4;
    }
  }
  ++p;
  bool negative = *p == '-';
  if (*p == '+' || *p == '-')
    ++p;
  int64_t binary = 0;
  for (; p != r.end && isDecDigit(*p); ++p) {
    if (binary < MAX_HEX_EXPONENT)
      binary = binary * 10 + (*p - '0');
  }
  exponent += negative ? -binary : binary;
  ConstFloat_round(format, significand, sticky, exponent, out);
}

/// Convert a well-formed decimal literal into the host type of exactly \p format with the C
/// library, and decode it.
///
/// \param r The literal, validated.
/// \param suffixLen The length of its suffix.
/// \param kind The host type of exactly \p format.
/// \param format The format.
/// \param out Receives the value.
static void parseDecimal(
    SMRange r,
    size_t suffixLen,
    ParsedFloatKind kind,
    TargetFloatFormat format,
    ConstFloat *out) {
  // Create a null-terminated copy without the suffix for the standard library parsing functions.
  // Use a small stack buffer for typical literals to avoid heap allocation.
  size_t len = SMRange_size(r) - suffixLen;
  char storage[32];
  char *buf = storage;
  if (len > sizeof(storage) - 1)
    buf = xmalloc(len + 1);
  memcpy(buf, r.start, len);
  buf[len] = 0;

  char *endPtr = NULL;
  ParsedFloat res;
  memset(&res, 0, sizeof(res));
  res.kind = kind;

  // The process locale and the calling thread's locale and floating-point environment may have
  // been changed by any code in the process, so don't depend on them. Convert in the "C" locale,
  // in subc's environment (C11 F.7.2 asks for the same rounding as strtod in the default
  // environment); decode the result there too, since a caller's denormals-are-zero would make a
  // subnormal result read as zero. The caller's environment and errno are restored before
  // anything is reported. An out-of-range value is told by the decoded result: the C library
  // returns HUGE_VAL* for an overflow when rounding to nearest (C11 7.22.1.3p10), the infinity
  // of the type.
  locale_t cLocale = getCLocale();
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  switch (kind) {
  case PARSED_FLOAT:
    res.u.floatValue = host_float_from_float(strtof_l(buf, &endPtr, cLocale));
    break;
  case PARSED_DOUBLE:
    res.u.doubleValue = host_double_from_double(strtod_l(buf, &endPtr, cLocale));
    break;
  case PARSED_LDOUBLE:
    res.u.ldoubleValue = host_ldouble_from_ldouble(strtold_l(buf, &endPtr, cLocale));
    break;
  case PARSED_FLOAT16:
    assert(false && "no host type converts a _Float16 literal");
    break;
  }
  ConstFloatHost_fromParsed(&res, format, out);
  FloatEnv_leave(&saved);
  assert(endPtr == buf + len && "a validated literal must be consumed entirely");

  if (buf != storage)
    free(buf);
}

/// The largest magnitude of a decimal exponent that compareWithMidpoint() reads exactly: no
/// literal held in memory has enough digits to make up for a larger one, so its value is then far
/// from every midpoint either way.
#define MAX_DEC_EXPONENT (INT64_C(1) << 50)

/// Compare a well-formed decimal literal with a midpoint between two binary16 values, exactly,
/// in integer code: the midpoint is written in decimal (m * 2^e with m below 2^12 and e at least
/// -25 is m * 5^-e / 10^-e, m * 5^25 below 2^71), and the two decimal expansions are compared.
///
/// \param r The literal, validated, decimal, with a digit other than zero.
/// \param suffixLen The length of its suffix.
/// \param sig The significand of the midpoint, below 2^12.
/// \param exponent The exponent of its least significant bit, from -25 to 16.
/// \return a negative number, 0 or a positive number as the literal is below, at or above the
///   midpoint.
static int compareWithMidpoint(SMRange r, size_t suffixLen, Int128 sig, int32_t exponent) {
  // The midpoint is 0.<mid> * 10^midExp, <mid> without leading zeros.
  Int128 n = sig;
  int64_t k = 0;
  if (exponent >= 0) {
    n = Int128_shl(sig, (unsigned)exponent);
  } else {
    for (int32_t i = exponent; i < 0; ++i)
      n = Int128_mul(n, Int128_fromU64(5));
    k = -exponent;
  }
  char mid[INT128_DECIMAL_SIZE];
  Int128_toDecimal(n, false, mid);
  size_t midLen = strlen(mid);
  int64_t midExp = (int64_t)midLen - k;

  // The literal is 0.<digits> * 10^litExp, <digits> its significant digits.
  const char *end = r.end - suffixLen;
  const char *mantEnd = r.start;
  while (mantEnd != end && (*mantEnd | 0x20) != 'e')
    ++mantEnd;
  int64_t x = 0;
  if (mantEnd != end) {
    const char *e = mantEnd + 1;
    bool negative = *e == '-';
    if (*e == '+' || *e == '-')
      ++e;
    for (; e != end; ++e) {
      if (x < MAX_DEC_EXPONENT)
        x = x * 10 + (*e - '0');
    }
    if (negative)
      x = -x;
  }
  int64_t intLen = 0, lead = 0;
  bool point = false;
  const char *first = NULL;
  for (const char *q = r.start; q != mantEnd; ++q) {
    if (*q == '.') {
      point = true;
      continue;
    }
    if (!point)
      ++intLen;
    if (!first && *q == '0')
      ++lead;
    else if (!first)
      first = q;
  }
  assert(first && "a literal with a digit other than zero");
  int64_t litExp = intLen + x - lead;
  if (litExp != midExp)
    return litExp > midExp ? 1 : -1;
  size_t i = 0;
  for (const char *q = first; q != mantEnd; ++q) {
    if (*q == '.')
      continue;
    char m = i < midLen ? mid[i] : '0';
    if (*q != m)
      return *q > m ? 1 : -1;
    ++i;
  }
  for (; i < midLen; ++i) {
    if (mid[i] != '0')
      return -1;
  }
  return 0;
}

/// Compute the value of a well-formed decimal literal in binary16, rounded once (see
/// ParseHostFloat_parseAs()).
///
/// \param r The literal, validated, decimal.
/// \param suffixLen The length of its suffix.
/// \param out Receives the value.
static void parseDecimalHalf(SMRange r, size_t suffixLen, ConstFloat *out) {
  ParsedFloatKind kind;
  if (!ConstFloatHost_parsedKind(TARGET_FLOAT_IEEE_SINGLE, &kind)) {
    out->cls = CONST_FLOAT_UNKNOWN;
    return;
  }
  ConstFloat single;
  parseDecimal(r, suffixLen, kind, TARGET_FLOAT_IEEE_SINGLE, &single);
  if (single.cls != CONST_FLOAT_FINITE) {
    ConstFloat_convert(&single, TARGET_FLOAT_IEEE_HALF, out);
    return;
  }
  // The exponent of the least significant bit binary16 keeps at this magnitude (precision 11,
  // the smallest subnormal value 2^-24): a value whose lowest bit is just below it is a midpoint.
  int64_t top = single.exponent + (int64_t)Int128_bitLength(single.significand) - 1;
  int64_t lsb = top - 10 > -24 ? top - 10 : -24;
  Int128 sig = single.significand;
  int64_t exponent = single.exponent;
  if (exponent == lsb - 1) {
    // Just above or below the midpoint, or on it (a tie, to even).
    int c = compareWithMidpoint(r, suffixLen, sig, single.exponent);
    if (c != 0) {
      sig = Int128_shl(sig, 1);
      sig = c > 0 ? Int128_add(sig, Int128_fromU64(1)) : Int128_sub(sig, Int128_fromU64(1));
      --exponent;
    }
  }
  ConstFloat_round(TARGET_FLOAT_IEEE_HALF, sig, false, exponent, out);
}

/// \param r A well-formed literal.
/// \return whether its significand has a digit other than zero.
static bool hasNonZeroDigit(SMRange r) {
  const char *p = r.start;
  bool hex = isHexLiteral(r);
  if (hex)
    p += 2;
  for (; p != r.end; ++p) {
    if (*p == '.')
      continue;
    if (hex ? !isHexDigit(*p) : !isDecDigit(*p))
      break;
    if (*p != '0')
      return true;
  }
  return false;
}

bool ParseHostFloat_parseAs(
    SourceMgr *sm,
    SMRange range,
    TargetFloatFormat format,
    const char *typeName,
    bool report,
    ConstFloat *out) {
  assert((!report || sm != NULL) && "sm must not be NULL");
  assert(out != NULL && "out must not be NULL");
  if (!report)
    sm = NULL;

  memset(out, 0, sizeof(*out));
  out->format = format;
  out->cls = CONST_FLOAT_ZERO;
  char suffix;
  if (!validateFloat(sm, range, &suffix))
    return false;

  ParsedFloatKind kind;
  if (isHexLiteral(range))
    parseHex(range, format, out);
  else if (format == TARGET_FLOAT_IEEE_HALF)
    parseDecimalHalf(range, suffixLength(suffix), out);
  else if (ConstFloatHost_parsedKind(format, &kind))
    parseDecimal(range, suffixLength(suffix), kind, format, out);
  else
    out->cls = CONST_FLOAT_UNKNOWN;

  bool overflow = out->cls == CONST_FLOAT_INF;
  bool underflow = out->cls == CONST_FLOAT_ZERO && hasNonZeroDigit(range);
  if (sm && (overflow || underflow)) {
    SourceMgr_reportWarningWithRange(
        sm,
        range,
        WARN_LITERAL_RANGE,
        "magnitude of floating-point constant too %s for type '%s'; %s is %s",
        overflow ? "large" : "small",
        typeName,
        overflow ? "maximum" : "minimum",
        ParseHostFloat_rangeLimit(format, overflow));
  }
  return true;
}
