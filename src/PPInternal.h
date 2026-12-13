#ifndef PP_INTERNAL_H
#define PP_INTERNAL_H

/// \file PPInternal.h
/// Private declarations shared by the files of the preprocessor: PP.c (the token source and
/// the public API), PPDirective.c (directives), PPExpand.c (macro expansion) and PPBuffers.c
/// (the buffers the preprocessor writes).
///
/// Tokens come from a stack of contexts. Each context holds a sequence of tokens: the result of
/// a macro expansion, an argument being pre-expanded, or tokens pushed back after looking for
/// the '(' of a function-like macro invocation. When the stack is empty, tokens come from the
/// lexer through PP_readSource(), which executes the directives.

#include "PP.h"

/// A macro definition.
typedef struct PPMacro {
  /// The macro name.
  UniqString *name;
  /// Location of the macro name in its definition.
  SMLoc nameLoc;
  /// True for a function-like macro.
  bool funcLike;
  /// True if the parameter list ends with '...'. The variadic parameter, __VA_ARGS__, comes
  /// after the \c paramCount named ones.
  bool variadic;
  /// True while a context holding an expansion of this macro is on the context stack: the
  /// macro must not be expanded again (C11 6.10.3.4p2).
  bool disabled;
  /// Number of named parameters (not counting '...').
  size_t paramCount;
  /// Index of the first parameter name in PP::paramNames_.
  size_t paramStart;
  /// Index of the first token of the replacement list in PP::replacements_. In the replacement
  /// list, white space is a single TOK_WHITESPACE token (never first or last), a parameter is
  /// TOK_PP_MACRO_PARAM, __VA_ARGS__ is TOK_PP_MACRO_VA_ARGS (both with Token::u.ppParamIndex
  /// set; __VA_ARGS__ has index \c paramCount) and the ## operator is TOK_PP_POUNDPOUND.
  size_t replStart;
  /// Index just past the last token of the replacement list in PP::replacements_.
  size_t replEnd;
} PPMacro;

/// A context of the expansion stack.
typedef struct PPContext {
  /// The next outer context, or NULL.
  struct PPContext *parent;
  /// The macro whose expansion this is, disabled while the context is on the stack, or NULL.
  PPMacro *macro;
  /// If true, the end of the context is the end of the input: reading past it returns TOK_EOF
  /// instead of continuing in the outer context. Used to pre-expand an argument in isolation.
  bool barrier;
  /// Index of the next token to return.
  size_t cur;
  /// vector<Token>: the tokens.
  VarSizeVector tokens;
  /// Inline storage for \c tokens.
  Token inlineTokens_[8];
} PPContext;

/// Read the next token of the source buffer, executing the directives and skipping blank lines
/// on the way. White space at the start of a line is returned only if the line produces tokens.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param stopAtDirective If true and a directive comes next, do not execute it yet: return
///   TOK_EOF instead and execute it on the next call. Used when looking for the '(' of a macro
///   invocation, which cannot be found past a directive.
/// \return the token, valid until the next call.
const Token *PP_readSource(PP *pp, bool stopAtDirective);

/// Reserve a line of up to \p maxLen bytes and its new-line in the buffer \p lb fills, adding a
/// new buffer to the SourceMgr if the current one has no room for it. The line is the last
/// physical line of the buffer (lb->buf on return) until PP_endLine() ends it.
///
/// \param pp The preprocessor (must not be NULL).
/// \param lb The line buffer (must not be NULL).
/// \param maxLen The largest length of the line, not counting its new-line.
/// \return where to write it.
char *PP_beginLine(PP *pp, PPLineBuffer *lb, size_t maxLen);

/// End the line begun with PP_beginLine() after \p len bytes (at most the reserved ones): write
/// its new-line and start the next physical line after it.
///
/// \param lb The line buffer (must not be NULL).
/// \param len The length of the line, not counting its new-line.
void PP_endLine(PPLineBuffer *lb, size_t len);

/// Copy \p len bytes of \p text to a new line of a "<scratch space>" buffer of the SourceMgr
/// (PP::scratch_.buf on return), so that a token can be spelled there, and record \p operatorLoc
/// as the operator location of the line (see SourceBuffer_addOperatorLoc()). The texts share
/// large buffers, one per line; a new buffer is added to the SourceMgr when the current one is
/// full.
///
/// \param pp The preprocessor (must not be NULL).
/// \param text The text (must not be NULL). It must not contain a new-line.
/// \param len Its length in bytes (must not be 0).
/// \param operatorLoc The location of the operator in a macro definition that made the text:
///   the # of a stringified argument, the ## of a pasted text; NULL for a text no operator made.
/// \return the location of the copy, the start of a physical line of PP::scratch_.buf. A new-line
///   follows it.
SMLoc PP_addScratchText(PP *pp, const char *text, size_t len, SMLoc operatorLoc);

/// Write the expansion line of \p toks to an expansion buffer and point their ranges into it: the
/// spellings of the tokens in order (white space as spaces, as many as it has bytes before its
/// first new-line or carriage return, at least one), then a new-line. A token that continues the
/// origin entry of the token before it is written right after it, or after a filler space when its
/// origin is one byte past the address the entry gives the write position; any other is written
/// after a separator space. The filler is inside the entry's length, the separator is not. The
/// buffer records an expansion of \p macro invoked at the macro name \p name, and the
/// origin entries of the tokens. TOKEN_FLAG_PP_ARGUMENT marks the argument tokens; it is cleared on
/// every token.
///
/// \param pp The preprocessor (must not be NULL).
/// \param macro The macro that was expanded (must not be NULL).
/// \param name The macro name token of the invocation (must not be NULL).
/// \param toks vector<Token>: the tokens of the expansion (not empty, without placemarkers).
/// \return false if the line would be longer than PP::expansionLineLimit_: the error is
///   reported at \p name and \p toks is emptied.
bool PP_writeExpansionLine(PP *pp, const PPMacro *macro, const Token *name, VarSizeVector *toks);

/// For tests: set the largest length of an expansion line, not counting its new-line.
///
/// \param pp The preprocessor (must not be NULL).
/// \param limit The limit, less than SOURCEBUFFER_MAX_EXPANSION_SIZE.
void PP_setExpansionLineLimit(PP *pp, size_t limit);

/// Warn about a use of __VA_ARGS__ outside the replacement list of a variadic macro (C11
/// 6.10.3p5).
///
/// \param pp The preprocessor (must not be NULL).
/// \param loc The location of the identifier.
void PP_warnVaArgs(PP *pp, SMLoc loc);

/// Execute a directive. The current token of the lexer must be the '#' starting it. On return
/// the current token of the lexer is the TOK_EOL (or TOK_EOF) ending the directive.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
void PP_processDirective(PP *pp);

/// \param pp The preprocessor (must not be NULL).
/// \param name An identifier.
/// \return the definition of the macro \p name, or NULL if it is not defined.
PPMacro *PP_findMacro(PP *pp, UniqString *name);

/// Read the next token from the context stack (or the source when it is empty) and macro-expand
/// it: expansions are pushed as contexts and rescanned, until a token that is not expanded comes
/// up. An identifier naming a disabled macro is returned painted (TOKEN_FLAG_MACRO_PAINTED).
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param out Receives the token (must not be NULL).
void PP_expandNext(PP *pp, Token *out);

/// Pop every context of the expansion stack, enabling their macros again.
///
/// \param pp The preprocessor (must not be NULL).
void PP_popAllContexts(PP *pp);

#endif // PP_INTERNAL_H
