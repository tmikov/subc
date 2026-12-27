#ifndef PARSERFIXTURE_H
#define PARSERFIXTURE_H

/// \file ParserFixture.h
/// A source string through the preprocessor, the token stream, sema and the parser, for the
/// unit tests of the parser: what it declared, the expressions it built, and its diagnostics.

#include "PPFixture.h"
#include "Parser.h"

#include <stdbool.h>

/// Flags of ParserFixture_initWith().
enum {
  /// Report the extensions that are off by default, as -pedantic does.
  PARSER_FIXTURE_PEDANTIC = 1,
};

/// The pieces of one compilation, from the preprocessor to the parser.
typedef struct ParserFixture {
  /// The preprocessor over "test.c", its SourceMgr capturing the diagnostics.
  PPFixture pp;
  /// The compiler proper's identifiers.
  IdentTable idents;
  /// The tokens.
  TokenStream ts;
  /// The types.
  TypeTable types;
  /// Sema.
  Sema sema;
  /// The parser.
  Parser parser;
} ParserFixture;

/// Start a fixture over \p src on the target named \p targetName, the extensions off by
/// default. The fixture must not move afterwards.
///
/// \param f The fixture to initialize (must not be NULL).
/// \param targetName The name of a known target.
/// \param src The NUL-terminated source.
void ParserFixture_init(ParserFixture *f, const char *targetName, const char *src);

/// ParserFixture_init() with PARSER_FIXTURE_* \p flags.
///
/// \param f The fixture to initialize (must not be NULL).
/// \param targetName The name of a known target.
/// \param src The NUL-terminated source.
/// \param flags PARSER_FIXTURE_* bits.
void ParserFixture_initWith(
    ParserFixture *f,
    const char *targetName,
    const char *src,
    unsigned flags);

/// ParserFixture_initWith() with the files #include finds (see PPFixture_setFiles()) and the
/// preprocessor's observer of included files set before the parser starts.
///
/// \param f The fixture to initialize (must not be NULL).
/// \param targetName The name of a known target.
/// \param src The NUL-terminated source.
/// \param flags PARSER_FIXTURE_* bits.
/// \param files The files, ending with an entry whose name is NULL (see FILES()).
/// \param observer The observer, or NULL for none.
void ParserFixture_initFiles(
    ParserFixture *f,
    const char *targetName,
    const char *src,
    unsigned flags,
    const PPTestFile *files,
    const PPIncludeObserver *observer);

/// Free a fixture.
///
/// \param f The fixture (must not be NULL).
void ParserFixture_done(ParserFixture *f);

/// Parse the whole source as a translation unit.
///
/// \param f The fixture (must not be NULL).
void ParserFixture_parse(ParserFixture *f);

/// Parse the whole source as one expression; fail the test if tokens are left after it.
///
/// \param f The fixture (must not be NULL).
/// \return the expression, or NULL after an error.
Expr *ParserFixture_parseExpr(ParserFixture *f);

/// \param f The fixture (must not be NULL).
/// \param name An identifier.
/// \return the visible ordinary declaration of \p name, or NULL.
Decl *ParserFixture_lookup(ParserFixture *f, const char *name);

/// \param t A type.
/// \param out Receives its spelling (initialized, must not be NULL).
void ParserFixture_spellType(QualType t, StringBuffer *out);

/// Describe \p e in \p out (appended), as an S-expression: a literal, a reference or a string
/// literal as its spelling, an enumeration constant as its name, `paren(X)`, `(OP X)` for a
/// unary operator (`(post++ X)` for a postfix one), `(OP X Y)` for a binary one or an
/// assignment, `(?: X Y Z)` (`(?: X <omitted> Z)` for GNU `X ?: Z`), `(cast T X)`, `(sizeof T)`,
/// `(sizeof X)` (the keyword as written), `([] X Y)`, `(call F X Y)`, `(. X m)` and `(-> X m)`
/// (`<anonymous>` for an anonymous member), `(recovery X Y)`, `(_Generic X #N Y)` (the index and
/// the expression of the selected association), `(choose C [X] Y)` (the chosen one in brackets),
/// `(offsetof T .m [X])`, `(types_compatible_p T, U)`, `(va_arg X T)`, and with \p implicit,
/// `(implicit T Kind X)` for a conversion, which is otherwise left out. Recursive: for small trees.
///
/// \param e An expression, or NULL (described as `<null>`).
/// \param implicit Whether to show the implicit conversions.
/// \param out Receives the text (initialized, must not be NULL).
void ParserFixture_describeExpr(const Expr *e, bool implicit, StringBuffer *out);

/// Append a description of an initializer tree for the tests' expectations: a leaf as
/// ParserFixture_describeExpr() describes its expression (`(compound T X)` for a compound
/// literal), a string literal as its spelling and `#N` the characters copied, a list as `{X, Y}`
/// (`{~X}` when its holes keep an update's values; a hole `_`; of a union only its member, `.N=X`),
/// an update `update(BASE, LIST)`, or `elided(BASE, LIST)` with Init::u.update.elided; a node a GNU
/// range shares is marked `*`. Recursive: for small trees.
///
/// \param init A node, or NULL (described as `_`).
/// \param out Receives the text (initialized, must not be NULL).
void ParserFixture_describeInit(const Init *init, StringBuffer *out);

/// Check the diagnostics captured since the last check against \p expected, described as
/// PPFixture_describeDiags() does without ranges ("error 1:5 message / ..."), then forget them.
/// On a mismatch print both and fail the test.
///
/// \param f The fixture (must not be NULL).
/// \param expected The expected description; "" for none.
void ParserFixture_expectDiags(ParserFixture *f, const char *expected);

/// Check that the visible declaration of \p name has the type spelled \p type (for a typedef
/// name, the type it stands for, as Clang's AST shows it); on a mismatch print both and fail
/// the test.
///
/// \param f The fixture (must not be NULL).
/// \param name An identifier with a visible declaration.
/// \param type The expected spelling of its type (QualType_print()).
void ParserFixture_expectType(ParserFixture *f, const char *name, const char *type);

/// Start \p f on \p target over \p src, parse it whole as an expression and check the
/// diagnostics (see ParserFixture_expectDiags()); print the row.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param target The name of the target.
/// \param src The expression.
/// \param flags PARSER_FIXTURE_* bits.
/// \param diags The expected diagnostics.
/// \return the expression, or NULL after an error.
Expr *ParserFixture_parseExprIn(
    ParserFixture *f,
    const char *target,
    const char *src,
    unsigned flags,
    const char *diags);

/// Check that \p e is described as \p expected.
///
/// \param e The expression.
/// \param implicit Whether to show the implicit conversions.
/// \param expected The expected description.
void ParserFixture_expectTree(const Expr *e, bool implicit, const char *expected);

/// Check that \p t is spelled \p expected.
///
/// \param t A type.
/// \param expected Its expected spelling.
void ParserFixture_expectTypeSpelled(QualType t, const char *expected);

/// Parse \p src on x86_64-linux-gnu to the bracket limit and check the stack used at the deepest
/// level, per level: at most the budget of a level of the parser's recursion, 1400 bytes, in a
/// build the compiler optimizes without an address sanitizer; printed in any build.
///
/// \param what The recursion, for the messages.
/// \param src The source, as a translation unit if \p unit, else as an expression.
/// \param unit Whether \p src is a translation unit.
/// \param levels The number of levels of recursion at the limit.
void ParserFixture_checkStackPerLevel(
    const char *what,
    const char *src,
    bool unit,
    unsigned levels);

/// ParserFixture_checkStackPerLevel() of a translation unit whose function bodies are parsed.
///
/// \param what The recursion, for the messages.
/// \param src The source.
/// \param levels The number of levels of recursion at the limit.
void ParserFixture_checkBodyStackPerLevel(const char *what, const char *src, unsigned levels);

#endif // PARSERFIXTURE_H
