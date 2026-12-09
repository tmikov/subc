#ifndef PP_H
#define PP_H

/// \file PP.h
/// The preprocessor: translation phase 4 of C11 (5.1.1.2), on top of PPLex.
///
/// PP reads the preprocessing tokens of a source buffer, executes the preprocessing directives
/// and macro-expands the rest (C11 6.10.3), returning the resulting tokens one at a time from
/// PP_next().
///
/// Implemented: object-like and function-like macros with the # and ## operators and
/// __VA_ARGS__, #line and GNU line markers (`# 33 "file" 1 3`; the flags after the file name
/// are checked and ignored; unlike GCC, the line number must be at least 1 like that of #line,
/// so GCC's `# 0 "<built-in>"` markers are rejected). Not
/// implemented yet: #include, #undef, the conditional directives, #error and #pragma (reported as
/// invalid preprocessing directives), predefined macros, the `defined` operator and _Pragma.
///
/// The returned stream keeps white space: a TOK_WHITESPACE token stands for a run of white space
/// and comments, and a TOK_EOL token ends each source line that produced any tokens. Blank
/// lines and directive lines produce no tokens at all, and new-lines inside a macro invocation
/// are white space within it (C11 6.10.3p10).
///
/// Every token produced by a macro expansion has Token::macroInvocation set to the location of
/// the name of the outermost macro invocation in the source, while its range keeps its spelling
/// (in the source, in a macro definition, or, for a token created by # or ##, on its own line
/// of a "<scratch space>" buffer added to the SourceMgr). An identifier that must never be
/// macro-expanded again (C11 6.10.3.4p2) has TOKEN_FLAG_MACRO_PAINTED.
///
/// All fields of PP are private: use the functions below.

#include "FixedSizePool.h"
#include "PPLex.h"
#include "StringTable.h"
#include "UintptrVoidTable.h"

/// A context of the macro expansion stack. Private to the PP implementation (see PPInternal.h).
struct PPContext;

/// Preprocessor state. All fields are private.
struct PP {
  /// The lexer of the source buffer.
  PPLex lex_;
  /// A second lexer, used to re-lex the result of the ## operator.
  PPLex scratchLex_;
  /// Allocator for the text of scratch buffers.
  BumpAlloc *alloc_;
  /// String table for the file names of #line directives.
  StringTable *st_;
  /// The file name of the scratch buffers holding tokens created by # and ##.
  UniqString *scratchName_;
  /// The scratch buffer being filled: the text of each token is a line of it, and the part
  /// after the last line is filled with spaces.
  SourceBuffer *scratchBuf_;
  /// Where the next text goes in \c scratchBuf_: the start of its last physical line, or its
  /// end when it is full.
  char *scratchCur_;
  /// Number of bytes from \c scratchCur_ to the end of \c scratchBuf_.
  size_t scratchLeft_;
  /// A single space in a scratch buffer: the spelling of all white space inside macro
  /// arguments, so that a new-line there reads as a space to consumers of the tokens.
  SMRange space_;

  /// The innermost context of the expansion stack, or NULL when tokens come from the lexer.
  struct PPContext *ctx_;
  /// Pool of PPContext.
  FixedSizePool contextPool_;
  /// Number of macro arguments being pre-expanded, one inside the other.
  unsigned argDepth_;

  /// vector<Token>: the replacement lists of all macro definitions, back to back.
  VarSizeVector replacements_;
  /// vector<UniqString *>: the parameter names of all macro definitions, back to back.
  VarSizeVector paramNames_;
  /// Pool of PPMacro.
  FixedSizePool macroPool_;
  /// Map from a macro name (UniqString *) to its PPMacro *.
  UintptrVoidTable macros_;
  /// Map from a parameter name (UniqString *) to its index, for the #define being parsed.
  UintptrVoidTable params_;

  /// True at the start of a source line, where a directive may begin.
  bool atLineStart_;
  /// True if lex_.tok has been lexed but not returned yet.
  bool lexPending_;
  /// The white space at the start of a line, returned before lex_.tok when \c lexPending_.
  Token lineWs_;
  /// The token returned by PP_next().
  Token tok_;

  /// Identifiers with a meaning to the preprocessor (see pp-kw.def), e.g. pp_define_.
#define PP_KW(name, str) UniqString *name##_;
#include "pp-kw.def"
};
typedef struct PP PP;

/// Initialize a preprocessor with no macros. It must be given a buffer with PP_start() before
/// PP_next() can be called.
///
/// \param pp The preprocessor to initialize (must not be NULL).
/// \param alloc Allocator for continuation and scratch buffers (must not be NULL). The SourceMgr
///   keeps these buffers, so \p alloc must outlive the tokens and every use of their locations,
///   such as a diagnostic reported at one.
/// \param sm Source manager for diagnostics; continuation and scratch buffers are added to it
///   (must not be NULL). The macro definitions refer to the text of the buffers it owns, so it
///   must outlive the preprocessor.
/// \param identTable String table for identifiers (must not be NULL).
/// \param st String table for the file names of #line directives (must not be NULL).
void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st);

/// Release the resources of the preprocessor, including its macro definitions. Calling it again
/// is harmless.
///
/// \param pp The preprocessor (must not be NULL).
void PP_done(PP *pp);

/// \param pp The preprocessor (must not be NULL).
/// \return the source manager the preprocessor reports diagnostics to.
static inline SourceMgr *PP_getSourceMgr(const PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  return PPLex_getSourceMgr(&pp->lex_);
}

/// Start preprocessing a buffer from its beginning. No other buffer may be active. The macros
/// defined by earlier buffers stay defined.
///
/// \param pp The preprocessor (must not be NULL).
/// \param sb The buffer (must not be NULL). It must have been added to the preprocessor's
///   SourceMgr, which owns it (see PPLex_startBuffer()). Its text must stay valid and unchanged
///   until PP_done(), even after PP_stop(): the returned tokens and the macros it defines refer
///   to it. This matters when the SourceBuffer is a view of memory it does not own.
void PP_start(PP *pp, SourceBuffer *sb);

/// Stop preprocessing the buffer started with PP_start(), discarding any macro expansion in
/// progress. Another buffer can be started afterwards.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
void PP_stop(PP *pp);

/// Return the next token of the preprocessed buffer: an expanded token, TOK_WHITESPACE,
/// TOK_EOL, or TOK_EOF at the end of the buffer (and on every call after that).
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the token. It stays valid until the next call of PP_next() or PP_stop().
const Token *PP_next(PP *pp);

#endif // PP_H
