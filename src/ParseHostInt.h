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
/// Contains the parsed integer value along with suffix information
/// to determine the appropriate C type during semantic analysis.
typedef struct ParsedInt {
  /// The parsed integer value
  hostmax_t value;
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
/// \param sm Source manager for error reporting
/// \param r Source range containing the integer literal (excluding any prefix tokens)
/// \param pi Parsed integer result (zeroed on error)
/// \return true if parsing succeeded, false on error
///
/// \note The input range should contain only the numeric literal without
///       surrounding whitespace or operators.
bool parseHostInt(SourceMgr *sm, SMRange r, ParsedInt *pi);

#endif // PARSEHOSTINT_H