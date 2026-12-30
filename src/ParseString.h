#ifndef PARSESTRING_H
#define PARSESTRING_H

/// \file ParseString.h
/// Parse C string and character literals, converting escape sequences.
///
/// This module provides functionality to parse the contents of C string
/// and character literals, handling all C11 escape sequences including
/// simple escapes, octal, hexadecimal, and universal character names, and
/// the prefixes of C11 (`u8`, `L`, `u`, `U`).

#include "SourceBuffer.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "Target.h"

#include <stdbool.h>
#include <stddef.h>

/// The encoding of a string literal or character constant, from its prefix.
typedef enum LiteralEncoding {
  /// No prefix.
  LITERAL_ENCODING_ORDINARY,
  /// `u8` (string literals only).
  LITERAL_ENCODING_UTF8,
  /// `L`: wchar_t.
  LITERAL_ENCODING_WIDE,
  /// `u`: char16_t, UTF-16.
  LITERAL_ENCODING_UTF16,
  /// `U`: char32_t, UTF-32.
  LITERAL_ENCODING_UTF32,
} LiteralEncoding;

/// \param range A whole literal token (must start with a prefix or a quote).
/// \param prefixLength Receives the number of characters before the opening quote (0, 1 or 2);
///   may be NULL.
/// \return the encoding its prefix names.
LiteralEncoding ParseString_getEncoding(SMRange range, size_t *prefixLength);

/// \param encoding An encoding.
/// \return the prefix that names it, empty for LITERAL_ENCODING_ORDINARY.
const char *ParseString_getPrefix(LiteralEncoding encoding);

/// \param encoding An encoding.
/// \param target The target, or NULL.
/// \return the size in bytes of a code unit of \p encoding on \p target: 1 for
///   LITERAL_ENCODING_ORDINARY and LITERAL_ENCODING_UTF8, the size of wchar_t, char16_t and
///   char32_t (Target::wcharType, Target::char16Type and Target::char32Type) for
///   LITERAL_ENCODING_WIDE, LITERAL_ENCODING_UTF16 and LITERAL_ENCODING_UTF32. Without a target
///   they are 4, 2 and 4.
unsigned ParseString_getUnitSize(LiteralEncoding encoding, const Target *target);

/// Parse a string or character literal, converting escape sequences to bytes.
///
/// It should only be invoked for tokens that are not already marked as having an error
/// (TOKEN_FLAG_ERROR), because that would cause double error reporting.
///
/// \p range covers the whole literal token, including its prefix and the quotes: it must not be
/// empty and must start with the opening quote (`"` or `'`, depending on \p isChar), possibly
/// after a prefix. The prefix only locates the quote: the literal is decoded in \p encoding, and
/// a prefix other than none must name \p encoding (an unprefixed piece of a concatenation is
/// decoded in the encoding of the whole). An unescaped closing quote, if present, must be the
/// last character of \p range. If the range ends without an unescaped closing quote (for example
/// `"abc\"`), the literal is reported as unterminated.
/// The contents between the quotes are decoded into \p output, which is cleared first, so
/// \p range must not point into the storage of \p output.
///
/// In LITERAL_ENCODING_UTF8 the literal is decoded as in LITERAL_ENCODING_ORDINARY, but its
/// source bytes must be valid UTF-8: the first invalid byte is reported (and still copied to
/// \p output).
///
/// Handles the following escape sequences:
/// - Simple: \' \" \? \\ \a \b \f \n \r \t \v
/// - Octal: \nnn (up to 3 octal digits); a value above 0xFF is an error
/// - Hexadecimal: \xhh... (all following hex digits); a value above 0xFF is an error
/// - Universal character names: \uhhhh and \Uhhhhhhhh (converted to UTF-8). Naming a character
///   below 0xA0 other than `$` (0x24), `@` (0x40) and the grave accent (0x60), a surrogate
///   (0xD800-0xDFFF) or a value above 0x10FFFF is an error (C11 6.4.3p2).
///
/// Each escape error is reported at its backslash, with a range over the escape sequence. Only
/// the first error in a literal is reported. After an error, \p output still contains a
/// best-effort decoding: out-of-range octal and hexadecimal escapes are clamped to 0xFF, while
/// the other invalid escapes (including universal character names) produce no bytes.
///
/// An empty character constant is an error. Character constants with more than one byte are not
/// diagnosed; the caller decides what to do with them.
///
/// \param sm the source manager used for error reporting; must not be NULL
/// \param range the source range of the whole literal, including the quotes
/// \param isChar true if parsing a character constant, false for a string literal
/// \param encoding the encoding to decode into: LITERAL_ENCODING_ORDINARY or
///   LITERAL_ENCODING_UTF8 (the others are decoded by ParseString_parseWideLiteral())
/// \param output the initialized StringBuffer that receives the decoded bytes; must not be NULL
/// \return true if parsing succeeded, false if an error was reported
bool ParseString_parseLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    StringBuffer *output);

/// Decode an ordinary character constant (one without a prefix) with ParseString_parseLiteral()
/// and count its characters: an escape sequence is one character, and so is a source character
/// of several UTF-8 bytes. After the errors of the decoder, these are reported, located at the
/// start of \p range and highlighting it:
/// - the error `character too large for enclosing character literal type` if a character needs
///   more than one byte (`'é'`, `'\u00e9'`); nothing else is reported then;
/// - the warning `multi-character character constant` (WARN_MULTICHAR) for two, three, or more
///   than four characters (not for exactly four);
/// - and the warning `character constant too long for its type` (WARN_MULTICHAR) after it for
///   more than four.
///
/// What the characters are worth is the caller's business: `#if` and the compiler proper differ.
///
/// \param sm The source manager used for error reporting; must not be NULL.
/// \param range The whole constant, including the quotes, without a prefix; it must not have been
///   marked TOKEN_FLAG_ERROR by the lexer.
/// \param unusable Set to true if the constant has an error after which Clang makes nothing of it:
///   any but `\x` without digits, an octal escape out of range and an unknown escape sequence.
///   NULL if the caller does not ask.
/// \param bytes Receives the decoded bytes (initialized; cleared first); on success, one byte per
///   character. \p range must not point into its storage.
/// \param chars Receives the number of characters on success; must not be NULL.
/// \return true on success, false if an error was reported.
bool ParseString_parseCharConstant(
    SourceMgr *sm,
    SMRange range,
    bool *unusable,
    StringBuffer *bytes,
    size_t *chars);

/// Decode a string literal or character constant into the code units of \p encoding:
/// LITERAL_ENCODING_WIDE, LITERAL_ENCODING_UTF16 or LITERAL_ENCODING_UTF32.
///
/// \p sm, \p range and \p isChar are as for ParseString_parseLiteral(), and so is the prefix of
/// \p range: none, or the one that names \p encoding. The source characters between the quotes
/// are UTF-8, and each code point is encoded in the code units of the encoding: one unit if
/// \p unitSize is 4, UTF-16 (a surrogate pair beyond U+FFFF) if it is 2.
/// A universal character name gives a code point, encoded the same way, with the checks of
/// ParseString_parseLiteral(). An octal or hexadecimal escape gives one code unit directly (so
/// `u"\xD800"` is valid); a value too large for the unit is an error and is clamped to the
/// largest unit. Source bytes that are not valid UTF-8 are an error, reported at the first
/// invalid byte in a string literal and at the start of the token in a character constant; they
/// produce no unit.
///
/// A character constant must have exactly one character (a source character or an escape
/// sequence) that fits in one code unit. Only the first error of a literal is reported, in the
/// order of Clang: a character that needs a surrogate pair is reported when it is decoded if it
/// is a universal character name, and at the end of its run of source characters (up to the next
/// escape sequence) if it is a source character, so that an invalid byte anywhere in the run is
/// reported instead; more than one character is reported after the whole literal has been
/// decoded. Both are reported at the start of the token.
///
/// \param encoding The encoding to decode into.
/// \param unitSize The size of a code unit of \p encoding in bytes (see
///   ParseString_getUnitSize()): 2 for UTF-16, 4 for UTF-32, the target's sizeof(wchar_t) for
///   wide (2 or 4).
/// \param unusable As for ParseString_parseCharConstant(); of a string literal, set to true after
///   the errors ParseString_parsePiece() lists for its \c groupError.
/// \param units Receives the code units, each stored as one uint32_t in host byte order (the
///   buffer's length is 4 times their number); cleared first.
/// \return false if an error was reported (units then holds a best-effort decoding, as for
///   ParseString_parseLiteral()).
bool ParseString_parseWideLiteral(
    SourceMgr *sm,
    SMRange range,
    bool isChar,
    LiteralEncoding encoding,
    unsigned unitSize,
    bool *unusable,
    StringBuffer *units);

/// Decode one piece of a string literal of several pieces (C11 6.4.5p5) in the encoding of the
/// whole, with ParseString_parseLiteral() or ParseString_parseWideLiteral(), keeping across the
/// pieces the state by which Clang decides which errors to report. Clang reports an out-of-range
/// hex escape only if the string has had none of these errors before, in an earlier piece or
/// earlier in the same one: an out-of-range hex escape, an invalid universal character name
/// (incomplete, naming a character below 0xA0 other than `$`, `@` and the grave accent, a
/// surrogate or a value above 0x10FFFF), a source byte that is not valid UTF-8, or prefixes that
/// cannot be joined. Every other error is reported whatever came before (`\x` without digits, an
/// out-of-range octal escape, an unknown escape sequence), and does not stop a later
/// out-of-range hex escape from being reported. Only the first error of the piece is reported,
/// as for the other decoders.
///
/// \param sm The source manager used for error reporting; must not be NULL.
/// \param range The piece, as for ParseString_parseLiteral(); a string literal.
/// \param encoding The encoding of the whole string; a prefix of \p range must name it.
/// \param unitSize The size of a code unit of \p encoding (see ParseString_getUnitSize()).
/// \param groupError Whether the string has had one of the errors above (must not be NULL):
///   false before the first piece, or true if its prefixes cannot be joined; set when the piece
///   has one.
/// \param out Receives the bytes or the code units, as the decoder of \p encoding gives them;
///   cleared first.
/// \return false if the piece has an error, reported or not.
bool ParseString_parsePiece(
    SourceMgr *sm,
    SMRange range,
    LiteralEncoding encoding,
    unsigned unitSize,
    bool *groupError,
    StringBuffer *out);

#endif // PARSESTRING_H
