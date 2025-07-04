#ifndef PARSENUMBER_H
#define PARSENUMBER_H

/// \file ParseNumber.h
/// Number parsing utilities for C99 integer and floating-point literals.
///
/// This module provides functions to parse C99 numeric literals from source text,
/// handling all standard integer and floating-point formats including:
/// - Decimal, hexadecimal, and octal integers
/// - Integer suffixes (u/U for unsigned, l/L for long, ll/LL for long long)
/// - Floating-point numbers with optional exponents
/// - Floating-point suffixes (f/F for float, l/L for long double)
///
/// The parser validates numeric literals and reports errors through SourceMgr,
/// ensuring proper integration with the compiler's diagnostic system.

#include "HostTypes.h"
#include "SourceMgr.h"

/// Kinds of parsed floating-point values.
///
/// Indicates the type of floating-point literal based on its suffix:
/// - No suffix: double
/// - f/F suffix: float
/// - l/L suffix: long double
typedef enum ParsedFloatKind {
  PARSED_FLOAT, /// float literal (f/F suffix)
  PARSED_DOUBLE, /// double literal (no suffix)
  PARSED_LDOUBLE, /// long double literal (l/L suffix)
} ParsedFloatKind;

/// Result of parsing a floating-point literal.
///
/// Contains the parsed value in the appropriate type based on the suffix,
/// along with the kind indicator to determine which union member is valid.
typedef struct ParsedFloat {
  union {
    /// Value for PARSED_FLOAT
    host_float_t floatValue;
    /// Value for PARSED_DOUBLE
    host_double_t doubleValue;
    /// Value for PARSED_LDOUBLE
    host_ldouble_t ldoubleValue;
  };
  /// Which union member contains the value
  ParsedFloatKind kind;
} ParsedFloat;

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

/// Parse a C99 floating-point literal from source text.
///
/// Parses floating-point literals in decimal notation with optional:
/// - Decimal point and fractional part
/// - Exponent (e/E followed by optional sign and digits)
/// - Type suffix (f/F for float, l/L for long double, none for double)
///
/// Uses the C locale for consistent parsing regardless of the current locale.
/// Errors are reported through the provided SourceMgr.
///
/// \param sm Source manager for error reporting
/// \param range Source range containing the floating-point literal
/// \param pf Parsed floating-point result (zeroed on error)
/// \return true if parsing succeeded, false on error
///
/// \note Currently uses strtof/strtod/strtold for parsing. A future
///       enhancement would be to use a custom implementation for
///       better cross-platform consistency.
bool parseHostFloat(SourceMgr *sm, SMRange range, ParsedFloat *pf);

#endif // PARSENUMBER_H
