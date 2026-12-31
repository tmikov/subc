#ifndef PPLEX_H
#define PPLEX_H

/// \file PPLex.h
/// Preprocessing lexer: translation phases 1-3 of C11 (5.1.1.2).
///
/// PPLex decomposes a source buffer into preprocessing tokens (C11 6.4): identifiers, pp-numbers,
/// character constants, string literals, punctuators (including the digraphs), header names (on
/// request, see PPLex_scanIncludeName()) and single "other" characters. White space and comments
/// are returned as TOK_WHITESPACE tokens and new-lines as TOK_EOL tokens, because the
/// preprocessor needs them.
///
/// Phase 1: source bytes are used as they are (UTF-8 passes through). A new-line is '\\n'; a
/// carriage return is white space, so CR LF line endings work. Trigraphs are not supported: as
/// with GCC's default, "??=" and the other trigraph sequences are left alone. A UTF-8 byte-order
/// mark (the bytes EF BB BF) at the very start of a buffer started with PPLex_startBuffer() is
/// skipped: it produces no token, but columns still count bytes from the start of the line, so
/// a token right after it is at column 4. Anywhere else the mark is a TOK_OTHER token.
///
/// Phase 2: a backslash immediately followed by a new-line (or by CR LF, or at the end of the
/// buffer) is deleted, splicing physical lines. The lexer copies each group of spliced physical
/// lines into a new SourceBuffer (a "continuation buffer", ending with a new-line, registered
/// with the SourceMgr and based at the first of the lines, see SourceBuffer_setBaseLocation())
/// and lexes that instead, so token ranges are contiguous. The continuation buffer records where
/// each physical line starts in it, so a diagnostic shows the part of the joined text that came
/// from the physical line of its location, with that line's number, and the column in that part.
/// Splices are found everywhere, including inside block comments.
///
/// Phase 3: each run of white space and comments becomes one TOK_WHITESPACE token; a block
/// comment may span lines and does not produce TOK_EOL tokens. A NUL character that is not the
/// end of the buffer is ignored as white space with a warning. Every
/// non-white-space character that cannot start another pp-token becomes a TOK_OTHER token (a
/// UTF-8 sequence counts as one character). Universal character names in identifiers are not
/// supported yet.
///
/// An encoding prefix of C11 immediately followed by a quote is part of the literal: `u8`, `u`,
/// `U` or `L` followed by '"' starts a TOK_STRING, and `u`, `U` or `L` followed by '\'' a
/// TOK_CHAR_CONST. C11 has no `u8` character constant: `u8'a'` is the identifier `u8` and the
/// character constant `'a'`. Anything else (`U8"a"`, a prefix followed by white space) is an
/// identifier followed by whatever follows it.
///
/// The lexer works on one buffer at a time, but a buffer can be suspended between two tokens
/// (PPLex_suspendBuffer()), another one lexed, and the first resumed where it was
/// (PPLex_resumeBuffer()); the preprocessor does so for an included file. The saved position
/// (PPLexPosition) holds the whole state of the buffer: the position in it and, while a
/// continuation buffer is being lexed, the position in the source buffer to return to after it.

#include "BumpAlloc.h"
#include "SourceMgr.h"
#include "StringTable.h"

#include <assert.h>
#include <stdbool.h>

/// Token kinds recognized by the preprocessor lexer.
typedef enum TokenKind {
#define DEF_TOKEN(name) TOK_##name,
#include "TokenKinds.def"

  /// Number of token kinds (not a token kind).
  TOK_NUM_KINDS
} TokenKind;

/// \param kind A token kind (must be less than TOK_NUM_KINDS)
/// \return the name of \p kind, e.g. "IDENT" for TOK_IDENT.
const char *TokenKind_str(TokenKind kind);

/// Bits of Token::flags.
enum TokenFlag {
  /// Set if an error was found while lexing this token; a quiet lexer (PPLex_setQuiet()) does not
  /// report it, nor does a lexer with quiet literals (PPLex_setQuietLiterals()) if the token is
  /// a malformed character constant or string literal.
  TOKEN_FLAG_ERROR = 1,
  /// Set if a string literal or character constant contains a backslash (an escape sequence).
  TOKEN_FLAG_HAS_ESCAPE = 2,
  /// Set on a TOK_NUMBER that has the form of a floating constant: it contains '.', or an
  /// exponent letter ('e' or 'E' if it is decimal, 'p' or 'P' if it starts with "0x" or "0X").
  /// The constant may still be invalid.
  TOKEN_FLAG_FLOATING = 4,
  /// Reserved for the preprocessor, never set by the lexer: marks an identifier that must not
  /// be macro-expanded again ("painted blue", C11 6.10.3.4p2).
  TOKEN_FLAG_MACRO_PAINTED = 8,
  /// Reserved for the preprocessor, never set on a token it returns: marks a token copied from a
  /// macro argument while an expansion is being built.
  TOKEN_FLAG_PP_ARGUMENT = 16,
  /// Reserved for the preprocessor, never set by the lexer: marks a token of the source, not of an
  /// expansion, right after the invocation of a macro that expands to nothing, on the same line or
  /// not, unless a directive or a `_Pragma` is in between. As Clang's Token::LeadingEmptyMacro:
  /// if what the macro expands to is not empty but expands to nothing in turn, it does not count.
  /// Unlike there, the name of a function-like macro without a `(` after it is not marked.
  TOKEN_FLAG_AFTER_EMPTY_MACRO = 32,
};

/// A preprocessing token with its location and attributes.
typedef struct Token {
  /// The kind of token (identifier, number, punctuator, etc.).
  TokenKind kind;
  /// A combination of TokenFlag bits.
  uint8_t flags;
  /// The text of the token: [start, end) in a source or continuation buffer. A TOK_EOL token
  /// covers the new-line, a TOK_EOF token is empty at the end of the buffer. A TOK_WHITESPACE
  /// token that continues into another buffer (a block comment followed by spliced lines) covers
  /// only its part in the buffer where it starts. A token returned by the preprocessor may
  /// instead be spelled in a buffer the preprocessor writes: a "<scratch space>" buffer for a
  /// token created by # or ##, or a "<macro expansion>" buffer for a token of a macro expansion
  /// (see PP.h).
  SMRange range;

  union {
    /// The identifier of a TOK_IDENT token (NULL for the other kinds made by the lexer).
    UniqString *ident;
    /// Set by the preprocessor: the parameter index of a TOK_PP_MACRO_PARAM or
    /// TOK_PP_MACRO_VA_ARGS token.
    size_t ppParamIndex;
  } u;
} Token;

/// The kind of buffer a PPLexBuffer lexes.
typedef enum {
  /// A buffer given to PPLex_startBuffer().
  PPLEX_SOURCE_BUFFER,
  /// A continuation buffer: a copy of one group of spliced lines of the source buffer.
  PPLEX_CONCAT_BUFFER,
} PPLexBufferKind;

/// The lexing position within a buffer. Private to PPLex.
typedef struct PPLexBuffer {
  /// The kind of buffer being lexed.
  PPLexBufferKind kind;

  /// The buffer being lexed.
  SourceBuffer *sb;

  /// Source buffers only: the file name of the last #line directive that had one, or NULL. Used
  /// when a #line directive has no file name.
  UniqString *logicalFilename;

  /// The next character to lex.
  const char *curChar;

  /// Cache of the last physical line looked up: its start and its index, so the next lookup
  /// can continue scanning from there.
  const char *cachedLineStart;
  /// The index of the line starting at \c cachedLineStart.
  size_t cachedLineIndex;
} PPLexBuffer;

/// The whole lexing position of a buffer, saved by PPLex_suspendBuffer() and restored by
/// PPLex_resumeBuffer(). Private to PPLex.
typedef struct PPLexPosition {
  /// The current buffer position.
  PPLexBuffer buf;
  /// The saved position in the source buffer while \c buf is a continuation buffer.
  PPLexBuffer savedSource;
} PPLexPosition;

/// Preprocessing lexer state. The fields with a trailing underscore are private.
struct PPLex {
  /// Allocator for the text of continuation buffers.
  BumpAlloc *alloc_;
  /// Source manager for diagnostics and continuation buffers.
  SourceMgr *sm_;
  /// String table for identifiers.
  StringTable *identTable_;
  /// Whether diagnostics are suppressed (see PPLex_setQuiet()).
  bool quiet_;
  /// Whether the diagnostics about malformed character constants and string literals are
  /// suppressed (see PPLex_setQuietLiterals()).
  bool quietLiterals_;

  /// The position in the source buffer after the group of spliced lines, saved while their
  /// continuation buffer is lexed (only valid while \c buf_ is a PPLEX_CONCAT_BUFFER).
  /// Continuation buffers are not nested.
  PPLexBuffer savedSource_;

  /// The token that was just lexed. Read-only for users.
  Token tok;

  /// The current buffer position and state.
  PPLexBuffer buf_;
};
typedef struct PPLex PPLex;

/// Initialize a preprocessing lexer. It must be given a buffer with PPLex_startBuffer() before
/// it can lex.
///
/// \param plex The lexer to initialize (must not be NULL).
/// \param alloc Allocator for the text of continuation buffers (must not be NULL). The SourceMgr
///   keeps these buffers, so \p alloc must outlive the tokens and every use of their locations,
///   such as a diagnostic reported at one.
/// \param sm Source manager for diagnostics; continuation buffers are added to it (must not be
///   NULL).
/// \param identTable String table for identifiers (must not be NULL).
void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable);

/// Release the resources of the lexer. Calling it again is harmless.
///
/// \param plex The lexer (must not be NULL).
void PPLex_done(PPLex *plex);

/// \param plex The lexer (must not be NULL).
/// \return the source manager the lexer reports diagnostics to.
static inline SourceMgr *PPLex_getSourceMgr(const PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  return plex->sm_;
}

/// Start lexing a buffer from its beginning. No other buffer may be active. A UTF-8 byte-order
/// mark (EF BB BF) at the start of the buffer is skipped: it produces no token, not even white
/// space, also when the first line is spliced. The columns of the first line still count it.
///
/// \param plex The lexer (must not be NULL).
/// \param sb The buffer to lex (must not be NULL). It must have been added to the lexer's
///   SourceMgr (asserted), which owns it: the continuation buffers made from it are added to the
///   SourceMgr too and refer to it as their base, so it must live as long as they do.
void PPLex_startBuffer(PPLex *plex, SourceBuffer *sb);

/// Start lexing a buffer at the start of one of its physical lines instead of its beginning, as
/// if the lines before it did not exist. No other buffer may be active. The preprocessor uses it
/// to lex a line of a scratch buffer. Unlike PPLex_startBuffer(), it does not skip a byte-order
/// mark, even at the start of the buffer: the mark is a TOK_OTHER token.
///
/// \param plex The lexer (must not be NULL).
/// \param sb The buffer to lex (must not be NULL), with the same requirements as for
///   PPLex_startBuffer().
/// \param lineStart The start of a physical line of \p sb.
void PPLex_startBufferAt(PPLex *plex, SourceBuffer *sb, SMLoc lineStart);

/// Stop lexing the buffer started with PPLex_startBuffer() or PPLex_startBufferAt(). Another
/// buffer can be started afterwards.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
void PPLex_stopBuffer(PPLex *plex);

/// Save the whole position of the active buffer in \p pos and leave the lexer with no active
/// buffer, as after PPLex_stopBuffer(). Another buffer can then be started, and the saved one
/// resumed with PPLex_resumeBuffer() once that one is stopped. Call it between two tokens.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
/// \param pos Receives the position (must not be NULL).
void PPLex_suspendBuffer(PPLex *plex, PPLexPosition *pos);

/// Resume lexing a buffer at a position saved by PPLex_suspendBuffer(). No other buffer may be
/// active. The next PPLex_next() returns the token that would have followed when the position
/// was saved; plex->tok is TOK_INVALID until then.
///
/// \param plex The lexer (must not be NULL, with no active buffer).
/// \param pos The saved position (must not be NULL).
void PPLex_resumeBuffer(PPLex *plex, const PPLexPosition *pos);

/// Move to the end of the source buffer, leaving a continuation buffer if one is being lexed:
/// every further PPLex_next() returns TOK_EOF. The rest of the buffer is not lexed, so nothing
/// in it is reported.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
void PPLex_skipToEnd(PPLex *plex);

/// \param plex The lexer (must not be NULL, with an active buffer).
/// \return the next unread character of the current buffer, 0 at its end (or at a NUL character
///   in it). A spliced line is lexed from its continuation buffer, so the character is the one
///   after any splices.
static inline char PPLex_peekChar(const PPLex *plex) {
  assert(plex != NULL && "plex cannot be NULL");
  assert(plex->buf_.sb != NULL && "PPLex not started");
  return *plex->buf_.curChar;
}

/// Make the lexer quiet or not. A quiet lexer reports no diagnostic; a malformed token still
/// gets TOKEN_FLAG_ERROR. A new lexer is not quiet, and the setting stays across buffers.
///
/// \param plex The lexer (must not be NULL).
/// \param quiet Whether the lexer is quiet.
void PPLex_setQuiet(PPLex *plex, bool quiet);

/// Make the literals of the lexer quiet or not. A lexer with quiet literals does not report a
/// malformed character constant or string literal (an empty character constant, an unterminated
/// one, an unterminated escape sequence); the token still gets TOKEN_FLAG_ERROR. Every other
/// diagnostic is reported (unless the lexer is quiet, see PPLex_setQuiet()). A new lexer does not
/// have quiet literals, and the setting stays across buffers.
///
/// \param plex The lexer (must not be NULL).
/// \param quiet Whether the literals are quiet.
void PPLex_setQuietLiterals(PPLex *plex, bool quiet);

/// Add a logical line mapping for a #line directive. It must be called right after the
/// directive's TOK_EOL (or TOK_EOF) token: the line after the directive gets the logical line
/// number \p logicalLine, and the following lines are numbered consecutively. If the next line is
/// spliced, the mapping is still added to the source buffer, so it also covers the lines after
/// the splice.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
/// \param logicalLine Logical line number from the #line directive (1-based).
/// \param logicalFilename File name from the #line directive (borrowed, not copied), or NULL
///   to keep the file name of the previous #line directive, or the buffer's file name if there
///   was none (the mapping then has no file name if the buffer has none).
void PPLex_appendLogicalLineMapping(PPLex *plex, size_t logicalLine, UniqString *logicalFilename);

/// Lex the next preprocessing token into plex->tok. At the end of the buffer the token is
/// TOK_EOF, and every further call returns TOK_EOF again.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
void PPLex_next(PPLex *plex);

/// Skip the rest of the current line: lex tokens until TOK_EOL or TOK_EOF, which is left in
/// plex->tok. Used by the preprocessor to recover from errors in directives. The skipped text
/// is lexed normally (so comments spanning lines are skipped as a whole), and lexical errors in
/// it are reported.
///
/// \param plex The lexer (must not be NULL, with an active buffer). Its current token must be a
///   token of the line to skip, not the TOK_EOL or TOK_EOF that ends it: the whole next line
///   would be skipped.
void PPLex_skipPastEOL(PPLex *plex);

/// Skip the rest of the current line as text, without lexing it: nothing in it is a token, so a
/// quote or the start of a comment means nothing and nothing is reported. A backslash followed
/// by a new-line continues the line, as everywhere (C11 5.1.1.2p1 phase 2). Afterwards plex->tok
/// is the TOK_EOL that ends the line, or TOK_EOF at the end of the buffer, as after
/// PPLex_skipPastEOL().
///
/// \param plex The lexer (must not be NULL, with an active buffer). Its current token must be a
///   token of the line to skip, not the TOK_EOL or TOK_EOF that ends it: the whole next line
///   would be skipped.
void PPLex_skipLineAsText(PPLex *plex);

/// If white space or a comment starts at the current position (anything PPLex_next() makes part
/// of a TOK_WHITESPACE token: space, tab, vertical tab, form feed, carriage return, a NUL
/// character that is not the end of the buffer, a comment), lex the run of it into plex->tok as
/// PPLex_next() would. Otherwise leave the position and plex->tok unchanged. It never lexes a
/// token of another kind.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
/// \return true if a TOK_WHITESPACE token was lexed.
bool PPLex_skipWhitespace(PPLex *plex);

/// Lex a header name (C11 6.4.7) after `#include`: call it after lexing the `include` identifier
/// and any white space after it. On success plex->tok is TOK_HEADER_NAME for <...> or
/// TOK_Q_HEADER_NAME for "...", and its range includes the delimiters. On error an error is
/// reported and the token has TOKEN_FLAG_ERROR: if the next character is not '<' or '"', or there
/// is no closing delimiter on the line, the token ends at the character where the error was
/// found and lexing continues there (a missing '>' gets a note at the '<'); if the header name is
/// empty (<> or ""), which C11 does not allow, the token covers the delimiters and lexing continues
/// after them.
///
/// \param plex The lexer (must not be NULL, with an active buffer).
/// \return true if a valid header name was found, false on error.
bool PPLex_scanIncludeName(PPLex *plex);

#endif // PPLEX_H
