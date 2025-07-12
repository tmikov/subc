#ifndef PP_H
#define PP_H

#include "FixedSizePool.h"
#include "PPLex.h"
#include "StringTable.h"
#include "UintptrVoidTable.h"

typedef struct PPMacro {
  /// Whether it is function-like or object-like.
  bool funcLike;
  /// True if there is a variadic parameter (i.e. '...') after \c paramCount params.
  bool variadic;
  /// Set to true if this macro is currently being expanded, to prevent recursion.
  bool beingExpanded;
  /// Macro name.
  UniqString *name;
  /// Location of the macro name in the macro definition.
  SMLoc nameLoc;
  /// Number of parameters in the macro.
  size_t paramCount;
  /// Start index in PP::allReplacements.
  size_t startReplIndex;
  /// End index in PP::allReplacements (exclusive).
  size_t endReplIndex;
} PPMacro;

typedef enum {
  PP_FRAME_SOURCE,
  PP_FRAME_OBJ_MACRO,
  PP_FRAME_FUNC_MACRO,
  PP_FRAME_ARG,
} PPFrameKind;

// Frame for token provider
typedef struct PPExpansionFrame {
  PPFrameKind kind;
  struct PPExpansionFrame *parent;
  SMLoc invocationLoc;

  /// A copy of the current token can be stored here if we want to modify it before returning it.
  Token tokenCopy;

  union {
    struct {
      PPMacro *macro;
      // Last replacement token index in allReplacements vector.
      size_t endTokenIndex;
      // Cur replacement token index in allReplacements vector.
      size_t curTokenIndex;
    } obj;
    struct {
      PPMacro *macro;

      // Last replacement token tokens vector.
      size_t endTokenIndex;
      // Cur replacement token tokens vector.
      size_t curTokenIndex;

      /// vector<Token>: All argument tokens first unexpanded, followed by expanded, followed by
      /// the replacement list (with expanded arguments replaced).
      VarSizeVector tokens;
      Token _tokens_inlineStorage[8];

      /// vector<size_t>: For each arg, the index of its end token (exclusive) in \c argTokens.
      VarSizeVector args;
      size_t _args_inlineStorage[8];

      /// vector<size_t>: For each arg, the index of its end expanded token (exclusive) in
      /// \c argTokens.
      VarSizeVector expandedArgs;
      size_t _expandedArgs_inlineStorage[8];

      /// Index in argTokens of the first expanded token.
      size_t firstExpandedArgToken;

      /// Index in argTokens of the first replacement token (with arguments already expanded).
      size_t firstReplToken;
    } func;
    struct {
      // Which argument's token list are we expanding.
      size_t argIndex;
      /// The argument token list's end token index in the parent frame.
      size_t endTokenIndex;
      /// The current token index.
      size_t curTokenIndex;

      struct PPExpansionFrame *prevArgFrame;
    } arg;
  };
} PPExpansionFrame;

enum { PP_LOOKAHEAD_SIZE = 4 };

struct PP {
  PPLex lex;
  /// String literals table for storing unique string constants.
  StringTable *st;

  /// This is an internal-only field.
  const Token *curTok;

  PPExpansionFrame *curFrame_;
  PPExpansionFrame *curArgFrame_;
  /// The outermost macro expansion frame, if any.
  PPExpansionFrame *outerMacroFrame_;
  /// The invocation loc of the outermost macro being expanded at the moment or NULL.
  SMLoc outerMacroInvocation_;

  /// Stack of expansion frames.
  FixedSizePool framePool_;

  /// All macros store their replacement lists here, remembering the start and end index.
  VarSizeVector allReplacements_;

  /// Pool for macro definitions. Holds PPMacro structs.
  FixedSizePool macroPool_;

  /// Map from a UniqString macro name, to a PPMacro (inside \c macroPool).
  UintptrVoidTable macroMap_;

  /// Table for macro parameters. It is cleared for each macro declaration.
  UintptrVoidTable macroParams_;

  /// If true, we have started a non-empty non-directive line.
  bool lineStarted_;

  /// Lookahead fifo head.
  unsigned laHead;
  /// Lookahead fifo count.
  unsigned laCount;
  /// Lookahead tokens.
  Token laBuf[PP_LOOKAHEAD_SIZE];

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
