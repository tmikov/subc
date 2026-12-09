#ifndef TESTSOURCEMGR_H
#define TESTSOURCEMGR_H

/// \file TestSourceMgr.h
/// A SourceMgr for unit tests of components that report diagnostics.
///
/// TestSourceMgr wraps a SourceMgr whose diagnostic handler captures every diagnostic instead of
/// printing it, and provides queries over the captured diagnostics. Like the default rendering,
/// it captures each secondary location of a diagnostic as a DIAG_KIND_NOTE right after the
/// diagnostic. Everywhere in this API an "error" is a diagnostic of kind DIAG_KIND_ERROR or
/// DIAG_KIND_FATAL (warnings promoted to errors arrive as errors). All counts and queries are
/// over the captured diagnostics, including those notes.

#include "SourceMgr.h"
#include "StringTable.h"
#include "TypedPtrVector.h"

/// A captured diagnostic.
typedef struct CapturedDiagnostic {
  /// The diagnostic kind (error, warning, note, fatal)
  DiagnosticKind kind;
  /// Warning ID if this is a warning (WARN_NONE for a captured secondary location)
  WarningID warningId;
  /// The diagnostic message (owned by this struct)
  char *message;
  /// Primary source location
  SMLoc primaryLoc;
  /// Primary range if specified ({NULL, NULL} for a captured secondary location)
  SMRange primaryRange;
  /// Logical line number (1-based) of the location, or 0 if it is not in a buffer
  size_t line;
  /// Column number (1-based, in bytes) of the location, or 0 if it is not in a buffer. A
  /// location past the end of its line is at the column just past the last character, as in the
  /// rendered diagnostics.
  size_t column;
} CapturedDiagnostic;

/// Vector of CapturedDiagnostic pointers.
DECLARE_TYPED_PTR_VECTOR(CapturedDiagnostic, CapturedDiagnosticVector)

/// Test-oriented SourceMgr wrapper.
typedef struct TestSourceMgr {
  /// Memory allocator for the string table.
  BumpAlloc alloc;
  /// StringTable for file names.
  StringTable st;
  /// The underlying SourceMgr. Its handler points to this TestSourceMgr.
  SourceMgr sm;
  /// All captured diagnostics in order (owned).
  CapturedDiagnosticVector diagnostics;
  /// The buffer of the last TestSourceMgr_setSource() call (NULL before the first one).
  SourceBuffer *testBuffer;
  /// Buffer ID of \c testBuffer (INVALID_BUFFER_ID before the first TestSourceMgr_setSource()).
  BufferID testBufferId;
} TestSourceMgr;

// Initialization and cleanup

/// Initialize a TestSourceMgr with no buffers and diagnostic capture enabled. The SourceMgr's
/// handler refers to \p tsm, so it must not be moved.
///
/// \param tsm The TestSourceMgr to initialize (must not be NULL)
void TestSourceMgr_init(TestSourceMgr *tsm);

/// Free all buffers and captured diagnostics, invalidating the pointers returned by the
/// diagnostic access functions. Calling it again is harmless.
///
/// \param tsm The TestSourceMgr to finalize (must not be NULL)
void TestSourceMgr_done(TestSourceMgr *tsm);

// Test source management

/// Add a buffer holding a copy of \p source and make it the test buffer. A previous test buffer
/// stays in the SourceMgr, so locations in it remain valid until TestSourceMgr_done().
///
/// \param tsm The TestSourceMgr (must not be NULL)
/// \param source The source code string (null-terminated, copied, must not be NULL)
/// \param filename File name for diagnostics (copied; NULL means "test.c")
void TestSourceMgr_setSource(TestSourceMgr *tsm, const char *source, const char *filename);

/// Get the source range for the entire test buffer.
///
/// \param tsm The TestSourceMgr (must not be NULL, with a test buffer)
/// \return The full range of the test buffer
SMRange TestSourceMgr_getSourceRange(TestSourceMgr *tsm);

// Diagnostic verification - counts

/// \param tsm The TestSourceMgr (must not be NULL)
/// \return true if at least one error (or fatal error) was reported
bool TestSourceMgr_hasErrors(TestSourceMgr *tsm);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param n The expected number of errors
/// \return true if exactly \p n errors (including fatal errors) were reported
bool TestSourceMgr_hasExactlyNErrors(TestSourceMgr *tsm, unsigned int n);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \return true if at least one warning was reported
bool TestSourceMgr_hasWarnings(TestSourceMgr *tsm);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param n The expected number of warnings
/// \return true if exactly \p n warnings were reported
bool TestSourceMgr_hasExactlyNWarnings(TestSourceMgr *tsm, unsigned int n);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \return the number of captured diagnostics of all kinds, including notes
unsigned int TestSourceMgr_getDiagnosticCount(TestSourceMgr *tsm);

// Diagnostic verification - content

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param substring The substring to search for (must not be NULL)
/// \return true if the message of any error contains \p substring
bool TestSourceMgr_hasErrorContaining(TestSourceMgr *tsm, const char *substring);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param substring The substring to search for (must not be NULL)
/// \return true if the message of any warning contains \p substring
bool TestSourceMgr_hasWarningContaining(TestSourceMgr *tsm, const char *substring);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param substring The substring to search for (must not be NULL)
/// \return true if the message of any diagnostic contains \p substring
bool TestSourceMgr_hasDiagnosticContaining(TestSourceMgr *tsm, const char *substring);

// Diagnostic verification - location

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param line Expected line number (1-based)
/// \param column Expected column number (1-based)
/// \param expectedMsg Expected message substring (NULL matches any message)
/// \return true if an error exists at the location with a matching message
bool TestSourceMgr_hasErrorAt(
    TestSourceMgr *tsm,
    size_t line,
    size_t column,
    const char *expectedMsg);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param line Expected line number (1-based)
/// \param column Expected column number (1-based)
/// \param expectedMsg Expected message substring (NULL matches any message)
/// \return true if a warning exists at the location with a matching message
bool TestSourceMgr_hasWarningAt(
    TestSourceMgr *tsm,
    size_t line,
    size_t column,
    const char *expectedMsg);

// Diagnostic access
//
// The returned diagnostics are owned by the TestSourceMgr and must not be freed. They stay valid
// when more diagnostics are reported, until TestSourceMgr_clearDiagnostics() or
// TestSourceMgr_done().

/// \param tsm The TestSourceMgr (must not be NULL)
/// \param index The diagnostic index (0-based)
/// \return the captured diagnostic at \p index (borrowed), or NULL if \p index is out of bounds
CapturedDiagnostic *TestSourceMgr_getDiagnostic(TestSourceMgr *tsm, unsigned int index);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \return the first error (borrowed), or NULL if there are none
CapturedDiagnostic *TestSourceMgr_getFirstError(TestSourceMgr *tsm);

/// \param tsm The TestSourceMgr (must not be NULL)
/// \return the first warning (borrowed), or NULL if there are none
CapturedDiagnostic *TestSourceMgr_getFirstWarning(TestSourceMgr *tsm);

// Test management

/// Discard all captured diagnostics, so that the queries start from zero, invalidating the
/// pointers returned by the diagnostic access functions. The SourceMgr's own counters
/// (SourceMgr_getErrorCount() and friends) are not reset.
///
/// \param tsm The TestSourceMgr (must not be NULL)
void TestSourceMgr_clearDiagnostics(TestSourceMgr *tsm);

/// Print all captured diagnostics to stderr for debugging.
///
/// \param tsm The TestSourceMgr (must not be NULL)
void TestSourceMgr_dumpDiagnostics(TestSourceMgr *tsm);

#endif // TESTSOURCEMGR_H
