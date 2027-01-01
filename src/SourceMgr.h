#ifndef SOURCE_MGR_H
#define SOURCE_MGR_H

/// \file SourceMgr.h
/// Source manager: owns the source buffers of a compilation and reports diagnostics.
///
/// Buffers are added with SourceMgr_addBuffer(), which assigns each a BufferID (its index) and
/// keeps them in a tree ordered by address, so the buffer containing any SMLoc can be found.
///
/// Diagnostics are reported with SourceMgr_reportDiagnostic() or the printf-style wrappers.
/// Warnings are filtered and possibly promoted to errors according to their kind (see
/// WarningKind) and the per-warning WarningState; the remaining diagnostics are counted, checked
/// against the error limit (see SourceMgr_setErrorLimit()) and passed to the custom handler, if
/// one is set, or rendered to the diagnostic stream (stderr by default):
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
/// and a range that ends inside one includes it. (The column in "line:col" counts bytes.) A UTF-8
/// byte-order mark at the start of a file is left out of its first line and takes no column, also
/// when that line is spliced with the next ones; "line:col" still counts its three bytes, and a
/// location inside the mark is shown at the start of the line. The start of a file, for this rule,
/// is the first line of a source buffer or of the continuation buffer of its first line, not of a
/// buffer the preprocessor writes (macro expansions, the text made by an operator). If the
/// stream is a terminal at least 7 columns wide and the lines are wider than it, they are cut to a
/// window around the caret, with "..." marking the cut sides; a multi-byte character is never
/// split. Secondary locations follow as notes.
///
/// A diagnostic located on a line that starts at the end of its buffer (the only line of an empty
/// file) has no source line, as in Clang.
///
/// A diagnostic without a location (one in no buffer) has no source line, and "<unknown>" stands
/// for "file:line:col", except for a note and a diagnostic marked
/// DiagnosticInfo::noLocationPrefix (the fatal error of the error limit), which have no prefix at
/// all:
///
///     <unknown>: error: message
///     note: (skipping 2 macro expansions)
///     fatal error: too many errors emitted, stopping now
///
/// A location in a macro expansion is first resolved to the code the user wrote, and the
/// diagnostic is followed by notes leading into the macro definitions:
///
///     t.c:3:2: error: bad
///     ;FOO("\xTT")
///      ^~~
///     t.c:2:28: note: expanded from macro 'FOO'
///     #define FOO(a)     ADD(a, "\xNN")
///                                ^~
///
/// A buffer may record where it was included from and whether it is a system header (see
/// SourceBuffer.h). SourceMgr_getIncludeLoc() and SourceMgr_isInSystemHeader() give these facts
/// for the file that contains the expansion location of a location; a continuation buffer
/// belongs to the file of its base buffer. A macro invocation never spans two files, so the
/// location a diagnostic is delivered at and its expansion location give the same answers.
///
/// A warning whose primary location is in a system header is dropped, unless
/// SourceMgr_setSystemHeaderWarnings() turned the dropping off: it is not promoted to an error,
/// not counted, not checked against the limit, and its notes are not reported. Errors and fatal
/// errors in system headers are reported as usual.
///
/// Before an error, a warning or a fatal error in an included file, the default rendering prints
/// the chain of including files, outermost first, with the presumed file name and line of each
/// include location (just the file name without line numbers):
///
///     In file included from a.c:1:
///     In file included from b.h:3:
///     c.h:2:9: error: message
///
/// The chain is printed only when the include location of the diagnostic differs from that of
/// the last error, warning or fatal error rendered, so consecutive diagnostics in one file share
/// it. Notes never print a chain and do not change what is remembered. A custom diagnostic
/// handler receives no chain.

#include "CompilerSupport.h"
#include "RBTree.h"
#include "SourceBuffer.h"
#include "StringBuffer.h"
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
  /// stopping is up to the caller. As in Clang, nothing is reported after it but the notes that
  /// follow it at once.
  DIAG_KIND_FATAL
} DiagnosticKind;

/// Warning identifiers for specific warning control, listed with their kinds in warnings.def.
typedef enum WarningID {
#define WARNING_KIND(name, kind) name,
#include "warnings.def"
  WARN_COUNT ///< Total number of warning IDs
} WarningID;

/// The kinds of warning, Clang's: what a warning becomes by default, under -pedantic
/// (SourceMgr_setPedantic() with \c warn), -pedantic-errors (with \c errors), -w
/// (SourceMgr_setIgnoreAllWarnings()) and inside `__extension__`
/// (SourceMgr_pushExtensionsSilenced()). warnings.def gives each WarningID its kind. In a system
/// header every kind is dropped (see SourceMgr_setSystemHeaderWarnings()).
///
/// | Kind         | Default | -pedantic | -pedantic-errors | -w      | `__extension__` |
/// |--------------|---------|-----------|------------------|---------|-----------------|
/// | WARNING      | warning | warning   | warning          | dropped | warning         |
/// | WARNING_OFF  | dropped | dropped   | dropped          | dropped | dropped         |
/// | EXT_WARN     | warning | warning   | error            | dropped | warning         |
/// | EXTENSION    | dropped | warning   | error            | dropped | dropped         |
/// | DEFAULT_ERROR| error   | error     | error            | error   | error           |
///
/// A WarningState other than WARN_STATE_DEFAULT is the user's choice for that warning, which
/// -pedantic and -pedantic-errors leave alone: WARN_STATE_ENABLED makes it a warning,
/// WARN_STATE_ERROR an error, WARN_STATE_DISABLED drops it. `__extension__` drops an EXTENSION
/// whatever its state. -w drops whatever is a warning then, and also an error that is not one by
/// default: only DEFAULT_ERROR keeps its error (also if WARN_STATE_ERROR asks for one).
typedef enum WarningKind {
  /// Clang's Warning: a warning, on by default.
  WARN_KIND_WARNING,
  /// Clang's Warning marked DefaultIgnore: off by default.
  WARN_KIND_WARNING_OFF,
  /// Clang's ExtWarn: an extension warning, on by default; an error under -pedantic-errors.
  WARN_KIND_EXT_WARN,
  /// Clang's Extension: off by default; a warning under -pedantic, an error under
  /// -pedantic-errors; dropped inside `__extension__`.
  WARN_KIND_EXTENSION,
  /// Clang's ExtWarn marked DefaultError (implicit int): an error by default, not lowered by -w.
  WARN_KIND_DEFAULT_ERROR,
} WarningKind;

/// Warning state control.
typedef enum WarningState {
  WARN_STATE_DEFAULT, ///< What the warning's kind gives (see WarningKind)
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
  /// Whether the default rendering leaves out the "<unknown>: " of a diagnostic without a
  /// location: one about no place at all, such as the fatal error of the error limit.
  bool noLocationPrefix;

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
/// the secondary locations; the notes in \c info->notes and the "expanded from macro" and
/// "expanded from here" notes are delivered as separate calls. The locations of \p info are never
/// in a macro expansion buffer: they are resolved as SourceMgr_reportDiagnostic() says.
/// \c info->notes, however, still points at the caller's notes, which are not resolved; the
/// handler must not read it, since each note is delivered to it separately, resolved.
///
/// \param info The diagnostic (valid only during the call)
/// \param context The context passed to SourceMgr_setDiagnosticHandler()
typedef void (*DiagnosticHandler)(const DiagnosticInfo *info, void *context);

/// Diagnostic observer function type (see SourceMgr_setDiagnosticObserver()). It sees each
/// diagnostic reported with SourceMgr_reportDiagnostic() that is not one of the notes attached to
/// another, once the warning filter has let it through and before the error limit and the
/// diagnostic limit apply: a warning promoted to an error arrives as an error, a dropped warning
/// and anything after a fatal error never arrive. Reporting \p info again later reports the same
/// diagnostic again, under the limits as they are then.
///
/// \param info The diagnostic, as reported (valid only during the call)
/// \param context The context passed to SourceMgr_setDiagnosticObserver()
typedef void (*DiagnosticObserver)(const DiagnosticInfo *info, void *context);

/// Diagnostic options. All but \c maxDiagnostics and \c macroBacktraceLimit affect only the
/// default rendering; those two also apply when a custom handler is set.
typedef struct DiagnosticOptions {
  bool showColors; ///< Use ANSI colors when the stream is a terminal
  bool showCarets; ///< Show the ^ and ~~~ marker line under the source line
  bool showLineNumbers; ///< Include line:column after the file name
  bool showSourceLine; ///< Display the source line
  unsigned int tabWidth; ///< Tab expansion width (usually 8, must be at least 1)
  /// Maximum number of errors, warnings and fatal errors delivered (0 = unlimited). Unlike the
  /// error limit (SourceMgr_setErrorLimit()), it counts warnings too, and the driver does not
  /// use it. When an
  /// error, warning or fatal error is reported after this many have been counted, it is dropped
  /// and a "diagnostic limit reached" note (at the file location of its location, without
  /// expansion notes) is delivered instead; from then on every diagnostic, including
  /// notes, is dropped. Dropped errors, warnings and fatal errors are
  /// still counted, so SourceMgr_hasErrors() sees them. Notes reported before the limit is
  /// reached are delivered as usual, even after the count is reached.
  unsigned int maxDiagnostics;
  /// Maximum number of "expanded from macro" and "expanded from here" notes after a diagnostic in
  /// a macro expansion (0 = unlimited). When there are more, the first half of this many and the
  /// last half (which gets the extra one when it is odd) are delivered, with a "(skipping N macro
  /// expansions)" note without a location between them.
  unsigned int macroBacktraceLimit;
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
  /// Whether an error keeps the program from being compiled (see
  /// SourceMgr_hasUncompilableError()).
  bool uncompilable_;

  /// Custom diagnostic handler (NULL for the default rendering).
  DiagnosticHandler diagnosticHandler_;
  /// Context passed to \c diagnosticHandler_.
  void *diagnosticContext_;
  /// Diagnostic observer (NULL for none).
  DiagnosticObserver diagnosticObserver_;
  /// Context passed to \c diagnosticObserver_.
  void *observerContext_;
  /// Above 0 while the notes attached to a diagnostic are reported.
  unsigned int reportingNotes_;

  /// Diagnostic presentation options.
  DiagnosticOptions diagnosticOptions_;

  /// Output stream of the default rendering.
  FILE *diagnosticStream_;
  /// What the default rendering has made of the diagnostic being reported, not written yet.
  StringBuffer rendered_;

  /// Whether the diagnostic limit has been reached.
  bool diagnosticLimitReached_;

  /// Whether warnings in system headers are reported (see SourceMgr_setSystemHeaderWarnings()).
  bool systemHeaderWarnings_;

  /// Whether extensions are warnings (-pedantic, see SourceMgr_setPedantic()).
  bool pedanticWarn_;
  /// Whether extensions are errors (-pedantic-errors, see SourceMgr_setPedantic()).
  bool pedanticErrors_;
  /// Whether every warning is dropped (-w, see SourceMgr_setIgnoreAllWarnings()).
  bool ignoreAllWarnings_;
  /// The depth of `__extension__` (see SourceMgr_pushExtensionsSilenced()).
  unsigned int extensionsSilenced_;

  /// The largest number of errors reported before the rest are silenced (see
  /// SourceMgr_setErrorLimit()); 0 for no limit.
  unsigned int errorLimit_;
  /// Whether the error limit has been reached: its fatal error has been reported.
  bool errorLimitReached_;
  /// Whether a fatal error has been reported: from the next diagnostic that is not a note on,
  /// nothing is reported.
  bool fatalReported_;
  /// Whether every diagnostic is dropped, after a fatal error (see \c fatalReported_).
  bool silenced_;
  /// Whether the last diagnostic that is not a note was a dropped warning: the notes after it are
  /// about it, and are dropped too.
  bool lastDropped_;

  /// The include location of the last error, warning or fatal error rendered by the default
  /// rendering, or NULL: the include chain is printed only when it changes.
  SMLoc lastIncludeLoc_;
};

// Buffer Management API

/// Initialize SourceMgr with default settings: no buffers, all warnings in the default state,
/// warnings in system headers dropped, colors, carets, line numbers and source lines on, tab width
/// 8, no diagnostic limit, a macro backtrace limit of 6, output to stderr.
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
/// For a location in a macro expansion buffer, the information describes the expansion buffer
/// itself (file name "<macro expansion>"). A caller that wants the position in the source
/// resolves the location first with SourceMgr_getSpellingLoc(), SourceMgr_getFileLoc() or
/// SourceMgr_getExpansionLoc().
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc Source location to query (may be NULL)
/// \param info Output parameter for line information (must not be NULL). It is zeroed if the
///   function returns false.
/// \return true if successful, false if \p loc is NULL or no buffer contains it
bool SourceMgr_getLineInfo(const SourceMgr *sm, SMLoc loc, SourceBufferLineInfo *info);

// Locations in macro expansions
//
// A location in an expansion buffer (see SourceBuffer.h) is resolved by following the records of
// the buffer. Each step of a chain costs one buffer lookup, so these functions are for
// diagnostics and for the -E driver, not for per-token work. A location that is not in an
// expansion buffer, NULL included, resolves to itself.

/// Find the expansion that contains a location, with SourceBuffer_getExpansionInfo().
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \param info Output parameter (must not be NULL), written only if the function returns true
/// \return true if \p loc is in an expansion buffer and has an origin entry, false otherwise
bool SourceMgr_getExpansionInfo(const SourceMgr *sm, SMLoc loc, SourceExpansionInfo *info);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to resolve (may be NULL)
/// \return the spelling location of \p loc: where the text of its token is. Origins are followed
///   until the location is not in an expansion buffer.
SMLoc SourceMgr_getSpellingLoc(const SourceMgr *sm, SMLoc loc);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to resolve (may be NULL)
/// \return the file location of \p loc: the place in the code the user wrote. From an argument
///   token the origin is followed, from any other token the invocation location, until the
///   location is not in an expansion buffer.
SMLoc SourceMgr_getFileLoc(const SourceMgr *sm, SMLoc loc);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to resolve (may be NULL)
/// \return the expansion location of \p loc: the outermost invocation. Invocation locations are
///   followed until the location is not in an expansion buffer.
SMLoc SourceMgr_getExpansionLoc(const SourceMgr *sm, SMLoc loc);

/// Like SourceMgr_getExpansionLoc(), and also give the buffer that contains the result. For a
/// location that is not in an expansion buffer this does one buffer lookup.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to resolve (may be NULL)
/// \param buffer Output parameter (must not be NULL): the buffer containing the result, or NULL
///   if none does
/// \return the expansion location of \p loc
SMLoc SourceMgr_getExpansionLocAndBuffer(const SourceMgr *sm, SMLoc loc, SourceBuffer **buffer);

/// Follow the invocation ends (see SourceBuffer_getExpansionEnd()) from \p loc until the location
/// is not in an expansion buffer.
/// The ends must lead out of the expansions: the end recorded for a line must not be in that
/// line, nor in a line whose own ends lead back to it (the preprocessor records only tokens that
/// existed before the line was written).
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to resolve (may be NULL)
/// \return the end of the outermost macro invocation that \p loc came out of: the start of its
///   ')', or of its name for an object-like macro; \p loc itself if it is not in an expansion.
SMLoc SourceMgr_getExpansionEndLoc(const SourceMgr *sm, SMLoc loc);

/// Find the end of a token in the text the user wrote, where something could be inserted after it
/// (Clang's getLocForEndOfToken()): in a macro expansion, the end of the outermost invocation, if
/// the token is the last one of each expansion it is in.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param end The end of the token: one past its last byte (must not be NULL)
/// \return that end, or NULL if other tokens of an expansion follow the token
SMLoc SourceMgr_getLocAfterToken(const SourceMgr *sm, SMLoc end);

/// Resolve a range to its spelling. The start becomes the spelling of \p range.start. The end of
/// a range that is not empty becomes the location after the spelling of its last byte (so that a
/// range ending at the start of the next token does not jump to that token's origin), the end of
/// an empty one the spelling of \p range.end.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param range The range to resolve; {NULL, NULL} stays so
/// \return the spelling range, or {NULL, NULL} if its ends are not in the same buffer, or its end
///   is before its start
SMRange SourceMgr_getSpellingRange(const SourceMgr *sm, SMRange range);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return the operator location of the line that contains \p loc (see
///   SourceBuffer_addOperatorLoc()), or NULL.
SMLoc SourceMgr_getOperatorLoc(const SourceMgr *sm, SMLoc loc);

/// The place of a location among all those of a translation unit, in the order in which Clang
/// makes them: those in the main file, those in each included file in the order the files were
/// entered, then those in macro expansions in the order of the expansions (see
/// SourceMgr_getOrder()).
typedef struct SourceOrder {
  /// Whether it is in a macro expansion.
  bool inExpansion;
  /// The buffer it is in: for a continuation buffer, that of its file.
  BufferID buffer;
  /// Its physical line in that buffer.
  size_t line;
  /// Whether it is in an argument of the expansion: the arguments come after the tokens of the
  /// definition.
  bool isArgument;
  /// Its place in the line.
  size_t column;
} SourceOrder;

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location, in a buffer
/// \return its place in the order of Clang's locations. It costs a few buffer lookups.
SourceOrder SourceMgr_getOrder(const SourceMgr *sm, SMLoc loc);

/// \param a A place.
/// \param b Another one.
/// \return less than, equal to or greater than 0 as \p a comes before \p b, is the same place, or
///   comes after it.
int SourceOrder_compare(const SourceOrder *a, const SourceOrder *b);

// Included files

/// Find the buffer of the file that contains the expansion location of \p loc (see
/// SourceMgr_getExpansionLocAndBuffer()). A buffer with a base buffer (see
/// SourceBuffer_setBaseLocation()) stands for its base.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return the buffer of the file, or NULL if \p loc is in no buffer.
SourceBuffer *SourceMgr_getFileBuffer(const SourceMgr *sm, SMLoc loc);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return the include location (see SourceBuffer_getIncludeLoc()) of the buffer that
///   SourceMgr_getFileBuffer() finds for \p loc, or NULL if there is none.
SMLoc SourceMgr_getIncludeLoc(const SourceMgr *sm, SMLoc loc);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return whether the buffer that SourceMgr_getFileBuffer() finds for \p loc is a system header;
///   false if \p loc is in no buffer.
bool SourceMgr_isInSystemHeader(const SourceMgr *sm, SMLoc loc);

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

/// Turn the reporting of warnings in system headers on or off. They are dropped by default.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param report Whether warnings in system headers are reported
/// \return whether they were until now
bool SourceMgr_setSystemHeaderWarnings(SourceMgr *sm, bool report);

/// Make extensions (WARN_KIND_EXT_WARN, WARN_KIND_EXTENSION) warnings or errors: -pedantic and
/// -pedantic-errors (see WarningKind). Neither by default.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param warn Whether a WARN_KIND_EXTENSION is a warning (-pedantic)
/// \param errors Whether both are errors (-pedantic-errors); it wins over \p warn
void SourceMgr_setPedantic(SourceMgr *sm, bool warn, bool errors);

/// Drop every warning, and every error that is not one by default (-w, see WarningKind). Off by
/// default.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param ignore Whether the warnings are dropped
void SourceMgr_setIgnoreAllWarnings(SourceMgr *sm, bool ignore);

/// \param sm The SourceMgr (must not be NULL)
/// \param loc A location (as for SourceMgr_isInSystemHeader())
/// \return whether every warning at \p loc is dropped: by -w, or because it is in a system header
///   whose warnings are not reported
bool SourceMgr_dropsWarningsAt(const SourceMgr *sm, SMLoc loc);

/// Enter `__extension__`: until the matching SourceMgr_popExtensionsSilenced(), every
/// WARN_KIND_EXTENSION is dropped, whatever its state. The calls nest.
///
/// \param sm The SourceMgr (must not be NULL)
void SourceMgr_pushExtensionsSilenced(SourceMgr *sm);

/// Leave the `__extension__` entered by the last SourceMgr_pushExtensionsSilenced().
///
/// \param sm The SourceMgr (must not be NULL), inside `__extension__` (a debug build asserts it)
void SourceMgr_popExtensionsSilenced(SourceMgr *sm);

/// \param id A warning ID (must be less than WARN_COUNT)
/// \return the kind of \p id (see warnings.def)
WarningKind SourceMgr_getWarningKind(WarningID id);

/// Decide what a warning of a kind in a state becomes now, outside a system header: the rules of
/// WarningKind, with the settings of \p sm.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param kind The kind of the warning
/// \param state Its state
/// \param out Receives DIAG_KIND_WARNING or DIAG_KIND_ERROR if the warning is reported
/// \return false if the warning is dropped
bool SourceMgr_resolveWarning(
    const SourceMgr *sm,
    WarningKind kind,
    WarningState state,
    DiagnosticKind *out);

/// Check if a warning should be reported.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param id Warning ID to check (must be less than WARN_COUNT)
/// \return true if SourceMgr_resolveWarning() reports the warning (as a warning or an error) now
///   outside a system header
bool SourceMgr_shouldReportWarning(const SourceMgr *sm, WarningID id);

// Diagnostic Reporting API

/// Report a diagnostic with full information. After a fatal error, and the notes that follow it
/// at once, every diagnostic is dropped without being counted, as in Clang; after the fatal error
/// of the error limit (see SourceMgr_setErrorLimit()), its notes too. A warning is
/// resolved with SourceMgr_resolveWarning(): one it drops is dropped without being counted, and
/// so is a warning whose primary location is in a system header (see
/// SourceMgr_isInSystemHeader()), unless SourceMgr_setSystemHeaderWarnings() turned that off;
/// the notes of a dropped warning are dropped with it, those reported on their own after it too.
/// One it makes an error is reported as an error. An error that would go past the error limit is
/// replaced by the fatal error "too many errors emitted, stopping now", without a location (and
/// marked DiagnosticInfo::noLocationPrefix), which reaches the limit. Errors, warnings and fatal
/// errors are counted. One that would exceed DiagnosticOptions::maxDiagnostics is
/// replaced by a "diagnostic limit reached" note, after which everything is dropped (but still
/// counted).
/// Otherwise the diagnostic is passed to the handler or rendered, and followed by its notes.
///
/// Locations in macro expansion buffers are resolved before the diagnostic is delivered. The
/// primary location becomes its file location. If that is its spelling location (an argument as
/// the user wrote it), the primary range becomes its spelling range; otherwise the primary range
/// becomes the name of the macro invoked at the file location. Secondary locations become their
/// file locations. The diagnostic is then followed by "expanded from macro 'NAME'" notes, from
/// the outermost expansion in, each at the spelling of the token in that macro's expansion; the
/// note for the token of the diagnostic itself, if there is one, is the last and carries the
/// spelling of the primary range. An argument passed on to a macro adds no note. A token made by
/// an operator, spelled on a line that has an operator location (see
/// SourceMgr_getOperatorLoc()), gets two notes instead of one: "expanded from macro 'NAME'" at
/// the operator, without a range, followed by "expanded from here" at the token's spelling,
/// which carries the range if the single note would have. A token spelled on a line that is its
/// own operator location (the text of a predefined macro) gets only the "expanded from here"
/// note, without a note for its macro. DiagnosticOptions::macroBacktraceLimit
/// limits these notes, each of the two counting as one. Then come the notes in
/// \c info->notes, each reported the same way. A diagnostic with no location in an expansion
/// buffer is delivered as \p info itself (or as its copy, for a warning promoted to an error).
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

/// Set the diagnostic observer (NULL for none), which sees the diagnostics as reported, before
/// they are rendered or handled (see DiagnosticObserver).
///
/// \param sm The SourceMgr (must not be NULL)
/// \param observer The observer (may be NULL)
/// \param context Context passed to it
void SourceMgr_setDiagnosticObserver(SourceMgr *sm, DiagnosticObserver observer, void *context);

/// \param sm The SourceMgr (must not be NULL)
/// \param context Receives the observer's context (must not be NULL)
/// \return the diagnostic observer, or NULL
DiagnosticObserver SourceMgr_getDiagnosticObserver(const SourceMgr *sm, void **context);

/// \param sm The SourceMgr (must not be NULL)
/// \return whether every diagnostic reported from now on is dropped, after a fatal error
bool SourceMgr_isSilenced(const SourceMgr *sm);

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

/// Set output stream for diagnostics. Each diagnostic is written with one fwrite(), its include
/// chain and the notes attached to it included, before the function that reports it returns.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param stream Output stream (must not be NULL; stderr until this is called)
void SourceMgr_setDiagnosticStream(SourceMgr *sm, FILE *stream);

// Statistics API

/// Get error count.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return Number of errors reported, including warnings promoted to errors and errors dropped
///   by the diagnostic limit, but not fatal errors nor anything silenced after a fatal
///   error. The count stops at UINT_MAX.
unsigned int SourceMgr_getErrorCount(const SourceMgr *sm);

/// Get warning count.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return Number of warnings reported, including those dropped by the diagnostic limit but not
///   dropped ones (see SourceMgr_resolveWarning()), those promoted to errors or those silenced
///   after a fatal error. The count stops at UINT_MAX.
unsigned int SourceMgr_getWarningCount(const SourceMgr *sm);

/// Check if any errors have been reported.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return true if errors or fatal errors have been reported, including those dropped by the
///   diagnostic limit
bool SourceMgr_hasErrors(const SourceMgr *sm);

/// Check if the program cannot be compiled, as Clang's hasUncompilableErrorOccurred() does: after
/// that it analyses no function, and withholds no warning of one.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return whether an error was reported that keeps the program from being compiled: any but those
///   that only `-pedantic-errors`, or WARN_STATE_ERROR, makes of a warning
bool SourceMgr_hasUncompilableError(const SourceMgr *sm);

/// Set the error limit: when an error is reported after \p limit errors and fatal errors, the
/// fatal error "too many errors emitted, stopping now" takes its place, and nothing is reported
/// after it (see SourceMgr_reportDiagnostic()). Warnings do not count. As in Clang, the work goes
/// on: only the diagnostics are silenced. No limit by default.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param limit The number of errors allowed, or 0 for no limit
void SourceMgr_setErrorLimit(SourceMgr *sm, unsigned int limit);

/// \param sm The SourceMgr (must not be NULL)
/// \return true once the error limit has been reached: every diagnostic is dropped.
static inline bool SourceMgr_errorLimitReached(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->errorLimitReached_;
}

/// Check if diagnostic limit has been reached.
///
/// \param sm The SourceMgr (must not be NULL)
/// \return true if diagnostic limit has been reached
static inline bool SourceMgr_isDiagnosticLimitReached(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->diagnosticLimitReached_;
}

#endif // SOURCE_MGR_H
