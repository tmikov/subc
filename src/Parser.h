#ifndef PARSER_H
#define PARSER_H

/// \file Parser.h
/// Parser - the recursive-descent parser of the compiler proper, over the token stream.
///
/// The parser has one function per construct of C11's grammar (Annex A) that needs one, and
/// calls sema (Sema.h) for every decision that needs the symbol table or the types: whether an
/// identifier names a type, what a declaration means, what an expression's type is. It knows the
/// grammar and nothing else.
///
/// Every token passes through one consumption function. A `#pragma pack` token
/// (CTOK_PRAGMA_PACK) is applied to sema's PragmaPack where Clang applies it: between external
/// declarations, among declaration specifiers (so at the start of a parameter declaration and
/// of a type name too), between the members of a structure or union, where a statement may start
/// (a statement is still wanted after it), and while a function body is skipped. Anywhere else it
/// is a token the grammar does not expect, with Clang's error (`expected expression`, `expected
/// identifier or '('` ...), and skipping a malformed construct consumes it without applying it, as
/// Clang does.
///
/// Recursion is bounded. The parser recurses only into brackets: a parenthesized declarator or
/// expression, the parameters of a function declarator, the bound of an array, a type name in
/// parentheses, the body of a structure or union, a compound statement. Each kind of bracket may be
/// nested PARSER_MAX_BRACKET_DEPTH deep, as in Clang (the depths are the token stream's, see
/// TokenStream_depth()); the next opener is the fatal error `bracket nesting level exceeded maximum
/// of 256`, after which the parser reads nothing more and every token is the end of the file.
/// Parameter lists have Clang's own limit too (PARSER_MAX_PROTOTYPE_DEPTH). Chains without brackets
/// (`!!!...x`, `a ? b : c ? ...`, `1 + 1 + ...`, `****p`, `if (a) while (b) ...`, `else if` after
/// `else if`) are parsed iteratively, on stacks of the parser's own.
///
/// The body of a function is skipped unless Parser_setParseBodies() was called: only its brackets
/// and its `#pragma pack` matter then. Parsed, it is told to an observer
/// (Parser_setBodyObserver()), and given back.
///
/// The memory of an expression or a statement ends with the external declaration it is in, but for
/// what a type, a declaration or an attribute keeps: the parser has sema make expressions in an
/// arena of its own, which it resets after each external declaration, and in the compilation's
/// arena those that are kept (see Sema_setArena()).
///
/// The error limit (SourceMgr_setErrorLimit()) only silences the diagnostics, as in Clang: the
/// parser goes on to the end.

#include "BumpAlloc.h"
#include "FixedSizePool.h"
#include "GrowableBuffer.h"
#include "Sema.h"
#include "TokenStream.h"

#include <stdbool.h>

/// How deep each kind of bracket, `(`, `[` and `{`, may be nested: Clang's default
/// `-fbracket-depth`.
#define PARSER_MAX_BRACKET_DEPTH 256

/// How deep the parameter lists of function declarators may be nested, as in Clang (its
/// ParmVarDecl's limit): a parameter type list nested deeper is the fatal error `function scope
/// depth exceeded maximum of 127`, after which the parser reads nothing more.
#define PARSER_MAX_PROTOTYPE_DEPTH 127

/// A function the parser calls with every token it consumes, in order, `#pragma pack` tokens
/// included (the driver prints them with `--debug`).
///
/// \param context The context given to Parser_setTokenObserver().
/// \param tok The token, valid only during the call.
typedef void (*ParserTokenObserver)(void *context, const CToken *tok);

/// A function the parser calls with each function whose body it parsed, valid or not.
///
/// \param context The context given to Parser_setBodyObserver().
/// \param fn The declaration of the definition; its body (Decl::u.function.body) is valid only
///   during the call.
typedef void (*ParserBodyObserver)(void *context, const Decl *fn);

/// What `break`, `continue` and `case` mean where the parser is, in a function body.
typedef struct ParserStmtContext {
  /// The innermost loop or `switch`: what `break` leaves; NULL for none.
  struct Stmt *breakTarget;
  /// The innermost loop: what `continue` continues; NULL for none.
  struct Stmt *continueTarget;
  /// The innermost `switch`: what `case` and `default` select in; NULL for none.
  struct Stmt *switchTarget;
} ParserStmtContext;

/// The state of the parser of one translation unit. All fields are private.
typedef struct Parser {
  /// The tokens.
  TokenStream *ts_;
  /// The semantic layer the parser reports to.
  Sema *sema_;
  /// Sema's source manager.
  SourceMgr *sm_;
  /// The end of the last token consumed, for joined string literals that of the last one: where
  /// Clang puts the caret of a missing `;`.
  SMLoc prevEnd_;
  /// Whether a fatal error cut the parse off: every token is then \c eof_.
  bool cutOff_;
  /// The number of parameter lists of function declarators being parsed, one inside the other.
  unsigned prototypeDepth_;
  /// Above 0 while tokens are skipped as Clang's SkipUntil() skips them: a numeric constant met
  /// is not converted, nor diagnosed (see TokenStream_setDeferNumbers()).
  unsigned skipping_;
  /// The end of the file, given after a cut-off.
  CToken eof_;
  /// The number of tokens synthesized before the current token of the stream, at most 2: with any,
  /// \c synth_ is the current token (see Parser_synthesizeSemi(), Parser_synthesizeWord()).
  unsigned synthCount_;
  /// The first synthesized token: a `;`, a word that a correction put in place of an identifier or
  /// before it, or an operator put back.
  CToken synth_;
  /// The second one: the corrected identifier after the keyword of its tag, or the corrected word
  /// after an operator put back.
  CToken synthNext_;
  /// The first token inside the parentheses of the parenthesized expression being parsed: an
  /// identifier there may have been meant as the start of a type name, for typo correction.
  SMLoc parenStart_;
  /// Whether a `:` belongs to what is around the tokens being parsed (Clang's ColonIsSacred): the
  /// one after the type name of a `_Generic` association, that of a conditional operator, that of
  /// a bit-field. `enum E :` then has no fixed underlying type (see Parser_setColonTaken()).
  bool colonTaken_;
  /// Whether the innermost scope is the body of a structure or union (Clang's isClassScope()),
  /// not that of an enumeration or a parameter list: `enum E : 3` may then be a bit-field.
  bool inRecord_;
  /// Called with every token consumed, or NULL.
  ParserTokenObserver observer_;
  /// The context of \c observer_.
  void *observerContext_;
  /// Whether function bodies are parsed (see Parser_setParseBodies()).
  bool parseBodies_;
  /// Called with each function whose body was parsed, or NULL.
  ParserBodyObserver bodyObserver_;
  /// The context of \c bodyObserver_.
  void *bodyObserverContext_;
  /// Where the statement being parsed is.
  ParserStmtContext stmtContext_;
  /// The preprocessor's observer of included files before Parser_init(), told of each event
  /// after the parser and set again by Parser_done(); its functions are NULL for none.
  PPIncludeObserver outerIncludeObserver_;
  /// DeclChunk[]: the derivations of the declarators being parsed, the innermost declarator's
  /// last.
  GrowableBuffer chunks_;
  /// DeclChunk[]: the pointer derivations of the levels of declarators being parsed, each level's
  /// waiting for the end of its direct declarator.
  GrowableBuffer pointers_;
  /// Decl *[]: the parameters of the function declarators being parsed.
  GrowableBuffer params_;
  /// IdentListName[]: the names of the identifier list being parsed; one has no other in it.
  GrowableBuffer identNames_;
  /// The operands of the binary operators being parsed (ParseExpr.c).
  GrowableBuffer operands_;
  /// The operators being parsed, waiting for their right operands (ParseExpr.c).
  GrowableBuffer operators_;
  /// The prefix operators and casts being parsed, waiting for their operand (ParseExpr.c).
  GrowableBuffer prefixes_;
  /// The closing tokens that skipping waits for, innermost last (Parser.c).
  GrowableBuffer skipFrames_;
  /// ParserBracket[]: the brackets open in an expression being skipped as not supported yet,
  /// innermost last (ParseExpr.c).
  GrowableBuffer skipBrackets_;
  /// An identifier after attributes in a block that is declared, and no type: as in Clang, it is
  /// neither an unknown type nor a declarator's name. NULL if there is none.
  SMLoc notName_;
  /// Expr *[]: the arguments of the calls and the expressions in the parentheses after a cast
  /// being parsed, the innermost last (ParsePostfix.c).
  GrowableBuffer callArgs_;
  /// GenericAssoc[]: the associations of the generic selections being parsed, the innermost
  /// one's last (ParsePostfix.c).
  GrowableBuffer genericAssocs_;
  /// OffsetOfDesignator[]: the components of the `__builtin_offsetof` designators being parsed,
  /// the innermost one's last (ParsePostfix.c).
  GrowableBuffer offsetofParts_;
  /// InitItem[]: the items of the brace-enclosed initializers being parsed, the innermost one's
  /// last (ParseInit.c).
  GrowableBuffer initItems_;
  /// InitDesig[]: the designators of the item being parsed (ParseInit.c).
  GrowableBuffer initDesigs_;
  /// PendingStmt[]: the statements that wait for a statement in them, innermost last
  /// (ParseStmt.c).
  GrowableBuffer pendingStmts_;
  /// Stmt *[]: the statements of the blocks being parsed, the innermost block's last
  /// (ParseStmt.c).
  GrowableBuffer stmtItems_;
  /// Decl *[]: what the declaration of a block being parsed declares so far (ParseDeclaration.c).
  GrowableBuffer groupDecls_;
  /// The state of constructs being parsed that recurse through brackets, kept off the stack:
  /// parenthesized type names (ParseExpr.c), structure, union and enumeration specifiers and
  /// member declarations (ParseTag.c); each element of Parser_frameSize() bytes.
  FixedSizePool frames_;
  /// The arena of the external declaration being parsed (Sema::cur), reset after each one.
  BumpAlloc declArena_;
} Parser;

/// Start a parser on \p ts, reporting to \p sema. The stream converts a numeric constant only
/// when it becomes the parser's current token outside a skip (see Parser_skipUntil()), as Clang
/// converts one only when it parses it.
///
/// From here to Parser_done() the parser is the preprocessor's observer of included files
/// (PP_setIncludeObserver()), comparing the `#pragma pack` value around each #include; it tells
/// the observer set before it, if any, of each event in turn, and Parser_done() sets that one
/// again.
///
/// \param p The parser to initialize (must not be NULL).
/// \param ts The tokens of the translation unit (must not be NULL), none read yet; they must
///   outlive the parser.
/// \param sema The semantic state, with its file scope open (must not be NULL); it must outlive
///   the parser.
void Parser_init(Parser *p, TokenStream *ts, Sema *sema);

/// Free the parser's memory and set again the preprocessor's observer of included files that
/// Parser_init() found. The declarations it made, and the expressions they keep, stay valid as long
/// as the compilation's arena (Sema::alloc).
///
/// \param p The parser (must not be NULL).
void Parser_done(Parser *p);

/// Call \p observer with every token consumed from now on.
///
/// \param p The parser (must not be NULL).
/// \param observer The function, or NULL for none.
/// \param context Passed to \p observer.
void Parser_setTokenObserver(Parser *p, ParserTokenObserver observer, void *context);

/// Parse the bodies of functions, or skip them.
///
/// \param p The parser (must not be NULL).
/// \param parse Whether to parse them: false after Parser_init().
void Parser_setParseBodies(Parser *p, bool parse);

/// Call \p observer with each function whose body was parsed; the body (Decl::u.function.body) is
/// valid until it returns.
///
/// \param p The parser (must not be NULL).
/// \param observer The function, or NULL for none.
/// \param context Passed to \p observer.
void Parser_setBodyObserver(Parser *p, ParserBodyObserver observer, void *context);

/// Parse the translation unit to its end (C11 6.9): each external declaration is declared
/// through sema; the body of a function definition is parsed (see Parser_setParseBodies()) or
/// skipped. The statements of each one, and the expressions that no type, declaration or attribute
/// keeps, are given back after it.
///
/// \param p The parser (must not be NULL).
void Parser_parseTranslationUnit(Parser *p);

/// Parse an expression (C11 6.5.17), as the parser does where the grammar has one. It is in the
/// arena sema makes expressions in (Sema::cur).
///
/// \param p The parser (must not be NULL).
/// \return the expression, or NULL after an error, or if it uses an invalid declaration (which is
///   not reported again).
Expr *Parser_parseExpression(Parser *p);

/// Parse a type name (C11 6.7.7), as the parser does in a cast or `sizeof`.
///
/// \param p The parser (must not be NULL).
/// \param type Receives the type (must not be NULL); `int` after an error.
/// \return false if the type name had an error that made it invalid.
bool Parser_parseTypeName(Parser *p, QualType *type);

/// \param p The parser (must not be NULL).
/// \return whether the parser is at the end of the file (or cut off).
bool Parser_atEnd(Parser *p);

#endif // PARSER_H
