#ifndef SOURCE_MGR_H
#define SOURCE_MGR_H

/// \file SourceMgr.h
/// Source manager: owns the source buffers of a compilation and reports diagnostics.
///
/// Buffers are added with SourceMgr_addBuffer(), which assigns each a BufferID (its index) and
/// keeps them in a tree ordered by address, so the buffer containing any SMLoc can be found.
///
/// Diagnostics are reported with SourceMgr_reportDiagnostic() or the printf-style wrappers.
/// Warnings are filtered and possibly promoted to errors according to the per-warning
/// WarningState; the remaining diagnostics are counted and passed to the custom handler, if one
/// is set, or rendered to the diagnostic stream (stderr by default):
///
///     file:line:col: error: message
///     the source line
///         ~~~^~~~
///
/// The caret marks the primary location and tildes the rest of the primary range on that line.
/// Columns in the source line are display columns: a tab extends to the next tab stop, a UTF-8
/// multi-byte character takes one column, and a control character, a byte 0xF8-0xFF or a stray
/// UTF-8 continuation byte (one that does not continue a sequence started by a lead byte
/// 0xC0-0xF7) is shown as '?'. A location inside a multi-byte character is shown at that character,
/// and a range that ends inside one includes it. (The column in "line:col" counts bytes.) If the
/// stream is a terminal at least 7 columns wide and the lines are wider than it, they are cut to a
/// window around the caret, with "..." marking the cut sides; a multi-byte character is never
/// split. Secondary locations follow as notes.

#include "CompilerSupport.h"
#include "RBTree.h"
#include "SourceBuffer.h"
#include "TypedPtrVector.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/// Diagnostic severity kinds.
typedef enum DiagnosticKind {
  DIAG_KIND_ERROR, ///< An error: compilation fails, but may continue to find more errors
  DIAG_KIND_WARNING, ///< A warning that may indicate a problem
  DIAG_KIND_NOTE, ///< Additional information for a preceding error or warning
  /// An error after which compilation cannot continue. SourceMgr only reports and counts it;
  /// stopping is up to the caller.
  DIAG_KIND_FATAL
} DiagnosticKind;

/// Warning identifiers for specific warning control.
typedef enum WarningID {
  /// Ad-hoc warnings without a specific ID. They share one WarningState, which is set by
  /// SourceMgr_setAllWarningsState() like the others.
  WARN_NONE = 0,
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
  WARN_STATE_DEFAULT, ///< Use default behavior (currently the same as enabled)
  WARN_STATE_ENABLED, ///< Force enabled
  WARN_STATE_DISABLED, ///< Force disabled
  WARN_STATE_ERROR ///< Report as an error
} WarningState;

/// Capacity of DiagnosticInfo::secondaryLocs.
#define DIAG_MAX_SECONDARY_LOCS 3
/// Capacity of DiagnosticInfo::notes.
#define DIAG_MAX_NOTES 5

/// Secondary location information for diagnostics.
typedef struct SecondaryLoc {
  SMLoc loc; ///< Source location (may be NULL)
  const char *message; ///< Message for this location (not owned, must not be NULL)
} SecondaryLoc;

/// Complete diagnostic information. Zero-initialize it, set the fields, and add secondary
/// locations and notes only with DiagnosticInfo_addSecondaryLoc() and DiagnosticInfo_addNote(),
/// which keep the counts in range.
typedef struct DiagnosticInfo {
  DiagnosticKind kind; ///< Severity of the diagnostic
  WarningID warningId; ///< Warning ID of a warning (WARN_NONE for ad-hoc warnings and the rest)
  const char *message; ///< Primary diagnostic message (not owned, must not be NULL)

  SMLoc primaryLoc; ///< Primary source location (may be NULL)
  /// Optional range to highlight ({NULL, NULL} for none). It is shown only on the line of
  /// \c primaryLoc and only if it is in the same buffer.
  SMRange primaryRange;

  /// Additional related locations (e.g. "previous definition is here"), printed as notes.
  SecondaryLoc secondaryLocs[DIAG_MAX_SECONDARY_LOCS];
  /// Number of used entries in \c secondaryLocs.
  unsigned int secondaryCount;

  /// Notes reported (with SourceMgr_reportDiagnostic()) right after this diagnostic, unless it
  /// is suppressed. Not owned.
  const struct DiagnosticInfo *notes[DIAG_MAX_NOTES];
  /// Number of used entries in \c notes.
  unsigned int noteCount;
} DiagnosticInfo;

/// Add a secondary location to a diagnostic. Asserts that there is room for it (fewer than
/// DIAG_MAX_SECONDARY_LOCS); with NDEBUG an extra location is dropped.
///
/// \param info The diagnostic (must not be NULL)
/// \param loc The location (may be NULL)
/// \param message The message for the location (not copied, must not be NULL)
static inline void
DiagnosticInfo_addSecondaryLoc(DiagnosticInfo *info, SMLoc loc, const char *message) {
  assert(info != NULL && "info cannot be NULL");
  assert(message != NULL && "message cannot be NULL");
  assert(info->secondaryCount < DIAG_MAX_SECONDARY_LOCS && "too many secondary locations");
  if (info->secondaryCount >= DIAG_MAX_SECONDARY_LOCS)
    return;
  info->secondaryLocs[info->secondaryCount].loc = loc;
  info->secondaryLocs[info->secondaryCount].message = message;
  ++info->secondaryCount;
}

/// Add a note to a diagnostic. Asserts that there is room for it (fewer than DIAG_MAX_NOTES);
/// with NDEBUG an extra note is dropped.
///
/// \param info The diagnostic (must not be NULL)
/// \param note The note (not copied, must not be NULL, must outlive the report)
static inline void DiagnosticInfo_addNote(DiagnosticInfo *info, const DiagnosticInfo *note) {
  assert(info != NULL && "info cannot be NULL");
  assert(note != NULL && "note cannot be NULL");
  assert(info->noteCount < DIAG_MAX_NOTES && "too many notes");
  if (info->noteCount >= DIAG_MAX_NOTES)
    return;
  info->notes[info->noteCount++] = note;
}

/// Custom diagnostic handler function type. It receives every diagnostic that passes the
/// warning filter (warnings promoted to errors arrive as errors) and the diagnostic limit, plus
/// the "diagnostic limit reached" note. It replaces the default rendering, so it is responsible for
/// the secondary locations; the notes in \c info->notes are delivered as separate calls.
///
/// \param info The diagnostic (valid only during the call)
/// \param context The context passed to SourceMgr_setDiagnosticHandler()
typedef void (*DiagnosticHandler)(const DiagnosticInfo *info, void *context);

/// Diagnostic options. All but \c maxDiagnostics affect only the default rendering;
/// \c maxDiagnostics also applies when a custom handler is set.
typedef struct DiagnosticOptions {
  bool showColors; ///< Use ANSI colors when the stream is a terminal
  bool showCarets; ///< Show the ^ and ~~~ marker line under the source line
  bool showLineNumbers; ///< Include line:column after the file name
  bool showSourceLine; ///< Display the source line
  unsigned int tabWidth; ///< Tab expansion width (usually 8, must be at least 1)
  /// Maximum number of errors, warnings and fatal errors delivered (0 = unlimited). When an
  /// error, warning or fatal error is reported after this many have been counted, it is dropped
  /// and a "diagnostic limit reached" note (at its location) is delivered instead; from then on
  /// every diagnostic, including notes, is dropped. Dropped errors, warnings and fatal errors are
  /// still counted, so SourceMgr_hasErrors() sees them. Notes reported before the limit is
  /// reached are delivered as usual, even after the count is reached.
  unsigned int maxDiagnostics;
} DiagnosticOptions;

// Forward declaration
struct SourceMgr;
typedef struct SourceMgr SourceMgr;

/// Vector of SourceBuffer pointers.
DECLARE_TYPED_PTR_VECTOR(SourceBuffer, SourceBufferVector)

/// Source manager for buffer and diagnostic management. All fields are private: use the
/// functions below.
struct SourceMgr {
  /// All source buffers (owned), indexed by BufferID.
  SourceBufferVector buffers_;

  /// The buffers ordered by start address, for finding the buffer containing an SMLoc.
  RBTree buffersTree_;

  /// Warning state table indexed by WarningID.
  WarningState warningStates_[WARN_COUNT];

  /// Number of errors reported, including warnings promoted to errors.
  unsigned int errorCount_;
  /// Number of warnings reported.
  unsigned int warningCount_;
  /// Number of fatal errors reported.
  unsigned int fatalCount_;

  /// Custom diagnostic handler (NULL for the default rendering).
  DiagnosticHandler diagnosticHandler_;
  /// Context passed to \c diagnosticHandler_.
  void *diagnosticContext_;

  /// Diagnostic presentation options.
  DiagnosticOptions diagnosticOptions_;

  /// Output stream of the default rendering.
  FILE *diagnosticStream_;

  /// Whether the diagnostic limit has been reached.
  bool diagnosticLimitReached_;
};

// Buffer Management API

/// Initialize SourceMgr with default settings: no buffers, all warnings in the default state,
/// colors, carets, line numbers and source lines on, tab width 8, no diagnostic limit, output to
/// stderr.
///
/// \param sm The SourceMgr to initialize (must not be NULL)
void SourceMgr_init(SourceMgr *sm);

/// Free all owned buffers and resources. Calling it again is harmless.
///
/// \param sm The SourceMgr to finalize (must not be NULL)
void SourceMgr_done(SourceMgr *sm);

/// Add a source buffer, taking ownership of it, and assign it the next BufferID.
/// SourceMgr_done() finalizes it with SourceBuffer_done() and frees it with free().
///
/// \param sm The SourceMgr (must not be NULL)
/// \param buffer The SourceBuffer to add (must not be NULL, allocated with the malloc family,
///   must not overlap a buffer already added; one starting at the same address as an added
///   buffer is rejected with an assertion)
/// \return The assigned buffer ID
BufferID SourceMgr_addBuffer(SourceMgr *sm, SourceBuffer *buffer);

/// Get buffer by ID.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param id Buffer ID to look up. It must be a valid BufferID.
/// \return SourceBuffer pointer.
static inline SourceBuffer *SourceMgr_getBuffer(const SourceMgr *sm, BufferID id) {
  assert(sm != NULL && "sm cannot be NULL");
  return SourceBufferVector_at(&sm->buffers_, id);
}

/// Find buffer ID containing the given SMLoc. A location at a buffer's NUL terminator is in
/// that buffer.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location to search for (may be NULL)
/// \return Buffer ID or INVALID_BUFFER_ID if \p loc is NULL or not in any buffer
BufferID SourceMgr_findBufferContainingLoc(const SourceMgr *sm, SMLoc loc);

/// Find the buffer containing a source location and retrieve the line information for it with
/// SourceBuffer_getLineInfo(). A caller that already has the buffer can call
/// SourceBuffer_getLineInfo() directly.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location to query (may be NULL)
/// \param info Output parameter for line information (must not be NULL). It is zeroed if the
///   function returns false.
/// \return true if successful, false if \p loc is NULL or no buffer contains it
bool SourceMgr_getLineInfo(const SourceMgr *sm, SMLoc loc, SourceBufferLineInfo *info);

// Warning Control API

/// Set warning state for a specific warning.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param id Warning ID to configure (must be less than WARN_COUNT)
/// \param state New warning state
void SourceMgr_setWarningState(SourceMgr *sm, WarningID id, WarningState state);

/// Set the state of all warnings, including the ad-hoc WARN_NONE ones.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param state New warning state for all warnings
void SourceMgr_setAllWarningsState(SourceMgr *sm, WarningState state);

/// Check if a warning should be reported.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param id Warning ID to check (must be less than WARN_COUNT)
/// \return true if the warning is not disabled (it may be reported as an error)
bool SourceMgr_shouldReportWarning(const SourceMgr *sm, WarningID id);

// Diagnostic Reporting API

/// Report a diagnostic with full information. A disabled warning is dropped without being
/// counted; a warning in WARN_STATE_ERROR is reported as an error. Errors, warnings and fatal
/// errors are counted. One that would exceed DiagnosticOptions::maxDiagnostics is replaced by a
/// "diagnostic limit reached" note, after which everything is dropped (but still counted).
/// Otherwise the diagnostic is passed to the handler or rendered, and followed by its notes.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param info Complete diagnostic information (must not be NULL; \c info->warningId must be
///   less than WARN_COUNT and the counts must be in range)
void SourceMgr_reportDiagnostic(SourceMgr *sm, const DiagnosticInfo *info);

/// Report an error at a specific location.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportError(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report a warning at a specific location.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location (may be NULL)
/// \param id Warning ID (must be less than WARN_COUNT)
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportWarning(SourceMgr *sm, SMLoc loc, WarningID id, const char *format, ...)
    COMPILER_FORMAT(4, 5);

/// Report a note at a specific location.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportNote(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report a fatal error at a specific location. It is reported and counted like an error (see
/// SourceMgr_hasErrors()); this function returns normally and the caller must stop compiling.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location (may be NULL)
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportFatal(SourceMgr *sm, SMLoc loc, const char *format, ...) COMPILER_FORMAT(3, 4);

/// Report an error at \p range.start, highlighting \p range.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param range Source range to highlight
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportErrorWithRange(SourceMgr *sm, SMRange range, const char *format, ...)
    COMPILER_FORMAT(3, 4);

/// Report a warning at \p range.start, highlighting \p range.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param range Source range to highlight
/// \param id Warning ID (must be less than WARN_COUNT)
/// \param format Printf-style format string (must not be NULL)
void SourceMgr_reportWarningWithRange(
    SourceMgr *sm,
    SMRange range,
    WarningID id,
    const char *format,
    ...) COMPILER_FORMAT(4, 5);

// Configuration API

/// Set custom diagnostic handler (NULL for default terminal output).
///
/// \param sm The SourceMgr (must not be NULL)
/// \param handler Custom handler function (may be NULL)
/// \param context User context passed to handler
void SourceMgr_setDiagnosticHandler(SourceMgr *sm, DiagnosticHandler handler, void *context);

/// Configure diagnostic presentation options.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param options New diagnostic options (copied, must not be NULL, tabWidth at least 1)
void SourceMgr_setDiagnosticOptions(SourceMgr *sm, const DiagnosticOptions *options);

/// Get the diagnostic presentation options, e.g. to change one of them with
/// SourceMgr_setDiagnosticOptions().
///
/// \param sm The SourceMgr (must not be NULL)
/// \return The options, stored in \p sm (SourceMgr_setDiagnosticOptions() changes them)
const DiagnosticOptions *SourceMgr_getDiagnosticOptions(const SourceMgr *sm);

/// Set output stream for diagnostics.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param stream Output stream (must not be NULL; stderr until this is called)
void SourceMgr_setDiagnosticStream(SourceMgr *sm, FILE *stream);

// Statistics API

/// Get error count.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return Number of errors reported, including warnings promoted to errors and errors dropped
///   by the diagnostic limit, but not fatal errors. The count stops at UINT_MAX.
unsigned int SourceMgr_getErrorCount(const SourceMgr *sm);

/// Get warning count.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return Number of warnings reported, including those dropped by the diagnostic limit but not
///   disabled ones or those promoted to errors. The count stops at UINT_MAX.
unsigned int SourceMgr_getWarningCount(const SourceMgr *sm);

/// Check if any errors have been reported.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return true if errors or fatal errors have been reported, including those dropped by the
///   diagnostic limit
bool SourceMgr_hasErrors(const SourceMgr *sm);

/// Check if diagnostic limit has been reached.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return true if diagnostic limit has been reached
static inline bool SourceMgr_isDiagnosticLimitReached(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->diagnosticLimitReached_;
}

#endif // SOURCE_MGR_H
