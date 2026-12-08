#ifndef TESTSOURCEMGR_H
#define TESTSOURCEMGR_H

/// \file TestSourceMgr.h
/// Testing utilities for SourceMgr-based unit tests.
///
/// This module provides a specialized configuration of SourceMgr designed for
/// unit testing compiler components that emit diagnostics. It captures all
/// diagnostics in a structured format and provides convenient verification
/// methods to check for expected errors, warnings, and their content.

#include "SourceMgr.h"
#include "StringBuffer.h"
#include "StringTable.h"
#include "TypedPtrVector.h"

/// Captured diagnostic information for testing.
///
/// Stores a copy of diagnostic information for later verification in tests.
typedef struct CapturedDiagnostic {
  /// The diagnostic kind (error, warning, note, fatal)
  DiagnosticKind kind;
  /// Warning ID if this is a warning
  WarningID warningId;
  /// The diagnostic message (owned by this struct)
  char *message;
  /// Primary source location
  SMLoc primaryLoc;
  /// Primary range if specified
  SMRange primaryRange;
  /// Line number (1-based) if location is valid
  unsigned int line;
  /// Column number (1-based) if location is valid
  unsigned int column;
} CapturedDiagnostic;

/// Vector of CapturedDiagnostic pointers.
DECLARE_TYPED_PTR_VECTOR(CapturedDiagnostic, CapturedDiagnosticVector)

/// Test diagnostic capture handler.
///
/// Captures all diagnostics reported through SourceMgr for verification in tests.
typedef struct TestDiagnosticCapture {
  /// All captured diagnostics in order
  CapturedDiagnosticVector capturedDiagnostics;
  /// Concatenated messages for simple substring searches
  StringBuffer allMessages;
  /// Whether to capture full diagnostic info (including locations)
  bool captureFullInfo;
  /// Reference to the SourceMgr for location resolution
  SourceMgr *sm;
} TestDiagnosticCapture;

/// Test-oriented SourceMgr wrapper.
///
/// Provides a SourceMgr pre-configured for unit testing with diagnostic
/// capture and convenient test source buffer management.
typedef struct TestSourceMgr {
  /// Memory allocator for temporary allocations.
  BumpAlloc alloc;
  /// StringTable for filename uniquing.
  StringTable st;
  /// The underlying SourceMgr
  SourceMgr sm;
  /// Diagnostic capture handler
  TestDiagnosticCapture capture;
  /// Primary test buffer (may be NULL)
  SourceBuffer *testBuffer;
  /// Buffer ID of the test buffer
  BufferID testBufferId;
} TestSourceMgr;

// Initialization and cleanup

/// Initialize a TestSourceMgr for unit testing.
///
/// Sets up a SourceMgr with diagnostic capture enabled and appropriate
/// settings for deterministic test output.
///
/// \param tsm The TestSourceMgr to initialize
void TestSourceMgr_init(TestSourceMgr *tsm);

/// Clean up a TestSourceMgr and all associated resources.
///
/// \param tsm The TestSourceMgr to finalize
void TestSourceMgr_done(TestSourceMgr *tsm);

// Test source management

/// Set the test source code from a string.
///
/// Creates a SourceBuffer from the provided string and sets it as the
/// primary test buffer. Any previous test buffer is replaced.
///
/// \param tsm The TestSourceMgr
/// \param source The source code string (null-terminated)
/// \param filename Optional filename for diagnostics (defaults to "test.c")
void TestSourceMgr_setSource(TestSourceMgr *tsm, const char *source, const char *filename);

/// Get the source range for the entire test buffer.
///
/// \param tsm The TestSourceMgr
/// \return The full range of the test buffer
SMRange TestSourceMgr_getSourceRange(TestSourceMgr *tsm);

// Diagnostic verification - counts

/// Check if any errors have been reported.
///
/// \param tsm The TestSourceMgr
/// \return true if at least one error was reported
bool TestSourceMgr_hasErrors(TestSourceMgr *tsm);

/// Check if exactly N errors have been reported.
///
/// \param tsm The TestSourceMgr
/// \param n The expected number of errors
/// \return true if exactly n errors were reported
bool TestSourceMgr_hasExactlyNErrors(TestSourceMgr *tsm, unsigned int n);

/// Check if any warnings have been reported.
///
/// \param tsm The TestSourceMgr
/// \return true if at least one warning was reported
bool TestSourceMgr_hasWarnings(TestSourceMgr *tsm);

/// Check if exactly N warnings have been reported.
///
/// \param tsm The TestSourceMgr
/// \param n The expected number of warnings
/// \return true if exactly n warnings were reported
bool TestSourceMgr_hasExactlyNWarnings(TestSourceMgr *tsm, unsigned int n);

/// Get the total number of diagnostics (all kinds).
///
/// \param tsm The TestSourceMgr
/// \return Total diagnostic count
unsigned int TestSourceMgr_getDiagnosticCount(TestSourceMgr *tsm);

// Diagnostic verification - content

/// Check if any error contains the given substring.
///
/// \param tsm The TestSourceMgr
/// \param substring The substring to search for
/// \return true if any error message contains the substring
bool TestSourceMgr_hasErrorContaining(TestSourceMgr *tsm, const char *substring);

/// Check if any warning contains the given substring.
///
/// \param tsm The TestSourceMgr
/// \param substring The substring to search for
/// \return true if any warning message contains the substring
bool TestSourceMgr_hasWarningContaining(TestSourceMgr *tsm, const char *substring);

/// Check if any diagnostic contains the given substring.
///
/// \param tsm The TestSourceMgr
/// \param substring The substring to search for
/// \return true if any diagnostic message contains the substring
bool TestSourceMgr_hasDiagnosticContaining(TestSourceMgr *tsm, const char *substring);

// Diagnostic verification - location

/// Check if an error exists at the specified line and column.
///
/// \param tsm The TestSourceMgr
/// \param line Expected line number (1-based)
/// \param column Expected column number (1-based)
/// \param expectedMsg Optional expected message substring (may be NULL)
/// \return true if an error exists at the location with matching message
bool TestSourceMgr_hasErrorAt(
    TestSourceMgr *tsm,
    unsigned int line,
    unsigned int column,
    const char *expectedMsg);

/// Check if a warning exists at the specified line and column.
///
/// \param tsm The TestSourceMgr
/// \param line Expected line number (1-based)
/// \param column Expected column number (1-based)
/// \param expectedMsg Optional expected message substring (may be NULL)
/// \return true if a warning exists at the location with matching message
bool TestSourceMgr_hasWarningAt(
    TestSourceMgr *tsm,
    unsigned int line,
    unsigned int column,
    const char *expectedMsg);

// Diagnostic access

/// Get a specific captured diagnostic by index.
///
/// \param tsm The TestSourceMgr
/// \param index The diagnostic index (0-based)
/// \return Pointer to the diagnostic or NULL if index is out of bounds
CapturedDiagnostic *TestSourceMgr_getDiagnostic(TestSourceMgr *tsm, unsigned int index);

/// Get the first error diagnostic.
///
/// \param tsm The TestSourceMgr
/// \return Pointer to the first error or NULL if no errors
CapturedDiagnostic *TestSourceMgr_getFirstError(TestSourceMgr *tsm);

/// Get the first warning diagnostic.
///
/// \param tsm The TestSourceMgr
/// \return Pointer to the first warning or NULL if no warnings
CapturedDiagnostic *TestSourceMgr_getFirstWarning(TestSourceMgr *tsm);

// Test management

/// Clear all captured diagnostics.
///
/// Useful for resetting state between test cases that reuse the same TestSourceMgr.
///
/// \param tsm The TestSourceMgr
void TestSourceMgr_clearDiagnostics(TestSourceMgr *tsm);

/// Print all captured diagnostics to stderr for debugging.
///
/// \param tsm The TestSourceMgr
void TestSourceMgr_dumpDiagnostics(TestSourceMgr *tsm);

#endif // TESTSOURCEMGR_H
