/// \file ParseString.c
/// Implementation of C string and character literal parsing.

#include "ParseString.h"

#include <assert.h>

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

bool ParseString_parseLiteral(SourceMgr *sm, SMRange range, bool isChar, StringBuffer *output) {
  assert(output != NULL && "output cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(range.start < range.end && "the literal cannot be empty");

  StringBuffer_clear(output);

  if (*range.start == 'L') {
    SourceMgr_reportError(
        sm,
        range.start,
        "wide %s are not supported",
        isChar ? "character constants" : "string literals");
    return false;
  }

  const char quote = isChar ? '\'' : '"';
  const char *what = isChar ? "character constant" : "string literal";
  assert(*range.start == quote && "Range must start with the opening quote");

  bool hasError = false;
  const char *cur = range.start + 1;
  const char *end = range.end;
  // Becomes true when an unescaped closing quote is found.
  bool terminated = false;

  while (cur < end) {
    if (*cur == quote) {
      assert(cur + 1 == end && "the closing quote must end the range");
      terminated = true;
      break;
    }
    if (*cur != '\\') {
      // Regular character
      StringBuffer_pushBack(output, *cur);
      ++cur;
      continue;
    }

    // Escape sequence. Every error is reported at the backslash, with a range over the escape.
    const char *escStart = cur;
    ++cur;
    // A backslash at the end of the range escapes the missing closing quote.
    if (cur >= end)
      break;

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
          SourceMgr_reportErrorWithRange(
              sm, (SMRange){escStart, cur}, "octal escape sequence out of range in %s", what);
          hasError = true;
        }
        value = 255; // Clamp to valid range
      }

      StringBuffer_pushBack(output, (char)value);
      break;
    }

    // Hexadecimal escape sequences
    case 'x': {
      ++cur;
      if (cur >= end || hexDigitValue(*cur) < 0) {
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm, (SMRange){escStart, cur}, "\\x used with no following hex digits in %s", what);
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
              sm, (SMRange){escStart, cur}, "hex escape sequence out of range in %s", what);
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
      int expectedDigits = *cur == 'u' ? 4 : 8;
      ++cur;

      unsigned int codePoint = 0;
      int i;
      for (i = 0; i < expectedDigits && cur < end; ++i) {
        int digit = hexDigitValue(*cur);
        if (digit < 0)
          break;
        codePoint = (codePoint << 4) | (unsigned)digit;
        ++cur;
      }

      if (i < expectedDigits) {
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm, (SMRange){escStart, cur}, "incomplete universal character name in %s", what);
          hasError = true;
        }
      } else if (codePoint < 0xA0 && codePoint != 0x24 && codePoint != 0x40 && codePoint != 0x60) {
        // C11 6.4.3p2: only $, @ and ` may be named below 0xA0.
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm,
              (SMRange){escStart, cur},
              "universal character name specifies invalid character in %s",
              what);
          hasError = true;
        }
      } else if (!appendUTF8(codePoint, output)) {
        // A surrogate or a code point above 0x10FFFF.
        if (!hasError) {
          SourceMgr_reportErrorWithRange(
              sm,
              (SMRange){escStart, cur},
              "universal character name specifies invalid Unicode character in %s",
              what);
          hasError = true;
        }
      }
      break;
    }

    default:
      // Skip the unknown escape character.
      ++cur;
      if (!hasError) {
        SourceMgr_reportErrorWithRange(
            sm, (SMRange){escStart, cur}, "unknown escape sequence '\\%c' in %s", cur[-1], what);
        hasError = true;
      }
      break;
    }
  }

  if (!terminated) {
    if (!hasError)
      SourceMgr_reportError(sm, range.end, "unterminated %s", what);
    return false;
  }
  if (isChar && cur == range.start + 1) {
    SourceMgr_reportErrorWithRange(sm, range, "empty character constant");
    return false;
  }

  return !hasError;
}
