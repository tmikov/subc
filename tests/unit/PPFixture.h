#ifndef PPFIXTURE_H
#define PPFIXTURE_H

/// \file PPFixture.h
/// Helpers for the unit tests of the preprocessor: a preprocessor over a test buffer, compact
/// descriptions of its output and of its diagnostics, and a way to run a test function in a
/// separate process.

#include "PP.h"
#include "StringBuffer.h"
#include "TestSourceMgr.h"

/// A preprocessor started on a test buffer named "test.c".
typedef struct PPFixture {
  /// Captures the diagnostics.
  TestSourceMgr tsm;
  /// Allocator for the string tables and the continuation and scratch buffers.
  BumpAlloc alloc;
  /// Identifier table.
  StringTable idents;
  /// String table for the file names of #line directives.
  StringTable strings;
  /// The test buffer (owned by the SourceMgr).
  SourceBuffer *sb;
  /// The preprocessor, started on \c sb.
  PP pp;
} PPFixture;

/// Initialize \p f with a preprocessor started on a copy of \p src.
///
/// \param f The fixture (must not be NULL).
/// \param src The NUL-terminated source (must not be NULL).
void PPFixture_init(PPFixture *f, const char *src);

/// Initialize \p f with a preprocessor started on a copy of the \p len characters at \p src,
/// which may include NUL characters.
///
/// \param f The fixture (must not be NULL).
/// \param src The source (must not be NULL).
/// \param len The number of characters of the source.
void PPFixture_initLen(PPFixture *f, const char *src, size_t len);

/// Stop the preprocessor and release everything in \p f.
///
/// \param f The fixture (must not be NULL).
void PPFixture_done(PPFixture *f);

/// Preprocess the rest of the buffer and describe the output tokens in \p out, separated by
/// single spaces: white space is dropped, a new-line is "$", every other token is its spelling.
///
/// \param f The fixture (must not be NULL).
/// \param out Receives the description (initialized, must not be NULL).
void PPFixture_run(PPFixture *f, StringBuffer *out);

/// Describe the captured diagnostics of \p f in \p out, separated by " / ", each
/// "KIND L:C+N message", where KIND is "error", "warning" or "note", L and C are the line and
/// the 1-based column of its location, and N is the size of its range; "+N" is left out if
/// \p withRanges is false or the diagnostic has no range. A diagnostic located outside the test
/// buffer and its continuation buffers is "KIND <buffer name>"TEXT" message", where TEXT is the
/// text of its range (or of the rest of its line if it has none), or "KIND ? message" if it is in
/// no buffer.
///
/// \param f The fixture (must not be NULL).
/// \param withRanges Whether to describe the ranges.
/// \param out Receives the description (initialized and empty, must not be NULL).
void PPFixture_describeDiags(PPFixture *f, bool withRanges, StringBuffer *out);

/// Check that \p src preprocesses to \p expected (see PPFixture_run()) with exactly \p errors
/// errors and \p warnings warnings; on failure, print the details and fail the test.
///
/// \param src The source.
/// \param expected The expected description.
/// \param errors The expected number of errors.
/// \param warnings The expected number of warnings.
void checkPPDiags(const char *src, const char *expected, unsigned errors, unsigned warnings);

/// Check that \p src preprocesses to \p expected without diagnostics.
///
/// \param src The source.
/// \param expected The expected description.
void checkPP(const char *src, const char *expected);

/// Preprocess the \p len characters at \p src, which may include NUL characters, and compare
/// the description of the captured diagnostics, with their ranges (see
/// PPFixture_describeDiags()), with \p expected.
///
/// Also check that every diagnostic is located in the test buffer, or in a continuation buffer
/// whose base buffer is the test buffer (a line spliced with a backslash is lexed there), with
/// its range, if it has one, starting at its location, and, unless \p output is NULL, that the
/// output of the preprocessor (see PPFixture_run()) is \p output. On failure, print the details
/// and fail the test.
///
/// \param src The source.
/// \param len The number of characters of the source.
/// \param expected The expected description.
/// \param output The expected output, or NULL.
void checkDiagsOutputLen(const char *src, size_t len, const char *expected, const char *output);

/// checkDiagsOutputLen() for the NUL-terminated source \p src.
///
/// \param src The source.
/// \param expected The expected description of the diagnostics.
/// \param output The expected output, or NULL.
void checkDiagsOutput(const char *src, const char *expected, const char *output);

/// checkDiagsOutput() without checking the output.
///
/// \param src The source.
/// \param expected The expected description of the diagnostics.
void checkDiags(const char *src, const char *expected);

/// Run \p fn in a forked child that must exit successfully within a few seconds, so a crash or
/// a hang fails only that test function.
///
/// \param fn The test function.
/// \param name Its name, for the messages.
void PPFixture_runIsolated(void (*fn)(void), const char *name);

#endif // PPFIXTURE_H
