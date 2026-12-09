/// \file ParseHostFloat.c
/// Implementation of C99 floating-point literal parsing.
///
/// The syntax of the literal is validated here according to C99 6.4.4.2; the value is then
/// computed by the C library (strtof_l/strtod_l/strtold_l in the "C" locale).

// glibc only declares the *_l parsing functions with _GNU_SOURCE. It must be defined before the
// first system header is included, so it goes ahead of everything.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "ParseHostFloat.h"

#include "xmalloc.h"

#include <assert.h>
#include <errno.h>
#include <locale.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif

/// \return the "C" locale, so parsing does not depend on the process locale.
static locale_t cLocale(void) {
#ifdef __APPLE__
  return LC_C_LOCALE;
#else
  static locale_t loc = (locale_t)0;
  if (!loc)
    loc = newlocale(LC_ALL_MASK, "C", (locale_t)0);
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
/// \param sm the source manager
/// \param r the literal
/// \param bad the first invalid character, within [r.start, r.end]
static void reportInvalid(SourceMgr *sm, SMRange r, const char *bad) {
  SourceMgr_reportErrorWithRange(
      sm, (SMRange){r.start, bad < r.end ? bad + 1 : r.end}, "invalid floating-point constant");
}

/// Validate the syntax of a C99 floating constant (6.4.4.2) and report an error if it is invalid.
///
/// \param sm the source manager for error reporting
/// \param r the literal
/// \param suffix receives the lowercased suffix character ('f' or 'l'), or 0 if there is none
/// \return true if the literal is valid
static bool validateFloat(SourceMgr *sm, SMRange r, char *suffix) {
  const char *p = r.start;
  const char *end = r.end;
  unsigned digits = 0;
  // The exponent letter: 'p' for hex, 'e' for decimal.
  char expChar;

  *suffix = 0;
  if (end - p >= 2 && p[0] == '0' && (p[1] | 0x20) == 'x') {
    // Hexadecimal: the binary exponent is mandatory.
    expChar = 'p';
    p += 2;
    for (; p != end && isHexDigit(*p); ++p)
      ++digits;
    if (p != end && *p == '.') {
      for (++p; p != end && isHexDigit(*p); ++p)
        ++digits;
    }
    if (!digits) {
      reportInvalid(sm, r, p);
      return false;
    }
    if (p == end || (*p | 0x20) != expChar) {
      if (p == end || (*p | 0x20) == 'f' || (*p | 0x20) == 'l') {
        SourceMgr_reportErrorWithRange(sm, r, "hexadecimal floating constant requires an exponent");
      } else {
        reportInvalid(sm, r, p);
      }
      return false;
    }
  } else {
    // Decimal: a decimal point or an exponent is mandatory.
    expChar = 'e';
    for (; p != end && isDecDigit(*p); ++p)
      ++digits;
    bool hasDot = false;
    if (p != end && *p == '.') {
      hasDot = true;
      for (++p; p != end && isDecDigit(*p); ++p)
        ++digits;
    }
    if (!digits || (!hasDot && (p == end || (*p | 0x20) != expChar))) {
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

bool ParseHostFloat_parse(SourceMgr *sm, SMRange range, ParsedFloat *pf) {
  assert(sm != NULL && "sm must not be NULL");
  assert(pf != NULL && "pf must not be NULL");

  // The result on error.
  memset(pf, 0, sizeof(ParsedFloat));
  pf->kind = PARSED_DOUBLE;
  pf->u.doubleValue = host_double_from_double(0.0);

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

  char *endPtr;
  bool overflow;
  const char *typeName;
  ParsedFloat res;
  memset(&res, 0, sizeof(res));

  // A valid literal has no sign, so overflow always produces +HUGE_VAL*.
  errno = 0;
  if (suffix == 'f') {
    res.kind = PARSED_FLOAT;
    typeName = "float";
    float v = strtof_l(buf, &endPtr, cLocale());
    overflow = errno == ERANGE && v == HUGE_VALF;
    res.u.floatValue = host_float_from_float(v);
  } else if (suffix == 'l') {
    res.kind = PARSED_LDOUBLE;
    typeName = "long double";
    long double v = strtold_l(buf, &endPtr, cLocale());
    overflow = errno == ERANGE && v == HUGE_VALL;
    res.u.ldoubleValue = host_ldouble_from_ldouble(v);
  } else {
    res.kind = PARSED_DOUBLE;
    typeName = "double";
    double v = strtod_l(buf, &endPtr, cLocale());
    overflow = errno == ERANGE && v == HUGE_VAL;
    res.u.doubleValue = host_double_from_double(v);
  }
  assert(endPtr == buf + len && "a validated literal must be consumed entirely");

  if (buf != storage)
    free(buf);

  if (overflow) {
    SourceMgr_reportErrorWithRange(
        sm, range, "floating-point constant is too large to be represented in type '%s'", typeName);
    return false;
  }

  *pf = res;
  return true;
}
