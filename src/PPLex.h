#ifndef PPLEX_H
#define PPLEX_H

/// \file PPLex.h
/// Preprocessor lexer for C-like languages.
///
/// This module implements a C99 preprocessor lexer that tokenizes source code
/// into preprocessing tokens. It handles line continuation, comments, identifiers,
/// numbers, character/string constants, and all C99 punctuators including digraphs.

#include "BumpAlloc.h"
#include "SourceMgr.h"
#include "StringTable.h"
#include "VarSizeVector.h"

#include <stdbool.h>

/// Token kinds recognized by the preprocessor lexer.
typedef enum TokenKind {
  // Pre-processor only tokens.
  TOK_WHITESPACE,
  TOK_EOL,
  TOK_LAST_PP = TOK_EOL,
  // Pre-processor only tokens end.

  TOK_EOF,
  TOK_IDENT,
  TOK_NUMBER,
  TOK_CHAR_CONST,
  TOK_STRING,
  TOK_HEADER_NAME,
  TOK_Q_HEADER_NAME,

  // Punctuators.
  TOK_POUND,
  TOK_FIRST_PUNCT = TOK_POUND,
  TOK_DIV,
  TOK_DOT,
  TOK_DOTDOTDOT,
  TOK_LBRACKET,
  TOK_RBRACKET,
  TOK_LPAREN,
  TOK_RPAREN,
  TOK_LBRACE,
  TOK_RBRACE,
  TOK_ARROW,
  TOK_PLUSPLUS,
  TOK_MINUSMINUS,
  TOK_AMP,
  TOK_STAR,
  TOK_PLUS,
  TOK_MINUS,
  TOK_TILDE,
  TOK_BANG,
  TOK_PERCENT,
  TOK_LTLT,
  TOK_GTGT,
  TOK_LT,
  TOK_GT,
  TOK_LTEQ,
  TOK_GTEQ,
  TOK_EQEQ,
  TOK_BANGEQ,
  TOK_CARET,
  TOK_PIPE,
  TOK_AMPAMP,
  TOK_PIPEPIPE,
  TOK_QUESTION,
  TOK_COLON,
  TOK_SEMI,
  TOK_EQ,
  TOK_STAREQ,
  TOK_DIVEQ,
  TOK_PERCENTEQ,
  TOK_PLUSEQ,
  TOK_MINUSEQ,
  TOK_LTLTEQ,
  TOK_GTGTEQ,
  TOK_AMPEQ,
  TOK_CARETEQ,
  TOK_PIPEEQ,
  TOK_COMMA,
  TOK_POUNDPOUND,
} TokenKind;

enum TokenFlag {
  /// Set if an error was encountered while lexing this token.
  TOKEN_FLAG_ERROR = 1,
  /// Set if the token contains escape sequences (in strings/chars).
  TOKEN_FLAG_HAS_ESCAPE = 2,
  /// Set if '.', 'e', 'E', 'p', 'P' was encountered in a number constant.
  TOKEN_FLAG_FLOATING = 4,
};

/// Represents a preprocessor token with its location and attributes.
typedef struct Token {
  /// The kind of token (identifier, number, punctuator, etc.).
  TokenKind kind;
  /// A combination of TokenFlag bits.
  uint8_t flags;
  /// Source location range spanning from start to end of the token.
  SMRange range;
} Token;

typedef enum {
  PPLEX_SOURCE_BUFFER,
  PPLEX_CONCAT_BUFFER,
} PPLexBufferKind;

/// Represents the current lexing position within a source buffer.
typedef struct PPLexBuffer {
  /// The kind of buffer being lexed (source, concatenated, etc).
  PPLexBufferKind kind;

  /// The source buffer being lexed.
  SourceBuffer *sb;

  /// Current logical filename. Used when `#line` doesn't have a filename.
  UniqString *logicalFilename;

  /// Pointer to the current character being examined.
  const char *curChar;

  /// This is cache for the last physical line we looked up. We are caching its start and
  /// its index, so we can continue scanning from there.
  const char *cachedLineStart;
  size_t cachedLineIndex;
} PPLexBuffer;

/// Preprocessor lexer state and context.
struct PPLex {
  /// Allocator for temporary allocations during lexing.
  BumpAlloc *alloc;
  /// Source manager for error reporting and buffer management.
  SourceMgr *sm;

  /// Stack of buffers for handling line continuations and includes.
  VarSizeVector bufferStack;

  /// The current token that was just lexed.
  Token tok;

  /// The current buffer position and state.
  PPLexBuffer buf;

#ifndef NDEBUG
  int dbgNewLine;
#endif
};
typedef struct PPLex PPLex;

/// Initialize a preprocessor lexer with the given allocator and source buffer.
///
/// \param plex The lexer to initialize (must not be NULL).
/// \param alloc Bump allocator for temporary allocations during lexing.
/// \param sm Source manager for error reporting and buffer management.
void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm);

/// Clean up and release resources used by the preprocessor lexer.
///
/// \param plex The lexer to clean up (must not be NULL).
void PPLex_done(PPLex *plex);

/// Start lexing from the initial source buffer.
///
/// \param plex The lexer to initialize (must not be NULL).
/// \param sb Initial source buffer to begin lexing from.
void PPLex_startBuffer(PPLex *plex, SourceBuffer *sb);

/// Add a logical line mapping from a #line directive at the current physical line.
///
/// \param plex The preprocessor lexer (must not be NULL).
/// \param logicalLine Logical line number from #line directive (1-based)
/// \param logicalFilename Filename from #line directive (borrowed, not copied)
void PPLex_appendLogicalLineMapping(PPLex *plex, size_t logicalLine, UniqString *logicalFilename);

/// Advance to the next token in the input stream.
///
/// Updates plex->tok with the next token information. Sets tok.kind to
/// TOK_EOF when the end of input is reached. Handles line continuations,
/// comments, and all preprocessing tokens according to C99 rules.
///
/// \param plex The lexer to advance (must not be NULL).
void PPLex_next(PPLex *plex);

/// Move the scanning pointer past the next EOL or to EOF, if that is found first.
/// Used when errors are encountered by the preprocessor.
void PPLex_skipPastEOL(PPLex *plex);

/// Scan an include file name after #include directive.
///
/// This function should be called after the caller has parsed:
/// newline, #, optional whitespace, "include", optional whitespace.
/// It will attempt to parse either a <filename> or "filename" form.
/// Sets tok.kind to TOK_HEADER_NAME for <...> or TOK_Q_HEADER_NAME for "...".
///
/// \param plex The lexer to use for scanning (must not be NULL).
/// \return true if a valid header name was found, false on error.
bool PPLex_scanIncludeName(PPLex *plex);

#endif // PPLEX_H
