#ifndef PP_H
#define PP_H

#include "PPLex.h"
#include "StringTable.h"

struct PP {
  PPLex lex;
  /// String literals table for storing unique string constants.
  StringTable *st;
};
typedef struct PP PP;

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, SourceBuffer *sb, StringTable *st);
void PP_done(PP *pp);
bool PP_internStringLiteral(PP *pp, SMRange range, uint8_t tokFlags, const UniqString **out);
bool PP_scanLine(PP *pp);

#endif // PP_H
