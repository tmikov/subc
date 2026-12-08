#ifndef SOURCE_MGR_H
#define SOURCE_MGR_H

/// \file SourceMgr.h
/// Source manager for buffer management and diagnostic reporting.
///
/// SourceMgr provides centralized management of all source buffers in a
/// compilation unit and unified diagnostic reporting with error, warning,
/// and note support. It tracks diagnostic counts, controls warning behavior,
/// and provides customizable diagnostic presentation.

#include "CompilerSupport.h"
#include "RBTree.h"
#include "SourceBuffer.h"
#include "TypedPtrVector.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

/// Diagnostic severity kinds.
typedef enum DiagnosticKind {
  DIAG_KIND_ERROR, ///< Hard errors that prevent compilation
  DIAG_KIND_WARNING, ///< Warnings that may indicate problems
  DIAG_KIND_NOTE, ///< Additional information for errors/warnings
  DIAG_KIND_FATAL ///< Fatal errors that immediately terminate compilation
} DiagnosticKind;

/// Warning identifiers for specific warning control.
typedef enum WarningID {
  WARN_NONE = 0, ///< Ad-hoc warnings without specific ID
  WARN_UNUSED_VARIABLE, ///< Unused variable warning
  WARN_IMPLICIT_CONVERSION, ///< Implicit type conversion
  WARN_MISSING_PROTOTYPE, ///< Function without prototype
  WARN_MISSING_RETURN, ///< Missing return statement
  WARN_UNREACHABLE_CODE, ///< Code that cannot be reached
  WARN_SIGN_COMPARE, ///< Comparison between signed and unsigned
  WARN_SHADOW, ///< Variable shadows another variable
  WARN_UNINITIALIZED, ///< Use of uninitialized variable

  /// Extra tokens at end of #line directive.
  WARN_EXTRA_TOKENS,
  /// ISO C99 requires whitespace after the macro name
  WARN_OBJMACRO_NO_SPACE,
  /// Macro redefined with different contents.
  WARN_MACRO_REDEFINED,

  WARN_COUNT ///< Total number of warning IDs
} WarningID;

/// Warning state control.
typedef enum WarningState {
  WARN_STATE_DEFAULT, ///< Use default behavior
  WARN_STATE_ENABLED, ///< Force enabled
  WARN_STATE_DISABLED, ///< Force disabled
  WARN_STATE_ERROR ///< Treat as error
} WarningState;

/// Secondary location information for diagnostics.
typedef struct SecondaryLoc {
  SMLoc loc; ///< Source location
  const char *message; ///< Additional message for this location
} SecondaryLoc;

/// Complete diagnostic information.
typedef struct DiagnosticInfo {
  DiagnosticKind kind; ///< Severity of the diagnostic
  WarningID warningId; ///< Warning ID (WARN_NONE for errors/notes)
  const char *message; ///< Primary diagnostic message. Not owned by this struct.

  // Primary location information
  SMLoc primaryLoc; ///< Primary source location (may be NULL)
  SMRange primaryRange; ///< Optional range highlight

  // Secondary locations (e.g., "previous declaration was here")
  SecondaryLoc secondaryLocs[3]; ///< Additional related locations
  unsigned int secondaryCount; ///< Number of secondary locations

  // Associated notes (only for errors/warnings)
  struct DiagnosticInfo *notes[5]; ///< Additional notes
  unsigned int noteCount; ///< Number of notes
} DiagnosticInfo;

/// Custom diagnostic handler function type.
typedef void (*DiagnosticHandler)(const DiagnosticInfo *info, void *context);

/// Diagnostic presentation options.
typedef struct DiagnosticOptions {
  bool showColors; ///< Use ANSI colors in output
  bool showCarets; ///< Show ^ and ~~~ indicators
  bool showLineNumbers; ///< Include line:column info
  bool showSourceLine; ///< Display the source line
  unsigned int tabWidth; ///< Tab expansion width (usually 8)
  unsigned int maxDiagnostics; ///< Maximum number of errors/warnings (0 = unlimited)
} DiagnosticOptions;

// Forward declaration
struct SourceMgr;
typedef struct SourceMgr SourceMgr;

/// Vector of SourceBuffer pointers.
DECLARE_TYPED_PTR_VECTOR(SourceBuffer, SourceBufferVector)

/// Source manager for buffer and diagnostic management.
struct SourceMgr {
  /// All source buffers, indexed by BufferID
  SourceBufferVector buffers;

  /// Sorted buffers for efficient SMLoc lookup
  RBTree buffersTree;

  /// Warning state table indexed by WarningID
  WarningState warningStates[WARN_COUNT];

  /// Diagnostic statistics
  unsigned int errorCount;
  unsigned int warningCount;
  unsigned int fatalCount;

  /// Custom diagnostic handler (NULL for default)
  DiagnosticHandler diagnosticHandler;
  void *diagnosticContext;

  /// Diagnostic presentation options
  DiagnosticOptions diagnosticOptions;

  /// Output stream for diagnostics
  FILE *diagnosticStream;

  /// Whether diagnostic limit has been reached
  bool diagnosticLimitReached;
};

// Buffer Management API

/// Initialize SourceMgr with default settings.
///
/// \param sm The SourceMgr to initialize
void SourceMgr_init(SourceMgr *sm);

/// Clean up SourceMgr and all owned buffers.
///
/// \param sm The SourceMgr to finalize
void SourceMgr_done(SourceMgr *sm);

/// Add an existing source buffer (takes ownership).
/// The buffer must have been allocated with malloc/xmalloc.
///
/// \param sm The SourceMgr
/// \param buffer The SourceBuffer to add (ownership transferred)
/// \return The assigned buffer ID
BufferID SourceMgr_addBuffer(SourceMgr *sm, SourceBuffer *buffer);

/// Get buffer by ID.
///
/// \param sm The SourceMgr
/// \param id Buffer ID to look up. It must be a valid BufferID.
/// \return SourceBuffer pointer.
static inline SourceBuffer *SourceMgr_getBuffer(SourceMgr *sm, BufferID id) {
  assert(sm != NULL && "sm cannot be NULL");
  return SourceBufferVector_at(&sm->buffers, id);
}

/// Find buffer ID containing the given SMLoc.
///
/// \param sm The SourceMgr
/// \param loc Source location to search for
/// \return Buffer ID or INVALID_BUFFER_ID if not found
BufferID SourceMgr_findBufferContainingLoc(SourceMgr *sm, SMLoc loc);

/// Retrieve line information for a source location with SourceBuffer_getLineInfo(), finding
/// the buffer containing it first if \p sb is NULL.
///
/// \param sm The SourceMgr
/// \param sb The SourceBuffer containing \p loc (if NULL, will be found by location)
/// \param loc Source location to query
/// \param info Output parameter for line information
/// \return true if successful, false if no buffer contains \p loc
bool SourceMgr_getLineInfo(SourceMgr *sm, SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info);

// Warning Control API

/// Set warning state for a specific warning.
///
/// \param sm The SourceMgr
/// \param id Warning ID to configure
/// \param state New warning state
void SourceMgr_setWarningState(SourceMgr *sm, WarningID id, WarningState state);

/// Set state for all warnings.
///
/// \param sm The SourceMgr
/// \param state New warning state for all warnings
void SourceMgr_setAllWarningsState(SourceMgr *sm, WarningState state);

/// Check if a warning should be reported.
///
/// \param sm The SourceMgr
/// \param id Warning ID to check
/// \return true if warning should be reported
bool SourceMgr_shouldReportWarning(SourceMgr *sm, WarningID id);

// Diagnostic Reporting API

/// Report a diagnostic with full information.
///
/// \param sm The SourceMgr
/// \param info Complete diagnostic information
void SourceMgr_reportDiagnostic(SourceMgr *sm, const DiagnosticInfo *info);

/// Report an error at a specific location.
///
/// \param sm The SourceMgr
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string
void SourceMgr_reportError(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report a warning at a specific location.
///
/// \param sm The SourceMgr
/// \param loc Source location (may be NULL)
/// \param id Warning ID
/// \param format Printf-style format string
void SourceMgr_reportWarning(SourceMgr *sm, SMLoc loc, WarningID id, const char *format, ...)
    COMPILER_FORMAT(4, 5);

/// Report a note at a specific location.
///
/// \param sm The SourceMgr
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string
void SourceMgr_reportNote(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report a fatal error at a specific location.
/// This will typically terminate compilation after reporting.
///
/// \param sm The SourceMgr
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string
void SourceMgr_reportFatal(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report error with range highlighting.
///
/// \param sm The SourceMgr
/// \param range Source range to highlight
/// \param format Printf-style format string
void SourceMgr_reportErrorWithRange(SourceMgr *sm, SMRange range, const char *format, ...)
    COMPILER_FORMAT(3, 4);

/// Report warning with range highlighting.
///
/// \param sm The SourceMgr
/// \param range Source range to highlight
/// \param id Warning ID
/// \param format Printf-style format string
void SourceMgr_reportWarningWithRange(
    SourceMgr *sm,
    SMRange range,
    WarningID id,
    const char *format,
    ...) COMPILER_FORMAT(4, 5);

// Configuration API

/// Set custom diagnostic handler (NULL for default terminal output).
///
/// \param sm The SourceMgr
/// \param handler Custom handler function (may be NULL)
/// \param context User context passed to handler
void SourceMgr_setDiagnosticHandler(SourceMgr *sm, DiagnosticHandler handler, void *context);

/// Configure diagnostic presentation options.
///
/// \param sm The SourceMgr
/// \param options New diagnostic options
void SourceMgr_setDiagnosticOptions(SourceMgr *sm, const DiagnosticOptions *options);

/// Set output stream for diagnostics.
///
/// \param sm The SourceMgr
/// \param stream Output stream (defaults to stderr)
void SourceMgr_setDiagnosticStream(SourceMgr *sm, FILE *stream);

// Statistics API

/// Get error count.
///
/// \param sm The SourceMgr
/// \return Number of errors reported
unsigned int SourceMgr_getErrorCount(SourceMgr *sm);

/// Get warning count.
///
/// \param sm The SourceMgr
/// \return Number of warnings reported
unsigned int SourceMgr_getWarningCount(SourceMgr *sm);

/// Check if any errors have been reported.
///
/// \param sm The SourceMgr
/// \return true if errors have been reported
bool SourceMgr_hasErrors(SourceMgr *sm);

/// Check if diagnostic limit has been reached.
///
/// \param sm The SourceMgr
/// \return true if diagnostic limit has been reached
static inline bool SourceMgr_isDiagnosticLimitReached(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->diagnosticLimitReached;
}

#endif // SOURCE_MGR_H
