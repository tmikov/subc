/// \file ParseHostFloat.c
/// Implementation of C11 floating-point literal parsing.
///
/// The syntax of the literal is validated here according to C11 6.4.4.2; the value is then
/// computed by the C library (strtof_l/strtod_l/strtold_l in the "C" locale), in the
/// floating-point environment FloatEnv_enter() sets: rounding to nearest, subnormals kept.

// glibc only declares the *_l parsing functions with _GNU_SOURCE. It must be defined before the
// first system header is included, so it goes ahead of everything.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "ParseHostFloat.h"

#include "FloatEnv.h"
#include "xmalloc.h"

#include <assert.h>
#include <errno.h>
#include <float.h>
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
/// \param suffix receives the lowercased suffix character ('f' or 'l'), or 0 if there is none
/// \return true if the literal is valid
static bool validateFloat(SourceMgr *sm, SMRange r, char *suffix) {
  const char *p = r.start;
  const char *end = r.end;
  // Whether the significand has at least one digit.
  bool hasDigits = false;
  // The exponent letter: 'p' for hex, 'e' for decimal.
  char expChar;

  *suffix = 0;
  if (end - p >= 2 && p[0] == '0' && (p[1] | 0x20) == 'x') {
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

  if (p != end && ((*p | 0x20) == 'f' || (*p | 0x20) == 'l')) {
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
  return true;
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
};

const char *ParseHostFloat_rangeLimit(TargetFloatFormat format, bool largest) {
  assert((unsigned)format < sizeof(kRangeLimits) / sizeof(kRangeLimits[0]) && "a format");
  return kRangeLimits[format][largest ? 0 : 1];
}

/// \param kind A host type.
/// \return its format, which must be one of the four of TargetFloatFormat (float and double are
///   binary32 and binary64 on every host subc runs on).
static TargetFloatFormat hostFormat(ParsedFloatKind kind) {
  switch (kind) {
  case PARSED_FLOAT:
    return TARGET_FLOAT_IEEE_SINGLE;
  case PARSED_DOUBLE:
    return TARGET_FLOAT_IEEE_DOUBLE;
  case PARSED_LDOUBLE:
    break;
  }
  assert(
      (LDBL_MANT_DIG == 53 || LDBL_MANT_DIG == 64 || LDBL_MANT_DIG == 113) &&
      "long double has one of the formats");
  return LDBL_MANT_DIG == 53 ? TARGET_FLOAT_IEEE_DOUBLE
      : LDBL_MANT_DIG == 64  ? TARGET_FLOAT_X87_EXTENDED
                             : TARGET_FLOAT_IEEE_QUAD;
}

/// Set \p pf to the result of a malformed literal: the double 0.0.
///
/// \param pf The result.
static void setErrorResult(ParsedFloat *pf) {
  memset(pf, 0, sizeof(ParsedFloat));
  pf->kind = PARSED_DOUBLE;
  pf->u.doubleValue = host_double_from_double(0.0);
}

bool ParseHostFloat_parseAs(
    SourceMgr *sm,
    SMRange range,
    ParsedFloatKind hostKind,
    const char *typeName,
    bool report,
    ParsedFloat *pf) {
  assert((!report || sm != NULL) && "sm must not be NULL");
  assert(pf != NULL && "pf must not be NULL");
  if (!report)
    sm = NULL;

  setErrorResult(pf);
  char suffix;
  if (!validateFloat(sm, range, &suffix))
    return false;

  // Create a null-terminated copy without the suffix for the standard library parsing functions.
  // Use a small stack buffer for typical literals to avoid heap allocation.
  // TODO: Replace with custom floating-point parsing for better portability.
  size_t len = SMRange_size(range) - (suffix != 0);
  char storage[32];
  char *buf = storage;
  if (len > sizeof(storage) - 1)
    buf = xmalloc(len + 1);
  memcpy(buf, range.start, len);
  buf[len] = 0;

  char *endPtr = NULL;
  bool overflow = false;
  bool underflow = false;
  ParsedFloat res;
  memset(&res, 0, sizeof(res));
  res.kind = hostKind;

  // The process locale and the calling thread's locale and floating-point environment may have
  // been changed by any code in the process, so don't depend on them. Convert in the "C" locale,
  // in subc's environment (C11 F.7.2 asks for the same rounding as strtod in the default
  // environment); classify the result there too, since a caller's denormals-are-zero would
  // make a subnormal result compare equal to zero. The caller's environment and errno are
  // restored before anything is reported.
  locale_t cLocale = getCLocale();
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);

  // ERANGE means overflow or underflow. When rounding to nearest, overflow returns HUGE_VAL*
  // (C11 7.22.1.3p10), the infinity of the type, while underflow returns a value no larger than
  // the smallest normalized one. A valid literal has no sign, so a result above 1 tells overflow
  // apart, and a result of zero tells an underflow to zero apart from a subnormal result.
  errno = 0;
  switch (hostKind) {
  case PARSED_FLOAT: {
    float v = strtof_l(buf, &endPtr, cLocale);
    overflow = errno == ERANGE && v > 1.0f;
    underflow = errno == ERANGE && v == 0.0f;
    res.u.floatValue = host_float_from_float(v);
    break;
  }
  case PARSED_DOUBLE: {
    double v = strtod_l(buf, &endPtr, cLocale);
    overflow = errno == ERANGE && v > 1.0;
    underflow = errno == ERANGE && v == 0.0;
    res.u.doubleValue = host_double_from_double(v);
    break;
  }
  case PARSED_LDOUBLE: {
    long double v = strtold_l(buf, &endPtr, cLocale);
    overflow = errno == ERANGE && v > 1.0L;
    underflow = errno == ERANGE && v == 0.0L;
    res.u.ldoubleValue = host_ldouble_from_ldouble(v);
    break;
  }
  }
  FloatEnv_leave(&saved);
  assert(endPtr == buf + len && "a validated literal must be consumed entirely");

  if (buf != storage)
    free(buf);

  if (sm && (overflow || underflow)) {
    SourceMgr_reportWarningWithRange(
        sm,
        range,
        WARN_LITERAL_RANGE,
        "magnitude of floating-point constant too %s for type '%s'; %s is %s",
        overflow ? "large" : "small",
        typeName,
        overflow ? "maximum" : "minimum",
        ParseHostFloat_rangeLimit(hostFormat(hostKind), overflow));
  }

  *pf = res;
  return true;
}

bool ParseHostFloat_parse(SourceMgr *sm, SMRange range, ParsedFloat *pf) {
  assert(sm != NULL && "sm must not be NULL");
  ParsedFloatKind kind;
  if (!ParseHostFloat_validate(sm, range, &kind)) {
    setErrorResult(pf);
    return false;
  }
  static const char *const typeNames[] = {
      [PARSED_FLOAT] = "float", [PARSED_DOUBLE] = "double", [PARSED_LDOUBLE] = "long double"};
  return ParseHostFloat_parseAs(sm, range, kind, typeNames[kind], true, pf);
}
