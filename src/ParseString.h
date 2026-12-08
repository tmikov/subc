#ifndef PARSESTRING_H
#define PARSESTRING_H

/// \file ParseString.h
/// Parse C string and character literals, converting escape sequences.
///
/// This module provides functionality to parse the contents of C string
/// and character literals, handling all C99 escape sequences including
/// simple escapes, octal, hexadecimal, and universal character names.

#include "SourceBuffer.h"
#include "SourceMgr.h"
#include "StringBuffer.h"

#include <stdbool.h>

/// Parse a string or character literal, converting escape sequences to bytes.
///
/// It should only be invoked for tokens that are not already marked as having an error
/// (TOKEN_FLAG_ERROR), because that would cause double error reporting.
///
/// \p range covers the whole literal token, including the quotes: it must start with the opening
/// quote (`"` or `'`, depending on \p isChar) or with `L`. Wide literals (`L` prefix) are not
/// supported: an error is reported and \p output is left empty. A missing closing quote is
/// reported as an unterminated literal. The contents between the quotes are decoded into
/// \p output, which is cleared first.
///
/// Handles the following escape sequences:
/// - Simple: \' \" \? \\ \a \b \f \n \r \t \v
/// - Octal: \nnn (up to 3 octal digits); a value above 0xFF is an error
/// - Hexadecimal: \xhh... (all following hex digits); a value above 0xFF is an error
/// - Universal character names: \uhhhh and \Uhhhhhhhh (converted to UTF-8)
///
/// Only the first error in a literal is reported. After an error, \p output still contains a
/// best-effort decoding (out-of-range escapes are clamped to 0xFF).
///
/// An empty character constant is an error. Character constants with more than one byte are not
/// diagnosed; the caller decides what to do with them.
///
/// \param sm the source manager used for error reporting; must not be NULL
/// \param range the source range of the whole literal, including the quotes
/// \param isChar true if parsing a character constant, false for a string literal
/// \param output the initialized StringBuffer that receives the decoded bytes; must not be NULL
/// \return true if parsing succeeded, false if an error was reported
bool parseCString(SourceMgr *sm, SMRange range, bool isChar, StringBuffer *output);

#endif // PARSESTRING_H
