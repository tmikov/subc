#ifndef PARSEHOSTINT_H
#define PARSEHOSTINT_H

/// \file ParseHostInt.h
/// Parsing of C11 integer constants.
///
/// This module provides a function to parse integer constants from source text,
/// handling all standard integer formats including:
/// - Decimal integers
/// - Hexadecimal integers (0x/0X prefix)
/// - Octal integers (0 prefix)
/// - Binary integers (0b/0B prefix), a GNU extension that C23 adopted, accepted as Clang accepts
///   it in C11
/// - Integer suffixes (u/U for unsigned, l/L for long, ll/LL for long long)
///
/// The parser validates integer literals and reports errors through SourceMgr,
/// ensuring proper integration with the compiler's diagnostic system.

#include "HostTypes.h"
#include "SourceMgr.h"

/// Result of parsing an integer literal.
///
/// Contains the parsed integer value along with the radix and suffix information needed to
/// determine the C type of the constant (C11 6.4.4.1p5: decimal constants without a `u` suffix
/// only take signed types, while octal, hexadecimal and binary ones may also take unsigned types).
typedef struct ParsedInt {
  /// The parsed integer value
  hostmax_t value;
  /// The radix of the literal: 10 (decimal), 8 (octal), 16 (hexadecimal) or 2 (binary). A lone
  /// "0" is an octal constant. 0 only after a failed parse.
  uint8_t radix;
  /// true if unsigned suffix (u/U) was present
  bool u;
  /// Number of 'l' suffixes: 0 (none), 1 (long), 2 (long long)
  uint8_t lc;
} ParsedInt;

/// Parse an integer constant (C11 6.4.4.1) from source text.
///
/// Parses decimal, hexadecimal (0x/0X prefix), binary (0b/0B prefix) and octal (0 prefix)
/// integer literals with an
/// optional suffix: u/U, l/L, ll/LL (both letters in the same case), or a combination of u/U
/// with l/L or ll/LL in either order (ul, ull, lu, llu, ...).
///
/// Any value up to 2^64-1 (the maximum of hostmax_t) is accepted, whatever the radix and the
/// suffix; for example `18446744073709551615` succeeds. Choosing the C type of the constant, and
/// diagnosing a value that is too large for the type its suffix allows, is left to the caller,
/// which uses \c radix, \c u and \c lc of the result.
///
/// A binary prefix followed by a binary digit is Clang's extension warning
/// WARN_GNU_BINARY_LITERAL, `binary integer literals are a GNU extension`, at the start of the
/// constant (dropped by default, see WarningKind), whether or not the rest is well-formed.
///
/// These are reported as errors through \p sm:
/// - an empty range, a range that is only a suffix (`ul`), or one that doesn't start with a digit
/// - a hex or binary prefix without digits (`0x`, `0xu`, `0b`)
/// - a character that is not a digit of the radix (`12a`, `089`, `0x1g`, `0b12`), including an
///   invalid
///   or repeated suffix (`42lL`, `42uu`, `42lll`); the error highlights the literal up to and
///   including that character, unless it is a control byte (below 0x20), which is left out
/// - a value above 2^64-1, Clang's `integer literal is too large to be represented in any
///   integer type` (whatever the radix); the error highlights the literal up to and including
///   the first digit that doesn't fit
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param r Source range covering exactly the pp-number of the constant, without surrounding
///     whitespace or a preceding sign
/// \param pi Receives the parsed integer; zeroed on error. Must not be NULL.
/// \return true if parsing succeeded, false if an error was reported
bool ParseHostInt_parse(SourceMgr *sm, SMRange r, ParsedInt *pi);

/// Like ParseHostInt_parse(), except that a value above 2^64-1 is not an error: \p tooLarge is
/// set, nothing is reported for it, and the value of the result is its low 64 bits, as Clang
/// takes it after its error. The rest of the constant is still checked, so a constant that is
/// malformed after the digit where the value overflows (`18446744073709551616abc`) is reported
/// as malformed. Used where the caller reports the error itself, or where the value does not
/// matter (an unevaluated operand of a #if expression).
///
/// \param sm Source manager for error reporting; must not be NULL
/// \param r Source range covering exactly the pp-number of the constant
/// \param pi Receives the parsed integer; zeroed on error. Must not be NULL.
/// \param tooLarge Receives, on success, whether the value is above 2^64-1. Must not be NULL.
/// \return true if parsing succeeded, false if an error was reported
bool ParseHostInt_parseAllowTooLarge(SourceMgr *sm, SMRange r, ParsedInt *pi, bool *tooLarge);

#endif // PARSEHOSTINT_H