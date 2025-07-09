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
/// It should only be invoked for tokens that are not already markes as having
/// an error (TOKEN_FLAG_ERROR), because that would cause double error reporting.
///
/// This function parses the contents of a string or character literal (without
/// the surrounding quotes) and converts all escape sequences to their byte
/// representations. The result is stored in the provided StringBuffer.
///
/// Handles the following escape sequences:
/// - Simple: \' \" \? \\ \a \b \f \n \r \t \v
/// - Octal: \nnn (up to 3 octal digits)
/// - Hexadecimal: \xhh (unlimited hex digits, but truncated to byte)
/// - Universal character names: \uhhhh and \Uhhhhhhhh (converted to UTF-8)
///
/// \param range The source range containing the literal contents (no quotes)
/// \param sm The source manager for error reporting
/// \param output The StringBuffer to store the parsed result (must be initialized)
/// \param isChar True if parsing a character constant, false for string literal
/// \return True if parsing succeeded, false if errors were encountered
bool parseCString(SourceMgr *sm, SMRange range, bool isChar, StringBuffer *output);

#endif // PARSESTRING_H
