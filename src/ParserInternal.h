#ifndef PARSERINTERNAL_H
#define PARSERINTERNAL_H

/// \file ParserInternal.h
/// What the parts of the parser share: the token layer, brackets and skipping (Parser.c), and
/// the entry points of declarations (ParseDecl.c, ParseDeclarator.c, ParseDeclaration.c) and
/// expressions (ParseExpr.c) that the others call. Not part of the parser's interface.
///
/// After an error the parser does what Clang's does, by what the error leaves (see SemaExpr.h).
/// An expression, maybe one with an error in it (EXPR_ERROR_MARKS): the parse goes on as after any
/// other, a missing bracket is reported, a declaration is initialized. NULL, nothing: the error was
/// reported, and whoever asked for the expression skips to where Clang goes on, its own closing
/// bracket, a comma or the end of the declaration. Most report no missing bracket then; a
/// subscript, a brace-enclosed list, `_Alignas` and an attribute do, as in Clang. No state of the
/// parser says that an expression failed. Two deviations: where Clang then gives up the rest of the
/// file (nothing is left inside a bracket that stays open), the parse goes on with the next
/// declaration; and an undeclared identifier is reported where it stands.

#include "CompilerSupport.h"
#include "Parser.h"
#include "SemaAvailability.h"
#include "SemaExpr.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

// ---------------------------------------------------------------------------------------------
// Stacks on GrowableBuffers

/// \param gb A buffer holding an array of elements of \p size bytes.
/// \param size The size of an element.
/// \return the number of elements.
static inline size_t ParserStack_count(const GrowableBuffer *gb, size_t size) {
  return gb->used / size;
}

/// Append an element.
///
/// \param gb A buffer holding an array of elements of \p size bytes.
/// \param elem The element, not in the buffer.
/// \param size The size of an element.
static inline void ParserStack_push(GrowableBuffer *gb, const void *elem, size_t size) {
  GrowableBuffer_append(gb, elem, size);
}

/// Append an element, for the caller to write.
///
/// \param gb A buffer holding an array of elements of \p size bytes.
/// \param size The size of an element.
/// \return the element, valid until the buffer grows.
static inline void *ParserStack_add(GrowableBuffer *gb, size_t size) {
  if (UNLIKELY(gb->capacity - gb->used < size))
    GrowableBuffer_ensureCapacity(gb, gb->used + size);
  void *elem = gb->data + gb->used;
  gb->used += size;
  return elem;
}

/// \param gb A buffer holding an array of elements of \p size bytes, not empty.
/// \param size The size of an element.
/// \return the last element, valid until the buffer grows.
static inline void *ParserStack_top(const GrowableBuffer *gb, size_t size) {
  assert(gb->used >= size && "an element is there");
  return gb->data + gb->used - size;
}

/// Drop the elements from \p count on.
///
/// \param gb A buffer holding an array of elements of \p size bytes.
/// \param count The number of elements to keep, at most their number.
/// \param size The size of an element.
static inline void ParserStack_truncate(GrowableBuffer *gb, size_t count, size_t size) {
  gb->used = count * size;
}

// ---------------------------------------------------------------------------------------------
// Tokens (Parser.c)

/// \param p The parser.
/// \return the current token: the next one to consume, a `#pragma pack` token included. After a
///   cut-off, the end of the file.
const CToken *Parser_tok(Parser *p);

/// Apply the current token, a `#pragma pack`, to sema's PragmaPack, and consume it.
///
/// \param p The parser.
void Parser_applyPragma(Parser *p);

/// \param p The parser.
/// \return the kind of the current token (see CToken::kind).
static inline int Parser_kind(Parser *p) {
  return Parser_tok(p)->kind;
}

/// \param p The parser.
/// \return the canonical keyword of the current token (see Ident::canonical), or KW_NONE if it
///   is not a keyword.
Keyword Parser_keyword(Parser *p);

/// \param p The parser.
/// \return where the current token starts.
static inline SMLoc Parser_tokLoc(Parser *p) {
  return Parser_tok(p)->range.start;
}

/// \param p The parser.
/// \return the token after the current one, without consuming anything. It may be a `#pragma
///   pack` token: nothing after one is read until it is consumed.
const CToken *Parser_peekNext(Parser *p);

/// \param p The parser.
/// \return the second token after the current one, as Parser_peekNext() gives the first; the first
///   again if nothing is read after it.
const CToken *Parser_peekSecond(Parser *p);

/// Say whether a `:` belongs to what is around the tokens parsed from here on. As in Clang, it does
/// in the type name of a `_Generic` association, in the second operand of a conditional operator
/// and in the declarator of a member, and does not in the parentheses of an expression, of a cast,
/// of `sizeof`, `_Alignof` or `__typeof__`; anything else (the parentheses of a builtin or of a
/// parameter list, the body of a structure) leaves it as it is.
///
/// \param p The parser.
/// \param taken Whether it does.
/// \return whether it did before, to give back at the end.
static inline bool Parser_setColonTaken(Parser *p, bool taken) {
  bool before = p->colonTaken_;
  p->colonTaken_ = taken;
  return before;
}

/// Consume the current token (never the end of the file). A `#pragma pack` token consumed so is
/// not applied.
///
/// \param p The parser.
/// \return its range.
SMRange Parser_consume(Parser *p);

/// Consume the current token if it is of kind \p kind.
///
/// \param p The parser.
/// \param kind A token kind.
/// \return whether it was.
bool Parser_tryConsume(Parser *p, int kind);

/// Put the keyword or identifier \p name before the current token, as the current token, at \p
/// range: Clang's recovery from a typo of it (see Sema_actOnIdentifier(),
/// Sema_correctStatementName()), or from a tag without its keyword (see Sema_reportMissingTag()).
/// The current token may itself be a synthesized one, not two.
///
/// \param p The parser.
/// \param name The word.
/// \param range Where the identifier it replaces was written.
void Parser_synthesizeWord(Parser *p, const char *name, SMRange range);

/// Put a token already consumed before the current token, as the current token (Clang's
/// UnconsumeToken()). The end of the last token stays where it is. The current token may itself be
/// a synthesized one, not two.
///
/// \param p The parser.
/// \param kind Its kind: a punctuator that is no bracket.
/// \param range Its range.
void Parser_putBack(Parser *p, TokenKind kind, SMRange range);

/// Parse a cast-expression (C11 6.5.4), the current token its first.
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parseCastExpression(Parser *p);

/// Make the current token a synthesized `;` (Clang's recovery after a structure, union or
/// enumeration specifier that a `;` should follow): Parser_tok() gives a `;` at the place of the
/// current token, whose consumption reads nothing; the current token follows it. Nothing happens
/// after a cut-off.
///
/// \param p The parser.
void Parser_synthesizeSemi(Parser *p);

/// Report an error at the current token: `expected X`, X given.
///
/// \param p The parser.
/// \param what What was expected, as Clang spells it: `')'`, `identifier or '('`.
void Parser_errorExpected(Parser *p, const char *what);

// ---------------------------------------------------------------------------------------------
// Brackets (Parser.c)

/// An open bracket that the parser expects to be closed.
typedef struct ParserBracket {
  /// The kind of the opener: TOK_LPAREN, TOK_LBRACKET or TOK_LBRACE.
  int open;
  /// The kind of the closer.
  int close;
  /// Where the opener is.
  SMLoc openLoc;
} ParserBracket;

/// Consume the current token, an opener, after checking the bracket limit: when
/// PARSER_MAX_BRACKET_DEPTH openers of its kind are open already, it is the fatal error `bracket
/// nesting level exceeded maximum of 256` with the note `use -fbracket-depth=N to increase
/// maximum nesting level`, the opener is not consumed and the parse is cut off.
///
/// \param p The parser.
/// \param br Receives the bracket (set also when the parse is cut off).
/// \return false if the parse was cut off.
bool Parser_openBracket(Parser *p, ParserBracket *br);

/// Consume the closer of \p br. A `;` right before the closer is Clang's `unexpected ';' before
/// ')'`, consumed with it; most callers go on as if it was not there. If the closer is not the
/// current token: Clang's `expected ')'` (or `']'`, `'}'`) with the note `to match this '('` at the
/// opener; then, unless the current token is a closer of any kind, skip to the closer, stopping at
/// a `;`, and consume it if it is found.
/// A bracket that no closer closes stays open to the end of the statement or of the external
/// declaration, as in Clang: skipping stops at its closer (see Parser_skipUntil()), and it counts
/// against the limit.
///
/// \param p The parser.
/// \param br The bracket.
/// \return whether the closer was the current token.
bool Parser_closeBracket(Parser *p, const ParserBracket *br);

/// What Parser_endBracket() found.
typedef enum BracketEnd {
  /// The closer, the current token.
  BRACKET_CLOSED,
  /// The closer, after a `;` reported as unexpected before it.
  BRACKET_CLOSED_AFTER_SEMI,
  /// The closer, after tokens that were skipped to it.
  BRACKET_CLOSED_LATER,
  /// No closer: the bracket stays open.
  BRACKET_LEFT_OPEN,
} BracketEnd;

/// Parser_closeBracket() for a caller that needs to know where the closer was if it was not the
/// current token.
///
/// \param p The parser.
/// \param br The bracket.
/// \return where the closer was.
BracketEnd Parser_endBracket(Parser *p, const ParserBracket *br);

/// Cut the parse off after a fatal error: from then on every token is the end of the file.
///
/// \param p The parser.
/// \param loc Where the end of the file is said to be: where the fatal error is.
void Parser_cutOff(Parser *p, SMLoc loc);

// ---------------------------------------------------------------------------------------------
// Skipping (Parser.c)

/// Flags of Parser_skipUntil().
enum {
  /// Stop before a `;` that is not one of the tokens looked for.
  PARSER_SKIP_STOP_AT_SEMI = 1,
  /// Stop before the token looked for instead of consuming it.
  PARSER_SKIP_STOP_BEFORE_MATCH = 2,
  /// The tokens skipped are ones Clang parses (an initializer, a declaration list, the arguments
  /// of an attribute): the numeric constants among them are converted and diagnosed, which a
  /// skip does not do otherwise (see TokenStream_setDeferNumbers()).
  PARSER_SKIP_CONVERT_NUMBERS = 4,
};

/// Skip tokens until one of kind \p kind1 or \p kind2, as Clang's Parser::SkipUntil() does:
/// brackets and `? :` pairs are skipped as units; a closer is skipped unless an opener of its
/// kind is open outside and it is not the first token skipped (it then belongs to that opener:
/// skipping stops before it); the end of the file stops it. The numeric constants skipped are
/// not converted, nor diagnosed, as in Clang, unless PARSER_SKIP_CONVERT_NUMBERS.
///
/// \param p The parser.
/// \param kind1 A token kind.
/// \param kind2 Another token kind, or 0 for none.
/// \param flags PARSER_SKIP_* bits.
/// \return whether a token of kind \p kind1 or \p kind2 was found.
bool Parser_skipUntil(Parser *p, int kind1, int kind2, unsigned flags);

/// Skip what is left of a declaration that cannot be parsed, as Clang's SkipMalformedDecl()
/// does, without converting the numeric constants (see Parser_skipUntil()): up to and including the
/// next `;`, skipping brackets as units; after a braced block, only an optional `;` more unless a
/// `,` or `{` follows it; stopping before an unmatched `}` and at the end of the file.
///
/// \param p The parser.
void Parser_skipMalformedDecl(Parser *p);

/// How many brackets of each kind are open.
typedef struct BracketDepths {
  /// The parentheses.
  int parens;
  /// The square brackets.
  int squares;
  /// The braces.
  int braces;
} BracketDepths;

/// \param p The parser.
/// \return how many brackets are open.
BracketDepths Parser_bracketDepths(Parser *p);

/// Forget the brackets that a statement or an external declaration left open. Nothing happens after
/// a cut-off.
///
/// \param p The parser.
/// \param depths How many were open before it.
void Parser_restoreDepths(Parser *p, BracketDepths depths);

// ---------------------------------------------------------------------------------------------
// Declarations (ParseDecl.c, ParseDeclarator.c, ParseDeclaration.c, ParseExternal.c)

/// \param p The parser.
/// \param tok A token.
/// \return whether \p tok is an identifier that names a type here: a typedef name.
bool Parser_isTypeIdentifier(Parser *p, const CToken *tok);

/// Report the use of a typedef name (see Sema_checkAvailability()), once, where Clang looks it up
/// first: that may be before the specifiers it is one of are parsed, at the start of a statement or
/// after a declarator.
///
/// \param p The parser.
/// \param tok A token; nothing for one that is not a typedef name here.
void Parser_useTypeName(Parser *p, const CToken *tok);

/// \param p The parser.
/// \param tok A token.
/// \return whether \p tok can start a type name: a type specifier or qualifier keyword, or a
///   typedef name.
bool Parser_isTypeNameStart(Parser *p, const CToken *tok);

/// \param p The parser.
/// \param tok A token.
/// \return whether \p tok can start declaration specifiers: a type name, a storage class,
///   `_Thread_local`, a function specifier or `_Alignas`; or as in Clang `__attribute__`, or
///   `_Static_assert`, a declaration of its own.
bool Parser_isDeclarationSpecifier(Parser *p, const CToken *tok);

/// Parse declaration specifiers (C11 6.7.1-6.7.5), as many as there are, applying a `#pragma
/// pack` among them, as Clang does. An identifier is a
/// typedef name only when no type specifier is written yet and a typedef of that name is
/// visible; otherwise it is the declarator's name, unless no type specifier is written yet and
/// the token after it cannot follow a declarator's name (or this is a type name): it is then a
/// type name that is not declared, Clang's `unknown type name 'x'` (`_Float16`: `_Float16 is not
/// supported`), and the specifiers are invalid.
///
/// \param p The parser.
/// \param ds The specifiers, initialized.
/// \param context Where the declaration is.
void Parser_parseDeclarationSpecifiers(Parser *p, DeclSpec *ds, DeclaratorContext context);

/// Parse a structure, union or enumeration specifier (C11 6.7.2.1-6.7.2.3), the current token
/// being its keyword, and add it to \p ds: its head (GNU attributes, the tag, an enumeration's
/// fixed underlying type), its body if it has one, and Clang's recovery when a `;` is missing
/// after it (see ParseTag.c).
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param context Where the declaration is.
void Parser_parseTagSpecifier(Parser *p, DeclSpec *ds, DeclaratorContext context);

/// \return the size of the elements of Parser::frames_: large enough for a ParsedTypeName and
///   for what ParseTag.c keeps there.
size_t Parser_frameSize(void);

/// What a declaration of a block or of a `for` declares, in the arena of statements.
typedef struct DeclGroup {
  /// The declarations in order, invalid ones too, a tag its specifiers define or declare first;
  /// NULL if there are none.
  Decl **decls;
  /// Their number.
  size_t count;
} DeclGroup;

/// Parse a declaration (C11 6.7) at file scope, in a block or in the first clause of a `for`, or a
/// function definition at file scope (6.9.1), and declare each of its declarators through sema in
/// the current scope, with Clang's recovery (its ParseDeclGroup()):
/// - a first declarator without a name gives up the declaration (Parser_skipMalformedDecl());
/// - GNU attributes follow a function declarator (and a misplaced `_Noreturn`); then any
///   declarator may have an asm label, GNU attributes and an initializer, and a declarator after
///   a comma GNU attributes before it, all its own; after an error in the asm label of the first
///   declarator, the declaration ends there; after one that leaves nothing of an initializer, the
///   tokens up to the next `,` or `;` are skipped;
/// - a function declarator that is followed neither by what ends a declarator nor by the start
///   of a definition (a `:` is one without an identifier list, as in Clang) is `expected function
///   body after function declarator`, unless a declaration specifier follows (a missing `;`):
///   nothing is declared, and the rest is skipped to the next `;`; not at file scope, one followed
///   by a `{` is `function definition is not allowed here` at it: nothing is declared, and the body
///   is skipped (Parser_skipMalformedDecl()); anything else is a missing `;`;
/// - a comma followed, on the next line, by a token that cannot start a declarator was meant
///   for a `;`: `expected ';' at end of declaration` at the comma, and the declaration ends;
/// - once a declarator is invalid (Declarator::invalid, set by the parser or by sema), every later
///   one of the declaration is left out, as Clang's Declarator keeps its invalid flag from one
///   declarator to the next; so is every later one after a type specifier reported as an error;
/// - the `;` is expected as Parser_expectSemi() does, with `expected ';' after top level
///   declarator`, in a block `expected ';' at end of declaration`; that of a `for` is left to its
///   parser, there or not; when it is missing, the parse goes on if a declaration specifier
///   follows, else the rest of the declaration is skipped (Parser_skipMalformedDecl()).
///
/// \param p The parser.
/// \param context DECLARATOR_FILE, DECLARATOR_BLOCK or DECLARATOR_FOR.
/// \param leading The GNU attributes before the declaration, moved to its specifiers.
/// \param leadingRange Where they are written.
/// \param out Receives what it declares; NULL at file scope, where the scope keeps it.
void Parser_parseDeclaration(
    Parser *p,
    DeclaratorContext context,
    AttrList *leading,
    SMRange leadingRange,
    DeclGroup *out);

/// Keep what the scope of the parameters of a function derivation made visible, before it closes,
/// for the body of a definition (see DeclChunk::u.function.visible).
///
/// \param p The parser.
/// \param c The derivation.
void Parser_keepVisible(Parser *p, DeclChunk *c);

/// Parse the declaration list of a function definition with an identifier list (C11 6.9.1p6), the
/// current token being the first after its declarator, in a scope that is closed at the end, as
/// Clang's ParseKNRParamDeclarations(): each declaration declares parameters (see
/// Sema_actOnListedParam()). One without a declarator is `declaration does not declare a
/// parameter`, a storage class other than `register` `invalid storage class specifier in function
/// declarator`, once, and dropped; without its `;`, `expected ';' at end of declaration`, after
/// which the tokens up to the next `;` or to a `{`, the body's, are skipped. The names that are not
/// declared are then parameters of type `int` (see Sema_finishListedParams()).
///
/// \param p The parser.
/// \param c The function derivation of the declarator, which gets the parameters.
void Parser_parseDeclarationList(Parser *p, DeclChunk *c);

/// Parse the rest of a function definition, the current token being the `{` of its body, a `:`,
/// or after an identifier list the start of its declaration list: with `typedef`, that is `function
/// definition declared 'typedef'` there. The declaration list is parsed first (see
/// Parser_parseDeclarationList()): without a `{` then, that is `expected function body after
/// function declarator`, and nothing is declared unless one is found before a `;`. Then warn about
/// the attributes after its declarator (Clang's `GCC does not allow 'x' attribute in this position
/// on a function definition`, for those GCC knows), declare it as a definition and parse the body.
///
/// \param p The parser.
/// \param ds The specifiers.
/// \param d The declarator, whose first derivation is a function.
/// \param uses What the declaration uses, which is given before the body.
void Parser_parseFunctionDefinition(Parser *p, const DeclSpec *ds, Declarator *d, DeclUses *uses);

/// Expect the `;` that ends a declaration, as Clang's ExpectAndConsumeSemi() does: a `)` or `]`
/// right before it is `extraneous ')' before ';'` and both are consumed; a `:` or `,` instead of
/// it, a common typo, is \p message at it, and it is consumed as the `;`; anything else is
/// \p message at the end of the previous token, and nothing is consumed.
///
/// \param p The parser.
/// \param message The error, without its location.
/// \return false if the `;` is missing.
bool Parser_expectSemi(Parser *p, const char *message);

/// Consume a stray `;`, the current token, and those right after it on its line, then report one
/// for all of them: Clang's extension warning `extra ';' outside of a function` at the first. The
/// token after them is read before, so that what the preprocessor says of it comes first.
///
/// \param p The parser.
/// \param place Where it is: `outside of a function`, `inside a struct`, `inside a union`.
void Parser_parseExtraSemi(Parser *p, const char *place);

/// Parse `_Static_assert ( constant-expression , string-literal ) ;`, the current token being
/// `_Static_assert`, at file scope, in a block or among the members of a structure or union, as
/// Clang's ParseStaticAssertDeclaration() does, and act on it (see Sema_actOnStaticAssert()).
///
/// \param p The parser.
/// \return the declaration, or NULL after an error in its syntax.
Decl *Parser_parseStaticAssert(Parser *p);

/// Parse a declarator, its derivations appended to the parser's stack of derivations.
///
/// \param p The parser.
/// \param ds The specifiers before it.
/// \param d Receives the declarator; its chunks are set by Parser_finishDeclarator().
/// \param context Where it is parsed.
/// \return where its derivations start on the stack: give it to Parser_finishDeclarator(), then
///   to Parser_popChunks().
size_t
Parser_parseDeclarator(Parser *p, const DeclSpec *ds, Declarator *d, DeclaratorContext context);

/// Point \p d at its derivations, the elements of the stack from \p base on. The pointer stays
/// valid until the stack grows.
///
/// \param p The parser.
/// \param d The declarator.
/// \param base What Parser_parseDeclarator() returned.
void Parser_finishDeclarator(Parser *p, Declarator *d, size_t base);

/// A type name parsed, whose type is not made yet (see Parser_beginTypeName()).
typedef struct ParsedTypeName {
  /// The specifier-qualifier list.
  DeclSpec ds;
  /// The abstract declarator, its derivations on the parser's stack.
  Declarator d;
  /// Where its derivations start on the stack.
  size_t base;
  /// What Sema_markAgain() gave before it.
  size_t mark;
} ParsedTypeName;

/// What a type name gives.
typedef enum TypeNameResult {
  /// Its type, which may be one with an error in it (see QualType_hasError()).
  TYPE_NAME_VALID,
  /// No type, once it was parsed. Nothing is left of the expression it is in.
  TYPE_NAME_INVALID,
  /// As TYPE_NAME_INVALID, but the error was one of the parse: Clang gives up a cast or a `sizeof`
  /// there.
  TYPE_NAME_MALFORMED,
} TypeNameResult;

/// Parse a type name (C11 6.7.7), a specifier-qualifier list (checked as Clang's
/// ParseSpecifierQualifierList() does) and an abstract declarator, without making its type yet:
/// Clang makes the type of a parenthesized type name (of `sizeof`, a cast, `__typeof__`) once
/// its `)` is matched, which orders the diagnostics. Nothing else may be parsed that is left on
/// the stack of derivations before Parser_endTypeName().
///
/// \param p The parser.
/// \param tn Receives the parse.
void Parser_beginTypeName(Parser *p, ParsedTypeName *tn);

/// Parser_beginTypeName() for a type name that is an operand of its own, as Clang's ParseTypeName()
/// parses it: of `_Alignas`, `_Atomic( )`, a builtin, `_Generic` and its associations. Its type
/// specifier is checked first: without one it is `expected a type`.
///
/// \param p The parser.
/// \param tn Receives the parse.
void Parser_beginOperandTypeName(Parser *p, ParsedTypeName *tn);

/// Make the type of a type name parsed by Parser_beginTypeName(), with its diagnostics; its
/// attributes have no effect (see Sema_checkTypeNameAttrs()). Its derivations leave the stack.
///
/// \param p The parser.
/// \param tn The parse.
/// \param type Receives the type.
/// \return what it gives; \p type is to be used only if it is TYPE_NAME_VALID.
TypeNameResult Parser_endTypeName(Parser *p, ParsedTypeName *tn, QualType *type);

/// Parse a type name (C11 6.7.7) and give its type at once (see Parser_beginTypeName()).
///
/// \param p The parser.
/// \param type Receives the type.
/// \param operand Whether the type name is an operand of its own (see
///   Parser_beginOperandTypeName()).
/// \return what it gives.
TypeNameResult Parser_parseTypeNameResult(Parser *p, QualType *type, bool operand);

/// Drop the derivations of a declarator from the stack.
///
/// \param p The parser.
/// \param base What Parser_parseDeclarator() returned.
void Parser_popChunks(Parser *p, size_t base);

// ---------------------------------------------------------------------------------------------
// Attributes and asm labels (ParseAttr.c)

/// \param p The parser.
/// \return whether the current token is `__attribute__` (or `__attribute`).
bool Parser_isAttributeStart(Parser *p);

/// Parse GNU attribute lists, `__attribute__((...))`, as many as follow one another (Clang's
/// ParseGNUAttributes()), and append their attributes to \p list, in order. Each attribute is
/// an identifier or a keyword, with or without arguments; commas may be repeated. The arguments are
/// parsed and kept, all of them, each as what the table has it (see AttrInfo): an identifier, as
/// that of `mode`; a string literal, as those of `deprecated`; an expression. Those of a few are
/// skipped as balanced tokens (ATTR_FLAG_SKIP_ARGS). One that subc rejects is reported
/// here (see ATTR_REJECT). Clang's syntax errors: `expected '(' after 'attribute'` and `expected
/// '(' after '('` at the end of the previous token, after which the rest is skipped to the next
/// `)` (not past a `;`) and no more attributes are parsed; `expected ')'` at the end of the
/// previous token for each `)` missing, after which the rest is skipped to the next `)`; after
/// an error in its arguments, an attribute is dropped. Nothing is reported about what the
/// attributes mean: sema does that for the declaration that has them.
///
/// \param p The parser.
/// \param list Receives the attributes.
/// \param batch The number to give each attribute parsed (see Attr::batch).
void Parser_parseAttributes(Parser *p, AttrList *list, unsigned batch);

/// Parse GNU attribute lists after a declarator, if any, into its attributes
/// (Declarator::attrs), as one more list of them.
///
/// \param p The parser.
/// \param d The declarator.
/// \param afterFunction Whether it is the first of its declaration, of a function, and nothing is
///   between: Clang parses the arguments of its thread safety attributes there after the
///   declaration.
void Parser_parseDeclaratorAttributes(Parser *p, Declarator *d, bool afterFunction);

/// Parse an asm label, the current token being `__asm__` or `__asm`, as Clang's ParseSimpleAsm()
/// does for one, and record it on \p d: `( string-literal )`, the adjacent string literals
/// joined. One asm qualifier (`volatile`, `inline`, `goto`) before the `(` is Clang's
/// `meaningless 'volatile' on asm outside function`, and dropped. Clang's errors: no `(` is
/// `expected '(' after 'asm'`, no string literal `expected string literal in 'asm'`, both at the
/// current token; a wide one is `cannot use wide string literal in 'asm'`, one with another prefix
/// `cannot use unicode string literal in 'asm'`, an empty one `cannot use an empty string literal
/// in 'asm'`, at the token after it; after any of these the rest is skipped up to the next `;`,
/// which is not consumed, and nothing is recorded. A missing `)` is Clang's `expected ')'` with its
/// note (see Parser_closeBracket()), the label recorded all the same.
///
/// \param p The parser.
/// \param d The declarator.
/// \return false after an error that leaves no label.
bool Parser_parseAsmLabel(Parser *p, Declarator *d);

/// Parse a string literal, the current token, as an unevaluated string (the message of
/// `_Static_assert`, of `deprecated`), as Clang decodes one: an encoding prefix has no effect
/// (Clang's warning at it), simple escape sequences and universal character names are allowed
/// (the latter appended in UTF-8), and any other escape sequence is `invalid escape sequence
/// '\101' in an unevaluated string literal` at it.
///
/// \param p The parser.
/// \param out Receives the contents.
/// \return false if it is invalid: after an invalid escape sequence, or a malformed string
///   already reported.
bool Parser_parseUnevaluatedString(Parser *p, StringBuffer *out);

// ---------------------------------------------------------------------------------------------
// Expressions (ParseExpr.c)

/// Parse an assignment-expression (C11 6.5.16).
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parseAssignmentExpression(Parser *p);

/// Parse a constant-expression (C11 6.6): a conditional-expression, of which an undeclared
/// identifier leaves nothing (see Sema_openUndeclared()).
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parseConstantExpression(Parser *p);

/// Parser_parseConstantExpression() for a caller that takes the undeclared identifiers in it itself
/// (see Sema_openUndeclared()).
///
/// \param p The parser.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parseOpenConstant(Parser *p);

/// Parse and skip a block literal (`^{...}`, `^(params){...}`, `^type{...}`), the current token
/// being its `^`, as Clang's ParseBlockLiteralExpression() reads it:
/// - after `^`, a parenthesized parameter list is skipped; anything else but `{` is parsed as a
///   type name, with its diagnostics (`type name requires a specifier or qualifier` for none,
///   and on a target without Blocks the error of each `^` in its declarator);
/// - then the body must follow, else Clang's `expected expression` at what does, and nothing
///   more is reported;
/// - with a body, the literal is reported once, at the `^`: on a target with Blocks subc's own
///   `block literals are not supported`, elsewhere Clang's error that Blocks are disabled (see
///   Sema_checkBlocks()); the body and the postfix operators after it are skipped, as a form not
///   supported yet.
///
/// Clang's other diagnostics of a literal are not given: those of its parameter list (the error
/// of a `^` there on Linux, a parameter without a name), of its body, and of its use (`expression
/// is not an integer constant expression` for a call of a block in an enumerator), as what is left
/// of the literal is a recovery expression. A type of qualifiers alone (`^const {...}`), whose
/// return type Clang leaves to the body with a warning, is subc's implicit `int` error.
///
/// \param p The parser.
/// \return a recovery expression for the literal and its postfix operators, or NULL without a body.
Expr *Parser_blockLiteral(Parser *p);

// ---------------------------------------------------------------------------------------------
// Initializers and compound literals (ParseInit.c)

/// Parse a brace-enclosed initializer (C11 6.7.9), the current token being its `{`, as Clang's
/// ParseBraceInitializer() does: `{}` is Clang's extension warning `use of an empty initializer
/// is a C23 extension` at the `{`; the items are separated by commas, a comma may end the list;
/// after an item of which nothing is left, the parse goes on at the next comma, or, without one,
/// skips to the `}`. A missing `}` is Clang's `expected '}'` with its note (see
/// Parser_closeBracket()).
///
/// \param p The parser.
/// \return the list, or NULL if nothing is left of one of its items.
InitList *Parser_parseBraceInitializer(Parser *p);

/// Parse the brace-enclosed initializer of a compound literal, the current token being the `{`
/// after its type name, and make the literal (see Sema_actOnCompoundLiteral()). The postfix
/// operators after it are the caller's.
///
/// \param p The parser.
/// \param type The type of the type name, or a NULL type after an error in it.
/// \param lparen The `(` of the type name.
/// \return the compound literal, or NULL if nothing is left of it.
Expr *Parser_parseCompoundLiteral(Parser *p, QualType type, SMLoc lparen);

// ---------------------------------------------------------------------------------------------
// Primary and postfix expressions (ParsePostfix.c)

/// Parse a postfix-expression (C11 6.5.2): a primary expression (6.5.1) and its postfix
/// operators. Where none can start, nothing is consumed nor reported, but for some type specifiers,
/// Clang's `expected expression`; a typedef name is `unexpected type name 'T': expected expression`
/// (nothing is said of an invalid one), and leaves a recovery expression. A block literal is
/// reported and skipped (see Parser_blockLiteral()).
///
/// \param p The parser.
/// \param none Receives whether no expression starts at the current token, for the caller to
///   report.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parsePostfixExpression(Parser *p, bool *none);

/// Parse a parenthesized expression, the current token being its `(`; a `{` after it is a GNU
/// statement expression, reported (see Sema_reportStatementExpression()) and skipped to the `)`.
///
/// \param p The parser.
/// \return the expression, EXPR_PAREN but for one without its `)`, which is as Clang has it the
///   expression inside; NULL if nothing is left of it.
Expr *Parser_parseParenExpression(Parser *p);

/// Parse the postfix operators after an operand, as many as follow: subscripts, calls, `.` and
/// `->`, `++` and `--`. After an operand of which nothing is left, they are parsed and nothing is
/// made of them.
///
/// \param p The parser.
/// \param e The operand, or NULL.
/// \param open What Sema_openUndeclared() gave before the operand.
/// \return the expression, or NULL if nothing is left of it.
Expr *Parser_parsePostfixOperators(Parser *p, Expr *e, UndeclaredMark open);

/// Parse the parentheses right after the type name of a cast, the current token being their `(`,
/// and the postfix operators after them. Clang parses them as a list of expressions (its
/// ParenListExpr), and so does this: every comma is taken, the first expression of which nothing
/// is left ends the list, the rest skipped to the `)`, and the postfix operators are then not
/// parsed. The comma operators are made after the `)`, once the operator that follows is parsed:
/// see Sema_actOnParenList(). A statement expression is as in Parser_parseParenExpression().
///
/// The undeclared identifiers in the list are left for the cast to take (see
/// Sema_closeUndeclared()).
///
/// \param p The parser.
/// \param typeOk Whether the cast makes something of the operand: its type is not invalid.
/// \return the expression, or NULL if nothing is left of it, or the cast makes nothing of it.
Expr *Parser_parseCastOperand(Parser *p, bool typeOk);

// ---------------------------------------------------------------------------------------------
// Statements (ParseStmt.c)

/// Parse the body of a function definition, the current token being its `{`, in a scope of its own
/// with the parameters, and tell the observer of bodies. The body has gone from the declaration
/// when this returns.
///
/// Declarations, labels, `switch`, `goto`, `asm` and attributes in it are each reported once as not
/// supported yet, and skipped.
///
/// \param p The parser.
/// \param fn The declaration of the definition, valid or not.
/// \param params The function derivation of its declarator.
void Parser_parseFunctionBody(Parser *p, Decl *fn, const DeclChunk *params);

#endif // PARSERINTERNAL_H
