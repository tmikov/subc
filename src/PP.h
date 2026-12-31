#ifndef PP_H
#define PP_H

/// \file PP.h
/// The preprocessor: translation phase 4 of C11 (5.1.1.2), on top of PPLex.
///
/// PP reads the preprocessing tokens of a source buffer, executes the preprocessing directives
/// and macro-expands the rest (C11 6.10.3), returning the resulting tokens one at a time from
/// PP_next(). Besides C11 it implements GNU line markers and the extensions of GCC and Clang
/// that the system headers of Linux use: named variable arguments and the comma rule, #warning,
/// #include_next and #pragma once; and #import and #pragma mark, which those of macOS use.
///
/// Macros are object-like or function-like, with the # and ## operators and __VA_ARGS__, and
/// #undef removes them. As a GNU extension, the variable arguments may be named by a last
/// parameter written `name...`; __VA_ARGS__ in the replacement list of such a macro does not
/// stand for them and is an ordinary identifier. In a variadic macro, a comma followed by ## and
/// the variable arguments is not a paste (GNU's comma rule). If the invocation has no argument for
/// them at all (`f(1)` for `f(a, ...)`, `g()` for `g(...)`; an empty argument after a comma is not
/// omitted) and no ## follows them, the comma is removed, with the white space before it; a comma
/// that is itself the right operand of ## is then not pasted either (`x ## , ## __VA_ARGS__` gives
/// x, as in Clang). Otherwise the comma stays, followed by the arguments unexpanded (as any
/// operand of ##), after one white space if white space came before them in the invocation, or by
/// a placemarker if they are empty. The names of the predefined macros and `defined`
/// are reserved (C11 6.10.8p2): #define or #undef of `defined` is an error, and of a predefined
/// macro name a warning (WARN_BUILTIN_MACRO_REDEFINED); in a system header there is no warning
/// for a reserved name that the preprocessor does not define (`__STDC_IEC_559__`).
///
/// #error reports an error and #warning a warning (WARN_PP_WARNING_DIRECTIVE) at the directive
/// name; the message is the tokens of the rest of the line. #line and GNU line markers
/// (`# 33 "file" 1 3`) set the presumed line and file; their operands, after the number of a line
/// marker, are macro-expanded first; the flags after the file name are checked and ignored; unlike
/// GCC, the line number must be at least 1 like that of #line, so GCC's `# 0 "<built-in>"` markers
/// are rejected. The conditional directives are #if, #ifdef, #ifndef, #elif, #else and #endif, with
/// the `defined` operator (C11 6.10.1). A conditional belongs to the buffer it was opened in:
/// those still open at the end of the buffer are reported there, and PP_stop() discards them
/// silently. In a skipped group malformed character constants and string literals are not
/// reported, and only the conditional directives are recognized.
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
/// GNU's #include_next has the operand forms, the diagnostics (with its own name in their
/// messages) and the effects of #include. In an included file it asks the handler to search after
/// the place where that file was found (PP_INCLUDE_FLAG_NEXT). In the top-level buffer it is
/// warned about (WARN_INCLUDE_NEXT_OUTSIDE_HEADER) and searches like #include.
///
/// A #pragma directive (C11 6.10.6) is delivered by PP_next() as a pragma run:
///
///     TOK_PRAGMA   token token ...   TOK_PRAGMA_END
///
/// TOK_PRAGMA is located at the word `pragma` of the directive. The tokens between are those of
/// the rest of the line, not macro-expanded (unless PP_setExpandedPragma() names the pragma, see
/// below), in the order written, with exactly one TOK_WHITESPACE between two tokens that white
/// space or comments separated, and none before the first one or after the last; an empty pragma
/// is a run without tokens. Its literals are lexed quietly, as for #error: a malformed one keeps
/// TOKEN_FLAG_ERROR and is not reported. TOK_PRAGMA_END has an empty range at the end of the line
/// (the start of its new-line, or the end of the buffer). The line produces no TOK_EOL. A consumer
/// that does not care about pragmas skips from TOK_PRAGMA to TOK_PRAGMA_END. In a skipped group
/// #pragma is ignored. Among the arguments of a macro
/// invocation it is an error, located at the directive name, and the line is dropped. Like any
/// directive, a #pragma before the #ifndef of an include guard or after its #endif means the file
/// is not guarded.
///
/// The _Pragma operator (C11 6.10.9) is delivered as the same run. It is recognized on the tokens
/// PP_next() returns, after macro expansion: an identifier `_Pragma` that is not painted (a
/// `_Pragma` that a macro of that name produces itself is), never in the operand of a directive,
/// where it is an ordinary identifier. It may come from a macro, its operand may be made by #, and
/// it may sit among the arguments of a macro invocation. It is followed by `(`, one string literal
/// and `)`, read after macro expansion, with any white space and new-lines between them, possibly
/// from another file. An encoding prefix of the literal is dropped, its contents are destringized
/// (`\"` becomes `"`, `\\` becomes `\`), written to a line of a "<scratch space>" buffer and lexed
/// quietly, with white space as for #pragma: those are the tokens of the run. TOK_PRAGMA has the
/// range of the `_Pragma` token, and TOK_PRAGMA_END an empty range at its start. Anything else
/// after `_Pragma`, a malformed literal and the end of the input included, is the error "_Pragma
/// takes a parenthesized string literal" at `_Pragma`: the tokens read before the offending one
/// are dropped, and the offending one is returned as if it came next, or executed if it is itself
/// the operator. A directive between `_Pragma` and the `)` that ends its operand is processed as
/// anywhere else: a #define takes effect and the operand may use it, a #pragma once is consumed
/// with its usual effect. Only a #pragma line that delivers a run ends the operator: that run is
/// the next token of the stream, so it is such an offending token, delivered while the operator
/// is not (GCC and Clang deliver the pragma and go on with the operand). After a fatal error has
/// stopped the preprocessor, the end of the input is not reported as such an offending token. A
/// comment that the destringized text leaves unterminated is the error "unterminated comment" at
/// `_Pragma`, and the run holds the tokens before it. `_Pragma` is the operator like a predefined
/// macro: while a macro of that name is defined, the identifier is that macro's, and once a
/// #define or #undef of the name has run, it is an ordinary identifier for every buffer that
/// follows. Neither directive is warned about.
///
/// A run whose first token is an identifier given to PP_setExpandedPragma() (not macro-expanded)
/// is delivered with the tokens after it macro-expanded, with the macros defined where the pragma
/// is: those of a #pragma line as the operand of #line is, up to the end of the line; those of a
/// _Pragma operator on their own, as if they were the rest of the input, so that an invocation
/// cannot reach past them, inside the macro expansion the operator may sit in, which goes on after
/// the run. The tokens of a _Pragma operator are located at the operator, as an expansion of
/// `_Pragma` invoked at it and ending at its `)`: __LINE__ among them is the line of that `)`,
/// __FILE__ the file of `_Pragma`, and a diagnostic is located at `_Pragma` with the note
/// "expanded from here" at the destringized text. An invocation with too many or too few
/// arguments among the tokens gives its macro name after the error, rather than nothing; an
/// unterminated one gives nothing. Their white space is as for any run, and `_Pragma` among them
/// is an ordinary identifier. Clang expands the operand of `#pragma pack` so (and prints it
/// unexpanded with -E).
///
/// A run whose first token is the identifier `once`, from #pragma or from _Pragma, is #pragma once
/// (an extension of GCC and Clang): it is executed and not delivered; in a skipped group it is
/// ignored like any #pragma. In an included file, the file is marked read once by its identity:
/// from then on an #include of a file whose identity the handler reports to be the same does
/// nothing, without a load, whatever its guard, in every top-level buffer, after a fatal error too.
/// A file may be guarded and marked; either is enough. In the top-level buffer, which has no
/// identity, #pragma once is the warning "#pragma once in main file"
/// (WARN_PRAGMA_ONCE_OUTSIDE_HEADER) and has no effect; if that buffer's file is then included from
/// itself, it is entered that one time, and its #pragma once counts there. Tokens after `once` are
/// the warning "extra tokens at end of #pragma once directive" (WARN_EXTRA_TOKENS), and `once`
/// still counts. For the directive, the warnings are located at the first extra token and at
/// `once`; for the operator, both at `_Pragma`. The operator takes effect where its `)` is read,
/// which may be in the file that includes the one with `_Pragma`.
///
/// #pragma mark (an extension of Clang, which Apple's headers use to name sections of a file) is a
/// comment, consumed and not delivered. When the first token after `pragma` is the identifier
/// `mark` (not macro-expanded, case-sensitive), the rest of the line is skipped as text, without
/// being lexed: a quote or the start of a comment in it means nothing and nothing is reported; a
/// backslash at its end continues it, as everywhere. In a skipped group, and among the arguments
/// of a macro invocation, it is like any #pragma; and like any directive, a #pragma mark before
/// the #ifndef of an include guard or after its #endif means the file is not guarded. A run of the
/// _Pragma operator whose first token is `mark` is dropped quietly: nothing about its text is
/// reported, a comment it leaves unterminated included.
///
/// #import (an extension of Clang and GCC) has the operand forms, the diagnostics (with its own
/// name in their messages; the nesting error stays "#include nested too deeply") and the effects
/// of #include, and asks the handler like #include, but reads a file at most once. If the file
/// the handler finds has been entered before, by any directive, in any top-level buffer, #import
/// does nothing; otherwise it enters the file. Either way the file is then marked read once, as
/// by #pragma once, before its first line is read: an #include or #import of it does nothing from
/// then on, whatever its guard, also from the file itself. The test is the identity the handler
/// reports, so a file reached under two names is one file. The top-level buffer has no identity:
/// a header that imports the main file enters it once (Clang does not enter it). A file that the
/// nesting error keeps out is not entered, and so neither recorded nor marked. There is no
/// #import_next.
///
/// The predefined macros of C11 6.10.8.1 and 6.10.8.2 are defined when the preprocessor is
/// initialized: __LINE__, __FILE__, __DATE__, __TIME__ (see PP_setDateTime()), __STDC__,
/// __STDC_HOSTED__ and __STDC_VERSION__ (201112L), __STDC_UTF_16__ and __STDC_UTF_32__; the
/// conditional feature macros of C11 6.10.8.3 are not. Each expands to one token, spelled on a
/// line of a "<scratch space>" buffer: the five constants, the date and the time once per
/// preprocessor, a file name or line number when it differs from the last one made. __LINE__ is
/// the presumed line where the outermost macro invocation that produced the name ends (for a name
/// written in the source, the line of its first character), __FILE__ the presumed file name where
/// that invocation starts, as a string literal that decodes to exactly the bytes of the name.
/// #undef removes a predefined macro, and #define replaces it with an ordinary one, for every
/// buffer that follows.
///
/// Clang's feature tests __has_feature(name), __has_extension(name), __has_builtin(name) and
/// __has_attribute(name) are built-in function-like macros, defined like the predefined ones (for
/// #ifdef and `defined` too) and expanded wherever a macro is, in #if and in text. An invocation
/// expands to the preprocessing number `1` or `0`, spelled once per preprocessor in a scratch
/// buffer, after looking the name up in the four lists given to PP_setFeatures() (without a call
/// all are empty): __has_feature to `1` if the name is one of the features, __has_extension if it
/// is one of the features or of the extensions, __has_builtin if it is one of the built-in
/// functions, __has_attribute if it is one of the attributes. Each looks only in its own lists. A
/// name written with two underscores in front and behind (`__name__`) is looked up without them,
/// except by __has_builtin, which looks the name up as written (`__builtin_expect`). The operand
/// is a single identifier. It is not macro-expanded, except that of __has_attribute: its tokens up
/// to the ')' that closes the invocation are macro-expanded first, as in Clang and GCC, and must
/// then be one identifier; operands of __has_attribute nested in each other, directly or through
/// macros, count against the limit of depth that nested macro arguments and operands of
/// __has_include share (see below). An invocation without '(', without an identifier, with more
/// than one token or without its ')' is an error of macro expansion and expands to `0`; so does
/// one during whose reading another error of macro expansion is reported (in the operand of
/// __has_attribute, which may have lost tokens to it, or in a directive among the lines of any of
/// them), even if a valid operand is left. #undef removes any of the names and #define replaces it
/// with an ordinary macro, with the warning of a predefined macro.
///
/// Clang's __has_include("name") and __has_include(<name>) is a built-in function-like macro
/// too, defined in the same way, with the same #define and #undef, and expanded only while the
/// expression of #if or #elif is read: there it expands to `1` if the include handler's find()
/// finds the file, asked as for an #include in the file that contains the directive and with no
/// flag, and to `0` if it does not or if there is no handler; nothing is loaded. find() is called
/// whenever the macro is expanded without an error, also in an operand whose value is not used
/// (`0 && __has_include(<x.h>)`), but not in a skipped group or an #elif that is not evaluated. If
/// the '(' comes from the source (not from a macro) and the next character, white space and
/// comments aside, is '<' or '"', the operand is a header name as written, in which nothing is
/// expanded; otherwise it is the tokens up to the ')' after macro expansion, put together into a
/// header name as for #include, where a ')' between '<' and '>' is part of the name. The ')'
/// after a header name as written may come from a macro. An invocation without '(', without a
/// header name, with an empty one, with a '<' without its '>', or with anything but ')' after the
/// name is an error of macro expansion and expands to `0`, as does one during whose reading another
/// error of macro expansion is reported, even if a header name is left; find() is not called
/// then. The '(' is looked for without macro
/// expansion, as for every function-like macro: unlike in Clang, which expands macros there,
/// `__has_include EMPTY (<a.h>)` with `EMPTY` defined empty, and `__has_include LP <a.h>)` with
/// `LP` defined as `(`, have no '('. Operands of __has_include nested in each other, directly or
/// through macros, count with the macro arguments pre-expanded one inside the other and the
/// operands of __has_attribute against one limit of depth: an invocation of __has_include or
/// __has_attribute past it is an error of macro expansion, its operand is skipped without macro
/// expansion, and it expands to `0`. Anywhere else (in text, in the operand of
/// #include or #line) the name is the error "'__has_include' must be used within a
/// preprocessing directive", an error of macro expansion, and is left as it is, with nothing
/// after it read; an argument of a macro that is stringized or not used is not expanded and so
/// is no error.
///
/// The preprocessor does not know the macros that describe the target (`__x86_64__`,
/// `__SIZE_TYPE__`, ...). The embedder writes them as #define lines with
/// Target_writePredefines() and preprocesses that text as a buffer of its own before the source,
/// so they are ordinary macros. The two things the preprocessor takes from the target are
/// whether plain char is signed and the type of wchar_t, for the character constants of #if (see
/// PP_setTarget()). The macros defined at any point can be listed with PP_getMacroNames() and
/// PP_formatMacroDefinition().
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
#include "ParseString.h"
#include "SmallVoidVector.h"
#include "StringBuffer.h"
#include "StringTable.h"
#include "Target.h"
#include "UintptrVoidTable.h"
#include "VoidVector.h"

/// The slot of UniqString::userData that the preprocessor claims: its macro definitions.
#define PP_IDENT_SLOT 0

/// The names for which the feature tests answer 1. A list that is empty may be NULL.
typedef struct PPFeatureLists {
  /// The language features: __has_feature(), and __has_extension() too.
  const StringRef *features;
  /// The number of \c features.
  size_t featureCount;
  /// The extensions offered beyond the features: __has_extension().
  const StringRef *extensions;
  /// The number of \c extensions.
  size_t extensionCount;
  /// The built-in functions: __has_builtin().
  const StringRef *builtins;
  /// The number of \c builtins.
  size_t builtinCount;
  /// The attributes of __attribute__: __has_attribute().
  const StringRef *attributes;
  /// The number of \c attributes.
  size_t attributeCount;
} PPFeatureLists;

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
  /// The identifier table, whose slot PP_IDENT_SLOT of UniqString::userData this preprocessor has
  /// claimed; NULL after PP_done() has released it.
  StringTable *identTable_;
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
  /// Number of macro arguments being pre-expanded and operands of __has_include and
  /// __has_attribute being read, one inside the other.
  unsigned argDepth_;
  /// The records of the operands of __has_include (PPHasIncludeOperand, see PPFeatureTest.c), one
  /// for each level of nesting reached so far, outermost first: those below
  /// PP::hasIncludeDepth_ are in use, the others wait to be reused. All are freed by PP_done().
  VoidVector hasIncludeOperands_;
  /// Number of operands of __has_include being read, one inside the other: the records of
  /// PP::hasIncludeOperands_ in use.
  size_t hasIncludeDepth_;
  /// Number of errors reported by macro expansion: an unterminated invocation, a wrong number of
  /// arguments, arguments or operands of __has_include or __has_attribute nested too deeply, an
  /// invalid paste, an expansion that is too large. Compared before and after reading the tokens
  /// of a directive.
  size_t expandErrors_;

  /// vector<Token>: the replacement lists of all macro definitions, back to back.
  VarSizeVector replacements_;
  /// vector<UniqString *>: the parameter names of all macro definitions, back to back.
  VarSizeVector paramNames_;
  /// Pool of PPMacro. A record is not returned to the pool before PP_done(), also when its
  /// macro is undefined or redefined: an expansion in progress may still refer to it.
  FixedSizePool macroPool_;
  /// Map from a macro name (UniqString *) to its PPMacro *, for going through the macros. The
  /// slot PP_IDENT_SLOT of UniqString::userData of a name in it is the same PPMacro *; that of
  /// every other identifier is NULL (see PP_findMacro()).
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
  /// True while PP_evalCondition() reads the expression of #if or #elif: __has_include is
  /// expanded only then.
  bool condExpr_;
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
  /// Whether what was read last, but for white space, is the end of the expansion of a macro
  /// without a token in it (see TOKEN_FLAG_AFTER_EMPTY_MACRO). Meaningful until PP_next() returns
  /// a token that is not white space.
  bool afterEmptyMacro_;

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

  /// True once PP_start() or PP_startFile() has been called: the date and time, the target and
  /// the include handler can no longer be set.
  bool started_;
  /// Whether plain char is unsigned in the target (see PP_setTarget()).
  bool charUnsigned_;
  /// Whether wchar_t is unsigned in the target (see PP_setTarget()).
  bool wcharUnsigned_;
  /// Indexed by LiteralEncoding: the size in bytes of a code unit of the encoding in the target
  /// (see PP_setTarget()).
  unsigned char unitSizes_[LITERAL_ENCODING_UTF32 + 1];
  /// The names for which the feature tests answer 1, a copy of what PP_setFeatures() was given;
  /// every list empty without a call.
  PPFeatureLists featureLists_;
  /// Indexed by the value 0 or 1: the scratch text of that number, the expansion of the feature
  /// tests, once it has been made; {NULL, NULL} before.
  SMRange featureTestText_[2];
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
  /// The copy of the include observer; its functions are NULL if none is set.
  PPIncludeObserver includeObserver_;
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
  /// UniqString * of the macro that guards it, NULL if it is not known to be guarded, or the mark
  /// of a file read once (#pragma once; an address that no UniqString has, private to
  /// PPInclude.c). An entry, whatever its value, also says that the file was entered before (see
  /// \c includeLimitHit_).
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

  /// vector<Token>: the tokens of the pragma run that is ready or being delivered, between its
  /// TOK_PRAGMA and its TOK_PRAGMA_END (see the file comment).
  VarSizeVector pragmaToks_;
  /// The TOK_PRAGMA of the last run made ready.
  Token pragmaStart_;
  /// The TOK_PRAGMA_END of the last run made ready.
  Token pragmaEnd_;
  /// Index in \c pragmaToks_ of the next token PP_next() delivers.
  size_t pragmaPos_;
  /// True from the moment a run is made ready until PP_next() has returned its TOK_PRAGMA_END:
  /// after returning the TOK_PRAGMA, PP_next() returns the tokens of the run without reading
  /// the source.
  bool pragmaActive_;
  /// True once a #define or #undef of `_Pragma` has run: the identifier is no longer the
  /// operator, in this buffer and every one that follows (see the file comment).
  bool pragmaOpRemoved_;
  /// vector<const UniqString *>: the names given to PP_setExpandedPragma().
  VarSizeVector expandedPragmas_;
  /// True while the operand of a pragma named by PP_setExpandedPragma() is macro-expanded: an
  /// invocation with too many or too few arguments then gives its macro name, after the error,
  /// as in Clang, rather than nothing (an unterminated one still gives nothing).
  bool expandingPragmaOperand_;
  /// True after a fatal error has stopped the preprocessor, until the next top-level buffer: the
  /// end of the input that comes next is not the end of the user's source.
  bool stopped_;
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
///   an expansion buffer. The identifiers hold the macro definitions in slot PP_IDENT_SLOT of
///   UniqString::userData, so PP_init() claims the table (StringTable_claimUserData()) and
///   PP_done() releases it: no other preprocessor, or other client of the user data, may use the
///   table in between, and a debug build asserts that the table is not claimed already. PP_done()
///   writes into the identifiers to take the definitions out, so the table, and the allocator of
///   its strings, must still be alive when it runs.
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

/// Set the target the source is preprocessed for. May be called only before the first
/// PP_start() or PP_startFile(). Without a call, or with NULL, plain char is signed and wchar_t
/// is a signed 4-byte type.
///
/// The target is used for the character constants of #if and #elif only: the signedness of plain
/// char and the type of wchar_t (Target::wcharType). With an unsigned char, an unprefixed
/// single-character constant has the value of the character as an unsigned char, a
/// multi-character constant keeps its 32-bit value, and both are unsigned operands of the
/// expression. An `L` constant has the value of its code unit as a wchar_t: sign-extended from
/// the width of wchar_t when it is signed, zero-extended and an unsigned operand when it is
/// unsigned. (The `u` and `U` constants, char16_t and char32_t, are zero-extended and unsigned
/// operands on every target.)
///
/// \param pp The preprocessor (must not be NULL), never started.
/// \param target The target, or NULL. It is read during the call and need not outlive it.
void PP_setTarget(PP *pp, const Target *target);

/// Set the names for which __has_feature(), __has_extension(), __has_builtin() and
/// __has_attribute() answer 1. May be called only before the first PP_start() or
/// PP_startFile(). Without a call every list is empty. The structure is copied; the arrays and
/// the characters of the names must stay valid until PP_done().
///
/// \param pp The preprocessor (must not be NULL), never started.
/// \param lists The lists (must not be NULL).
void PP_setFeatures(PP *pp, const PPFeatureLists *lists);

/// Have the runs whose first token is the identifier \p name delivered with the tokens after it
/// macro-expanded (see the file comment). May be called only before the first PP_start() or
/// PP_startFile(), any number of times. Without a call no run is expanded.
///
/// \param pp The preprocessor (must not be NULL), never started.
/// \param name An identifier of the identifier table given to PP_init() (must not be NULL), not
///   `once` or `mark`, which the preprocessor consumes itself.
void PP_setExpandedPragma(PP *pp, const UniqString *name);

/// Release the resources of the preprocessor, including its macro definitions. Calling it again
/// is harmless. The buffers added to the SourceMgr stay there, and locations in them stay
/// usable. It takes the macro definitions out of the identifiers (slot PP_IDENT_SLOT of
/// UniqString::userData), so the identifier table given to PP_init() and the allocator of its
/// strings must still be alive, and releases the claim of the table, which another preprocessor may
/// then use.
///
/// \param pp The preprocessor (must not be NULL).
void PP_done(PP *pp);

/// \param pp The preprocessor (must not be NULL).
/// \return the source manager the preprocessor reports diagnostics to.
static inline SourceMgr *PP_getSourceMgr(const PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  return PPLex_getSourceMgr(&pp->lex_);
}

/// \param pp The preprocessor (must not be NULL), not done.
/// \return the identifier table given to PP_init().
static inline StringTable *PP_getIdentTable(const PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  return pp->identTable_;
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
/// expansion in progress, the conditionals still open, the included files still open and the
/// rest of a pragma run being delivered, without reporting anything. Another buffer can be started
/// afterwards.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
void PP_stop(PP *pp);

/// Return the next token of the preprocessed buffer: an expanded token, TOK_WHITESPACE,
/// TOK_EOL, a token of a pragma run (TOK_PRAGMA, the tokens of the pragma, TOK_PRAGMA_END; see
/// the file comment), or TOK_EOF at the end of the buffer (and on every call after that), or after
/// a fatal error that stopped the preprocessor.
///
/// \param pp The preprocessor (must not be NULL, with an active buffer).
/// \return the token. It stays valid until the next call of PP_next() or PP_stop().
const Token *PP_next(PP *pp);

/// Append the names of all macros that are defined now to \p names (vector of UniqString *),
/// in no particular order. The predefined macros are included. The names belong to the
/// preprocessor's identifier table and must not be freed.
///
/// \param pp The preprocessor (must not be NULL).
/// \param names Receives the names (initialized, must not be NULL).
void PP_getMacroNames(PP *pp, SmallVoidVector *names);

/// Append the definition of a macro to \p out in the form of a #define directive without the
/// "#define " in front: the name, the parameter list if it is function-like, a space, and the
/// replacement list. This is the form `clang -dM` prints: the parameters are separated by `,`
/// without spaces, the variable arguments are `...` or `name...`, a single space follows the name
/// or the `)` even when the replacement list is empty, and the tokens of the replacement list are
/// spelled as written, without line splices, with one space wherever the definition has white
/// space or a comment between two of them. A predefined constant is its name, a space and its
/// value.
///
/// \param pp The preprocessor (must not be NULL).
/// \param name The macro name (must not be NULL).
/// \param out Receives the definition, appended (initialized, must not be NULL).
/// \return false, appending nothing, if \p name is not defined as a macro, or if it is one of
///   __FILE__, __LINE__, __DATE__ and __TIME__ in their predefined meaning.
bool PP_formatMacroDefinition(PP *pp, UniqString *name, StringBuffer *out);

#endif // PP_H
