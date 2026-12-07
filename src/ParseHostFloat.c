/// \file ParseHostFloat.c
/// Implementation of C99 floating-point literal parsing.
///
/// This file implements the parsing logic for floating-point literals
/// according to C99 specifications. The implementation handles:
/// - Suffix parsing and validation (f/F, l/L)
/// - Decimal floating-point format validation
/// - Error reporting with precise source locations

// glibc only declares the *_l parsing functions with _GNU_SOURCE. It must be defined before the
// first system header is included, so it goes ahead of everything.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "ParseHostFloat.h"

#include "xmalloc.h"

#include <locale.h>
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

bool parseHostFloat(SourceMgr *sm, SMRange range, ParsedFloat *pf) {
  // Initialize to zero with default double type.
  memset(pf, 0, sizeof(ParsedFloat));
  pf->kind = PARSED_DOUBLE;

  size_t len = SMRange_size(range);
  if (len == 0) {
    SourceMgr_reportError(sm, range.start, "invalid floating-point constant");
    return false;
  }

  // Create a null-terminated string for the standard library parsing functions.
  // Use a small stack buffer for typical literals to avoid heap allocation.
  // TODO: Replace with custom floating-point parsing for better portability.
  char storage[32];
  char *buf = storage;
  if (len > sizeof(storage) - 1)
    buf = xmalloc(len + 1);
  memcpy(buf, range.start, len);
  buf[len] = 0;

  char *endPtr;

  // Check for type suffixes and parse accordingly.
  // The | 0x20 trick converts uppercase to lowercase.
  char lower = *(range.end - 1) | 0x20;
  if (lower == 'f') {
    // Float suffix - parse as float.
    pf->kind = PARSED_FLOAT;
    buf[--len] = 0; // Remove suffix from string
    pf->floatValue = host_float_from_float(strtof_l(buf, &endPtr, cLocale()));
  } else if (lower == 'l') {
    // Long double suffix - parse as long double.
    pf->kind = PARSED_LDOUBLE;
    buf[--len] = 0; // Remove suffix from string
    pf->ldoubleValue = host_ldouble_from_ldouble(strtold_l(buf, &endPtr, cLocale()));
  } else {
    // No suffix or unrecognized suffix - parse as double.
    // kind is already PARSED_DOUBLE.
    pf->doubleValue = host_double_from_double(strtod_l(buf, &endPtr, cLocale()));
  }

  // Validate that the entire string was consumed by the parsing function.
  bool res = true;
  if (endPtr != buf + len) {
    // Parsing stopped before the end - invalid format.
    res = false;
    SourceMgr_reportErrorWithRange(
        sm, (SMRange){range.start, endPtr + 1}, "invalid floating-point constant");
  }

  if (buf != storage)
    free(buf);
  return res;
}