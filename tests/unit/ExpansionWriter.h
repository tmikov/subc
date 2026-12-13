#ifndef EXPANSIONWRITER_H
#define EXPANSIONWRITER_H

/// \file ExpansionWriter.h
/// Writes hand-built macro expansion lines into an expansion buffer, for tests of the resolution
/// of locations in expansions. The preprocessor does the same with real tokens.

#include "SourceMgr.h"
#include "StringTable.h"

#include <stdbool.h>
#include <stddef.h>

/// Writes hand-built expansion lines into a buffer, for tests.
typedef struct ExpansionWriter {
  /// The expansion buffer (owned by the SourceMgr, which frees its text too).
  SourceBuffer *sb;
  /// The table that interns the macro names (borrowed).
  StringTable *st;
  /// The write position.
  char *cur;
  /// The end of the buffer.
  char *end;
  /// Whether nothing was written to the current line yet.
  bool lineEmpty;
} ExpansionWriter;

/// Add a writable expansion buffer of \p size spaces named "<macro expansion>" to \p sm and
/// start writing to it. The text of the buffer belongs to the buffer and is freed with it.
///
/// \param w The writer to initialize (must not be NULL)
/// \param sm The SourceMgr that gets the buffer (must not be NULL)
/// \param st Interns the buffer name and the macro names (must not be NULL, must outlive \p w)
/// \param size The size of the buffer in bytes, not counting the NUL terminator (must not be 0)
void ExpansionWriter_init(ExpansionWriter *w, SourceMgr *sm, StringTable *st, size_t size);

/// Release the writer (the buffer stays with the SourceMgr).
///
/// \param w The writer (must not be NULL)
void ExpansionWriter_done(ExpansionWriter *w);

/// Begin an expansion line of macro \p name invoked at \p invocation and ending at \p end.
///
/// \param w The writer (must not be NULL, at the start of a line)
/// \param name The macro name (must not be NULL)
/// \param invocation The start of the macro name token of the invocation
/// \param end The start of the last token of the invocation (see SourceBuffer_addExpansion())
void ExpansionWriter_lineBegin(ExpansionWriter *w, const char *name, SMLoc invocation, SMLoc end);

/// Append \p text as a new origin entry (after a separator space unless it is first in the
/// line).
///
/// \param w The writer (must not be NULL, with a line begun)
/// \param text The text to write (must not be empty or contain a new-line)
/// \param origin The origin of the first byte of \p text
/// \param isArgument Whether the entry's tokens are argument tokens
/// \return its location in the expansion buffer.
SMLoc ExpansionWriter_lineAdd(ExpansionWriter *w, const char *text, SMLoc origin, bool isArgument);

/// End the line: write the new-line and start the next physical line.
///
/// \param w The writer (must not be NULL, with a line begun)
void ExpansionWriter_lineEnd(ExpansionWriter *w);

/// Add a buffer named "<scratch space>" with the text "12zz\nab\n" to \p sm: two tokens made
/// by operators, with the operator location \p operatorLoc for the first line and none for the
/// second. The text is static: it is not freed with the buffer.
///
/// \param sm The SourceMgr that gets the buffer (must not be NULL)
/// \param st Interns the buffer name (must not be NULL)
/// \param operatorLoc The operator location of the first line
/// \return the start of the text of the buffer.
SMLoc ExpansionWriter_addScratch(SourceMgr *sm, StringTable *st, SMLoc operatorLoc);

/// The locations in the two expansion lines written by ExpansionWriter_writeFoo().
typedef struct FooLocs {
  /// In the line of FOO: "ADD(", the argument "\"\\xTT\"" and the literal "\"\\xNN\"" of the body.
  SMLoc add, tt1, nn1;
  /// In the line of ADD: "(", the argument "\"\\xTT\"", "+", the argument "\"\\xNN\"" and the
  /// foreign token "zz" (NULL if \p other was NULL).
  SMLoc lp, tt2, plus, nn2, zz;
} FooLocs;

/// Write the two expansions of FOO("\xTT") for a t.c of
///
///     #define ADD(a, b)  (a + b)
///     #define FOO(a)     ADD(a, "\xNN")
///     ;FOO("\xTT")
///
/// the expansion of FOO to \p w0 and the expansion of the ADD that came out of it to \p w1 (the
/// same writer is allowed). The ADD line ends with a token "zz" that comes from \p other, if
/// that is not NULL.
///
/// \param w0 The writer of the expansion of FOO (must not be NULL, at the start of a line)
/// \param w1 The writer of the expansion of ADD (must not be NULL, at the start of a line)
/// \param src The text of t.c (must not be NULL)
/// \param other The origin of "zz", or NULL for no "zz" token
/// \param locs Receives the locations (must not be NULL)
void ExpansionWriter_writeFoo(
    ExpansionWriter *w0,
    ExpansionWriter *w1,
    const char *src,
    SMLoc other,
    FooLocs *locs);

#endif // EXPANSIONWRITER_H
