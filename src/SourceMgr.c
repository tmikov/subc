/// \file SourceMgr.c
/// Implementation of source manager for buffer management and diagnostic reporting.

#include "SourceMgr.h"
#include "SourceMgrInternal.h"

#include "StringBuffer.h"
#include "Terminal.h"
#include "xmalloc.h"

#include <assert.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Comparator for comparing two SourceBuffer pointers by start address.
/// Both parameters are pointers to SourceBuffer pointers.
///
/// \param a Pointer to first SourceBuffer pointer
/// \param b Pointer to second SourceBuffer pointer
/// \param context Unused context parameter
/// \return -1, 0, 1
static int compareBufferToBuffer(const void *a, const void *b, void *context) {
  (void)context;
  // Compare as integers: relational comparisons of pointers into different objects are undefined.
  uintptr_t startA = (uintptr_t)BufferZ_getStart(&(*(SourceBuffer *const *)a)->buffer);
  uintptr_t startB = (uintptr_t)BufferZ_getStart(&(*(SourceBuffer *const *)b)->buffer);
  if (startA < startB)
    return -1;
  if (startA > startB)
    return 1;
  return 0;
}

void SourceMgr_init(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");

  SourceBufferVector_init(&sm->buffers_);
  StringBuffer_init(&sm->rendered_);
  RBTree_init(&sm->buffersTree_, sizeof(SourceBuffer *), compareBufferToBuffer, NULL);

  // Initialize all warnings to default state
  for (unsigned int i = 0; i < WARN_COUNT; ++i)
    sm->warningStates_[i] = WARN_STATE_DEFAULT;

  sm->errorCount_ = 0;
  sm->warningCount_ = 0;
  sm->fatalCount_ = 0;

  sm->diagnosticHandler_ = NULL;
  sm->diagnosticContext_ = NULL;
  sm->diagnosticObserver_ = NULL;
  sm->observerContext_ = NULL;
  sm->reportingNotes_ = 0;
  sm->diagnosticStream_ = stderr;

  // Default diagnostic options
  sm->diagnosticOptions_.showColors = true;
  sm->diagnosticOptions_.showCarets = true;
  sm->diagnosticOptions_.showLineNumbers = true;
  sm->diagnosticOptions_.showSourceLine = true;
  sm->diagnosticOptions_.tabWidth = 8;
  sm->diagnosticOptions_.maxDiagnostics = 0; // Unlimited by default
  sm->diagnosticOptions_.macroBacktraceLimit = 6;

  sm->diagnosticLimitReached_ = false;
  sm->systemHeaderWarnings_ = false;
  sm->pedanticWarn_ = false;
  sm->pedanticErrors_ = false;
  sm->ignoreAllWarnings_ = false;
  sm->extensionsSilenced_ = 0;
  sm->errorLimit_ = 0;
  sm->errorLimitReached_ = false;
  sm->uncompilable_ = false;
  sm->fatalReported_ = false;
  sm->silenced_ = false;
  sm->lastDropped_ = false;
  sm->lastIncludeLoc_ = NULL;
}

void SourceMgr_done(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");

  // Free all owned buffers
  for (size_t i = 0; i < SourceBufferVector_size(&sm->buffers_); ++i) {
    SourceBuffer *buffer = SourceBufferVector_at(&sm->buffers_, i);
    SourceBuffer_done(buffer);
    free(buffer);
  }

  SourceBufferVector_done(&sm->buffers_);
  StringBuffer_done(&sm->rendered_);
  RBTree_done(&sm->buffersTree_);
}

BufferID SourceMgr_addBuffer(SourceMgr *sm, SourceBuffer *buffer) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(buffer != NULL && "buffer cannot be NULL");

  // Assign buffer ID (vector index)
  BufferID id = (BufferID)SourceBufferVector_size(&sm->buffers_);
  BufferZ_setId(&buffer->buffer, id);

  // Add to main buffer vector
  SourceBufferVector_pushBack(&sm->buffers_, buffer);

  // Add to sorted tree. A buffer with the same start would not be found by its locations.
  bool inserted;
  RBTree_insert(&sm->buffersTree_, &buffer, &inserted);
  assert(inserted && "a buffer with the same start address was already added");
  (void)inserted;

  return id;
}

/// Comparator for finding the buffer containing a location; a location at a buffer's NUL
/// terminator is in that buffer.
///
/// \param smloc The location (an SMLoc)
/// \param ppBuffer Pointer to a SourceBuffer pointer
/// \param context Unused context parameter
/// \return -1 if the location is before the buffer, 1 if after it, 0 if in it
static int compareLocToBuffer(const void *smloc, const void *ppBuffer, void *context) {
  (void)context;
  const SourceBuffer *buffer = *(SourceBuffer *const *)ppBuffer;
  // Compare as integers: relational comparisons of pointers into different objects are undefined.
  uintptr_t loc = (uintptr_t)smloc;
  if (loc < (uintptr_t)BufferZ_getStart(&buffer->buffer))
    return -1;
  if (loc > (uintptr_t)BufferZ_getEnd(&buffer->buffer))
    return 1;
  return 0;
}

BufferID SourceMgr_findBufferContainingLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");

  if (loc == NULL)
    return INVALID_BUFFER_ID;

  RBTreeNode *node = RBTree_findWithCmp(&sm->buffersTree_, loc, compareLocToBuffer, NULL);
  return node ? BufferZ_getId(&(*(SourceBuffer **)RBTree_nodeData(node))->buffer)
              : INVALID_BUFFER_ID;
}

void SourceMgr_setWarningState(SourceMgr *sm, WarningID id, WarningState state) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(id < WARN_COUNT && "invalid warning ID");

  sm->warningStates_[id] = state;
}

void SourceMgr_setAllWarningsState(SourceMgr *sm, WarningState state) {
  assert(sm != NULL && "sm cannot be NULL");

  for (unsigned int i = 0; i < WARN_COUNT; ++i)
    sm->warningStates_[i] = state;
}

bool SourceMgr_setSystemHeaderWarnings(SourceMgr *sm, bool report) {
  assert(sm != NULL && "sm cannot be NULL");
  bool reported = sm->systemHeaderWarnings_;
  sm->systemHeaderWarnings_ = report;
  return reported;
}

void SourceMgr_setPedantic(SourceMgr *sm, bool warn, bool errors) {
  assert(sm != NULL && "sm cannot be NULL");
  sm->pedanticWarn_ = warn;
  sm->pedanticErrors_ = errors;
}

void SourceMgr_setIgnoreAllWarnings(SourceMgr *sm, bool ignore) {
  assert(sm != NULL && "sm cannot be NULL");
  sm->ignoreAllWarnings_ = ignore;
}

bool SourceMgr_dropsWarningsAt(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->ignoreAllWarnings_ ||
      (!sm->systemHeaderWarnings_ && SourceMgr_isInSystemHeader(sm, loc));
}

void SourceMgr_pushExtensionsSilenced(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  ++sm->extensionsSilenced_;
}

void SourceMgr_popExtensionsSilenced(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(sm->extensionsSilenced_ != 0 && "not inside __extension__");
  if (sm->extensionsSilenced_ != 0)
    --sm->extensionsSilenced_;
}

/// The kind of each warning, indexed by WarningID.
static const unsigned char kWarningKinds[WARN_COUNT] = {
#define WARNING_KIND(name, kind) WARN_KIND_##kind,
#include "warnings.def"
};

WarningKind SourceMgr_getWarningKind(WarningID id) {
  assert(id < WARN_COUNT && "invalid warning ID");
  return (WarningKind)kWarningKinds[id];
}

bool SourceMgr_resolveWarning(
    const SourceMgr *sm,
    WarningKind kind,
    WarningState state,
    DiagnosticKind *out) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(out != NULL && "out cannot be NULL");
  // The order of Clang's DiagnosticIDs::getDiagnosticSeverity().
  if (state == WARN_STATE_DISABLED)
    return false;
  if (kind == WARN_KIND_EXTENSION && sm->extensionsSilenced_ != 0)
    return false;

  bool report;
  bool error;
  switch (state) {
  case WARN_STATE_ENABLED:
    report = true;
    error = false;
    break;
  case WARN_STATE_ERROR:
    report = true;
    error = true;
    break;
  case WARN_STATE_DEFAULT:
  default:
    report = kind != WARN_KIND_WARNING_OFF && kind != WARN_KIND_EXTENSION;
    error = kind == WARN_KIND_DEFAULT_ERROR;
    // -pedantic and -pedantic-errors raise the extensions the user did not set.
    if (kind == WARN_KIND_EXT_WARN || kind == WARN_KIND_EXTENSION ||
        kind == WARN_KIND_DEFAULT_ERROR) {
      if (sm->pedanticErrors_)
        report = error = true;
      else if (sm->pedanticWarn_)
        report = true;
    }
    break;
  }
  if (!report)
    return false;
  // -w keeps only the errors that are errors by default.
  if (sm->ignoreAllWarnings_ && !(error && kind == WARN_KIND_DEFAULT_ERROR))
    return false;
  *out = error ? DIAG_KIND_ERROR : DIAG_KIND_WARNING;
  return true;
}

bool SourceMgr_shouldReportWarning(const SourceMgr *sm, WarningID id) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(id < WARN_COUNT && "invalid warning ID");

  DiagnosticKind kind;
  return SourceMgr_resolveWarning(sm, SourceMgr_getWarningKind(id), sm->warningStates_[id], &kind);
}

void SourceMgr_setErrorLimit(SourceMgr *sm, unsigned int limit) {
  assert(sm != NULL && "sm cannot be NULL");
  sm->errorLimit_ = limit;
}

void SourceMgr_setDiagnosticHandler(SourceMgr *sm, DiagnosticHandler handler, void *context) {
  assert(sm != NULL && "sm cannot be NULL");

  sm->diagnosticHandler_ = handler;
  sm->diagnosticContext_ = context;
}

void SourceMgr_setDiagnosticObserver(SourceMgr *sm, DiagnosticObserver observer, void *context) {
  assert(sm != NULL && "sm cannot be NULL");
  sm->diagnosticObserver_ = observer;
  sm->observerContext_ = context;
}

DiagnosticObserver SourceMgr_getDiagnosticObserver(const SourceMgr *sm, void **context) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(context != NULL && "context cannot be NULL");
  *context = sm->observerContext_;
  return sm->diagnosticObserver_;
}

bool SourceMgr_isSilenced(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->silenced_;
}

void SourceMgr_setDiagnosticOptions(SourceMgr *sm, const DiagnosticOptions *options) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(options != NULL && "options cannot be NULL");
  assert(options->tabWidth >= 1 && "tabWidth must be at least 1");

  sm->diagnosticOptions_ = *options;
}

const DiagnosticOptions *SourceMgr_getDiagnosticOptions(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return &sm->diagnosticOptions_;
}

void SourceMgr_setDiagnosticStream(SourceMgr *sm, FILE *stream) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(stream != NULL && "stream cannot be NULL");

  sm->diagnosticStream_ = stream;
}

unsigned int SourceMgr_getErrorCount(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->errorCount_;
}

unsigned int SourceMgr_getWarningCount(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->warningCount_;
}

bool SourceMgr_hasErrors(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->errorCount_ != 0 || sm->fatalCount_ != 0;
}

bool SourceMgr_hasUncompilableError(const SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->uncompilable_;
}

bool SourceMgr_getLineInfo(const SourceMgr *sm, SMLoc loc, SourceBufferLineInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  BufferID bufferId = SourceMgr_findBufferContainingLoc(sm, loc);
  if (bufferId == INVALID_BUFFER_ID) {
    memset(info, 0, sizeof(*info));
    return false;
  }
  return SourceBuffer_getLineInfo(SourceMgr_getBuffer(sm, bufferId), loc, info);
}

SourceBuffer *SourceMgr_getFileBuffer(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  SourceBuffer *buffer;
  SourceMgr_getExpansionLocAndBuffer(sm, loc, &buffer);
  while (buffer != NULL && SourceBuffer_getBaseBuffer(buffer) != NULL)
    buffer = SourceBuffer_getBaseBuffer(buffer);
  return buffer;
}

SMLoc SourceMgr_getIncludeLoc(const SourceMgr *sm, SMLoc loc) {
  SourceBuffer *buffer = SourceMgr_getFileBuffer(sm, loc);
  return buffer != NULL ? SourceBuffer_getIncludeLoc(buffer) : NULL;
}

bool SourceMgr_isInSystemHeader(const SourceMgr *sm, SMLoc loc) {
  SourceBuffer *buffer = SourceMgr_getFileBuffer(sm, loc);
  return buffer != NULL && SourceBuffer_isSystemHeader(buffer);
}

/// \return the display name of a diagnostic kind.
static const char *getDiagnosticKindName(DiagnosticKind kind) {
  switch (kind) {
  case DIAG_KIND_ERROR:
    return "error";
  case DIAG_KIND_WARNING:
    return "warning";
  case DIAG_KIND_NOTE:
    return "note";
  case DIAG_KIND_FATAL:
    return "fatal error";
  }
  return "unknown";
}

/// Compute the display width of one byte of a source line and how it is shown. A tab extends to
/// the next multiple of \p tabWidth and is shown as spaces. A UTF-8 continuation byte
/// (0x80-0xBF) that continues a sequence started by a lead byte (0xC0-0xDF for one continuation
/// byte, 0xE0-0xEF for two, 0xF0-0xF7 for three, as in PPLex) has width 0, so a multi-byte
/// character takes one column. A control byte (< 0x20 or 0x7F), a byte 0xF8-0xFF (never valid
/// UTF-8) and a stray continuation byte are shown as '?'. Every other byte takes one column and
/// is shown as is.
///
/// \param ch The byte
/// \param column The display column at which \p ch starts
/// \param tabWidth Tab expansion width (at least 1)
/// \param pending In: the number of continuation bytes the current UTF-8 sequence still
///   expects (0 at the start of the line); out: the same after \p ch
/// \param shown Receives the byte to print for each column of \p ch (or \p ch itself if the
///   width is 0)
/// \return the number of columns \p ch takes
static size_t byteWidth(
    unsigned char ch,
    size_t column,
    unsigned int tabWidth,
    unsigned int *pending,
    unsigned char *shown) {
  if ((ch & 0xC0) == 0x80 && *pending != 0) {
    --*pending;
    *shown = ch;
    return 0;
  }
  *pending = ch >= 0xF8 ? 0 : ch >= 0xF0 ? 3 : ch >= 0xE0 ? 2 : ch >= 0xC0 ? 1 : 0;
  if (ch == '\t') {
    *shown = ' ';
    return tabWidth - column % tabWidth;
  }
  *shown = ch < 0x20 || ch == 0x7F || ch >= 0xF8 || (ch & 0xC0) == 0x80 ? '?' : ch;
  return 1;
}

/// Compute the display column of a position in a line (see byteWidth()). A position inside a
/// multi-byte character (at one of its continuation bytes) has the column of the character, or
/// the column after it if \p after.
///
/// \param line The line (no UTF-8 sequence is pending at its start)
/// \param pos A position in \p line or just past its end
/// \param tabWidth Tab expansion width (at least 1)
/// \param after Whether a position inside a character maps past it (for the end of a range)
/// \return the display column (0-based) of \p pos
static size_t displayColumn(StringRef line, const char *pos, unsigned int tabWidth, bool after) {
  const char *lineEnd = line.data + line.length;
  assert(pos >= line.data && pos <= lineEnd && "pos must be in the line");
  size_t column = 0;
  // The column of the last character that started before pos.
  size_t charColumn = 0;
  unsigned int pending = 0;
  unsigned char shown;
  for (const char *p = line.data; p < pos; ++p) {
    size_t width = byteWidth((unsigned char)*p, column, tabWidth, &pending, &shown);
    if (width != 0)
      charColumn = column;
    column += width;
  }
  // pos continues the character before it, which takes one column.
  if (pending != 0 && pos < lineEnd && ((unsigned char)*pos & 0xC0) == 0x80)
    return after ? charColumn + 1 : charColumn;
  return column;
}

/// A source line in printable form, with the position of each display column in it.
typedef struct ExpandedLine {
  /// The printable text: tabs expanded to spaces, control bytes replaced by '?'.
  StringBuffer text;
  /// Number of display columns of \c text.
  size_t columns;
  /// colStart[c] is the offset in \c text of the first byte of column c, for c <= columns
  /// (colStart[columns] is the length of \c text). A column includes the UTF-8 continuation
  /// bytes that follow it, so printing whole columns never splits a character.
  size_t *colStart;
} ExpandedLine;

/// Initialize an ExpandedLine from a source line.
///
/// \param el The ExpandedLine to initialize
/// \param line The source line
/// \param tabWidth Tab expansion width (at least 1)
static void ExpandedLine_init(ExpandedLine *el, StringRef line, unsigned int tabWidth) {
  StringBuffer_init(&el->text);
  el->columns = displayColumn(line, line.data + line.length, tabWidth, false);
  el->colStart = xmallocArray(el->columns + 1, sizeof(size_t));

  size_t column = 0;
  unsigned int pending = 0;
  for (size_t i = 0; i < line.length; ++i) {
    unsigned char shown;
    size_t width = byteWidth((unsigned char)line.data[i], column, tabWidth, &pending, &shown);
    // A continuation byte (width 0) belongs to the column before it; it always follows one.
    if (width == 0)
      StringBuffer_pushBack(&el->text, (char)shown);
    for (; width != 0; --width) {
      el->colStart[column++] = el->text.length;
      StringBuffer_pushBack(&el->text, (char)shown);
    }
  }
  assert(column == el->columns && "column count mismatch");
  el->colStart[column] = el->text.length;
}

/// Free an ExpandedLine.
///
/// \param el The ExpandedLine
static void ExpandedLine_done(ExpandedLine *el) {
  free(el->colStart);
  StringBuffer_done(&el->text);
}

/// Append the columns [\p from, \p to) of an expanded line, or as many of them as it has.
///
/// \param out The text to append to
/// \param el The expanded line
/// \param from The first column
/// \param to The column after the last one
static void appendColumns(StringBuffer *out, const ExpandedLine *el, size_t from, size_t to) {
  if (to > el->columns)
    to = el->columns;
  if (from < to)
    StringBuffer_appendSequence(
        out, el->text.data + el->colStart[from], el->text.data + el->colStart[to]);
}

/// Append the marker line of a source line to an empty StringBuffer: '~' under the part of
/// \p range on the line and '^' at the caret column, with no trailing spaces.
///
/// \param out The empty StringBuffer to append to
/// \param line The source line
/// \param caretCol The display column of the caret
/// \param range The range to highlight, in the same buffer as \p line, or {NULL, NULL}
/// \param tabWidth Tab expansion width (at least 1)
static void buildMarker(
    StringBuffer *out,
    StringRef line,
    size_t caretCol,
    SMRange range,
    unsigned int tabWidth) {
  const char *lineEnd = line.data + line.length;
  size_t rangeStartCol = 0;
  size_t rangeEndCol = 0;
  // Highlight the part of the range on this line; a range spanning lines is cut at the line ends.
  if (range.start != NULL && range.start < range.end && range.start <= lineEnd &&
      range.end > line.data) {
    rangeStartCol =
        displayColumn(line, range.start > line.data ? range.start : line.data, tabWidth, false);
    rangeEndCol = displayColumn(line, range.end < lineEnd ? range.end : lineEnd, tabWidth, true);
  }

  size_t length = caretCol + 1 > rangeEndCol ? caretCol + 1 : rangeEndCol;
  for (size_t col = 0; col < length; ++col) {
    char ch = ' ';
    if (col == caretCol)
      ch = '^';
    else if (col >= rangeStartCol && col < rangeEndCol)
      ch = '~';
    StringBuffer_pushBack(out, ch);
  }
}

/// Append the characters [\p from, \p to) of a marker line (one character per column), or as
/// many of them as it has.
///
/// \param out The text to append to
/// \param marker The marker line
/// \param from The first column
/// \param to The column after the last one
static void appendMarker(StringBuffer *out, const StringBuffer *marker, size_t from, size_t to) {
  if (to > marker->length)
    to = marker->length;
  if (from < to)
    StringBuffer_appendSequence(out, marker->data + from, marker->data + to);
}

/// The longest source line, in bytes without its newline, shown under a diagnostic; a longer one
/// is not shown, nor its marker line (Clang's MaxLineLengthToPrint).
#define MAX_SOURCE_LINE_SHOWN 4096u

/// Width of the "..." that marks a truncated line.
#define ELLIPSIS_WIDTH 3
/// Terminals narrower than this are not truncated: it is the smallest width that fits one
/// column of text between two ellipses.
#define MIN_TRUNCATION_WIDTH (2 * ELLIPSIS_WIDTH + 1)

/// Render a source line and, if enabled, its marker line. If the stream is a terminal whose width
/// is known (Terminal_getSize() succeeds), at least MIN_TRUNCATION_WIDTH columns, and the lines
/// are wider than it, they are cut to a window around the caret, marked with "...", that fits
/// the terminal.
///
/// \param sm The SourceMgr
/// \param useColor Whether to color the marker
/// \param line The source line, without its newline
/// \param loc The caret location: in \p line or just past its end
/// \param range The range to highlight, in the same buffer as \p line, or {NULL, NULL}
static void
renderSourceLine(SourceMgr *sm, bool useColor, StringRef line, SMLoc loc, SMRange range) {
  StringBuffer *out = &sm->rendered_;
  unsigned int tabWidth = sm->diagnosticOptions_.tabWidth;
  assert(tabWidth >= 1 && "tabWidth must be at least 1");

  size_t caretCol = displayColumn(line, loc, tabWidth, false);
  ExpandedLine text;
  ExpandedLine_init(&text, line, tabWidth);
  StringBuffer marker;
  StringBuffer_init(&marker);
  if (sm->diagnosticOptions_.showCarets)
    buildMarker(&marker, line, caretCol, range, tabWidth);

  size_t total = text.columns > marker.length ? text.columns : marker.length;
  size_t windowStart = 0;
  size_t windowEnd = total;
  // Truncate only to the known width of a terminal, not to the default width.
  TerminalSize termSize;
  bool knownWidth = Terminal_getSize(sm->diagnosticStream_, &termSize);
  size_t termWidth = (size_t)termSize.columns;
  if (knownWidth && termWidth >= MIN_TRUNCATION_WIDTH && total > termWidth) {
    // Leave room for an ellipsis on both sides and center the window on the caret.
    size_t room = termWidth - 2 * ELLIPSIS_WIDTH;
    windowStart = caretCol > room / 2 ? caretCol - room / 2 : 0;
    if (windowStart + room > total)
      windowStart = total - room;
    windowEnd = windowStart + room;
  }

  if (windowStart != 0)
    StringBuffer_append(out, "...");
  appendColumns(out, &text, windowStart, windowEnd);
  if (windowEnd < text.columns)
    StringBuffer_append(out, "...");
  StringBuffer_pushBack(out, '\n');

  if (sm->diagnosticOptions_.showCarets) {
    if (windowStart != 0)
      StringBuffer_append(out, "   ");
    if (useColor)
      Terminal_setGreen(out);
    appendMarker(out, &marker, windowStart, windowEnd);
    if (useColor)
      Terminal_setNormal(out);
    StringBuffer_pushBack(out, '\n');
  }

  StringBuffer_done(&marker);
  ExpandedLine_done(&text);
}

/// Leave a UTF-8 byte-order mark (EF BB BF) out of a line about to be shown, if the line is the
/// first line of a file that starts with the mark: the first line of a buffer, or the first line
/// of a continuation buffer whose base location is the start of its base buffer. A buffer counts
/// as a file unless the preprocessor writes it: an expansion buffer (see
/// SourceBuffer_hasExpansions()) holds the text of macro expansions, and a buffer whose first line
/// has an operator location (see SourceBuffer_getOperatorLoc()) holds text made by an operator.
/// Those keep their mark, as does every other line.
///
/// \param buffer The buffer containing \p line
/// \param line A line of \p buffer
/// \return \p line without the mark, or \p line itself.
static StringRef skipByteOrderMark(const SourceBuffer *buffer, StringRef line) {
  if (line.data != BufferZ_getStart(&buffer->buffer))
    return line;
  const SourceBuffer *file = SourceBuffer_getBaseBuffer(buffer);
  if (file == NULL)
    file = buffer;
  else if (SourceBuffer_getBaseLocation(buffer) != BufferZ_getStart(&file->buffer))
    return line;
  if (SourceBuffer_hasExpansions(file))
    return line;
  if (SourceBuffer_getOperatorLoc(file, BufferZ_getStart(&file->buffer)) != NULL)
    return line;
  // A file that starts with an empty spliced line has none: its continuation buffer starts the
  // second line where it starts the first. A file that has one starts its first line with it, so
  // no other line of the buffer starts there.
  if (BufferZ_getEnd(&file->buffer) - BufferZ_getStart(&file->buffer) < 3 ||
      memcmp(BufferZ_getStart(&file->buffer), "\xEF\xBB\xBF", 3) != 0)
    return line;
  if (line.length < 3 || memcmp(line.data, "\xEF\xBB\xBF", 3) != 0)
    return line;
  return StringRef_fromData(line.data + 3, line.length - 3);
}

/// Render a diagnostic and its secondary locations into \c rendered_.
///
/// \param sm The SourceMgr
/// \param info The diagnostic
static void renderDiagnostic(SourceMgr *sm, const DiagnosticInfo *info) {
  StringBuffer *out = &sm->rendered_;
  const DiagnosticOptions *opts = &sm->diagnosticOptions_;
  // The Terminal functions append escape sequences unconditionally: this is the one place that
  // decides whether to use them.
  bool useColor = opts->showColors && Terminal_isTerminal(sm->diagnosticStream_);

  // Find the line of the location. A location past the end of the line (on its newline, a CR
  // before it, or the end of the buffer) is shown just past the last character.
  SourceBuffer *buffer = NULL;
  SourceBufferLineInfo lineInfo;
  SMLoc loc = NULL;
  BufferID bufferId = SourceMgr_findBufferContainingLoc(sm, info->primaryLoc);
  if (bufferId != INVALID_BUFFER_ID) {
    buffer = SourceMgr_getBuffer(sm, bufferId);
    bool found = SourceBuffer_getLineInfo(buffer, info->primaryLoc, &lineInfo);
    assert(found && "a location in a buffer has line info");
    (void)found;
    const char *lineEnd = lineInfo.lineContents.data + lineInfo.lineContents.length;
    loc = info->primaryLoc < lineEnd ? info->primaryLoc : lineEnd;
  }

  // Bold for the entire diagnostic line.
  if (useColor)
    Terminal_setBold(out);

  if (buffer != NULL) {
    StringBuffer_appendSprintf(
        out, "%s:", lineInfo.logicalFileName ? lineInfo.logicalFileName->data : "<unknown>");
    if (opts->showLineNumbers) {
      size_t column = (size_t)(loc - lineInfo.lineContents.data) + 1;
      StringBuffer_appendSprintf(out, "%zu:%zu:", lineInfo.logicalLineNo, column);
    }
    StringBuffer_pushBack(out, ' ');
  } else if (info->kind != DIAG_KIND_NOTE && !info->noLocationPrefix) {
    // A note without a location (such as "(skipping N macro expansions)") has no prefix, nor
    // has a diagnostic about no place at all.
    StringBuffer_append(out, "<unknown>: ");
  }

  if (useColor) {
    switch (info->kind) {
    case DIAG_KIND_ERROR:
    case DIAG_KIND_FATAL:
      Terminal_setRed(out);
      break;
    case DIAG_KIND_WARNING:
      Terminal_setGreen(out);
      break;
    case DIAG_KIND_NOTE:
      break;
    }
  }
  StringBuffer_appendSprintf(out, "%s: ", getDiagnosticKindName(info->kind));
  // Reset the color but keep bold for the message.
  if (useColor) {
    Terminal_setNormal(out);
    Terminal_setBold(out);
  }
  StringBuffer_append(out, info->message);
  if (useColor)
    Terminal_setNormal(out);
  StringBuffer_pushBack(out, '\n');

  // As in Clang, a line that starts at the end of its buffer (the only line of an empty file) is
  // not shown, nor is a line longer than MAX_SOURCE_LINE_SHOWN.
  if (buffer != NULL && opts->showSourceLine &&
      lineInfo.lineContents.data != BufferZ_getEnd(&buffer->buffer) &&
      lineInfo.lineContents.length <= MAX_SOURCE_LINE_SHOWN) {
    // Only a range in the same buffer can be shown on the line.
    SMRange range = info->primaryRange;
    if (!SourceBuffer_isValidLocation(buffer, range.start) ||
        !SourceBuffer_isValidLocation(buffer, range.end))
      range = (SMRange){NULL, NULL};
    // A location inside a mark that is left out is shown at the start of the line.
    StringRef shown = skipByteOrderMark(buffer, lineInfo.lineContents);
    renderSourceLine(sm, useColor, shown, loc > shown.data ? loc : shown.data, range);
  }

  for (unsigned int i = 0; i < info->secondaryCount; ++i) {
    const SecondaryLoc *sec = &info->secondaryLocs[i];
    renderDiagnostic(
        sm,
        &(DiagnosticInfo){.kind = DIAG_KIND_NOTE, .message = sec->message, .primaryLoc = sec->loc});
  }
}

/// Render one "In file included from" line for each file that includes the one containing
/// \p includeLoc, then for \p includeLoc itself: outermost first.
///
/// \param sm The SourceMgr
/// \param includeLoc An include location (must not be NULL)
static void renderIncludeChain(SourceMgr *sm, SMLoc includeLoc) {
  SMLoc outer = SourceMgr_getIncludeLoc(sm, includeLoc);
  if (outer != NULL)
    renderIncludeChain(sm, outer);

  StringBuffer *out = &sm->rendered_;
  SourceBufferLineInfo lineInfo;
  SourceMgr_getLineInfo(sm, includeLoc, &lineInfo);
  StringBuffer_appendSprintf(
      out,
      "In file included from %s:",
      lineInfo.logicalFileName ? lineInfo.logicalFileName->data : "<unknown>");
  if (sm->diagnosticOptions_.showLineNumbers)
    StringBuffer_appendSprintf(out, "%zu:", lineInfo.logicalLineNo);
  StringBuffer_pushBack(out, '\n');
}

void SourceMgr_deliver(SourceMgr *sm, const DiagnosticInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(info != NULL && "info cannot be NULL");
  if (sm->diagnosticHandler_ != NULL) {
    sm->diagnosticHandler_(info, sm->diagnosticContext_);
    return;
  }
  // Consecutive diagnostics in one file share the chain; notes never print it.
  if (info->kind != DIAG_KIND_NOTE) {
    SMLoc includeLoc = SourceMgr_getIncludeLoc(sm, info->primaryLoc);
    if (includeLoc != sm->lastIncludeLoc_) {
      sm->lastIncludeLoc_ = includeLoc;
      if (includeLoc != NULL)
        renderIncludeChain(sm, includeLoc);
    }
  }
  renderDiagnostic(sm, info);
}

/// Increment a diagnostic counter, stopping at UINT_MAX so that it never wraps to 0.
/// \param counter the counter to increment (must not be NULL)
static void incrementCount(unsigned int *counter) {
  if (*counter != UINT_MAX)
    ++*counter;
}

/// Report a diagnostic (see SourceMgr_reportDiagnostic()); what is rendered is left in
/// \c rendered_.
///
/// \param sm The SourceMgr
/// \param info The diagnostic
static void reportUnwritten(SourceMgr *sm, const DiagnosticInfo *info) {
  assert(info != NULL && "info cannot be NULL");
  assert(info->message != NULL && "message cannot be NULL");
  assert(info->warningId < WARN_COUNT && "invalid warning ID");
  assert(info->secondaryCount <= DIAG_MAX_SECONDARY_LOCS && "too many secondary locations");
  assert(info->noteCount <= DIAG_MAX_NOTES && "too many notes");

  // After a fatal error, nothing is reported but the notes that follow it at once, as in Clang's
  // DiagnosticIDs::ProcessDiag().
  if (sm->silenced_)
    return;
  if (sm->fatalReported_ && info->kind != DIAG_KIND_NOTE) {
    sm->silenced_ = true;
    return;
  }

  // A note reported on its own after a dropped warning is dropped too, as in Clang.
  if (info->kind == DIAG_KIND_NOTE) {
    if (sm->lastDropped_)
      return;
  } else {
    sm->lastDropped_ = false;
  }

  // A copy in case a warning is promoted to an error.
  DiagnosticInfo errorInfo;
  if (info->kind == DIAG_KIND_WARNING) {
    DiagnosticKind kind;
    if (!SourceMgr_resolveWarning(
            sm,
            SourceMgr_getWarningKind(info->warningId),
            sm->warningStates_[info->warningId],
            &kind) ||
        (!sm->systemHeaderWarnings_ && SourceMgr_isInSystemHeader(sm, info->primaryLoc))) {
      sm->lastDropped_ = true;
      return;
    }
    if (kind == DIAG_KIND_ERROR) {
      // Whatever else makes an error of a warning, the program can be compiled.
      if (SourceMgr_getWarningKind(info->warningId) == WARN_KIND_DEFAULT_ERROR)
        sm->uncompilable_ = true;
      errorInfo = *info;
      errorInfo.kind = DIAG_KIND_ERROR;
      info = &errorInfo;
    }
  } else if (info->kind != DIAG_KIND_NOTE) {
    sm->uncompilable_ = true;
  }

  if (sm->diagnosticObserver_ != NULL && sm->reportingNotes_ == 0)
    sm->diagnosticObserver_(info, sm->observerContext_);

  // The error after the last one allowed is replaced by a fatal error, which silences the rest,
  // the notes of the error included. As in Clang, the fatal errors reported before count.
  DiagnosticInfo fatalInfo;
  if (info->kind == DIAG_KIND_ERROR && sm->errorLimit_ != 0 &&
      (unsigned long long)sm->errorCount_ + sm->fatalCount_ >= sm->errorLimit_) {
    sm->errorLimitReached_ = true;
    sm->silenced_ = true;
    fatalInfo = (DiagnosticInfo){
        .kind = DIAG_KIND_FATAL,
        .message = "too many errors emitted, stopping now",
        .noLocationPrefix = true};
    info = &fatalInfo;
  }

  // Count before checking the limit, so that a dropped error still fails the compilation. The
  // counters saturate, so that an error count can never wrap back to 0.
  unsigned long long countedBefore =
      (unsigned long long)sm->errorCount_ + sm->warningCount_ + sm->fatalCount_;
  switch (info->kind) {
  case DIAG_KIND_ERROR:
    incrementCount(&sm->errorCount_);
    break;
  case DIAG_KIND_WARNING:
    incrementCount(&sm->warningCount_);
    break;
  case DIAG_KIND_FATAL:
    incrementCount(&sm->fatalCount_);
    sm->fatalReported_ = true;
    break;
  case DIAG_KIND_NOTE:
    break;
  }

  if (sm->diagnosticLimitReached_)
    return;
  if (info->kind != DIAG_KIND_NOTE && sm->diagnosticOptions_.maxDiagnostics != 0 &&
      countedBefore >= sm->diagnosticOptions_.maxDiagnostics) {
    sm->diagnosticLimitReached_ = true;
    SourceMgr_deliver(
        sm,
        &(DiagnosticInfo){
            .kind = DIAG_KIND_NOTE,
            .message = "diagnostic limit reached",
            .primaryLoc = SourceMgr_getFileLoc(sm, info->primaryLoc)});
    return;
  }

  SourceMgr_deliverResolved(sm, info);

  ++sm->reportingNotes_;
  for (unsigned int i = 0; i < info->noteCount; ++i)
    reportUnwritten(sm, info->notes[i]);
  --sm->reportingNotes_;
}

void SourceMgr_reportDiagnostic(SourceMgr *sm, const DiagnosticInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  reportUnwritten(sm, info);
  // At once, as the stream may have no buffer (stderr).
  if (sm->rendered_.length != 0) {
    fwrite(sm->rendered_.data, 1, sm->rendered_.length, sm->diagnosticStream_);
    StringBuffer_clear(&sm->rendered_);
  }
}

/// Format a message and report it as a diagnostic: the common part of the printf-style
/// reporting functions; nothing is formatted once the diagnostics are silenced.
///
/// \param sm The SourceMgr
/// \param kind The diagnostic kind
/// \param id The warning ID (WARN_NONE if \p kind is not a warning)
/// \param loc The location (may be NULL)
/// \param range The range to highlight, or {NULL, NULL}
/// \param format Printf-style format string
/// \param args The format arguments
static void reportFormatted(
    SourceMgr *sm,
    DiagnosticKind kind,
    WarningID id,
    SMLoc loc,
    SMRange range,
    const char *format,
    va_list args) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");
  // Dropped unformatted (see SourceMgr_reportDiagnostic()).
  if (sm->silenced_)
    return;

  StringBuffer message;
  StringBuffer_init(&message);
  StringBuffer_vsprintf(&message, format, args);

  DiagnosticInfo info = {
      .kind = kind,
      .warningId = id,
      .message = message.data,
      .primaryLoc = loc,
      .primaryRange = range,
  };
  SourceMgr_reportDiagnostic(sm, &info);

  StringBuffer_done(&message);
}

void SourceMgr_reportError(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_ERROR, WARN_NONE, loc, (SMRange){NULL, NULL}, format, args);
  va_end(args);
}

void SourceMgr_reportWarning(SourceMgr *sm, SMLoc loc, WarningID id, const char *format, ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_WARNING, id, loc, (SMRange){NULL, NULL}, format, args);
  va_end(args);
}

void SourceMgr_reportNote(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_NOTE, WARN_NONE, loc, (SMRange){NULL, NULL}, format, args);
  va_end(args);
}

void SourceMgr_reportFatal(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_FATAL, WARN_NONE, loc, (SMRange){NULL, NULL}, format, args);
  va_end(args);
}

void SourceMgr_reportErrorWithRange(SourceMgr *sm, SMRange range, const char *format, ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_ERROR, WARN_NONE, range.start, range, format, args);
  va_end(args);
}

void SourceMgr_reportWarningWithRange(
    SourceMgr *sm,
    SMRange range,
    WarningID id,
    const char *format,
    ...) {
  va_list args;
  va_start(args, format);
  reportFormatted(sm, DIAG_KIND_WARNING, id, range.start, range, format, args);
  va_end(args);
}
