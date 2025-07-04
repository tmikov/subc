/// \file ParseHostFloat.c
/// Implementation of C99 floating-point literal parsing.
///
/// This file implements the parsing logic for floating-point literals
/// according to C99 specifications. The implementation handles:
/// - Suffix parsing and validation (f/F, l/L)
/// - Decimal floating-point format validation
/// - Error reporting with precise source locations

#include "ParseHostFloat.h"

#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>
#include <xlocale.h>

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
    pf->floatValue = host_float_from_float(strtof_l(buf, &endPtr, LC_C_LOCALE));
  } else if (lower == 'l') {
    // Long double suffix - parse as long double.
    pf->kind = PARSED_LDOUBLE;
    buf[--len] = 0; // Remove suffix from string
    pf->ldoubleValue = host_ldouble_from_ldouble(strtold_l(buf, &endPtr, LC_C_LOCALE));
  } else {
    // No suffix or unrecognized suffix - parse as double.
    // kind is already PARSED_DOUBLE.
    pf->doubleValue = host_double_from_double(strtod_l(buf, &endPtr, LC_C_LOCALE));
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