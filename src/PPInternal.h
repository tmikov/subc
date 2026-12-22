#ifndef PP_INTERNAL_H
#define PP_INTERNAL_H

/// \file PPInternal.h
/// Private declarations shared by the files of the preprocessor: PP.c (the token source and
/// the public API), PPDirective.c (directives), PPCond.c (the conditional directives and
/// skipped groups), PPExpr.c (the expressions of #if), PPInclude.c (#include and the stack of
/// open files), PPPragma.c (#pragma, _Pragma and the delivery of pragma runs), PPExpand.c (macro
/// expansion), PPFeatureTest.c (the built-in function-like macros) and PPBuffers.c (the buffers
/// the preprocessor writes).
///
/// Tokens come from a stack of contexts. Each context holds a sequence of tokens: the result of
/// a macro expansion, an argument being pre-expanded, or tokens pushed back after looking for
/// the '(' of a function-like macro invocation. When the stack is empty, tokens come from the
/// lexer through PP_readSource(), which executes the directives.

#include "PP.h"

/// The maximum number of macro arguments pre-expanded and operands of __has_include and
/// __has_attribute read one inside the other, together (see PP::argDepth_). Each level is a cycle
/// of recursive calls (see expandArg() in PPExpand.c, and expandHasInclude() and
/// expandHasAttribute() in PPFeatureTest.c), so this protects the stack: the frames of the cycles
/// are kept small enough for all the levels, of any kind or mixed, to fit the stack of a thread
/// with a small one (a few hundred kilobytes; unit tests measure it).
#define PP_MAX_ARG_DEPTH 1024

/// How the preprocessor defines a predefined macro name (see pp-builtin.def). The kinds of the
/// built-in function-like macros come last, from PP_PREDEF_HAS_FEATURE on: they make the macro
/// function-like (see PP_init()), and PP_expandBuiltinFunction() expands an invocation by its
/// kind.
typedef enum PPPredefinedKind {
  /// Reserved, not defined.
  PP_PREDEF_NONE,
  /// A constant: its expansion is the text given in pp-builtin.def.
  PP_PREDEF_CONST,
  /// __LINE__.
  PP_PREDEF_LINE,
  /// __FILE__.
  PP_PREDEF_FILE,
  /// __DATE__.
  PP_PREDEF_DATE,
  /// __TIME__.
  PP_PREDEF_TIME,
  /// __has_feature, a function-like macro.
  PP_PREDEF_HAS_FEATURE,
  /// __has_extension, a function-like macro.
  PP_PREDEF_HAS_EXTENSION,
  /// __has_builtin, a function-like macro.
  PP_PREDEF_HAS_BUILTIN,
  /// __has_attribute, a function-like macro.
  PP_PREDEF_HAS_ATTRIBUTE,
  /// __has_include, a function-like macro.
  PP_PREDEF_HAS_INCLUDE,
} PPPredefinedKind;

/// A macro definition. A predefined macro is a macro with \c predefined set, an empty
/// replacement list, no parameters and no \c nameLoc: an object-like one (see
/// PP_expandPredefinedText()), or one of the function-like feature tests (__has_feature,
/// __has_extension, __has_builtin, __has_attribute, __has_include), whose invocation the expander
/// reads and replaces itself.
typedef struct PPMacro {
  /// The macro name.
  UniqString *name;
  /// Location of the macro name in its definition; NULL for a predefined macro.
  SMLoc nameLoc;
  /// True for a function-like macro.
  bool funcLike;
  /// True if the parameter list ends with '...'. The variadic parameter, __VA_ARGS__ or the
  /// name of \c namedVariadic, comes after the \c paramCount named ones.
  bool variadic;
  /// True if the variable arguments are named by a parameter written `name...` (a GNU
  /// extension) instead of __VA_ARGS__. Implies \c variadic. The name is in PP::paramNames_ at
  /// index \c paramStart + \c paramCount; nothing is stored there otherwise.
  bool namedVariadic;
  /// True while a context holding an expansion of this macro is on the context stack: the
  /// macro must not be expanded again (C11 6.10.3.4p2).
  bool disabled;
  /// For a predefined macro, 1 + its PP_BUILTIN_* index; 0 for a macro defined by #define.
  uint8_t predefined;
  /// Number of named parameters (not counting '...', nor the name of \c namedVariadic).
  size_t paramCount;
  /// Index of the first parameter name in PP::paramNames_.
  size_t paramStart;
  /// Index of the first token of the replacement list in PP::replacements_. In the replacement
  /// list, white space is a single TOK_WHITESPACE token (never first or last), a parameter is
  /// TOK_PP_MACRO_PARAM, the variable arguments (__VA_ARGS__, or the name of
  /// \c namedVariadic) are TOK_PP_MACRO_VA_ARGS (both with Token::u.ppParamIndex set; the
  /// variable arguments have index \c paramCount) and the ## operator is TOK_PP_POUNDPOUND.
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

/// The arguments of a function-like macro invocation.
typedef struct PPArgs {
  /// vector<Token>: the tokens of all arguments, back to back, as written (not macro-expanded).
  /// White space, including new-lines, is a single TOK_WHITESPACE token between two other
  /// tokens, spelled as PP::space_.
  VarSizeVector toks;
  /// vector<size_t>: for each argument, the index in \c toks just past its last token. It
  /// starts at the end of the previous argument (or at 0).
  VarSizeVector ends;
  /// vector<Token>: the fully macro-expanded tokens of the arguments expanded so far.
  VarSizeVector expToks;
  /// vector<PPArgRange>: for each argument, its range in \c expToks, or {SIZE_MAX, SIZE_MAX} if
  /// it has not been expanded yet.
  VarSizeVector expRanges;
  /// The location of the ')' that ends the invocation, as the token had it when it was read (it
  /// may be in an expansion buffer); NULL until it is read.
  SMLoc rparenLoc;
  /// True if the macro is variadic and the invocation has no argument for the variable
  /// parameter: it stops after the last named parameter, or, without named parameters, has
  /// nothing but white space between the parentheses. (An empty argument written after a comma
  /// is not omitted.) Set by each collection of arguments.
  bool vaOmitted;
  /// True if the macro is variadic and white space came before the first token of the variable
  /// arguments in the invocation. The collection drops that white space, like the white space at
  /// the start of any argument; a comma kept by GNU's comma rule (see pasteOperator() in
  /// PPExpand.c) puts it back. Set by each collection of arguments.
  bool vaSpaceBefore;
} PPArgs;

/// A range of token indexes.
typedef struct PPArgRange {
  /// The first index.
  size_t start;
  /// The index just past the last one.
  size_t end;
} PPArgRange;

/// What the expansion of one function-like macro invocation needs from the collection of its
/// arguments until its expansion is pushed. Invocations nest (one in an argument of another,
/// up to a fixed depth), so this is kept out of the C stack. The records are reused: a released
/// one waits in PP::freeInvocations_ with its vectors empty and their storage kept, so that an
/// invocation usually allocates nothing for its arguments.
typedef struct PPInvocation {
  /// The next record of PP::freeInvocations_ while this one is not in use.
  struct PPInvocation *next;
  /// A copy of the definition the invocation started with: a directive among the arguments may
  /// redefine or undefine the macro.
  PPMacro def;
  /// The arguments.
  PPArgs args;
  /// vector<Token>: the expansion while it is built; initialized and released for each
  /// invocation that gets that far.
  VarSizeVector out;
} PPInvocation;

/// Free the records of PP::freeInvocations_. No invocation may be in progress.
///
/// \param pp The preprocessor (must not be NULL).
void PP_freeInvocations(PP *pp);

/// Free the records of PP::hasIncludeOperands_, those in use included.
///
/// \param pp The preprocessor (must not be NULL).
void PP_freeHasIncludeOperands(PP *pp);

/// An open conditional: an entry of PP::conds_.
typedef struct PPCond {
  /// The location of the directive name that opened it: `if`, `ifdef` or `ifndef`.
  SMLoc loc;
  /// True once one of its groups has been taken, and from the start for a conditional nested in
  /// a skipped group: no further group of it may be processed.
  bool taken;
  /// True once its #else has been seen.
  bool sawElse;
  /// True if it is nested in a skipped group: its #else and #endif do not warn about extra
  /// tokens.
  bool nested;
} PPCond;

/// An entry of the stack of open files (PP::includeStack_): the state of the file that contains
/// the #include of an included file being lexed, restored when that file ends.
typedef struct PPIncludeEntry {
  /// The lexer's position in the including file, after the directive.
  PPLexPosition pos;
  /// PP::condBase_ of the including file.
  size_t condBase;
  /// The handle of the including file (PP::fileHandle_).
  uintptr_t handle;
  /// The identity of the including file (PP::fileIdentity_).
  uintptr_t identity;
  /// The guard detection state of the including file (PP::guardState_).
  PPGuardState guardState;
  /// The guard macro of the including file (PP::guardMacro_).
  UniqString *guardMacro;
  /// Where the #include that entered the file names it (PPIncludeObserver::left).
  SMLoc includeLoc;
} PPIncludeEntry;

/// Read the next token of the source buffer, executing the directives and skipping blank lines
/// on the way. White space at the start of a line is returned only if the line produces tokens.
/// At the end of the buffer the conditionals still open in it are reported (see
/// PP_reportOpenConditionals()).
///
/// At the end of an included file, unless \p stopAtDirective is true or arguments of a macro
/// invocation are being collected (PP::collecting_), the end is not returned: if the last line
/// has tokens, a TOK_EOL located at the end of the buffer is returned first; then the including
/// file is resumed (see PP_leaveFile()) and reading goes on there. Otherwise TOK_EOF is returned,
/// as at the end of any buffer, and the next call comes back to the same end.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param stopAtDirective If true and a directive comes next, do not execute it yet: return
///   TOK_EOF instead and execute it on the next call. Used when looking for the '(' of a macro
///   invocation, which cannot be found past a directive. Ignored while the rest of a directive
///   is read (see PP_beginDirectiveTokens()), where no directive can come before the end of the
///   line, which reads as TOK_EOF.
/// \return the token, valid until the next call. After a #pragma directive that made a run ready
///   (see PP_beginPragmaRun()), its TOK_PRAGMA, at once: the line has been read up to its
///   new-line and the next call starts at the next line.
const Token *PP_readSource(PP *pp, bool stopAtDirective);

/// Start reading the rest of the current directive through the token source (PP_expandNext(),
/// PP_readToken()): until PP_endDirectiveTokens(), PP_readSource() returns the lexer's tokens
/// without its start-of-line work, and a TOK_EOF, located at the TOK_EOL or TOK_EOF that ends
/// the line, when it reaches the end of the line, without consuming it. So a function-like
/// macro name at the end of the line is not an invocation, and an invocation whose ')' is not
/// on the line is unterminated. Each token marked as malformed by the lexer that is read
/// meanwhile, from the line or from the expansion stack, is counted in PP::directiveBadTokens_,
/// also if macro expansion drops it.
///
/// The counters of macro expansion errors (PP::expandErrors_) and of malformed tokens
/// (PP::directiveBadTokens_) are remembered, for PP_endDirectiveTokens().
///
/// \param pp The preprocessor (must not be NULL). Nothing may be pending and the expansion
///   stack must be empty.
void PP_beginDirectiveTokens(PP *pp);

/// Stop reading the rest of a directive through the token source: empty the expansion stack and
/// skip the rest of the line. On return the current token of the lexer is the TOK_EOL or TOK_EOF
/// that ends the directive, and nothing is pending.
///
/// \param pp The preprocessor (must not be NULL), after PP_beginDirectiveTokens().
/// \return true if the directive's tokens were read without an error of macro expansion and
///   without a malformed token (also one that macro expansion dropped) since
///   PP_beginDirectiveTokens().
bool PP_endDirectiveTokens(PP *pp);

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

/// Check whether lexing a text written with PP_addScratchText() could splice its line with the
/// next one of the scratch buffer: whether it ends with a backslash, or with a carriage return
/// (which forms one new-line with the line's own).
///
/// \param text The text (must not be NULL).
/// \param len Its length in bytes (must not be 0).
/// \return true if the last character of the text is a backslash or a carriage return.
static inline bool PP_scratchTextSplices(const char *text, size_t len) {
  char last = text[len - 1];
  return last == '\\' || last == '\r';
}

/// Like PP_addScratchText() for a text that no operator made and that stands for nothing written
/// anywhere (the token of a predefined macro, the destringized operand of _Pragma): the line is
/// recorded as its own operator location, which gives a diagnostic at the text the single note
/// "expanded from here".
///
/// \param pp The preprocessor (must not be NULL).
/// \param text The text (must not be NULL). It must not contain a new-line.
/// \param len Its length in bytes (must not be 0).
/// \return the location of the copy, the start of a physical line of PP::scratch_.buf. A new-line
///   follows it.
SMLoc PP_addPredefinedText(PP *pp, const char *text, size_t len);

/// Get the text of the token that the predefined macro \p macro expands to at the macro name
/// \p name, spelled in a scratch buffer with PP_addPredefinedText(). A text that does not change (a
/// constant, the date, the time) is made once, and a file name or a line number is made again
/// only if it differs from the last one made: otherwise the same scratch text is returned.
///
/// \param pp The preprocessor (must not be NULL).
/// \param macro The predefined macro (must not be NULL, with PPMacro::predefined set), an
///   object-like one.
/// \param name The macro name token (must not be NULL).
/// \param kind Receives the kind of the token: TOK_NUMBER or TOK_STRING.
/// \return the range of the text.
SMRange PP_expandPredefinedText(PP *pp, const PPMacro *macro, const Token *name, TokenKind *kind);

/// \param pp The preprocessor (must not be NULL).
/// \param value The value.
/// \return the text of the preprocessing number `0` or `1` that an invocation of a built-in
///   function-like macro (__has_feature, __has_extension, __has_builtin, __has_attribute or
///   __has_include) expands to, spelled in a scratch buffer with PP_addPredefinedText() once per
///   preprocessor.
SMRange PP_featureTestText(PP *pp, bool value);

/// \param macro A predefined macro (must not be NULL, with PPMacro::predefined set).
/// \return how the preprocessor defines it.
PPPredefinedKind PP_predefinedKind(const PPMacro *macro);

/// \param macro A predefined macro (must not be NULL, with PPMacro::predefined set).
/// \return the text a predefined constant expands to (see pp-builtin.def), or NULL for __LINE__,
///   __FILE__, __DATE__, __TIME__ and the function-like ones, whose expansion is computed.
const char *PP_predefinedConstText(const PPMacro *macro);

/// Write the expansion line of \p toks to an expansion buffer and point their ranges into it: the
/// spellings of the tokens in order (white space as spaces, as many as it has bytes before its
/// first new-line or carriage return, at least one), then a new-line. A token that continues the
/// origin entry of the token before it is written right after it, or after a filler space when its
/// origin is one byte past the address the entry gives the write position; any other is written
/// after a separator space. The filler is inside the entry's length, the separator is not. The
/// buffer records an expansion of \p macroName invoked at the macro name \p name and ending at
/// \p invocationEnd, and the origin entries of the tokens. TOKEN_FLAG_PP_ARGUMENT marks the
/// argument tokens; it is cleared on every token.
///
/// \param pp The preprocessor (must not be NULL).
/// \param macroName The name of the macro that was expanded, or `_Pragma` for the operand of
///   the operator (must not be NULL).
/// \param name The macro name token of the invocation, or the `_Pragma` token (must not be
///   NULL).
/// \param invocationEnd The start of the last token of the invocation: its ')' for a
///   function-like macro, the start of \p name otherwise. It is recorded as given, also when it
///   is in an expansion buffer.
/// \param toks vector<Token>: the tokens of the expansion (not empty, without placemarkers).
/// \return false if the line would be longer than PP::expansionLineLimit_: the error is
///   reported at \p name and \p toks is emptied.
bool PP_writeExpansionLine(
    PP *pp,
    UniqString *macroName,
    const Token *name,
    SMLoc invocationEnd,
    VarSizeVector *toks);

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

/// Lex the next token of a directive straight from the lexer.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the new current token of the lexer.
static inline const Token *PP_nextTok(PP *pp) {
  PPLex_next(&pp->lex_);
  return &pp->lex_.tok;
}

/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the current token of the lexer, or the one after it if it is white space.
static inline const Token *PP_skipWs(PP *pp) {
  const Token *tok = &pp->lex_.tok;
  return tok->kind == TOK_WHITESPACE ? PP_nextTok(pp) : tok;
}

/// \param tok A token (must not be NULL).
/// \return true if \p tok ends a line, and so a directive: TOK_EOL or TOK_EOF.
static inline bool PP_isEndOfLine(const Token *tok) {
  return tok->kind == TOK_EOL || tok->kind == TOK_EOF;
}

/// Skip the rest of the directive, unless the current token of the lexer already ends it.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
static inline void PP_skipLine(PP *pp) {
  if (!PP_isEndOfLine(&pp->lex_.tok))
    PPLex_skipPastEOL(&pp->lex_);
}

/// Read the macro name of a directive straight from the lexer: the token after the current one,
/// skipping white space. The current token of the lexer is the directive name.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the macro name, an identifier, which is the current token of the lexer; or NULL if
///   there is none (the error `macro name missing`, at the end of the directive) or if the token
///   is not an identifier (the error `macro name must be an identifier`, at the token): then the
///   rest of the line has been skipped and the current token ends the directive.
const Token *PP_readMacroName(PP *pp);

/// Warn about tokens after the last one a directive takes (WARN_EXTRA_TOKENS, at the first of
/// them) and skip the rest of the line. The current token of the lexer is the first one after
/// the directive's last token, possibly white space; on return the current token ends the
/// directive.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param name The directive name without '#', for the message
///   "extra tokens at end of #NAME directive".
void PP_checkEndOfDirective(PP *pp, const char *name);

/// Execute a directive. The current token of the lexer must be the '#' starting it. On return
/// the current token of the lexer is the TOK_EOL (or TOK_EOF) ending the directive, or, after a
/// conditional directive that skipped a group, ending the last line it read; or, after an
/// #include that entered a file or stopped the preprocessor, nothing has been lexed from the
/// position where the lexer resumes.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return true if the directive was a #pragma that made a run ready for delivery (see
///   PP_beginPragmaRun()): its TOK_PRAGMA is PP::pragmaStart_.
bool PP_processDirective(PP *pp);

/// Report a directive among the arguments of the macro invocation PP::collecting_, which does not
/// support it: the error "embedding a #NAME directive within macro arguments is not supported" at
/// the directive name, with the note "expansion of macro 'M' requested here" at the macro name of
/// the invocation.
///
/// \param pp The preprocessor (must not be NULL). The current token of the lexer is the
///   directive name.
/// \param directive The name of the directive without '#', for the message.
void PP_reportDirectiveInArgs(PP *pp, const char *directive);

/// Make the run whose tokens are in PP::pragmaToks_ ready for delivery.
///
/// \param pp The preprocessor.
/// \param start The range of the TOK_PRAGMA token.
/// \param end The location of the TOK_PRAGMA_END token.
/// \return the TOK_PRAGMA token, valid until the run has been delivered.
const Token *PP_beginPragmaRun(PP *pp, SMRange start, SMLoc end);

/// Deliver the next token of the run that PP_next() is delivering (PP::pragmaActive_): the next
/// token of PP::pragmaToks_, or, after the last one, the TOK_PRAGMA_END, which ends the delivery.
///
/// \param pp The preprocessor (must not be NULL), delivering a run.
/// \return the token, valid until the next call of PP_next().
const Token *PP_nextPragmaToken(PP *pp);

/// Discard the run that is ready or being delivered, if any.
///
/// \param pp The preprocessor (must not be NULL).
void PP_discardPragmaRun(PP *pp);

/// Execute the _Pragma operator (C11 6.10.9) if PP::tok_, the token PP_expandNextTop() has just
/// got, is the identifier `_Pragma` without TOKEN_FLAG_MACRO_PAINTED: read `(`, a string literal
/// and `)` with PP_expandNext(), skipping white space and new-lines, and make the destringized
/// contents of the literal, lexed quietly in a scratch buffer, a run ready (see
/// PP_beginPragmaRun()), located at the `_Pragma` token. Its TOK_PRAGMA is then PP::tok_. If a
/// token read is not the expected one, report the error at `_Pragma`, drop the tokens read before
/// it and leave it in PP::tok_, where it is examined again: it may be another `_Pragma`.
/// PP::pragmaToks_ is not touched until the operator has succeeded, so the offending token may
/// be the TOK_PRAGMA of a directive's run. A run whose first token is `once` is executed instead
/// of made ready (#pragma once, see the file comment of PP.h), once its `)` has been read, with
/// its warnings at `_Pragma`, and a run whose first token is `mark` is dropped quietly (#pragma
/// mark); the next token of the stream is then read into PP::tok_ and examined in the same way.
///
/// \param pp The preprocessor (must not be NULL).
void PP_pragmaOperator(PP *pp);

/// Process a #pragma directive. The current token is the directive name. A run whose first token
/// is `once` is executed (#pragma once, see the file comment of PP.h) and not delivered. If the
/// first token is `mark` (#pragma mark), the rest of the line is skipped as text and no run is
/// made.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return true if a run is ready for delivery (see PP_beginPragmaRun()), false if the
///   directive left nothing to deliver.
bool PP_processPragmaDirective(PP *pp);

/// The directives that enter a file (see PP_processInclude()).
typedef enum PPIncludeDirective {
  /// #include.
  PP_INCLUDE_DIRECTIVE_INCLUDE,
  /// GNU's #include_next.
  PP_INCLUDE_DIRECTIVE_INCLUDE_NEXT,
  /// #import: #include of a file that is read at most once.
  PP_INCLUDE_DIRECTIVE_IMPORT,
} PPIncludeDirective;

/// Execute an #include, #include_next or #import directive: read the header name, as written or,
/// for any other operand, built from the rest of the line after macro expansion, and enter the
/// file (see PP_enterInclude()). An invalid operand is reported and the line skipped; an expansion
/// error or a malformed token in a macro-expanded operand cancels the directive without a further
/// diagnostic. Among the arguments of a macro invocation (PP::collecting_) the directive is an
/// error and its line is skipped: the file is not entered. #include_next asks find() with
/// PP_INCLUDE_FLAG_NEXT in an included file; in the top-level buffer it is warned about
/// (WARN_INCLUDE_NEXT_OUTSIDE_HEADER, at the directive name, before anything else is read) and
/// asks find() with no flag, like #include. #import asks find() with no flag.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer). The current token of
///   the lexer is the directive name, `include`, `include_next` or `import`.
/// \param kind The directive.
void PP_processInclude(PP *pp, PPIncludeDirective kind);

/// How far the reading of a macro-expanded header name has got (see PP_readExpandedHeaderName()),
/// and, once it is over, how it ended.
typedef enum PPHeaderNameState {
  /// Before its first token; at the end: there was no token at all.
  PP_HEADER_NAME_START,
  /// After a '<', before the '>' that closes it; at the end: the '>' is missing.
  PP_HEADER_NAME_ANGLED,
  /// After a complete header name.
  PP_HEADER_NAME_DONE,
  /// After a first token that cannot start a header name.
  PP_HEADER_NAME_INVALID,
} PPHeaderNameState;

/// What PP_readExpandedHeaderName() has read.
typedef struct PPExpandedHeaderName {
  /// How the reading ended.
  PPHeaderNameState state;
  /// The form of the header name: PP_INCLUDE_ANGLED if its first token is '<'.
  PPIncludeForm form;
  /// The range of the first token: the string literal or the '<' of the header name, or the
  /// token that cannot start one; {NULL, NULL} if there was no token.
  SMRange first;
  /// The range of the first token after a complete header name, or {NULL, NULL} if there was
  /// none.
  SMRange extra;
  /// The token the reading stopped at: the TOK_EOF of the end of the input, or the ')' that
  /// closes an invocation.
  Token stop;
} PPExpandedHeaderName;

/// Read a header name made by macro expansion: read tokens with PP_expandNext() up to the end of
/// the input and build the header name from them. It is a string literal without a prefix, whose
/// spelling between the quotes is the name (no escape processing), or '<', tokens and '>', where
/// the name is the spellings of the tokens up to the first '>', with one space wherever white
/// space came before a token or before the '>'. Nothing is reported, no file is entered, and the
/// reading of a directive's tokens is neither begun nor ended here.
///
/// \param pp The preprocessor (must not be NULL).
/// \param stopAtRParen If true, also stop at the ')' that closes an invocation of __has_include:
///   a ')' where the header name should start, after it, or after a first token that cannot start
///   one, unless it matches a '(' read since. Between '<' and '>' a ')' is part of the name.
/// \param name Receives the header name (must not be NULL); cleared first.
/// \param out Receives what was read (must not be NULL).
void PP_readExpandedHeaderName(
    PP *pp,
    bool stopAtRParen,
    StringBuffer *name,
    PPExpandedHeaderName *out);

/// Report the error "expected '>'" at \p loc, with the note "to match this '<'" at \p ltLoc.
///
/// \param pp The preprocessor (must not be NULL).
/// \param loc The location of the error.
/// \param ltLoc The location of the '<'.
void PP_reportExpectedGt(PP *pp, SMLoc loc, SMLoc ltLoc);

/// Ask the include handler's find() for the header name \p name of the form \p form, from the
/// file being lexed (PP::fileHandle_), with \p flags. Nothing is loaded.
///
/// \param pp The preprocessor (must not be NULL).
/// \param name The characters of the header name between its delimiters (not empty: the lexer
///   rejects a header name as written that is empty, and the readers of one built by macro
///   expansion report it).
/// \param form The form of the header name.
/// \param flags The flags for find() (PP_INCLUDE_FLAG_*).
/// \param file Receives what find() gives (must not be NULL): a handle that is not 0 and an
///   identity that is neither 0 nor UINTPTR_MAX, which is asserted. Zeroed first.
/// \return true if the handler finds the file; false if it does not, or if there is no handler.
bool PP_findIncludeFile(
    PP *pp,
    StringRef name,
    PPIncludeForm form,
    unsigned flags,
    PPIncludeFile *file);

/// Enter the file named by an #include, #include_next or #import directive whose line has been
/// read to its end: ask the handler to find it, with \p flags (see PP_findIncludeFile()). For
/// #import, a file that has an entry in PP::enteredFiles_ (it has been entered before) is marked
/// read once there (see PP_markFileOnce()) and nothing else is done. Otherwise, unless it is
/// marked read once, guarded by a macro that is defined, or entered before while
/// PP::includeLimitHit_ is set (then nothing else is done), load it, record it in
/// PP::enteredFiles_ if it is new (for #import, marked read once, before its first line is read),
/// add it to the SourceMgr as a new SourceBuffer (named by the handler, with the expansion
/// location of \p loc as its include location, a system header if the handler says so or if the
/// file of \p loc is one), push the state of the current file on the stack of open files and start
/// lexing the new buffer at the start of a line, with the detection of its guard at
/// PP_GUARD_START. If 199 included files are already open, the error "#include nested too deeply"
/// is reported at \p loc, PP::includeLimitHit_ is set and nothing else is done: the file is not
/// recorded.
/// If the file cannot be found or loaded, a fatal error is reported at \p loc and the preprocessor
/// stops: the open conditionals and the stack of open files are discarded without a report, the
/// lexer is moved to the end of its buffer, so that the end of the input comes next, and the stop
/// is recorded in PP::stopped_.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer, nothing pending and the
///   expansion stack empty).
/// \param name The characters of the header name between its delimiters (not empty).
/// \param form The form of the header name.
/// \param flags The flags for the handler's find() (PP_INCLUDE_FLAG_*).
/// \param import true for #import.
/// \param loc The location of the header name, for the diagnostics and the include location.
/// \param range The range of the header name, for the diagnostics.
void PP_enterInclude(
    PP *pp,
    StringRef name,
    PPIncludeForm form,
    unsigned flags,
    bool import,
    SMLoc loc,
    SMRange range);

/// Mark the file being lexed read once in PP::enteredFiles_, for #pragma once (PP_enterInclude()
/// sets the same mark for #import): an #include of it does nothing from now on, by any top-level
/// buffer.
///
/// \param pp The preprocessor (must not be NULL), lexing an included file (PP::fileIdentity_ is
///   not 0).
void PP_markFileOnce(PP *pp);

/// At the end of an included file: record its guard macro in PP::enteredFiles_ if the file is
/// guarded (PP_GUARD_CLOSED) and not marked read once (see PP_markFileOnce()), stop lexing it,
/// pop the stack of open files and resume the including file where its #include ended, with its
/// conditionals, handle, identity and guard detection state. The conditionals still open in the
/// file that ends must have been reported already.
///
/// \param pp The preprocessor (must not be NULL).
/// \return false if no included file is open: nothing has been done.
bool PP_leaveFile(PP *pp);

/// Execute the directive whose name is the current token of the lexer, an identifier, if it is
/// a conditional directive: #if, #ifdef, #ifndef, #elif, #else or #endif (C11 6.10.1). A group
/// that is skipped is read here, up to the directive that makes a group processed or to the end
/// of the buffer. The expansion stack must be empty and nothing pending.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return false if the directive is not a conditional one: nothing has been read. Otherwise
///   true, and the current token of the lexer is the TOK_EOL or TOK_EOF that ends the last line
///   read.
bool PP_processConditional(PP *pp);

/// At the end of the active buffer: report each conditional opened in it that is still open,
/// the innermost first, at the directive name that opened it, and discard them.
///
/// \param pp The preprocessor (must not be NULL).
void PP_reportOpenConditionals(PP *pp);

/// Discard the conditionals opened in the active buffer that are still open, without reporting
/// them.
///
/// \param pp The preprocessor (must not be NULL).
void PP_discardOpenConditionals(PP *pp);

/// Every identifier is looked up, and most are not macros: the definition is kept in the
/// identifier itself (see PP::macros_), so that a lookup costs the same whatever the number of
/// macros defined.
///
/// \p pp is not read: the identifier table belongs to one preprocessor at a time. It stays so
/// that the call sites name the preprocessor whose macros they ask about, and so that a lookup
/// that depends on the preprocessor can replace this one without changing them.
///
/// \param pp The preprocessor (must not be NULL).
/// \param name An identifier.
/// \return the definition of the macro \p name, or NULL if it is not defined.
static inline PPMacro *PP_findMacro(PP *pp, UniqString *name) {
  (void)pp;
  return name->userData[PP_IDENT_SLOT];
}

/// Make \p macro the definition of \p name, in the identifier and in PP::macros_.
///
/// \param pp The preprocessor (must not be NULL).
/// \param name An identifier.
/// \param macro The definition (must not be NULL).
void PP_setMacro(PP *pp, UniqString *name, PPMacro *macro);

/// Remove the definition of \p name, if it has one.
///
/// \param pp The preprocessor (must not be NULL).
/// \param name An identifier.
void PP_removeMacro(PP *pp, UniqString *name);

/// Read the next token from the context stack (or the source when it is empty) and macro-expand
/// it: expansions are pushed as contexts and rescanned, until a token that is not expanded comes
/// up. An identifier naming a disabled macro is returned painted (TOKEN_FLAG_MACRO_PAINTED).
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param out Receives the token (must not be NULL).
void PP_expandNext(PP *pp, Token *out);

/// PP_expandNext() into PP::tok_, for PP_next(): an identifier `_Pragma` that comes up
/// unpainted executes the _Pragma operator (see PP_pragmaOperator()). The operator is not
/// executed in the arguments of a macro, which are read with PP_expandNext(): their tokens come
/// up again when the replacement list is rescanned.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return PP::tok_.
const Token *PP_expandNextTop(PP *pp);

/// Look for the '(' of a function-like macro invocation after its name, skipping white space
/// and new-lines. The search may leave contexts (enabling their macros), but not a barrier
/// context, and does not go past a directive. If the next token is not '(', the tokens that
/// were read are pushed back.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param lparenLoc Receives the location of the '(' if it was found; may be NULL.
/// \return true if the '(' was found (and consumed).
bool PP_findLParen(PP *pp, SMLoc *lparenLoc);

/// Replace \p tok, the name token of an invocation of the built-in function-like macro \p macro,
/// by the preprocessing number `0` or `1` (see PP_featureTestText()), written as an expansion line
/// of one token that starts at the name and ends at \p end (see PP_writeExpansionLine()). No
/// context is pushed and the macro is not disabled.
///
/// \param pp The preprocessor (must not be NULL).
/// \param macro The macro (must not be NULL).
/// \param tok The macro name token (must not be NULL); receives the number.
/// \param end The location where the invocation ends.
/// \param value The value.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
bool PP_writeFeatureTestResult(PP *pp, const PPMacro *macro, Token *tok, SMLoc end, bool value);

/// Expand an invocation of the built-in function-like macro \p macro, __has_feature,
/// __has_extension, __has_builtin, __has_attribute or __has_include (see the file comment of
/// PP.h), by its kind (PP_predefinedKind()): read the '(', the operand and the ')', and replace the
/// name by `0` or `1` (see PP_writeFeatureTestResult()). __has_include outside the expression of
/// #if and #elif is an error and is left as it is.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param macro The macro (must not be NULL), not disabled.
/// \param tok The macro name token (must not be NULL); receives the result.
/// \return false if the expansion line is too long: the error has been reported, \p tok is
///   unchanged and nothing is returned for the invocation.
bool PP_expandBuiltinFunction(PP *pp, const PPMacro *macro, Token *tok);

/// Read the next token without macro-expanding it: from the innermost context that is not
/// exhausted (popping the exhausted ones), or from the source.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \param stopAtDirective See PP_readSource().
/// \return the token, valid until the next read. TOK_EOF at the end of a barrier context.
const Token *PP_readToken(PP *pp, bool stopAtDirective);

/// Push a barrier context holding \p toks, so that PP_expandNext() expands them in isolation, as
/// if they were the rest of the input: an invocation cannot reach past them, and TOK_EOF comes
/// after the last. The contexts below it stay as they are, their macros disabled.
///
/// \param pp The preprocessor (must not be NULL).
/// \param toks vector<Token>: the tokens, moved into the context; left empty.
void PP_pushBarrier(PP *pp, VarSizeVector *toks);

/// Pop the barrier context pushed by PP_pushBarrier(), once PP_expandNext() has returned the
/// TOK_EOF at its end.
///
/// \param pp The preprocessor (must not be NULL); the barrier is the innermost context.
void PP_popBarrier(PP *pp);

/// Pop every context of the expansion stack, enabling their macros again.
///
/// \param pp The preprocessor (must not be NULL).
void PP_popAllContexts(PP *pp);

/// Evaluate the rest of the current directive as the expression of #if or #elif (C11
/// 6.10.1p4): macro-expand its tokens, evaluate `defined`, and compute the value. A character
/// constant follows the target's signedness of plain char or its type of wchar_t (see
/// PP_setTarget()).
///
/// \param pp The preprocessor. The current token of its lexer is the last token of the
///   directive before the expression (the directive name). The expansion stack is empty.
/// \param value Receives whether the value is not zero; false if the expression is invalid.
/// \return true if the expression is valid; otherwise an error has been reported. In both
///   cases the current token of the lexer is the TOK_EOL or TOK_EOF that ends the directive,
///   and the expansion stack is empty.
bool PP_evalCondition(PP *pp, bool *value);

#endif // PP_INTERNAL_H
