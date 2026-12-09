/// \file ParseHostFloat.c
/// Implementation of C11 floating-point literal parsing.
///
/// The syntax of the literal is validated here according to C11 6.4.4.2; the value is then
/// computed by the C library (strtof/strtod/strtold).

#include "ParseHostFloat.h"

#include "xmalloc.h"

#include <assert.h>
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>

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

/// Validate the syntax of a C11 floating constant (6.4.4.2) and report an error if it is invalid.
///
/// \param sm the source manager for error reporting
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

bool ParseHostFloat_parse(SourceMgr *sm, SMRange range, ParsedFloat *pf) {
  assert(sm != NULL && "sm must not be NULL");
  assert(pf != NULL && "pf must not be NULL");
  assert(
      strcmp(localeconv()->decimal_point, ".") == 0 &&
      "the decimal point of the LC_NUMERIC locale must be '.'");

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

  // ERANGE means overflow or underflow. Overflow returns HUGE_VAL* in the default rounding mode,
  // but the largest finite value when rounding down or towards zero (C11 7.22.1.3p10), while
  // underflow returns a value no larger than the smallest normalized one. A valid literal has no
  // sign, so a result above 1 tells overflow apart.
  errno = 0;
  if (suffix == 'f') {
    res.kind = PARSED_FLOAT;
    typeName = "float";
    float v = strtof(buf, &endPtr);
    overflow = errno == ERANGE && v > 1.0f;
    res.u.floatValue = host_float_from_float(v);
  } else if (suffix == 'l') {
    res.kind = PARSED_LDOUBLE;
    typeName = "long double";
    long double v = strtold(buf, &endPtr);
    overflow = errno == ERANGE && v > 1.0L;
    res.u.ldoubleValue = host_ldouble_from_ldouble(v);
  } else {
    res.kind = PARSED_DOUBLE;
    typeName = "double";
    double v = strtod(buf, &endPtr);
    overflow = errno == ERANGE && v > 1.0;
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
