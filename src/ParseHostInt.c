/// \file ParseHostInt.c
/// Implementation of C99 integer literal parsing.
///
/// This file implements the parsing logic for integer literals according to
/// C99 specifications. The implementation handles:
/// - Suffix parsing and validation
/// - Base detection (decimal, octal, hexadecimal)
/// - Overflow detection during parsing
/// - Error reporting with precise source locations

#include "ParseHostInt.h"

#include <assert.h>
#include <string.h>

bool ParseHostInt_parse(SourceMgr *sm, SMRange r, ParsedInt *pi) {
  assert(sm != NULL && "sm must not be NULL");
  assert(pi != NULL && "pi must not be NULL");

  // *pi stays zeroed on error. The result is built in `res` and only copied on success.
  memset(pi, 0, sizeof(ParsedInt));
  ParsedInt res;
  memset(&res, 0, sizeof(res));

  const char *end = r.end;
  if (end == r.start) {
    SourceMgr_reportError(sm, r.start, "invalid integer constant");
    return false;
  }

  // Phase 1: Parse suffixes from the end backwards.
  // C99 allows these suffix combinations: u, l, ll, ul, ull, lu, llu
  // The | 0x20 trick converts uppercase to lowercase for case-insensitive comparison.
  if ((*(end - 1) | 0x20) == 'u') {
    // Suffix ends with 'u' or 'U'
    res.u = true;
    --end;
    if (end != r.start && (*(end - 1) | 0x20) == 'l') {
      // Found 'lu' or 'lU'
      res.lc = 1;
      --end;
      if (end != r.start && *(end - 1) == *end) {
        // Found 'llu' or 'llU' (second 'l' must match case of first)
        res.lc = 2;
        --end;
      }
    }
  } else if ((*(end - 1) | 0x20) == 'l') {
    // Suffix ends with 'l' or 'L'
    res.lc = 1;
    --end;
    if (end != r.start) {
      if (*(end - 1) == *end) {
        // Found 'll' or 'LL' (both must have same case)
        res.lc = 2;
        --end;
        if (end != r.start && (*(end - 1) | 0x20) == 'u') {
          // Found 'ull' or 'ULL'
          res.u = true;
          --end;
        }
      } else if ((*(end - 1) | 0x20) == 'u') {
        // Found 'ul' or 'UL'
        res.u = true;
        --end;
      }
    }
  }

  // Now that we have skipped the suffixes, check for empty again.
  if (end == r.start) {
    SourceMgr_reportErrorWithRange(sm, r, "invalid integer constant");
    return false;
  }

  // Phase 2: Parse the numeric value based on its format.
  const char *cur = r.start;
  hostmax_t tmp = hostmax_from_unsigned(0);

  if (*cur == '0') {
    // Number starts with '0' - could be octal or hexadecimal.
    ++cur;

    if (cur != end && ((*cur | 0x20) == 'x')) {
      // Hexadecimal literal (0x or 0X prefix).
      //
      res.radix = 16;
      ++cur; // Skip 'x'
      if (cur == end) {
        SourceMgr_reportErrorWithRange(sm, (SMRange){r.start, cur}, "invalid hex constant");
        return false;
      }

      // Hexadecimal parsing with overflow detection.
      // Each hex digit represents 4 bits, so we shift by 4.
      const hostmax_t four = hostmax_from_unsigned(4);
      // Threshold for overflow: if tmp > HOSTMAX_MAX >> 4, then tmp << 4 would overflow.
      const hostmax_t TH = hostmax_shru(HOSTMAX_MAX, four);

      do {
        unsigned lower = *cur | 0x20; // Convert to lowercase
        if (lower >= '0' && lower <= '9')
          lower -= '0';
        else if (lower >= 'a' && lower <= 'f')
          lower -= 'a' - 10;
        else {
          SourceMgr_reportErrorWithRange(sm, SMRange_toHere(r.start, cur), "invalid hex constant");
          return false;
        }
        // Check for overflow before shifting.
        if (hostmax_gtu(tmp, TH)) {
          SourceMgr_reportErrorWithRange(
              sm,
              (SMRange){r.start, cur + 1},
              "hex literal is too large to be represented in any integer type");
          return false;
        }
        tmp = hostmax_add(hostmax_shl(tmp, four), hostmax_from_unsigned(lower));
      } while (++cur != end);
    } else {
      // Octal literal (0 prefix without x/X). A lone "0" is octal too (C99 6.4.4.1).
      //
      res.radix = 8;

      // Each octal digit represents 3 bits, so we shift by 3.
      const hostmax_t three = hostmax_from_unsigned(3);
      // Threshold for overflow: if tmp > HOSTMAX_MAX >> 3, then tmp << 3 would overflow.
      const hostmax_t TH = hostmax_shru(HOSTMAX_MAX, three);

      for (; cur < end; ++cur) {
        unsigned d = (unsigned char)*cur;
        if (d < '0' || d > '7') {
          SourceMgr_reportErrorWithRange(
              sm, SMRange_toHere(r.start, cur), "invalid octal constant");
          return false;
        }
        // Check for overflow before shifting.
        if (hostmax_gtu(tmp, TH)) {
          SourceMgr_reportErrorWithRange(
              sm,
              (SMRange){r.start, cur + 1},
              "octal literal is too large to be represented in any integer type");
          return false;
        }
        tmp = hostmax_add(hostmax_shl(tmp, three), hostmax_from_unsigned(d - '0'));
      }
    }
  } else if (*cur >= '1' && *cur <= '9') {
    // Decimal literal (starts with 1-9).
    res.radix = 10;
    const hostmax_t ten = hostmax_from_unsigned(10);
    // For overflow checking: threshold is HOSTMAX_MAX / 10.
    const hostmax_t TH = hostmax_divu(HOSTMAX_MAX, ten, NULL);
    // Remainder when dividing HOSTMAX_MAX by 10 (for precise overflow check).
    const unsigned RM = hostmax_to_unsigned(hostmax_modu(HOSTMAX_MAX, ten, NULL));
    // Start with the first digit.
    tmp = hostmax_from_unsigned(*cur - '0');
    ++cur;

    for (; cur != end; ++cur) {
      if (*cur < '0' || *cur > '9') {
        SourceMgr_reportErrorWithRange(
            sm, SMRange_toHere(r.start, cur), "invalid integer constant");
        return false;
      }
      unsigned d = *cur - '0';
      // Check for overflow: tmp * 10 + d must not exceed HOSTMAX_MAX.
      // This happens if tmp > TH, or if tmp == TH and d > RM.
      if (hostmax_gtu(tmp, TH) || (hostmax_eq(tmp, TH) && d > RM)) {
        SourceMgr_reportErrorWithRange(
            sm,
            (SMRange){r.start, cur + 1},
            "integer literal is too large to be represented in any integer type");
        return false;
      }
      tmp = hostmax_add(hostmax_mul(tmp, ten), hostmax_from_unsigned(d));
    }
  } else {
    // Invalid start of number.
    SourceMgr_reportError(sm, cur, "invalid integer constant");
    return false;
  }

  res.value = tmp;
  *pi = res;
  return true;
}
