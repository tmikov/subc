#ifndef PARSEHOSTINT_H
#define PARSEHOSTINT_H

/// \file ParseHostInt.h
/// Integer parsing utilities for C99 integer literals.
///
/// This module provides functions to parse C99 integer literals from source text,
/// handling all standard integer formats including:
/// - Decimal integers
/// - Hexadecimal integers (0x/0X prefix)
/// - Octal integers (0 prefix)
/// - Integer suffixes (u/U for unsigned, l/L for long, ll/LL for long long)
///
/// The parser validates integer literals and reports errors through SourceMgr,
/// ensuring proper integration with the compiler's diagnostic system.

#include "HostTypes.h"
#include "SourceMgr.h"

/// Result of parsing an integer literal.
///
/// Contains the parsed integer value along with the radix and suffix information needed to
/// determine the C type of the constant (C99 6.4.4.1p5: decimal constants without a `u` suffix
/// only take signed types, while octal and hexadecimal ones may also take unsigned types).
typedef struct ParsedInt {
  /// The parsed integer value
  hostmax_t value;
  /// The radix of the literal: 10 (decimal), 8 (octal) or 16 (hexadecimal). A lone "0" is an
  /// octal constant. 0 only after a failed parse.
  uint8_t radix;
  /// true if unsigned suffix (u/U) was present
  bool u;
  /// Number of 'l' suffixes: 0 (none), 1 (long), 2 (long long)
  uint8_t lc;
} ParsedInt;

/// Parse a C99 integer literal from source text.
///
/// Parses decimal, hexadecimal (0x/0X prefix), and octal (0 prefix) integer
/// literals with optional suffixes:
/// - u/U for unsigned
/// - l/L for long
/// - ll/LL for long long
/// - Combinations like ul, ull, lu, llu
///
/// The function validates the literal format and checks for overflow using
/// the hostmax_t type for maximum portability. Errors are reported through
/// the provided SourceMgr.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param r Source range containing the integer literal (excluding any prefix tokens)
/// \param pi Receives the parsed integer; zeroed on error. Must not be NULL.
/// \return true if parsing succeeded, false if an error was reported
///
/// \note The input range should contain only the numeric literal without
///       surrounding whitespace or operators.
bool ParseHostInt_parse(SourceMgr *sm, SMRange r, ParsedInt *pi);

#endif // PARSEHOSTINT_H