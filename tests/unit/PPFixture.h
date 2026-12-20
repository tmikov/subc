#ifndef PPFIXTURE_H
#define PPFIXTURE_H

/// \file PPFixture.h
/// Helpers for the unit tests of the preprocessor: a preprocessor over a test buffer, compact
/// descriptions of its output and of its diagnostics, and a way to run a test function in a
/// separate process.

#include "PP.h"
#include "StringBuffer.h"
#include "TestSourceMgr.h"

/// A file the test handler knows. Its handle is its index + 1.
typedef struct PPTestFile {
  const char *name; ///< The name find() matches, and reports
  const char *text; ///< The NUL-terminated content; load() returns a copy
  uintptr_t identity; ///< 0: the handle is the identity
  bool isSystem; ///< find() reports the file as a system header
  bool unreadable; ///< load() fails
  const char *error; ///< The reason load() gives when unreadable, or NULL
} PPTestFile;

/// A preprocessor started on a test buffer named "test.c", or not started yet (see
/// PPFixture_initUnstarted()). Its SourceMgr reports the extensions as -pedantic does
/// (SourceMgr_setPedantic()), so that the diagnostics off by default are seen too.
typedef struct PPFixture {
  /// Captures the diagnostics.
  TestSourceMgr tsm;
  /// Allocator for the string tables and the continuation and scratch buffers.
  BumpAlloc alloc;
  /// Identifier table.
  StringTable idents;
  /// String table for the file names of #line directives.
  StringTable strings;
  /// The test buffer (owned by the SourceMgr), or NULL before the first buffer is started.
  SourceBuffer *sb;
  /// The preprocessor, started on \c sb unless it is NULL.
  PP pp;
  /// Whether PPFixture_donePreprocessor() has released \c pp already.
  bool ppDone;
  /// The files of the test handler (see PPFixture_setFiles()), or NULL.
  const PPTestFile *files;
  /// The number of \c files.
  size_t fileCount;
  /// What the test handler was asked, in order, separated by single spaces: `F"NAME"@H` or
  /// `F<NAME>@H` for find() (H: the includer handle in decimal), with N in place of F if
  /// find() is asked with PP_INCLUDE_FLAG_NEXT, `LN` for load() (N: the handle).
  StringBuffer includeLog;
  /// The number of loads after which load() fails with the reason "too many loads"; 10,000
  /// unless a test changes it.
  size_t maxLoads;
  /// The number of calls of load() so far.
  size_t loads;
} PPFixture;

/// Set the files and install the test handler. \p files must outlive the fixture's use.
///
/// The handler's find() returns the first file whose name is the name asked, whatever the form;
/// with PP_INCLUDE_FLAG_NEXT, the first one after the includer in \p files, so that two entries
/// with the same name stand for files of that name in two directories. It fails the test if a
/// flag other than PP_INCLUDE_FLAG_NEXT is set. load() returns a copy of the text of the file. Both
/// log what they were asked in \c includeLog. Must be called before the first buffer is started.
///
/// \param f The fixture (must not be NULL), initialized with PPFixture_initUnstarted().
/// \param files The files.
/// \param count Their number.
void PPFixture_setFiles(PPFixture *f, const PPTestFile *files, size_t count);

/// The files of a test, ending with an entry whose name is NULL.
#define FILES(...) ((const PPTestFile[]){__VA_ARGS__, {NULL, NULL, 0, false, false, NULL}})

/// A file with a name and a text.
#define FILE_(name, text) \
  { name, text, 0, false, false, NULL }

/// A case of #include: the files the test handler knows, a source and what it gives.
typedef struct IncludeRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The files, ending with an entry whose name is NULL; NULL for no handler at all.
  const PPTestFile *files;
  /// The NUL-terminated source of "test.c".
  const char *src;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
  /// The expected output (see PPFixture_run()).
  const char *output;
  /// The expected log of the handler (see PPFixture::includeLog), or NULL if it is not checked.
  const char *log;
} IncludeRow;

/// \param files The files of a test, ending with an entry whose name is NULL.
/// \return their number.
size_t countTestFiles(const PPTestFile *files);

/// Initialize \p f with a preprocessor that knows \p files (unless it is NULL: then no handler is
/// set) and is started on \p src as "test.c".
///
/// \param f The fixture (must not be NULL).
/// \param files The files, ending with an entry whose name is NULL, or NULL.
/// \param src The NUL-terminated source.
void PPFixture_initWithFiles(PPFixture *f, const PPTestFile *files, const char *src);

/// Check a case of #include in a fixture of its own.
///
/// \param row The case.
/// \param loads The expected number of loads (see PPFixture::loads), or 0 if it is not checked.
/// \return true if it gives the expected diagnostics, output and log; otherwise the details have
///   been printed.
bool checkIncludeRow(const IncludeRow *row, size_t loads);

/// A case of #include whose number of loads is checked.
typedef struct IncludeLoadsRow {
  /// The case.
  IncludeRow row;
  /// The expected number of loads (see PPFixture::loads).
  size_t loads;
} IncludeLoadsRow;

/// Check every case of \p rows with checkIncludeRow() and its number of loads.
///
/// \param rows The cases.
/// \param count Their number.
/// \return the number of cases that failed; their details have been printed.
size_t checkIncludeLoadsRows(const IncludeLoadsRow *rows, size_t count);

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

/// Initialize \p f with a preprocessor that has not been given a buffer yet: start one with
/// PPFixture_startBuffer().
///
/// \param f The fixture (must not be NULL).
void PPFixture_initUnstarted(PPFixture *f);

/// Stop the buffer the preprocessor of \p f is working on, if any, and start it on a copy of the
/// \p len characters at \p src, which becomes the test buffer \c sb. The macros stay defined.
///
/// \param f The fixture (must not be NULL).
/// \param src The source (must not be NULL). It may include NUL characters.
/// \param len The number of characters of the source.
/// \param name The NUL-terminated name of the buffer, or NULL for a buffer without a name.
void PPFixture_startBuffer(PPFixture *f, const char *src, size_t len, const char *name);

/// Initialize \p f with a preprocessor that has run \p defs as a top-level buffer of its own,
/// named "defs.c", and is started on \p src as a second one, "test.c", so that \p src starts
/// at line 1 with the definitions in effect. Fail the test if the definitions produce output
/// or diagnostics.
///
/// \param f The fixture (must not be NULL).
/// \param defs The NUL-terminated definitions.
/// \param src The NUL-terminated source.
void PPFixture_initAfterDefs(PPFixture *f, const char *defs, const char *src);

/// Stop the preprocessor and release it (PP_done()), keeping the rest of \p f (the string
/// tables and their allocator) alive until PPFixture_done().
///
/// \param f The fixture (must not be NULL), whose preprocessor has not been released yet.
void PPFixture_donePreprocessor(PPFixture *f);

/// Stop the preprocessor and release everything in \p f.
///
/// \param f The fixture (must not be NULL).
void PPFixture_done(PPFixture *f);

/// Preprocess the rest of the buffer and describe the output tokens in \p out, separated by
/// single spaces: white space is dropped, a new-line is "$", TOK_PRAGMA is "#pragma[",
/// TOK_PRAGMA_END is "]", every other token is its spelling.
///
/// \param f The fixture (must not be NULL).
/// \param out Receives the description (initialized, must not be NULL).
void PPFixture_run(PPFixture *f, StringBuffer *out);

/// Preprocess the rest of the buffer of \p f and check its output (see PPFixture_run()), the
/// diagnostics captured since the last check, without their ranges (see
/// PPFixture_describeDiags()), and the log of the handler since the last check (see
/// PPFixture::includeLog); on a mismatch, print the details and fail the test. Then clear the
/// diagnostics and the log, so that the next check sees only what follows.
///
/// \param f The fixture (must not be NULL).
/// \param output The expected output.
/// \param diags The expected diagnostics, or NULL if they are not checked.
/// \param log The expected log, or NULL if it is not checked.
void PPFixture_expectRest(PPFixture *f, const char *output, const char *diags, const char *log);

/// Describe the captured diagnostics of \p f in \p out, separated by " / ", each
/// "KIND L:C+N message", where KIND is "error", "warning", "note" or "fatal", L and C are the
/// line and the 1-based column of its location, and N is the size of its range; "+N" is left
/// out if \p withRanges is false or the diagnostic has no range. A diagnostic located in an
/// included file (a buffer with an include location, or a continuation buffer of one) is
/// "KIND NAME:L:C message", with the presumed file name, line and column. A diagnostic located
/// elsewhere outside the test buffer and its continuation buffers is
/// "KIND <buffer name>"TEXT" message", where the buffer name is that of its file buffer (the base
/// buffer of a continuation buffer), "?" if it has none, and TEXT is the text of its range (or of
/// the rest of its line if it has none), or "KIND ? message" if it is in no buffer.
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

/// A case of a table of sources: a whole source and what it preprocesses to.
typedef struct PPRow {
  /// The name of the case, for the messages.
  const char *name;
  /// The NUL-terminated source.
  const char *src;
  /// The expected diagnostics, described as PPFixture_describeDiags() does without ranges.
  const char *diags;
  /// The expected output (see PPFixture_run()).
  const char *output;
} PPRow;

/// Preprocess the \p len characters at \p src, which may include NUL characters, and compare
/// the description of the captured diagnostics, without their ranges (see
/// PPFixture_describeDiags()), with \p diags and the output (see PPFixture_run()) with
/// \p output. On a mismatch, print the details.
///
/// \param name The name of the case, for the messages.
/// \param src The source.
/// \param len The number of characters of the source.
/// \param diags The expected diagnostics.
/// \param output The expected output.
/// \return true if both match.
bool checkSourceLen(
    const char *name,
    const char *src,
    size_t len,
    const char *diags,
    const char *output);

/// checkSourceLen() for the NUL-terminated source \p src.
///
/// \param name The name of the case, for the messages.
/// \param src The source.
/// \param diags The expected diagnostics.
/// \param output The expected output.
/// \return true if both match.
bool checkSource(const char *name, const char *src, const char *diags, const char *output);

/// Check every case of \p rows with checkSource(); fail the test after printing all the
/// failures.
///
/// \param rows The cases.
/// \param count Their number.
void checkPPRows(const PPRow *rows, size_t count);

/// Check each case of \p rows in a fresh fixture initialized with PPFixture_initAfterDefs(), so
/// that the case starts at line 1 with the definitions in effect. Compare the output (see
/// PPFixture_run()) and the diagnostics, without their ranges (see PPFixture_describeDiags()); fail
/// the test after printing all the failures.
///
/// \param defs The definitions shared by the cases: they must produce no output or diagnostics.
/// \param rows The cases.
/// \param count Their number.
void checkPPRowsAfterDefs(const char *defs, const PPRow *rows, size_t count);

/// Run \p fn in a forked child that must exit successfully within a few seconds, so a crash or
/// a hang fails only that test function.
///
/// \param fn The test function.
/// \param name Its name, for the messages.
void PPFixture_runIsolated(void (*fn)(void), const char *name);

#endif // PPFIXTURE_H
