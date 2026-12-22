/// \file ParseHostInt.c
/// Implementation of integer literal parsing: the suffixes are parsed backwards from the end, then
/// the radix is detected from the prefix, then the digits are accumulated with an exact overflow
/// check.

#include "ParseHostInt.h"

#include <assert.h>
#include <string.h>

/// Return the value of the digit \p c in base \p radix.
///
/// \param c the character to convert
/// \param radix 2, 8, 10 or 16
/// \return the value of the digit, or -1 if \p c is not a digit of \p radix
static int digitValue(char c, unsigned radix) {
  int value;
  if (c >= '0' && c <= '9')
    value = c - '0';
  else if (c >= 'a' && c <= 'f')
    value = c - 'a' + 10;
  else if (c >= 'A' && c <= 'F')
    value = c - 'A' + 10;
  else
    return -1;
  return value < (int)radix ? value : -1;
}

/// Return the name of the literal kind used in the diagnostics.
///
/// \param radix 2, 8, 10 or 16
/// \return "binary", "octal", "integer" or "hex"
static const char *radixName(unsigned radix) {
  return radix == 16 ? "hex" : radix == 8 ? "octal" : radix == 2 ? "binary" : "integer";
}

/// Parse an integer constant: ParseHostInt_parse() and ParseHostInt_parseAllowTooLarge().
///
/// \param sm Source manager for error reporting
/// \param r Source range of the pp-number
/// \param pi Receives the parsed integer; zeroed on error
/// \param tooLarge NULL to report a value above 2^64-1 as an error; otherwise such a value is
///   accepted, the rest of the constant is still checked, and *tooLarge says whether it was one
/// \return true if parsing succeeded, false if an error was reported
static bool parseInt(SourceMgr *sm, SMRange r, ParsedInt *pi, bool *tooLarge) {
  assert(sm != NULL && "sm must not be NULL");
  assert(pi != NULL && "pi must not be NULL");
  if (tooLarge)
    *tooLarge = false;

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
  // C11 allows these suffix combinations: u, l, ll, ul, ull, lu, llu (ll in one case only).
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

  // Phase 2: Find the radix and the first digit.
  const char *cur = r.start;
  if (*cur == '0' && cur + 1 != end && (cur[1] == 'x' || cur[1] == 'X')) {
    res.radix = 16;
    cur += 2;
    if (cur == end) {
      SourceMgr_reportErrorWithRange(sm, (SMRange){r.start, cur}, "invalid hex constant");
      return false;
    }
  } else if (*cur == '0' && cur + 1 != end && (cur[1] == 'b' || cur[1] == 'B')) {
    // A binary constant: a GNU extension (C23 6.4.4.1). Clang reports it for a prefix followed
    // by a binary digit, before it looks at the rest of the constant.
    res.radix = 2;
    cur += 2;
    if (cur != end && digitValue(*cur, 2) >= 0) {
      SourceMgr_reportWarning(
          sm, r.start, WARN_GNU_BINARY_LITERAL, "binary integer literals are a GNU extension");
    }
    if (cur == end) {
      SourceMgr_reportErrorWithRange(sm, (SMRange){r.start, cur}, "invalid binary constant");
      return false;
    }
  } else if (*cur == '0') {
    // A lone "0" is an octal constant too (C11 6.4.4.1). The leading 0 is parsed as a digit.
    res.radix = 8;
  } else if (*cur >= '1' && *cur <= '9') {
    res.radix = 10;
  } else {
    SourceMgr_reportError(sm, cur, "invalid integer constant");
    return false;
  }

  // Phase 3: Parse the digits. tmp * radix + d fits in hostmax_t if tmp < TH, or if tmp == TH and
  // d <= RM.
  const hostmax_t radix = hostmax_from_unsigned(res.radix);
  const hostmax_t TH = hostmax_divu(HOSTMAX_MAX, radix, NULL);
  const unsigned RM = hostmax_to_unsigned(hostmax_modu(HOSTMAX_MAX, radix, NULL));
  hostmax_t tmp = hostmax_from_unsigned(0);
  bool overflow = false;

  for (; cur != end; ++cur) {
    int d = digitValue(*cur, res.radix);
    if (d < 0) {
      SourceMgr_reportErrorWithRange(
          sm, SMRange_toHere(r.start, cur), "invalid %s constant", radixName(res.radix));
      return false;
    }
    if (!overflow && (hostmax_gtu(tmp, TH) || (hostmax_eq(tmp, TH) && (unsigned)d > RM))) {
      if (!tooLarge) {
        // Clang's text, whatever the radix.
        SourceMgr_reportErrorWithRange(
            sm,
            (SMRange){r.start, cur + 1},
            "integer literal is too large to be represented in any integer type");
        return false;
      }
      // Keep checking the digits; the value keeps its low 64 bits, as Clang's.
      overflow = true;
      *tooLarge = true;
    }
    tmp = hostmax_add(hostmax_mul(tmp, radix), hostmax_from_unsigned((unsigned)d));
  }

  res.value = tmp;
  *pi = res;
  return true;
}

bool ParseHostInt_parse(SourceMgr *sm, SMRange r, ParsedInt *pi) {
  return parseInt(sm, r, pi, NULL);
}

bool ParseHostInt_parseAllowTooLarge(SourceMgr *sm, SMRange r, ParsedInt *pi, bool *tooLarge) {
  assert(tooLarge != NULL && "tooLarge must not be NULL");
  return parseInt(sm, r, pi, tooLarge);
}
