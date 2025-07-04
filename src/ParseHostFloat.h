#ifndef PARSEHOSTFLOAT_H
#define PARSEHOSTFLOAT_H

/// \file ParseHostFloat.h
/// Floating-point parsing utilities for C99 floating-point literals.
///
/// This module provides functions to parse C99 floating-point literals from source text,
/// handling standard floating-point formats including:
/// - Decimal floating-point numbers with optional decimal point
/// - Optional exponent notation (e/E followed by optional sign and digits)
/// - Floating-point suffixes (f/F for float, l/L for long double)
///
/// The parser validates floating-point literals and reports errors through SourceMgr,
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

#endif // PARSEHOSTFLOAT_H