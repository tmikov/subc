#ifndef SEMAFIXTURE_H
#define SEMAFIXTURE_H

/// \file SemaFixture.h
/// A compilation's types, identifiers and sema for unit tests, over a source text that gives the
/// declarations their locations, and checks of the diagnostics against Clang's.
///
/// The tests build declarations with their types, as the parser does, and declare them through
/// sema; the source text only stands for them, so that each diagnostic has a line and a column.

#include "Sema.h"
#include "TestSourceMgr.h"

#include <stdbool.h>
#include <stddef.h>

/// Like TEST_ASSERT, and on failure also print \p row, the row being checked.
#define ROW_ASSERT(row, condition, message) \
  do {                                      \
    if (!(condition))                       \
      printf("  in row: %s\n", (row));      \
    TEST_ASSERT((condition), (message));    \
  } while (0)

/// The pieces of one compilation, and sema over them.
typedef struct SemaFixture {
  /// Captures the diagnostics; holds the source.
  TestSourceMgr tsm;
  /// Holds the strings, the types and the declarations.
  BumpAlloc alloc;
  /// The identifiers' strings.
  StringTable strings;
  /// The identifiers' records.
  IdentTable idents;
  /// The types.
  TypeTable tt;
  /// The state under test.
  Sema sema;
} SemaFixture;

/// A diagnostic expected from sema.
typedef struct ExpectedDiag {
  /// Its kind.
  DiagnosticKind kind;
  /// Its line.
  size_t line;
  /// Its column.
  size_t col;
  /// Its whole message.
  const char *message;
} ExpectedDiag;

/// Start a fixture on the target named \p targetName over \p source, named `t.c`. The fixture
/// must not move afterwards.
///
/// \param f The fixture to initialize (must not be NULL).
/// \param targetName The name of a known target.
/// \param source The source text the declarations stand for.
void SemaFixture_init(SemaFixture *f, const char *targetName, const char *source);

/// Free a fixture.
///
/// \param f The fixture (must not be NULL).
void SemaFixture_done(SemaFixture *f);

/// \param f The fixture (must not be NULL).
/// \param line A line of the source, from 1.
/// \param col A column of that line, from 1.
/// \return the location of that line and column.
SMLoc SemaFixture_at(SemaFixture *f, unsigned line, unsigned col);

/// \param f The fixture (must not be NULL).
/// \param text A NUL-terminated identifier.
/// \return its record.
Ident *SemaFixture_ident(SemaFixture *f, const char *text);

/// \param f The fixture (must not be NULL).
/// \param name An identifier.
/// \return the visible ordinary declaration of \p name, or NULL.
Decl *SemaFixture_lookup(SemaFixture *f, const char *name);

/// Make a declaration as the parser would: named \p name at \p line and \p col, its whole range
/// from the start of the line, and for a function, unnamed parameters of the type's parameter
/// types (at most 4) and whether the type has a prototype.
///
/// \param f The fixture (must not be NULL).
/// \param kind The kind.
/// \param name The name.
/// \param line The line of the name.
/// \param col The column of the name.
/// \param type The type.
/// \param storage The storage-class specifiers written (SC_*).
/// \return the declaration, not declared.
Decl *SemaFixture_make(
    SemaFixture *f,
    DeclKind kind,
    const char *name,
    unsigned line,
    unsigned col,
    QualType type,
    unsigned storage);

/// Make a declaration (see SemaFixture_make()) and declare it, expecting it kept.
///
/// \param f The fixture (must not be NULL).
/// \param kind The kind.
/// \param name The name.
/// \param line The line of the name.
/// \param col The column of the name.
/// \param type The type.
/// \param storage The storage-class specifiers written (SC_*).
/// \param definition DEF_FULL for a function with a body or an object with an initializer,
///   DEF_NONE otherwise.
/// \return the declaration.
Decl *SemaFixture_declare(
    SemaFixture *f,
    DeclKind kind,
    const char *name,
    unsigned line,
    unsigned col,
    QualType type,
    unsigned storage,
    DefKind definition);

/// \param f The fixture (must not be NULL).
/// \param name The name of the typedef.
/// \param underlying Its underlying type.
/// \param align 0, or its `aligned` attribute.
/// \return the typedef type.
QualType SemaFixture_typedef(SemaFixture *f, const char *name, QualType underlying, unsigned align);

/// Make a typedef name of a new typedef type (see SemaFixture_typedef()) and declare it,
/// expecting it kept.
///
/// \param f The fixture (must not be NULL).
/// \param name The name.
/// \param line The line of the name.
/// \param col The column of the name.
/// \param underlying The underlying type.
/// \param align 0, or the typedef's `aligned` attribute.
/// \return the declaration.
Decl *SemaFixture_declareTypedef(
    SemaFixture *f,
    const char *name,
    unsigned line,
    unsigned col,
    QualType underlying,
    unsigned align);

/// \param t A type.
/// \param expected Its expected spelling.
/// \return whether QualType_print() spells \p t \p expected; if not, the spelling is printed.
bool SemaFixture_spelled(QualType t, const char *expected);

/// Check that the diagnostics captured since the last check are exactly \p rows, in order (each
/// message whole), then forget them. On a mismatch print both lists and fail the test.
///
/// \param f The fixture (must not be NULL).
/// \param rows The expected diagnostics; may be NULL if \p count is 0.
/// \param count The number of rows.
void SemaFixture_expectDiags(SemaFixture *f, const ExpectedDiag *rows, size_t count);

/// Check that no diagnostic was captured since the last check.
///
/// \param f The fixture (must not be NULL).
void SemaFixture_expectNoDiags(SemaFixture *f);

/// \param f The fixture (must not be NULL).
/// \param d A declaration.
/// \return whether \p d is among the file scope's declarations.
bool SemaFixture_inFileScope(SemaFixture *f, const Decl *d);

#endif // SEMAFIXTURE_H
