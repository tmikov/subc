/// \file ParseString.c
/// Implementation of C string and character literal parsing.

#include "ParseString.h"

#include "xmalloc.h"

#include <assert.h>
#include <string.h>

/// Convert a hex digit character to its numeric value.
///
/// \param ch The character to convert
/// \return The numeric value (0-15) or -1 if not a hex digit
static int hexDigitValue(char ch) {
  if (ch >= '0' && ch <= '9')
    return ch - '0';
  if (ch >= 'a' && ch <= 'f')
    return ch - 'a' + 10;
  if (ch >= 'A' && ch <= 'F')
    return ch - 'A' + 10;
  return -1;
}

/// Convert a Unicode code point to UTF-8 and append to output.
///
/// \param codePoint The Unicode code point to convert
/// \param output The StringBuffer to append to
/// \return True if successful, false if invalid code point
static bool appendUTF8(unsigned int codePoint, StringBuffer *output) {
  if (codePoint <= 0x7F) {
    // 1-byte sequence
    StringBuffer_pushBack(output, (char)codePoint);
  } else if (codePoint <= 0x7FF) {
    // 2-byte sequence
    StringBuffer_pushBack(output, (char)(0xC0 | (codePoint >> 6)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  } else if (codePoint <= 0xFFFF) {
    // Check for surrogate pairs (invalid in UTF-8)
    if (codePoint >= 0xD800 && codePoint <= 0xDFFF)
      return false;
    // 3-byte sequence
    StringBuffer_pushBack(output, (char)(0xE0 | (codePoint >> 12)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 6) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  } else if (codePoint <= 0x10FFFF) {
    // 4-byte sequence
    StringBuffer_pushBack(output, (char)(0xF0 | (codePoint >> 18)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 12) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 6) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  } else {
    // Invalid code point
    return false;
  }
  return true;
}

bool parseCString(SourceMgr *sm, SMRange range, bool isChar, StringBuffer *output) {
  assert(output != NULL && "output cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");

  StringBuffer_clear(output);

  bool hasError = false;
  const char quote = isChar ? '\'' : '"';

  if (*range.start == 'L') {
    SourceMgr_reportError(
        sm,
        range.start,
        "wide %s are not supported",
        isChar ? "character constants" : "string literals");
    return false;
  }
  assert(*range.start == quote && "Range must start with the opening quote");

  const char *cur = range.start + 1;
  const char *end = range.end;

  // If the range ends with a closing quote, we skip it. We will report an error if it is missing
  // in the end.
  if (end > cur && *(end - 1) == quote)
    --end;

  if (cur == end && isChar) {
    // Empty character constant
    SourceMgr_reportError(sm, (SMLoc)cur, "empty character constant");
    return false;
  }

  while (cur < end) {
    if (*cur != '\\') {
      // Regular character
      StringBuffer_pushBack(output, *cur);
      ++cur;
      continue;
    }

    // Escape sequence
    ++cur;
    if (cur >= end) {
      if (!hasError) {
        SourceMgr_reportError(
            sm,
            (SMLoc)(cur - 1),
            "incomplete escape sequence in %s",
            isChar ? "character constant" : "string literal");
        hasError = true;
      }
      break;
    }

    switch (*cur) {
    // Simple escape sequences
    case '\'':
      StringBuffer_pushBack(output, '\'');
      ++cur;
      break;
    case '"':
      StringBuffer_pushBack(output, '"');
      ++cur;
      break;
    case '?':
      StringBuffer_pushBack(output, '?');
      ++cur;
      break;
    case '\\':
      StringBuffer_pushBack(output, '\\');
      ++cur;
      break;
    case 'a':
      StringBuffer_pushBack(output, '\a');
      ++cur;
      break;
    case 'b':
      StringBuffer_pushBack(output, '\b');
      ++cur;
      break;
    case 'f':
      StringBuffer_pushBack(output, '\f');
      ++cur;
      break;
    case 'n':
      StringBuffer_pushBack(output, '\n');
      ++cur;
      break;
    case 'r':
      StringBuffer_pushBack(output, '\r');
      ++cur;
      break;
    case 't':
      StringBuffer_pushBack(output, '\t');
      ++cur;
      break;
    case 'v':
      StringBuffer_pushBack(output, '\v');
      ++cur;
      break;

    // Octal escape sequences
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7': {
      unsigned int value = *cur - '0';
      ++cur;

      // Up to 2 more octal digits
      for (int i = 0; i < 2 && cur < end && *cur >= '0' && *cur <= '7'; ++i) {
        value = (value << 3) | (*cur - '0');
        ++cur;
      }

      if (value > 255) {
        if (!hasError) {
          SourceMgr_reportError(
              sm,
              (SMLoc)(cur - 3),
              "octal escape sequence out of range in %s",
              isChar ? "character constant" : "string literal");
          hasError = true;
        }
        value = 255; // Clamp to valid range
      }

      StringBuffer_pushBack(output, (char)value);
      break;
    }

    // Hexadecimal escape sequences
    case 'x': {
      const char *escStart = cur - 1;
      ++cur;
      if (cur >= end || hexDigitValue(*cur) < 0) {
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm,
              SMRange_toHere(cur - 2, cur),
              "\\x used with no following hex digits in %s",
              isChar ? "character constant" : "string literal");
          hasError = true;
        }
        break;
      }

      // All the digits belong to the escape, but the value must fit in a byte (C99 6.4.4.4p9).
      unsigned int value = 0;
      bool overflow = false;
      int digit;
      while (cur < end && (digit = hexDigitValue(*cur)) >= 0) {
        if (!overflow) {
          value = (value << 4) | (unsigned)digit;
          overflow = value > 255;
        }
        ++cur;
      }

      if (overflow) {
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm,
              (SMRange){escStart, cur},
              "hex escape sequence out of range in %s",
              isChar ? "character constant" : "string literal");
          hasError = true;
        }
        value = 255; // Clamp to valid range
      }

      StringBuffer_pushBack(output, (char)value);
      break;
    }

    // Universal character names
    case 'u':
    case 'U': {
      bool isShort = (*cur == 'u');
      int expectedDigits = isShort ? 4 : 8;
      ++cur;

      unsigned int codePoint = 0;
      int i;
      for (i = 0; i < expectedDigits && cur < end; ++i) {
        int digit = hexDigitValue(*cur);
        if (digit < 0) {
          if (!hasError) {
            SourceMgr_reportError(
                sm,
                (SMLoc)(cur - i - 1),
                "incomplete universal character name in %s",
                isChar ? "character constant" : "string literal");
            hasError = true;
          }
          break;
        }
        codePoint = (codePoint << 4) | digit;
        ++cur;
      }

      // Check if we got too few digits (hit end of input)
      if (i < expectedDigits && cur >= end) {
        if (!hasError) {
          SourceMgr_reportError(
              sm,
              (SMLoc)(cur - i - 1),
              "incomplete universal character name in %s",
              isChar ? "character constant" : "string literal");
          hasError = true;
        }
      } else if (i == expectedDigits) {
        // Validate according to C99 constraints
        if (codePoint < 0xA0 && codePoint != 0x24 && codePoint != 0x40 && codePoint != 0x60) {
          if (!hasError) {
            SourceMgr_reportError(
                sm,
                (SMLoc)(cur - expectedDigits - 1),
                "universal character name specifies invalid character in %s",
                isChar ? "character constant" : "string literal");
            hasError = true;
          }
        } else if (!appendUTF8(codePoint, output)) {
          if (!hasError) {
            SourceMgr_reportError(
                sm,
                (SMLoc)(cur - expectedDigits - 1),
                "universal character name specifies invalid Unicode character in %s",
                isChar ? "character constant" : "string literal");
            hasError = true;
          }
        }
      }
      break;
    }

    default:
      if (!hasError) {
        SourceMgr_reportError(
            sm,
            (SMLoc)cur,
            "unknown escape sequence '\\%c' in %s",
            *cur,
            isChar ? "character constant" : "string literal");
        hasError = true;
      }
      // Skip the unknown escape
      ++cur;
      break;
    }
  }

  // We adjusted `end` to skip the closing quote if it was present.
  if (end == range.end) {
    if (!hasError)
      SourceMgr_reportError(
          sm, end, "unterminated %s", isChar ? "char constant" : "string literal");
    hasError = true;
  }

  return !hasError;
}
