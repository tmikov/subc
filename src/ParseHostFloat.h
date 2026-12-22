#ifndef PARSEHOSTFLOAT_H
#define PARSEHOSTFLOAT_H

/// \file ParseHostFloat.h
/// Parsing of C11 floating-point literals.
///
/// This module parses C11 floating constants (C11 6.4.4.2) from source text:
/// - Decimal: digits with a decimal point and/or an exponent (e/E, optional sign, digits)
/// - Hexadecimal: 0x/0X, hex digits with an optional point, and a mandatory binary exponent
///   (p/P, optional sign, decimal digits)
/// - An optional suffix: f/F for float, l/L for long double, f16/F16 for _Float16
///
/// A literal is parsed into the target's format of its type (see ParseHostFloat_parseAs()),
/// once, so that its value is rounded once: a hexadecimal literal exactly, in integer code, for
/// every format; a decimal literal by the C library, in the host type of exactly that format,
/// where this host has one, and a decimal `_Float16` literal through binary32 with an exact
/// check of the binary16 midpoints (see ParseHostFloat_parseAs()). Errors and the warnings of a
/// value out of range, with Clang's texts, are reported through SourceMgr.
///
/// A hexadecimal literal's value is exact however many digits it has. Clang 18 clamps its
/// exponent, adjusted by the digits after the point, to +-32767, so for a literal of thousands of
/// digits whose exponent makes up for them it gives an infinity or zero with a warning where subc
/// gives the value: `0x.` with 10000 zeros and `1p40000` is 0.0625 here, infinity for Clang.

#include "ConstValue.h"
#include "SourceMgr.h"
#include "Target.h"

/// The types of floating literals, given by their suffix:
/// - No suffix: double
/// - f/F suffix: float
/// - l/L suffix: long double
/// - f16/F16 suffix: _Float16
typedef enum ParsedFloatKind {
  PARSED_FLOAT, ///< float literal (f/F suffix)
  PARSED_DOUBLE, ///< double literal (no suffix)
  PARSED_LDOUBLE, ///< long double literal (l/L suffix)
  PARSED_FLOAT16, ///< _Float16 literal (f16/F16 suffix), which no host type converts
} ParsedFloatKind;

/// Parse a C11 floating-point literal from source text into a given format, whatever its
/// suffix, naming a given C type in the warnings. The caller gives the target's format of the
/// literal's type, so that the value is rounded once: a `long double` literal of a target whose
/// long double is binary64 (arm64 macOS) is parsed into binary64, never into a wider format
/// then rounded.
///
/// A hexadecimal literal is rounded exactly, in integer code, into any of the formats: its
/// value does not depend on the host. A decimal literal is converted by the C library in the
/// host type of exactly \p format; where this host has none (see ConstFloat_canFold()), its
/// value is of class CONST_FLOAT_UNKNOWN and its range is not checked. Into binary16 a decimal
/// literal is converted by the C library in binary32, then rounded once to binary16: binary32
/// holds every midpoint between two binary16 values exactly, so its rounding never carries the
/// value across one; when it gives a midpoint, the digits are compared with the midpoint's exact
/// decimal expansion to decide the direction (`1.00048828125000001f16` is 0x1.004p0, where
/// binary32 alone gives the midpoint 0x1.002p0 and a tie to 1). It is CONST_FLOAT_UNKNOWN where
/// this host has no binary32.
///
/// The literal must be a complete C11 floating constant (C11 6.4.4.2): a decimal literal needs a
/// decimal point or an exponent, a hexadecimal literal needs a binary exponent (`0x1p3`, not
/// `0x8`), and at most one f/F/l/L/f16/F16 suffix may follow. Anything else is an error. A value
/// too large for the format (`1e999` as a `double`) is a warning (WARN_LITERAL_RANGE), Clang's
/// `magnitude of floating-point constant too large for type 'double'; maximum is
/// 1.7976931348623157E+308`, and becomes the infinity of the format. A value too small is
/// rounded: to a subnormal value silently, to zero with the warning `magnitude of
/// floating-point constant too small for type 'double'; minimum is 4.9406564584124654E-324`.
/// The limits are those of \p format (see ParseHostFloat_rangeLimit()).
///
/// The value is rounded to nearest, ties to even. It does not depend on the locale of the
/// process or the calling thread, nor on the calling thread's floating-point environment
/// (rounding mode, flush-to-zero, denormals-are-zero, traps; see FloatEnv.h), which is left as
/// it was, flags and `errno` included.
///
/// \param sm Source manager for error reporting; must not be NULL if \p report
/// \param range Source range containing exactly the floating-point literal
/// \param format The format to parse into
/// \param typeName The name of the literal's type in the warnings (`long double`); may be NULL
///   if not \p report
/// \param report Whether to report anything: if false, neither errors nor warnings are reported
///   and \p sm is not used, for a literal already checked
/// \param out Receives the value, in \p format; on error +0. Must not be NULL.
/// \return true if parsing succeeded (perhaps with a warning), false if the literal is malformed
bool ParseHostFloat_parseAs(
    SourceMgr *sm,
    SMRange range,
    TargetFloatFormat format,
    const char *typeName,
    bool report,
    ConstFloat *out);

/// \param format A format.
/// \param largest Whether to give the largest finite value, else the smallest subnormal one.
/// \return the limit of \p format as Clang prints it in its literal-range warnings, with
///   `2 + precision * 59 / 196` significant digits: `1.7976931348623157E+308` and
///   `4.9406564584124654E-324` for binary64, `65504` and `5.9605E-8` for binary16.
const char *ParseHostFloat_rangeLimit(TargetFloatFormat format, bool largest);

/// Check the form of a C11 floating-point literal, as ParseHostFloat_parseAs() does, without
/// computing its value: a literal whose value is out of the range of its type is not diagnosed.
/// Use it to learn the literal's type.
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param range Source range containing exactly the floating-point literal
/// \param kind Receives the type of the literal, given by its suffix; on error PARSED_DOUBLE.
///   Must not be NULL.
/// \return true if the literal is well formed, false if an error was reported
bool ParseHostFloat_validate(SourceMgr *sm, SMRange range, ParsedFloatKind *kind);

#endif // PARSEHOSTFLOAT_H
