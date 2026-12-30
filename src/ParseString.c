/// \file ParseString.c
/// Implementation of C string and character literal parsing.

#include "ParseString.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// The state of the decoding of one literal, shared by the decoder of each kind of literal and
/// the decoder of escape sequences.
typedef struct LiteralDecoder {
  /// Reports the errors.
  SourceMgr *sm;
  /// "string literal" or "character constant", for the messages of escape errors.
  const char *what;
  /// The largest value of an octal or hexadecimal escape: the largest code unit.
  uint32_t maxUnit;
  /// The next character to decode.
  const char *cur;
  /// The end of the literal's range.
  const char *end;
  /// True once an error has been reported: only the first error of a literal is reported.
  bool hasError;
  /// True if an out-of-range hex escape was found and not reported (see \c groupError): the
  /// literal has failed all the same.
  bool quietError;
  /// Whether the literal, or the string it is a piece of, has had an error after which Clang makes
  /// nothing of it, and does not report an out-of-range hex escape: an out-of-range hex escape, an
  /// invalid universal character name, an invalid UTF-8 byte, a character constant that does not
  /// have one character that fits, or an incompatible prefix (set by the caller). Set by the
  /// decoder when it finds one of the others; NULL if the caller does not ask.
  bool *groupError;
  /// True once the unescaped closing quote has been found.
  bool terminated;
} LiteralDecoder;

/// What an escape sequence gives.
typedef enum EscapeValue {
  /// A code unit: a simple, octal or hexadecimal escape.
  ESCAPE_UNIT,
  /// A code point: a valid universal character name.
  ESCAPE_CODE_POINT,
  /// Nothing: an invalid escape (already reported), or a backslash that ends the range.
  ESCAPE_NOTHING,
} EscapeValue;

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

/// \param codePoint any value
/// \return true if \p codePoint is a Unicode scalar value: at most 0x10FFFF and not a surrogate.
static bool isScalarValue(uint32_t codePoint) {
  return codePoint <= 0x10FFFF && !(codePoint >= 0xD800 && codePoint <= 0xDFFF);
}

/// Convert a Unicode scalar value to UTF-8 and append it to \p output.
///
/// \param codePoint The code point to convert; must satisfy isScalarValue()
/// \param output The StringBuffer to append to
static void appendUTF8(uint32_t codePoint, StringBuffer *output) {
  assert(isScalarValue(codePoint) && "not a Unicode scalar value");
  if (codePoint <= 0x7F) {
    StringBuffer_pushBack(output, (char)codePoint);
  } else if (codePoint <= 0x7FF) {
    StringBuffer_pushBack(output, (char)(0xC0 | (codePoint >> 6)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  } else if (codePoint <= 0xFFFF) {
    StringBuffer_pushBack(output, (char)(0xE0 | (codePoint >> 12)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 6) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  } else {
    StringBuffer_pushBack(output, (char)(0xF0 | (codePoint >> 18)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 12) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | ((codePoint >> 6) & 0x3F)));
    StringBuffer_pushBack(output, (char)(0x80 | (codePoint & 0x3F)));
  }
}

/// Decode the UTF-8 sequence at \p cur.
///
/// \param cur the first byte of the sequence; must be before \p end
/// \param end the end of the bytes available
/// \param codePoint receives the code point of a valid sequence
/// \return the length of the sequence if it is valid UTF-8 (in its shortest form, encoding a
///   Unicode scalar value), otherwise 0
static size_t decodeUTF8(const char *cur, const char *end, uint32_t *codePoint) {
  unsigned char lead = (unsigned char)*cur;
  size_t length;
  uint32_t value;
  uint32_t min;
  if (lead < 0x80) {
    *codePoint = lead;
    return 1;
  } else if (lead >= 0xC0 && lead < 0xE0) {
    length = 2;
    value = lead & 0x1F;
    min = 0x80;
  } else if (lead >= 0xE0 && lead < 0xF0) {
    length = 3;
    value = lead & 0x0F;
    min = 0x800;
  } else if (lead >= 0xF0 && lead < 0xF8) {
    length = 4;
    value = lead & 0x07;
    min = 0x10000;
  } else {
    return 0;
  }
  if ((size_t)(end - cur) < length)
    return 0;
  for (size_t i = 1; i < length; ++i) {
    unsigned char byte = (unsigned char)cur[i];
    if ((byte & 0xC0) != 0x80)
      return 0;
    value = (value << 6) | (byte & 0x3F);
  }
  if (value < min || !isScalarValue(value))
    return 0;
  *codePoint = value;
  return length;
}

/// Append one code unit to \p units, as a uint32_t in host byte order.
///
/// \param units the buffer of code units
/// \param unit the code unit
static void appendUnit(StringBuffer *units, uint32_t unit) {
  char bytes[sizeof(unit)];
  memcpy(bytes, &unit, sizeof(unit));
  StringBuffer_appendSequence(units, bytes, bytes + sizeof(bytes));
}

/// Append a Unicode scalar value to \p units: one unit if \p unitSize is 4, UTF-16 (a surrogate
/// pair beyond U+FFFF) if it is 2.
///
/// \param units the buffer of code units
/// \param codePoint the code point; must satisfy isScalarValue()
/// \param unitSize the size of a code unit in bytes, 2 or 4
static void appendCodePoint(StringBuffer *units, uint32_t codePoint, unsigned unitSize) {
  if (unitSize == 2 && codePoint > 0xFFFF) {
    codePoint -= 0x10000;
    appendUnit(units, 0xD800 | (codePoint >> 10));
    appendUnit(units, 0xDC00 | (codePoint & 0x3FF));
  } else {
    appendUnit(units, codePoint);
  }
}

/// Note that an error is about to be reported in the literal of \p d.
///
/// \param d the decoder
/// \return true if it is the literal's first error, which must then be reported
static bool firstError(LiteralDecoder *d) {
  if (d->hasError)
    return false;
  d->hasError = true;
  return true;
}

/// Note that the decoder found an error after which Clang reports no out-of-range hex escape in
/// the rest of the string (see LiteralDecoder::groupError), whether or not it was reported.
///
/// \param d the decoder
static void markGroupError(LiteralDecoder *d) {
  if (d->groupError)
    *d->groupError = true;
}

/// Report, unless an error has already been reported in the literal of \p d, that the character
/// constant \p range has a character too large for its code unit, at the start of the token, as
/// Clang does.
///
/// \param d the decoder
/// \param range the whole literal
static void reportTooLarge(LiteralDecoder *d, SMRange range) {
  markGroupError(d);
  if (firstError(d)) {
    SourceMgr_reportErrorWithRange(
        d->sm, range, "character too large for enclosing character literal type");
  }
}

/// Start decoding the literal \p range, whose prefix has \p prefixLength characters.
///
/// \param d the decoder to initialize
/// \param sm the source manager used for error reporting
/// \param range the whole literal
/// \param prefixLength the number of characters before the opening quote
/// \param isChar true for a character constant, false for a string literal
/// \param maxUnit the largest value of an octal or hexadecimal escape
/// \param groupError see LiteralDecoder::groupError
static void LiteralDecoder_init(
    LiteralDecoder *d,
    SourceMgr *sm,
    SMRange range,
    size_t prefixLength,
    bool isChar,
    uint32_t maxUnit,
    bool *groupError) {
  assert(range.start[prefixLength] == (isChar ? '\'' : '"') && "wrong opening quote");
  d->sm = sm;
  d->what = isChar ? "character constant" : "string literal";
  d->maxUnit = maxUnit;
  d->cur = range.start + prefixLength + 1;
  d->end = range.end;
  d->hasError = false;
  d->quietError = false;
  d->groupError = groupError;
  d->terminated = false;
}

/// Find out whether a character of the contents remains to be decoded at d->cur. An unescaped
/// closing quote ends the contents and the literal: it must be the last character of the range.
///
/// \param d the decoder
/// \param quote the closing quote
/// \return true if d->cur is a character of the contents
static bool LiteralDecoder_more(LiteralDecoder *d, char quote) {
  if (d->cur >= d->end)
    return false;
  if (*d->cur == quote) {
    assert(d->cur + 1 == d->end && "the closing quote must end the range");
    d->terminated = true;
    return false;
  }
  return true;
}

/// Decode the escape sequence whose backslash is at d->cur and advance past it. Every error is
/// reported at the backslash, with a range over the escape. An out-of-range octal or hexadecimal
/// escape is clamped to d->maxUnit.
///
/// \param d the decoder
/// \param value receives the code unit or the code point
/// \return what the escape gives
static EscapeValue LiteralDecoder_escape(LiteralDecoder *d, uint32_t *value) {
  const char *escStart = d->cur;
  const char *end = d->end;
  const char *cur = d->cur + 1;
  EscapeValue result = ESCAPE_UNIT;

  // A backslash at the end of the range escapes the missing closing quote.
  if (cur >= end) {
    d->cur = cur;
    return ESCAPE_NOTHING;
  }

  switch (*cur) {
  // Simple escape sequences
  case '\'':
  case '"':
  case '?':
  case '\\':
    *value = (unsigned char)*cur;
    ++cur;
    break;
  case 'a':
    *value = '\a';
    ++cur;
    break;
  case 'b':
    *value = '\b';
    ++cur;
    break;
  case 'f':
    *value = '\f';
    ++cur;
    break;
  case 'n':
    *value = '\n';
    ++cur;
    break;
  case 'r':
    *value = '\r';
    ++cur;
    break;
  case 't':
    *value = '\t';
    ++cur;
    break;
  case 'v':
    *value = '\v';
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
    uint32_t octal = (uint32_t)(*cur - '0');
    ++cur;
    // Up to 2 more octal digits
    for (int i = 0; i < 2 && cur < end && *cur >= '0' && *cur <= '7'; ++i) {
      octal = (octal << 3) | (uint32_t)(*cur - '0');
      ++cur;
    }
    if (octal > d->maxUnit) {
      if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm, (SMRange){escStart, cur}, "octal escape sequence out of range in %s", d->what);
      }
      octal = d->maxUnit;
    }
    *value = octal;
    break;
  }

  // Hexadecimal escape sequences
  case 'x': {
    ++cur;
    if (cur >= end || hexDigitValue(*cur) < 0) {
      if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm,
            (SMRange){escStart, cur},
            "\\x used with no following hex digits in %s",
            d->what);
      }
      result = ESCAPE_NOTHING;
      break;
    }

    // All the digits belong to the escape, but the value must fit in a code unit
    // (C11 6.4.4.4p9).
    uint32_t hex = 0;
    bool overflow = false;
    int digit;
    while (cur < end && (digit = hexDigitValue(*cur)) >= 0) {
      if (!overflow) {
        if (hex > d->maxUnit >> 4)
          overflow = true;
        else
          hex = (hex << 4) | (uint32_t)digit;
      }
      ++cur;
    }
    if (overflow) {
      // Clang reports it only if the string has had no such error before.
      if (d->groupError && *d->groupError) {
        d->quietError = true;
      } else if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm, (SMRange){escStart, cur}, "hex escape sequence out of range in %s", d->what);
      }
      markGroupError(d);
      hex = d->maxUnit;
    }
    *value = hex;
    break;
  }

  // Universal character names
  case 'u':
  case 'U': {
    int expectedDigits = *cur == 'u' ? 4 : 8;
    ++cur;

    uint32_t codePoint = 0;
    int i;
    for (i = 0; i < expectedDigits && cur < end; ++i) {
      int digit = hexDigitValue(*cur);
      if (digit < 0)
        break;
      codePoint = (codePoint << 4) | (uint32_t)digit;
      ++cur;
    }

    result = ESCAPE_NOTHING;
    if (i < expectedDigits ||
        (codePoint < 0xA0 && codePoint != 0x24 && codePoint != 0x40 && codePoint != 0x60) ||
        !isScalarValue(codePoint))
      markGroupError(d);
    if (i < expectedDigits) {
      if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm, (SMRange){escStart, cur}, "incomplete universal character name in %s", d->what);
      }
    } else if (codePoint < 0xA0 && codePoint != 0x24 && codePoint != 0x40 && codePoint != 0x60) {
      // C11 6.4.3p2: only $, @ and ` may be named below 0xA0.
      if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm,
            (SMRange){escStart, cur},
            "universal character name specifies invalid character in %s",
            d->what);
      }
    } else if (!isScalarValue(codePoint)) {
      if (firstError(d)) {
        SourceMgr_reportErrorWithRange(
            d->sm,
            (SMRange){escStart, cur},
            "universal character name specifies invalid Unicode character in %s",
            d->what);
      }
    } else {
      *value = codePoint;
      result = ESCAPE_CODE_POINT;
    }
    break;
  }

  default:
    // Skip the unknown escape character.
    ++cur;
    if (firstError(d)) {
      SourceMgr_reportErrorWithRange(
          d->sm,
          (SMRange){escStart, cur},
          "unknown escape sequence '\\%c' in %s",
          cur[-1],
          d->what);
    }
    result = ESCAPE_NOTHING;
    break;
  }

  d->cur = cur;
  return result;
}

/// Report what is wrong with a literal whose contents have been decoded: that it is unterminated,
/// or that it is an empty character constant.
///
/// \param d the decoder, at the end of the contents
/// \param range the whole literal
/// \param prefixLength the number of characters before the opening quote
/// \param isChar true for a character constant, false for a string literal
/// \return true if the literal has no error
static bool
LiteralDecoder_finish(LiteralDecoder *d, SMRange range, size_t prefixLength, bool isChar) {
  if (!d->terminated) {
    if (firstError(d))
      SourceMgr_reportError(d->sm, range.end, "unterminated %s", d->what);
    return false;
  }
  if (isChar && d->cur == range.start + prefixLength + 1) {
    SourceMgr_reportErrorWithRange(d->sm, range, "empty character constant");
    return false;
  }
  return !d->hasError && !d->quietError;
}

LiteralEncoding ParseString_getEncoding(SMRange range, size_t *prefixLength) {
  assert(range.start < range.end && "the literal cannot be empty");
  LiteralEncoding encoding;
  size_t length;
  switch (*range.start) {
  case 'L':
    encoding = LITERAL_ENCODING_WIDE;
    length = 1;
    break;
  case 'U':
    encoding = LITERAL_ENCODING_UTF32;
    length = 1;
    break;
  case 'u':
    if (range.start + 1 < range.end && range.start[1] == '8') {
      encoding = LITERAL_ENCODING_UTF8;
      length = 2;
    } else {
      encoding = LITERAL_ENCODING_UTF16;
      length = 1;
    }
    break;
  default:
    encoding = LITERAL_ENCODING_ORDINARY;
    length = 0;
    break;
  }
  assert(
      (size_t)(range.end - range.start) > length &&
      (range.start[length] == '"' || (range.start[length] == '\'' && length != 2)) &&
      "the prefix must be followed by a quote");
  if (prefixLength)
    *prefixLength = length;
  return encoding;
}

const char *ParseString_getPrefix(LiteralEncoding encoding) {
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return "";
  case LITERAL_ENCODING_UTF8:
    return "u8";
  case LITERAL_ENCODING_WIDE:
    return "L";
  case LITERAL_ENCODING_UTF16:
    return "u";
  case LITERAL_ENCODING_UTF32:
    return "U";
  }
  assert(false && "unknown encoding");
  return "";
}

unsigned ParseString_getUnitSize(LiteralEncoding encoding, const Target *target) {
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
  case LITERAL_ENCODING_UTF8:
    return 1;
  case LITERAL_ENCODING_WIDE:
    return target ? Target_getIntSize(target, target->wcharType) : 4;
  case LITERAL_ENCODING_UTF16:
    return target ? Target_getIntSize(target, target->char16Type) : 2;
  case LITERAL_ENCODING_UTF32:
    return target ? Target_getIntSize(target, target->char32Type) : 4;
  }
  assert(false && "unknown encoding");
  return 1;
}

/// Find the opening quote of the literal \p range, whose prefix, if it has one, must name
/// \p encoding.
///
/// \param range the whole literal
/// \param encoding the encoding the literal is decoded in
/// \return the number of characters before the opening quote
static size_t checkedPrefixLength(SMRange range, LiteralEncoding encoding) {
  size_t prefixLength = 0;
  LiteralEncoding own = ParseString_getEncoding(range, &prefixLength);
  assert(
      (own == LITERAL_ENCODING_ORDINARY || own == encoding) &&
      "a prefixed literal is decoded only in the encoding of its prefix");
  (void)own;
  return prefixLength;
}

/// ParseString_parseLiteral(), and for a piece of a string, ParseString_parsePiece().
///
/// \param groupError see LiteralDecoder::groupError
static bool parseLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    bool *groupError,
    StringBuffer *output) {
  assert(output != NULL && "output cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(range.start < range.end && "the literal cannot be empty");
  assert(
      (encoding == LITERAL_ENCODING_ORDINARY || encoding == LITERAL_ENCODING_UTF8) &&
      "L, u and U literals are decoded by ParseString_parseWideLiteral()");

  StringBuffer_clear(output);

  size_t prefixLength = checkedPrefixLength(range, encoding);
  const bool isUTF8 = encoding == LITERAL_ENCODING_UTF8;

  const char quote = isChar ? '\'' : '"';
  LiteralDecoder d;
  LiteralDecoder_init(&d, sm, range, prefixLength, isChar, 0xFF, groupError);

  while (LiteralDecoder_more(&d, quote)) {
    if (*d.cur == '\\') {
      uint32_t value = 0;
      switch (LiteralDecoder_escape(&d, &value)) {
      case ESCAPE_UNIT:
        StringBuffer_pushBack(output, (char)value);
        break;
      case ESCAPE_CODE_POINT:
        appendUTF8(value, output);
        break;
      case ESCAPE_NOTHING:
        break;
      }
      continue;
    }

    // A regular character, copied byte by byte (the inline fast path of StringBuffer_pushBack()
    // is the cheapest for the short runs between escapes).
    if (!isUTF8 || (unsigned char)*d.cur < 0x80) {
      StringBuffer_pushBack(output, *d.cur++);
      continue;
    }
    // In a u8 literal, the bytes of the source must be valid UTF-8; an invalid byte is still
    // copied.
    uint32_t codePoint = 0;
    size_t length = decodeUTF8(d.cur, d.end, &codePoint);
    if (length == 0) {
      if (firstError(&d))
        SourceMgr_reportError(sm, d.cur, "illegal character encoding in string literal");
      markGroupError(&d);
      length = 1;
    }
    for (size_t i = 0; i != length; ++i)
      StringBuffer_pushBack(output, d.cur[i]);
    d.cur += length;
  }

  return LiteralDecoder_finish(&d, range, prefixLength, isChar);
}

/// ParseString_parseWideLiteral(), and for a piece of a string, ParseString_parsePiece().
///
/// \param groupError see LiteralDecoder::groupError
static bool parseWideLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    unsigned unitSize,
    bool *groupError,
    StringBuffer *units) {
  assert(units != NULL && "units cannot be NULL");
  assert(sm != NULL && "sm cannot be NULL");
  assert(range.start < range.end && "the literal cannot be empty");
  assert(
      ((encoding == LITERAL_ENCODING_WIDE && (unitSize == 2 || unitSize == 4)) ||
       (encoding == LITERAL_ENCODING_UTF16 && unitSize == 2) ||
       (encoding == LITERAL_ENCODING_UTF32 && unitSize == 4)) &&
      "a wide encoding with the size of its unit");

  StringBuffer_clear(units);

  size_t prefixLength = checkedPrefixLength(range, encoding);

  const char quote = isChar ? '\'' : '"';
  LiteralDecoder d;
  LiteralDecoder_init(
      &d, sm, range, prefixLength, isChar, unitSize == 2 ? 0xFFFF : 0xFFFFFFFF, groupError);
  // The number of characters of the contents: each raw character and each escape sequence.
  size_t numChars = 0;
  // In a character constant, whether the current run of source characters (up to the next escape
  // sequence) has a character too large for a unit. It is reported at the end of the run, so that
  // an invalid byte anywhere in the run is reported instead, as Clang does.
  bool tooLarge = false;

  while (LiteralDecoder_more(&d, quote)) {
    ++numChars;
    if (*d.cur == '\\') {
      if (tooLarge)
        reportTooLarge(&d, range);
      uint32_t value = 0;
      switch (LiteralDecoder_escape(&d, &value)) {
      case ESCAPE_UNIT:
        // An octal or hexadecimal escape gives a code unit directly, not a code point.
        appendUnit(units, value);
        break;
      case ESCAPE_CODE_POINT:
        if (isChar && value > d.maxUnit)
          reportTooLarge(&d, range);
        appendCodePoint(units, value, unitSize);
        break;
      case ESCAPE_NOTHING:
        break;
      }
      continue;
    }

    // A regular character: the source is UTF-8. An invalid byte is skipped.
    uint32_t codePoint = 0;
    size_t length = decodeUTF8(d.cur, d.end, &codePoint);
    if (length == 0) {
      if (firstError(&d)) {
        if (isChar) {
          // Reported at the start of the token, as Clang does.
          SourceMgr_reportErrorWithRange(
              sm, range, "illegal character encoding in character literal");
        } else {
          SourceMgr_reportError(sm, d.cur, "illegal character encoding in string literal");
        }
      }
      markGroupError(&d);
      ++d.cur;
      continue;
    }
    if (isChar && codePoint > d.maxUnit)
      tooLarge = true;
    appendCodePoint(units, codePoint, unitSize);
    d.cur += length;
  }
  if (tooLarge)
    reportTooLarge(&d, range);
  if (isChar && numChars > 1)
    markGroupError(&d);

  if (!LiteralDecoder_finish(&d, range, prefixLength, isChar))
    return false;

  // A character constant has one character; one too large for a unit has been reported.
  if (isChar && numChars > 1) {
    SourceMgr_reportErrorWithRange(
        sm,
        range,
        "%s character literals may not contain multiple characters",
        encoding == LITERAL_ENCODING_WIDE ? "wide" : "Unicode");
    return false;
  }
  assert(
      (!isChar || units->length == sizeof(uint32_t)) &&
      "a valid character constant has one code unit");
  return true;
}

bool ParseString_parseLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    StringBuffer *output) {
  return parseLiteral(sm, range, isChar, encoding, NULL, output);
}

bool ParseString_parseWideLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    unsigned unitSize,
    bool *unusable,
    StringBuffer *units) {
  return parseWideLiteral(sm, range, isChar, encoding, unitSize, unusable, units);
}

bool ParseString_parsePiece(
    SourceMgr *sm,
    SMRange range,
    LiteralEncoding encoding,
    unsigned unitSize,
    bool *groupError,
    StringBuffer *out) {
  assert(groupError != NULL && "groupError cannot be NULL");
  if (encoding == LITERAL_ENCODING_ORDINARY || encoding == LITERAL_ENCODING_UTF8)
    return parseLiteral(sm, range, false, encoding, groupError, out);
  return parseWideLiteral(sm, range, false, encoding, unitSize, groupError, out);
}

/// Count the characters of a character constant that has been decoded without error: an escape
/// sequence is one character, and so is a multi-byte UTF-8 character.
///
/// \param range The range of the constant, including the quotes.
/// \return the number of characters between the quotes.
static size_t countChars(SMRange range) {
  const char *cur = range.start;
  while (*cur != '\'')
    ++cur;
  ++cur;
  const char *end = range.end - 1;
  size_t count = 0;
  while (cur < end) {
    ++count;
    unsigned char c = (unsigned char)*cur++;
    if (c == '\\') {
      c = (unsigned char)*cur++;
      if (c >= '0' && c <= '7') {
        for (int i = 1; i < 3 && cur < end && *cur >= '0' && *cur <= '7'; ++i)
          ++cur;
      } else if (c == 'x' || c == 'u' || c == 'U') {
        size_t max = c == 'x' ? SIZE_MAX : c == 'u' ? 4 : 8;
        for (size_t i = 0; i < max && cur < end &&
             ((*cur >= '0' && *cur <= '9') || ((*cur | 0x20) >= 'a' && (*cur | 0x20) <= 'f'));
             ++i)
          ++cur;
      }
    } else if (c >= 0xC0) {
      // A UTF-8 lead byte: its continuation bytes belong to the same character.
      while (cur < end && ((unsigned char)*cur & 0xC0) == 0x80)
        ++cur;
    }
  }
  return count;
}

bool ParseString_parseCharConstant(
    SourceMgr *sm,
    SMRange range,
    bool *unusable,
    StringBuffer *bytes,
    size_t *chars) {
  assert(chars != NULL && "chars cannot be NULL");
  if (!parseLiteral(sm, range, true, LITERAL_ENCODING_ORDINARY, unusable, bytes))
    return false;
  size_t count = countChars(range);
  if (bytes->length > count) {
    if (unusable)
      *unusable = true;
    SourceMgr_reportErrorWithRange(
        sm, range, "character too large for enclosing character literal type");
    return false;
  }
  if (count > 1 && count != 4)
    SourceMgr_reportWarningWithRange(
        sm, range, WARN_MULTICHAR, "multi-character character constant");
  if (count > 4)
    SourceMgr_reportWarningWithRange(
        sm, range, WARN_MULTICHAR, "character constant too long for its type");
  *chars = count;
  return true;
}
