#ifndef PARSEHOSTFLOAT_H
#define PARSEHOSTFLOAT_H

/// \file ParseHostFloat.h
/// Parsing of C11 floating-point literals.
///
/// This module parses C11 floating constants (C11 6.4.4.2) from source text:
/// - Decimal: digits with a decimal point and/or an exponent (e/E, optional sign, digits)
/// - Hexadecimal: 0x/0X, hex digits with an optional point, and a mandatory binary exponent
///   (p/P, optional sign, decimal digits)
/// - An optional suffix: f/F for float, l/L for long double
///
/// Errors are reported through SourceMgr.

#include "HostTypes.h"
#include "SourceMgr.h"

/// Kinds of parsed floating-point values.
///
/// Indicates the type of floating-point literal based on its suffix:
/// - No suffix: double
/// - f/F suffix: float
/// - l/L suffix: long double
typedef enum ParsedFloatKind {
  PARSED_FLOAT, ///< float literal (f/F suffix)
  PARSED_DOUBLE, ///< double literal (no suffix)
  PARSED_LDOUBLE, ///< long double literal (l/L suffix)
} ParsedFloatKind;

/// Result of parsing a floating-point literal.
///
/// Contains the parsed value in the appropriate type based on the suffix,
/// along with the kind indicator to determine which union member is valid.
typedef struct ParsedFloat {
  /// The parsed value; \c kind selects the valid member.
  union {
    /// Value for PARSED_FLOAT
    host_float_t floatValue;
    /// Value for PARSED_DOUBLE
    host_double_t doubleValue;
    /// Value for PARSED_LDOUBLE
    host_ldouble_t ldoubleValue;
  } u;
  /// Which union member contains the value
  ParsedFloatKind kind;
} ParsedFloat;

/// Parse a C11 floating-point literal from source text.
///
/// The literal must be a complete C11 floating constant (C11 6.4.4.2): a decimal literal needs a
/// decimal point or an exponent, a hexadecimal literal needs a binary exponent (`0x1p3`, not
/// `0x8`), and at most one f/F/l/L suffix may follow. Anything else is reported as an error.
/// A value too large for its type (`1e999`, `1e39f`, `0x1p99999`) is a warning
/// (WARN_LITERAL_RANGE) and becomes the infinity of the type. A value too small for its type is
/// rounded: to a subnormal value silently, to zero with a WARN_LITERAL_RANGE warning.
///
/// The value is rounded to nearest. It does not depend on the locale of the process or the
/// calling thread, nor on the calling thread's floating-point environment; the rounding mode and
/// exception flags are left as they were.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param range Source range containing exactly the floating-point literal
/// \param pf Receives the parsed value; on error it is set to the double 0.0. Must not be NULL.
/// \return true if parsing succeeded (perhaps with a warning), false if an error was reported
///
/// \note A future enhancement would be to compute the value with a custom implementation instead
///       of the host C library, for better cross-platform consistency.
bool ParseHostFloat_parse(SourceMgr *sm, SMRange range, ParsedFloat *pf);

/// Check the form of a C11 floating-point literal, as ParseHostFloat_parse() does, without
/// computing its value: a literal whose value is out of the range of its type in the host's
/// format is not diagnosed. Use it for a type whose format on the target differs from the host's.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param range Source range containing exactly the floating-point literal
/// \param kind Receives the type of the literal, given by its suffix; on error PARSED_DOUBLE.
///   Must not be NULL.
/// \return true if the literal is well formed, false if an error was reported
bool ParseHostFloat_validate(SourceMgr *sm, SMRange range, ParsedFloatKind *kind);

#endif // PARSEHOSTFLOAT_H
