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
/// __VA_ARGS__, #undef, #error, #line and GNU line markers (`# 33 "file" 1 3`; their operands,
/// after the number of a line marker, are macro-expanded first; the flags after the file name
/// are checked and ignored; unlike GCC, the line number must be at least 1 like that of #line,
/// so GCC's `# 0 "<built-in>"` markers are rejected), and the conditional
/// directives #if, #ifdef, #ifndef, #elif, #else and #endif with the `defined` operator (C11
/// 6.10.1). A conditional belongs to the buffer it was opened in: those still open at the end
/// of the buffer are reported there, and PP_stop() discards them silently. In a skipped group
/// malformed character constants and string literals are not reported, and only the
/// conditional directives are recognized. The names of the predefined macros and `defined` are
/// reserved (C11 6.10.8p2): #define or #undef of `defined` is an error, and of a predefined
/// macro name a warning (WARN_BUILTIN_MACRO_REDEFINED). Not implemented yet: #pragma (reported
/// as an invalid preprocessing directive, and ignored in a skipped group) and _Pragma.
///
/// #include asks the embedder for the file through the handler set with PP_setIncludeHandler() (see
/// PPInclude.h). If the operand starts with '<' or '"', it is a header name as written in the
/// source; otherwise the rest of the line is macro-expanded and must be a string literal without a
/// prefix, whose spelling between the quotes is the name (no escape processing), or '<', tokens and
/// '>', where the name is the spellings of the tokens up to the first '>', with one space wherever
/// white space came before a token or before the '>'. In that form an expansion error or a
/// malformed token on the line cancels the directive. Tokens after the header name are warned about
/// (WARN_EXTRA_TOKENS) and the file is still included. An #include among the arguments of a macro
/// invocation is an error and the file is not entered. The included file is lexed in place of the
/// including one until its end, which ends its last line (a TOK_EOL is returned if that line has
/// tokens and no new-line) and is the end of the input for a macro invocation in progress; then
/// the including file continues after the directive. The end of an included file is never
/// returned. A conditional still open at the end of an included file is reported there. At most
/// 200 files are open at once, counting the top-level buffer: an #include beyond that is the error
/// "#include nested too deeply", and the file is not entered. A file whose first directive is
/// `#ifndef M`, with only white space and comments before it, whose conditional has no #elif and
/// no #else, and after whose #endif there is only white space and comments, is guarded by M: once
/// it has been read to its end, an #include of the same file (by the identity the handler reports)
/// does nothing while M is defined. Any other directive, the null directive included, or token
/// before the #ifndef or after the #endif means the file is not guarded; `#if !defined(M)` is not
/// recognized. Once "#include nested too deeply" has been reported, an #include of a file entered
/// before does nothing until the next top-level buffer, so a file that includes itself does not
/// multiply. The files entered and their guard macros are remembered across top-level buffers,
/// like the macros; whether the nesting error has been reported belongs to one top-level buffer.
/// Each included file becomes a SourceBuffer of the SourceMgr, named by the handler, recording the
/// header name as its include location and marked as a system header if the handler says so or if
/// the including file is one. When the handler cannot find or load a file, a fatal error is
/// reported and the preprocessor stops: the open conditionals and files are discarded silently, and
/// PP_next() returns TOK_EOF until the next top-level buffer is started. #include in a skipped
/// group is ignored.
///
/// The predefined macros of C11 6.10.8.1 and 6.10.8.2 are defined when the preprocessor is
/// initialized: __LINE__, __FILE__, __DATE__, __TIME__ (see PP_setDateTime()), __STDC__,
/// __STDC_HOSTED__ and __STDC_VERSION__ (201112L), __STDC_UTF_16__ and __STDC_UTF_32__; the
/// conditional feature macros of C11 6.10.8.3 are not. Each expands to one token, spelled on a
/// line of a "<scratch space>" buffer: the five constants, the date and the time once per
/// preprocessor, a file name or line number when it differs from the last one made. __LINE__ is
/// the presumed line where the outermost macro invocation that produced the name ends (for a
/// name written in the source, the line of its first character), __FILE__ the presumed file name
/// where that invocation starts, as a string literal that decodes to exactly the bytes of the
/// name. #undef removes a predefined macro, and #define replaces it with an ordinary one, for
/// every buffer that follows.
///
/// The returned stream keeps white space: a TOK_WHITESPACE token stands for a run of white space
/// and comments, and a TOK_EOL token ends each source line that produced any tokens. Blank
/// lines and directive lines produce no tokens at all, and new-lines inside a macro invocation
/// are white space within it (C11 6.10.3p10). A UTF-8 byte-order mark at the start of the
/// top-level buffer or of an included file produces nothing, not even white space (see
/// PPLex_startBuffer()), so a guarded header can start with one.
///
/// The result of every macro expansion is written as a line of a "<macro expansion>" buffer
/// added to the SourceMgr (an expansion buffer, see SourceBuffer.h), and the range of each of
/// its tokens is its copy in that line. A token comes from a macro expansion exactly when its
/// range is in an expansion buffer. The buffer records, for each expansion, the macro, its
/// invocation and where the invocation ends, and where each token was before it was copied: in the
/// source, in a macro definition, in another expansion buffer, or, for a token created by # or ##,
/// on its own line of a "<scratch space>" buffer added to the SourceMgr. Such a line records the
/// location of the operator that made the token, the # or the ## in the macro definition (see
/// SourceMgr_getOperatorLoc()); the line of the text of a predefined macro records its own start
/// instead (see PP_addPredefinedText()). The text made by ## is re-lexed with a quiet lexer: a text
/// that is not a single valid preprocessing token, including one the lexer finds malformed, is an
/// invalid paste, reported at the macro name, and both operands are kept. SourceMgr resolves
/// locations in expansion buffers (SourceMgr_getSpellingLoc() and the related functions) and
/// reports diagnostics at them in the code the user wrote. White space in an expansion line is
/// written as spaces. An identifier that must never be macro-expanded again (C11 6.10.3.4p2) has
/// TOKEN_FLAG_MACRO_PAINTED.
///
/// All fields of PP are private: use the functions below.

#include "FixedSizePool.h"
#include "PPInclude.h"
#include "PPLex.h"
#include "StringBuffer.h"
#include "StringTable.h"
#include "UintptrVoidTable.h"

/// A series of buffers of the SourceMgr that the preprocessor writes line by line. The part of
/// a buffer after its last line is filled with spaces until a line is written there. Private to
/// the PP implementation (see PPInternal.h).
typedef struct PPLineBuffer {
  UniqString *name; ///< The file name of the buffers
  size_t chunkSize; ///< The size of a buffer, unless a line needs a larger one
  bool expansions; ///< Whether the buffers record expansions
  SourceBuffer *buf; ///< The buffer being filled, or NULL
  char *cur; ///< Where the next line starts in \c buf
  size_t left; ///< Number of bytes from \c cur to the end of \c buf
} PPLineBuffer;

/// How far the detection of an include guard has got in the file being lexed. Private to the PP
/// implementation. PP_GUARD_START and PP_GUARD_CLOSED, the two states that any directive or a line
/// starting with a token ends, come after the other two, so that one comparison finds them.
typedef enum PPGuardState {
  /// The file is not guarded.
  PP_GUARD_NONE,
  /// Inside the conditional opened by the #ifndef of the guard.
  PP_GUARD_OPEN,
  /// Only white space and comments so far.
  PP_GUARD_START,
  /// After the #endif of the guard, only white space and comments so far.
  PP_GUARD_CLOSED,
} PPGuardState;

/// The predefined macro names, in the order of pp-builtin.def.
enum {
#define PP_BUILTIN(id, str, how, text) PP_BUILTIN_##id,
#include "pp-builtin.def"
  /// The number of predefined macro names.
  PP_BUILTIN_COUNT
};

/// A context of the macro expansion stack. Private to the PP implementation (see PPInternal.h).
struct PPContext;

/// The state of a function-like macro invocation being expanded. Private to the PP
/// implementation (see PPInternal.h).
struct PPInvocation;

/// A macro definition. Private to the PP implementation (see PPInternal.h).
struct PPMacro;

/// Preprocessor state. All fields are private.
struct PP {
  /// The lexer of the source buffer.
  PPLex lex_;
  /// A second lexer, quiet (see PPLex_setQuiet()), used to re-lex the result of the ## operator.
  PPLex scratchLex_;
  /// Allocator for the text of the scratch and expansion buffers.
  BumpAlloc *alloc_;
  /// String table for the file names of #line directives and of included buffers. The
  /// SourceBuffers of included files borrow their names from it.
  StringTable *st_;
  /// The "<scratch space>" buffers: each token created by # or ## is spelled on a line of its
  /// own, and so is each text of a predefined macro, which several tokens can share.
  PPLineBuffer scratch_;
  /// The "<macro expansion>" buffers: the result of each macro expansion is a line of them.
  PPLineBuffer expansions_;
  /// The largest length of an expansion line, not counting its new-line.
  size_t expansionLineLimit_;
  /// A single space in a scratch buffer: the spelling of all white space inside macro
  /// arguments, so that a new-line there reads as a space to consumers of the tokens.
  SMRange space_;

  /// The innermost context of the expansion stack, or NULL when tokens come from the lexer.
  struct PPContext *ctx_;
  /// Pool of PPContext.
  FixedSizePool contextPool_;
  /// The PPInvocation records (see PPInternal.h) that are not in use, linked through their
  /// \c next, or NULL.
  struct PPInvocation *freeInvocations_;
  /// Number of macro arguments being pre-expanded, one inside the other.
  unsigned argDepth_;
  /// Number of errors reported by macro expansion: an unterminated invocation, a wrong number of
  /// arguments, arguments nested too deeply, an invalid paste, an expansion that is too large.
  /// Compared before and after reading the tokens of a directive.
  size_t expandErrors_;

  /// vector<Token>: the replacement lists of all macro definitions, back to back.
  VarSizeVector replacements_;
  /// vector<UniqString *>: the parameter names of all macro definitions, back to back.
  VarSizeVector paramNames_;
  /// Pool of PPMacro. A record is not returned to the pool before PP_done(), also when its
  /// macro is undefined or redefined: an expansion in progress may still refer to it.
  FixedSizePool macroPool_;
  /// Map from a macro name (UniqString *) to its PPMacro *.
  UintptrVoidTable macros_;
  /// Map from a parameter name (UniqString *) to its index, for the #define being parsed.
  UintptrVoidTable params_;

  /// True at the start of a source line, where a directive may begin.
  bool atLineStart_;
  /// True if lex_.tok has been lexed but not returned yet.
  bool lexPending_;
  /// True while the rest of a directive is read through macro expansion (see
  /// PP_beginDirectiveTokens()): the end of the line is the end of the input.
  bool directiveTokens_;
  /// The end of the input while \c directiveTokens_: a TOK_EOF located at the TOK_EOL or TOK_EOF
  /// that ends the directive.
  Token directiveEnd_;
  /// Number of tokens marked as malformed by the lexer (TOKEN_FLAG_ERROR) read while
  /// \c directiveTokens_, from the line or from the expansion stack (a macro's replacement list,
  /// an argument), whether the reader used them or macro expansion dropped them. Those of the
  /// line are counted when PP_readSource() returns them, those of a context when it is pushed
  /// (before the end of the directive all of them are read, unless the expression stopped at an
  /// error first). A token may be counted more than once. Compared before and after reading the
  /// tokens of a directive.
  size_t directiveBadTokens_;
  /// The value of \c expandErrors_ when PP_beginDirectiveTokens() was called.
  size_t directiveStartExpandErrors_;
  /// The value of \c directiveBadTokens_ when PP_beginDirectiveTokens() was called.
  size_t directiveStartBadTokens_;
  /// The white space at the start of a line, returned before lex_.tok when \c lexPending_.
  Token lineWs_;
  /// The token returned by PP_next().
  Token tok_;

  /// vector<PPCond>: the open conditionals, the innermost last (see PPInternal.h).
  VarSizeVector conds_;
  /// Index in \c conds_ of the first conditional opened in the active buffer: the ones before it
  /// belong to other buffers.
  size_t condBase_;

  /// Identifiers with a meaning to the preprocessor (see pp-kw.def), e.g. pp_define_.
#define PP_KW(name, str) UniqString *name##_;
#include "pp-kw.def"
  /// The predefined macro names (see pp-builtin.def), indexed by PP_BUILTIN_*.
  UniqString *builtinNames_[PP_BUILTIN_COUNT];

  /// True once PP_start() or PP_startFile() has been called: the date and time and the include
  /// handler can no longer be set.
  bool started_;
  /// The text __DATE__ expands to, "\"Mmm dd yyyy\"", NUL-terminated.
  char date_[14];
  /// The text __TIME__ expands to, "\"hh:mm:ss\"", NUL-terminated.
  char time_[11];
  /// Indexed by PP_BUILTIN_*: the scratch text of a predefined constant, of __DATE__ or of
  /// __TIME__ once it has been made; {NULL, NULL} before.
  SMRange predefinedText_[PP_BUILTIN_COUNT];
  /// The presumed file name (NULL included) whose __FILE__ text is \c lastFileText_. It means
  /// nothing while \c lastFileText_.start is NULL (no text made yet).
  UniqString *lastFileName_;
  /// The scratch text of the last __FILE__ made, or {NULL, NULL} if none was.
  SMRange lastFileText_;
  /// The line number whose __LINE__ text is \c lastLineText_. It means nothing while
  /// \c lastLineText_.start is NULL (no text made yet).
  size_t lastLine_;
  /// The scratch text of the last __LINE__ made, or {NULL, NULL} if none was.
  SMRange lastLineText_;

  /// The copy of the include handler; its \c find is NULL if none was set.
  PPIncludeHandler includeHandler_;
  /// The handle of the file being lexed: the includer passed to find() for its #include
  /// directives, 0 if it has no file.
  uintptr_t fileHandle_;
  /// vector<PPIncludeEntry>: the stack of open files, one entry for each included file being
  /// lexed, the innermost last. An entry holds what comes back when that file ends: the state of
  /// the file that includes it (see PPInternal.h).
  VarSizeVector includeStack_;
  /// The TOK_EOL returned at the end of an included file whose last line has tokens and no
  /// new-line: empty, at the end of the buffer.
  Token fileEndEol_;
  /// The macro whose arguments are being collected, or NULL: while it is not NULL, the end of an
  /// included file is the end of the input.
  const struct PPMacro *collecting_;
  /// The location of the macro name of the invocation whose arguments are being collected; NULL
  /// while \c collecting_ is NULL.
  SMLoc collectingLoc_;
  /// True once the error "#include nested too deeply" has been reported since the current
  /// top-level buffer was started.
  bool includeLimitHit_;
  /// Map from the identity of every file entered so far, by any top-level buffer, to the
  /// UniqString * of the macro that guards it, or NULL if it is not known to be guarded.
  UintptrVoidTable enteredFiles_;
  /// The identity of the file being lexed, or 0 if it has no entry in \c enteredFiles_ (a
  /// top-level buffer).
  uintptr_t fileIdentity_;
  /// How far the detection of the guard of the file being lexed has got; PP_GUARD_NONE for a
  /// top-level buffer.
  PPGuardState guardState_;
  /// The macro of the #ifndef of the guard of the file being lexed, in the states
  /// PP_GUARD_OPEN and PP_GUARD_CLOSED; NULL otherwise.
  UniqString *guardMacro_;
  /// The header name of an #include whose operand comes from macro expansion, while it is built.
  StringBuffer includeName_;
};
// The typedef PP is in PPInclude.h.

/// Initialize a preprocessor whose only macros are the predefined ones (see the file comment). It
/// must be given a buffer with PP_start() or PP_startFile() before PP_next() can be called.
///
/// \param pp The preprocessor to initialize (must not be NULL).
/// \param alloc Allocator for the text of continuation, scratch and expansion buffers (must not
///   be NULL). The SourceMgr keeps these buffers, so \p alloc must outlive the tokens and every
///   use of their locations, such as a diagnostic reported at one, also after PP_done().
/// \param sm Source manager for diagnostics; continuation, scratch and expansion buffers are
///   added to it (must not be NULL). The macro definitions refer to the text of the buffers it
///   owns, so it must outlive the preprocessor.
/// \param identTable String table for identifiers (must not be NULL). The expansion buffers
///   borrow the macro names from it, so like \p alloc it must outlive every use of a location in
///   an expansion buffer.
/// \param st String table for the file names of #line directives and of included buffers (must
///   not be NULL). The SourceBuffers of included files borrow their names from it, so it must
///   outlive every use of those buffers, such as a diagnostic reported in one, also after
///   PP_done().
void PP_init(PP *pp, BumpAlloc *alloc, SourceMgr *sm, StringTable *identTable, StringTable *st);

/// Set the date and time of translation: what __DATE__ and __TIME__ expand to. May be called only
/// before the first PP_start() or PP_startFile(). Without a call they are "Jan  1 1970" and
/// "00:00:00".
///
/// \param pp The preprocessor (must not be NULL), never started.
/// \param year The year, 0 to 9999.
/// \param month The month, 1 to 12.
/// \param day The day, from 1 to the length of the month in that year (Gregorian leap years).
/// \param hour The hour, 0 to 23.
/// \param minute The minute, 0 to 59.
/// \param second The second, 0 to 60 (a leap second).
void PP_setDateTime(PP *pp, int year, int month, int day, int hour, int minute, int second);

/// Release the resources of the preprocessor, including its macro definitions. Calling it again
/// is harmless. The buffers added to the SourceMgr stay there, and locations in them stay
/// usable.
///
/// \param pp The preprocessor (must not be NULL).
void PP_done(PP *pp);

/// \param pp The preprocessor (must not be NULL).
/// \return the source manager the preprocessor reports diagnostics to.
static inline SourceMgr *PP_getSourceMgr(const PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  return PPLex_getSourceMgr(&pp->lex_);
}

/// Start preprocessing a buffer from its beginning, as a buffer that has no file:
/// PP_startFile(pp, sb, 0). No other buffer may be active. The macros defined by earlier buffers
/// stay defined.
///
/// \param pp The preprocessor (must not be NULL).
/// \param sb The buffer (must not be NULL). It must have been added to the preprocessor's
///   SourceMgr, which owns it (see PPLex_startBuffer()). Its text must stay valid and unchanged
///   until PP_done(), even after PP_stop(): the returned tokens and the macros it defines refer
///   to it. This matters when the SourceBuffer is a view of memory it does not own.
void PP_start(PP *pp, SourceBuffer *sb);

/// Stop preprocessing the buffer started with PP_start() or PP_startFile(), discarding any macro
/// expansion in progress, the conditionals still open and the included files still open,
/// without reporting anything. Another buffer can be started afterwards.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
void PP_stop(PP *pp);

/// Return the next token of the preprocessed buffer: an expanded token, TOK_WHITESPACE,
/// TOK_EOL, or TOK_EOF at the end of the buffer (and on every call after that), or after a fatal
/// error that stopped the preprocessor.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the token. It stays valid until the next call of PP_next() or PP_stop().
const Token *PP_next(PP *pp);

#endif // PP_H
