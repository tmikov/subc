#ifndef PP_H
#define PP_H

#include "PPLex.h"
#include "StringTable.h"
#include "UintptrVoidTable.h"

typedef struct PPMacro {
  /// Whether it is function-like or object-like.
  bool funcLike;
  /// True if there is a variadic parameter (i.e. '...') after \c paramCount params.
  bool variadic;
  /// Location of the macro name in the macro definition.
  SMLoc nameLoc;
  /// Number of parameters in the macro.
  size_t paramCount;
  /// Start index in PP::allReplacements.
  size_t startReplIndex;
  /// End index in PP::allReplacements (exclusive).
  size_t endReplIndex;
} PPMacro;

struct PP {
  PPLex lex;
  /// String literals table for storing unique string constants.
  StringTable *st;

  /// All macros store their replacement lists here, remembering the start and end index.
  VarSizeVector allReplacements;

  /// Pool for macro definitions. Holds PPMacro structs.
  FixedSizePool macroPool;

  /// Map from a UniqString macro name, to a PPMacro (inside \c macroPool).
  UintptrVoidTable macroMap;

  /// Table for macro parameters. It is cleared for each macro declaration.
  UintptrVoidTable macroParams;

  /// If true, we have started a non-empty non-directive line.
  bool lineStarted;
  /// When we encounter whitespace at start of non-empty non-directive line, we save it here
  /// so it can be returned as a token first.
  Token tokenWhitespace;

#define PP_KW(name, str) UniqString *name;
#include "pp-kw.def"
};
typedef struct PP PP;

void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st);

void PP_done(PP *pp);

void PP_start(PP *pp, SourceBuffer *sb);
void PP_stop(PP *pp);
const Token *PP_next(PP *pp);

#endif // PP_H
