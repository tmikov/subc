#ifndef PPLEX_H
#define PPLEX_H

/// \file PPLex.h
/// Preprocessor lexer for C-lile languages.

#include "BumpAlloc.h"
#include "SourceMgr.h"
#include "VarSizeVector.h"

typedef enum TokenKind {
  TOK_EOF,
  TOK_IDENT,
  TOK_NUMBER,
  TOK_CHAR_CONST,
  TOK_STRING,
  TOK_DIV,
  TOK_DOT,
  TOK_DOTDOTDOT,
  TOK_EOL,
  TOK_WHITESPACE,
} TokenKind;

typedef struct Token {
  TokenKind kind;
  SMRange range;
  bool error;
  bool hasEscapes;
} Token;

typedef struct PPLexBuffer {
  SourceBuffer *sb;
  size_t lastPhysLineNo;
  size_t physLineNo;
  const char *curChar;
} PPLexBuffer;

struct PPLex {
  BumpAlloc *alloc;
  SourceMgr *sm;

  VarSizeVector bufferStack;

  Token tok;

  PPLexBuffer buf;
};
typedef struct PPLex PPLex;

void PPLex_init(PPLex *plex, BumpAlloc *alloc, SourceMgr *sm, SourceBuffer *sb);
void PPLex_done(PPLex *plex);
void PPLex_next(PPLex *plex);

#endif // PPLEX_H
