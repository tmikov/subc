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
/// A literal is parsed into a host type of exactly the target's format of its type (see
/// ParseHostFloat_parseAs()), once, so that its value is rounded once. Errors and the warnings
/// of a value out of range, with Clang's texts, are reported through SourceMgr.

#include "HostTypes.h"
#include "SourceMgr.h"
#include "Target.h"

/// Kinds of parsed floating-point values: the host floating types.
///
/// The type of a literal, given by its suffix, or the host type a literal is parsed into (see
/// ParseHostFloat_parseAs()):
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

/// Parse a C11 floating-point literal from source text into a given host type, whatever its
/// suffix, naming a given C type in the warnings. The caller picks the host type of exactly the
/// target's format of the literal's type (see ConstFloatHost_parsedKind()), so that the value
/// is rounded once: a `long double` literal of a target whose long double is binary64 (arm64
/// macOS) is parsed as a `double`, never as a wider host `long double` then rounded.
///
/// The literal must be a complete C11 floating constant (C11 6.4.4.2): a decimal literal needs a
/// decimal point or an exponent, a hexadecimal literal needs a binary exponent (`0x1p3`, not
/// `0x8`), and at most one f/F/l/L suffix may follow. Anything else is an error. A value too
/// large for the host type (`1e999` as a `double`) is a warning (WARN_LITERAL_RANGE), Clang's
/// `magnitude of floating-point constant too large for type 'double'; maximum is
/// 1.7976931348623157E+308`, and becomes the infinity of the type. A value too small is rounded:
/// to a subnormal value silently, to zero with the warning `magnitude of floating-point constant
/// too small for type 'double'; minimum is 4.9406564584124654E-324`. The limits are those of
/// the host type's format (see ParseHostFloat_rangeLimit()).
///
/// The value is rounded to nearest. It does not depend on the locale of the process or the
/// calling thread, nor on the calling thread's floating-point environment (rounding mode,
/// flush-to-zero, denormals-are-zero, traps; see FloatEnv.h), which is left as it was, flags
/// and `errno` included.
///
/// \param sm Source manager for error reporting; must not be NULL if \p report
/// \param range Source range containing exactly the floating-point literal
/// \param hostKind The host type to parse into, a type of exactly one of the four formats of
///   TargetFloatFormat on this host
/// \param typeName The name of the literal's type in the warnings (`long double`); may be NULL
///   if not \p report
/// \param report Whether to report anything: if false, neither errors nor warnings are reported
///   and \p sm is not used, for a literal already checked
/// \param pf Receives the parsed value, of kind \p hostKind; on error it is set to the double
///   0.0. Must not be NULL.
/// \return true if parsing succeeded (perhaps with a warning), false if the literal is malformed
bool ParseHostFloat_parseAs(
    SourceMgr *sm,
    SMRange range,
    ParsedFloatKind hostKind,
    const char *typeName,
    bool report,
    ParsedFloat *pf);

/// Parse a C11 floating-point literal into the host type its suffix names, as
/// ParseHostFloat_parseAs() does, reporting errors and warnings; the host type must be of one of
/// the four formats of TargetFloatFormat.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param range Source range containing exactly the floating-point literal
/// \param pf Receives the parsed value; on error it is set to the double 0.0. Must not be NULL.
/// \return true if parsing succeeded (perhaps with a warning), false if an error was reported
bool ParseHostFloat_parse(SourceMgr *sm, SMRange range, ParsedFloat *pf);

/// \param format A format.
/// \param largest Whether to give the largest finite value, else the smallest subnormal one.
/// \return the limit of \p format as Clang prints it in its literal-range warnings, with
///   `2 + precision * 59 / 196` significant digits: `1.7976931348623157E+308` and
///   `4.9406564584124654E-324` for binary64.
const char *ParseHostFloat_rangeLimit(TargetFloatFormat format, bool largest);

/// Check the form of a C11 floating-point literal, as ParseHostFloat_parse() does, without
/// computing its value: a literal whose value is out of the range of its type is not diagnosed.
/// Use it to learn the literal's type, and alone for a type whose format on the target this host
/// has no type of.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param range Source range containing exactly the floating-point literal
/// \param kind Receives the type of the literal, given by its suffix; on error PARSED_DOUBLE.
///   Must not be NULL.
/// \return true if the literal is well formed, false if an error was reported
bool ParseHostFloat_validate(SourceMgr *sm, SMRange range, ParsedFloatKind *kind);

#endif // PARSEHOSTFLOAT_H
