#ifndef LAYOUTFIXTURE_H
#define LAYOUTFIXTURE_H

/// \file LayoutFixture.h
/// A reader of layout fixtures, the format of `tests/layout/expected.txt` (described in
/// `utils/measure-layout.py`): each fixture's typedefs, enumerations, records and objects are
/// built with a TypeTable of the target under test, with the `#pragma pack` state of its `pack`
/// lines handed to the records, and every `expect` line for that target is compared with what
/// was built: sizes, alignments, member offsets and bit-field positions.

#include "StringBuffer.h"
#include "Target.h"

#include <stdbool.h>

/// What running the fixtures of a text on one target found.
typedef struct LayoutFixtureResult {
  /// The number of fixtures in the text.
  unsigned fixtureCount;
  /// The number of fixtures built and compared.
  unsigned runCount;
  /// The names of the fixtures expected to be errors on the target, in order, separated by
  /// single spaces; they are not built.
  StringBuffer errorNames;
  /// The number of failures: values that differ from their expectation, and malformed lines.
  unsigned failureCount;
  /// One line per failure, naming the fixture, the target, the item and both values.
  StringBuffer failures;
} LayoutFixtureResult;

/// Initialize an empty result.
///
/// \param r The result (must not be NULL).
void LayoutFixtureResult_init(LayoutFixtureResult *r);

/// Free a result.
///
/// \param r The result (must not be NULL).
void LayoutFixtureResult_done(LayoutFixtureResult *r);

/// Run every fixture of \p text on \p target, adding to \p r.
///
/// \param text The fixtures, NUL-terminated (must not be NULL).
/// \param target The target under test (must not be NULL).
/// \param r Receives the counts and the failures (initialized, must not be NULL).
void LayoutFixture_run(const char *text, const Target *target, LayoutFixtureResult *r);

/// Read the whole file \p path.
///
/// \param path The path (must not be NULL).
/// \param out Receives the contents (initialized, must not be NULL).
/// \return false if the file cannot be read.
bool LayoutFixture_readFile(const char *path, StringBuffer *out);

#endif // LAYOUTFIXTURE_H
