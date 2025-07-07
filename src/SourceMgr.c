/// \file SourceMgr.c
/// Implementation of source manager for buffer management and diagnostic reporting.

#include "SourceMgr.h"

#include "Algo.h"
#include "StringBuffer.h"
#include "Terminal.h"

#include <assert.h>
#include <stdlib.h>
#include <unistd.h>

/// Special less-than comparator for finding buffer containing a location.
/// This comparator is designed specifically for use with Algo_upperBound,
/// which always calls less(value, element). It compares a SMLoc with a
/// SourceBuffer pointer to determine ordering.
///
/// \param a The SMLoc to search for (first parameter from upperBound)
/// \param b Pointer to SourceBuffer pointer in sorted array (second parameter)
/// \param context Unused context parameter
/// \return true if loc should be searched before this buffer
static bool compareLocToBuffer(const void *a, const void *b, void *context) {
  (void)context;
  SMLoc loc = (SMLoc)a;
  SourceBuffer *buffer = *(SourceBuffer **)b;

  // If loc is before buffer start, it's "less than" this buffer
  return loc < BufferZ_getStart(&buffer->buffer);
}

/// Comparator for comparing two SourceBuffer pointers by start address.
/// Used with Algo_lowerBound to find insertion position in sorted array.
/// Both parameters are pointers to SourceBuffer pointers.
///
/// \param a Pointer to first SourceBuffer pointer
/// \param b Pointer to second SourceBuffer pointer
/// \param context Unused context parameter
/// \return true if first buffer's start address < second buffer's start address
static bool compareBufferToBuffer(const void *a, const void *b, void *context) {
  (void)context;
  SourceBuffer *bufferA = *(SourceBuffer **)a;
  SourceBuffer *bufferB = *(SourceBuffer **)b;
  return BufferZ_getStart(&bufferA->buffer) < BufferZ_getStart(&bufferB->buffer);
}

/// Insert buffer into sorted array maintaining order.
///
/// \param sm The SourceMgr
/// \param buffer The buffer to insert
static void insertIntoSortedBuffers(SourceMgr *sm, SourceBuffer *buffer) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(buffer != NULL && "buffer cannot be NULL");

  // Find insertion point using binary search
  // We search for the buffer itself in the array of buffers
  SourceBuffer **insertPos = (SourceBuffer **)Algo_lowerBound(
      SourceBufferVector_data(&sm->sortedBuffers),
      SourceBufferVector_size(&sm->sortedBuffers),
      sizeof(SourceBuffer *),
      &buffer,
      compareBufferToBuffer,
      NULL);

  // Calculate index for insertion
  size_t index = insertPos - SourceBufferVector_data(&sm->sortedBuffers);

  // Insert at the found position
  SourceBufferVector_insert(&sm->sortedBuffers, index, buffer);
}

void SourceMgr_init(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");

  VoidVector_init(&sm->buffers);
  VoidVector_init(&sm->sortedBuffers);

  // Initialize all warnings to default state
  for (unsigned int i = 0; i < WARN_COUNT; i++) {
    sm->warningStates[i] = WARN_STATE_DEFAULT;
  }

  sm->errorCount = 0;
  sm->warningCount = 0;
  sm->fatalCount = 0;

  sm->diagnosticHandler = NULL;
  sm->diagnosticContext = NULL;
  sm->diagnosticStream = stderr;

  // Default diagnostic options
  sm->diagnosticOptions.showColors = true;
  sm->diagnosticOptions.showCarets = true;
  sm->diagnosticOptions.showLineNumbers = true;
  sm->diagnosticOptions.showSourceLine = true;
  sm->diagnosticOptions.tabWidth = 8;
  sm->diagnosticOptions.maxDiagnostics = 0; // Unlimited by default

  sm->diagnosticLimitReached = false;
}

void SourceMgr_done(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");

  // Free all owned buffers
  for (size_t i = 0; i < SourceBufferVector_size(&sm->buffers); i++) {
    SourceBuffer *buffer = *SourceBufferVector_at(&sm->buffers, i);
    if (buffer != NULL) {
      SourceBuffer_done(buffer);
      free(buffer);
    }
  }

  VoidVector_done(&sm->buffers);
  VoidVector_done(&sm->sortedBuffers);
}

BufferID SourceMgr_addBuffer(SourceMgr *sm, SourceBuffer *buffer) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(buffer != NULL && "buffer cannot be NULL");

  // Assign buffer ID (vector index)
  BufferID id = (BufferID)SourceBufferVector_size(&sm->buffers);
  BufferZ_setId(&buffer->buffer, id);

  // Add to main buffer vector
  SourceBufferVector_pushBack(&sm->buffers, buffer);

  // Add to sorted array
  insertIntoSortedBuffers(sm, buffer);

  return id;
}

BufferID SourceMgr_findBufferContainingLoc(SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");

  if (loc == NULL) {
    return INVALID_BUFFER_ID;
  }

  // Use upper_bound to find first buffer whose start > loc
  SourceBuffer **upperBound = (SourceBuffer **)Algo_upperBound(
      SourceBufferVector_data(&sm->sortedBuffers),
      SourceBufferVector_size(&sm->sortedBuffers),
      sizeof(SourceBuffer *),
      loc,
      compareLocToBuffer,
      NULL);

  // If upper_bound is at beginning, loc is before all buffers
  if (upperBound == SourceBufferVector_data(&sm->sortedBuffers)) {
    return INVALID_BUFFER_ID;
  }

  // Check the buffer before upper_bound
  SourceBuffer **candidate = upperBound - 1;
  SourceBuffer *buffer = *candidate;

  // Verify loc is actually within this buffer
  const char *start = BufferZ_getStart(&buffer->buffer);
  const char *end = BufferZ_getEnd(&buffer->buffer);

  if (loc >= start && loc < end) {
    return BufferZ_getId(&buffer->buffer);
  }

  return INVALID_BUFFER_ID;
}

void SourceMgr_setWarningState(SourceMgr *sm, WarningID id, WarningState state) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(id < WARN_COUNT && "invalid warning ID");

  sm->warningStates[id] = state;
}

void SourceMgr_setAllWarningsState(SourceMgr *sm, WarningState state) {
  assert(sm != NULL && "sm cannot be NULL");

  for (unsigned int i = 0; i < WARN_COUNT; i++) {
    sm->warningStates[i] = state;
  }
}

bool SourceMgr_shouldReportWarning(SourceMgr *sm, WarningID id) {
  assert(sm != NULL && "sm cannot be NULL");

  if (id >= WARN_COUNT) {
    return true; // Report unknown warnings by default
  }

  switch (sm->warningStates[id]) {
  case WARN_STATE_DEFAULT:
  case WARN_STATE_ENABLED:
  case WARN_STATE_ERROR:
    return true;
  case WARN_STATE_DISABLED:
    return false;
  }

  return true; // Default to reporting
}

void SourceMgr_setDiagnosticHandler(SourceMgr *sm, DiagnosticHandler handler, void *context) {
  assert(sm != NULL && "sm cannot be NULL");

  sm->diagnosticHandler = handler;
  sm->diagnosticContext = context;
}

void SourceMgr_setDiagnosticOptions(SourceMgr *sm, const DiagnosticOptions *options) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(options != NULL && "options cannot be NULL");

  sm->diagnosticOptions = *options;
}

void SourceMgr_setDiagnosticStream(SourceMgr *sm, FILE *stream) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(stream != NULL && "stream cannot be NULL");

  sm->diagnosticStream = stream;
}

unsigned int SourceMgr_getErrorCount(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->errorCount;
}

unsigned int SourceMgr_getWarningCount(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->warningCount;
}

bool SourceMgr_hasErrors(SourceMgr *sm) {
  assert(sm != NULL && "sm cannot be NULL");
  return sm->errorCount != 0 || sm->fatalCount != 0;
}

// Forward declarations for diagnostic implementation
static void printDefaultDiagnostic(SourceMgr *sm, const DiagnosticInfo *info);
static void updateDiagnosticCounts(SourceMgr *sm, const DiagnosticInfo *info);

void SourceMgr_reportDiagnostic(SourceMgr *sm, const DiagnosticInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  // Check if we've hit the diagnostic limit
  if (sm->diagnosticLimitReached) {
    return; // Ignore all diagnostics after limit
  }

  // Use in case we need to convert a warning to an error.
  DiagnosticInfo errorInfo;

  // Check if we should report this diagnostic
  if (info->kind == DIAG_KIND_WARNING && info->warningId != WARN_NONE) {
    if (!SourceMgr_shouldReportWarning(sm, info->warningId)) {
      return; // Warning is disabled
    }

    // Check if warning should be treated as error
    if (sm->warningStates[info->warningId] == WARN_STATE_ERROR) {
      // Create a copy with error kind
      errorInfo = *info;
      errorInfo.kind = DIAG_KIND_ERROR;
      info = &errorInfo;
    }
  }

  // Check if this diagnostic would exceed the limit
  if (sm->diagnosticOptions.maxDiagnostics > 0 &&
      (info->kind == DIAG_KIND_ERROR || info->kind == DIAG_KIND_WARNING ||
       info->kind == DIAG_KIND_FATAL)) {
    unsigned int totalDiagnostics = sm->errorCount + sm->warningCount + sm->fatalCount;
    if (totalDiagnostics >= sm->diagnosticOptions.maxDiagnostics) {
      sm->diagnosticLimitReached = true;

      DiagnosticInfo limitInfo = {
          .kind = DIAG_KIND_NOTE,
          .message = "diagnostic limit reached",
          .primaryLoc = info->primaryLoc,
          .noteCount = 0,
      };
      if (sm->diagnosticHandler != NULL)
        sm->diagnosticHandler(&limitInfo, sm->diagnosticContext);
      else
        printDefaultDiagnostic(sm, &limitInfo);
      return;
    }
  }

  // Update statistics
  updateDiagnosticCounts(sm, info);

  // Use custom handler if available
  if (sm->diagnosticHandler != NULL)
    sm->diagnosticHandler(info, sm->diagnosticContext);
  else
    printDefaultDiagnostic(sm, info);

  // Report associated notes
  for (unsigned int i = 0; i < info->noteCount; i++) {
    if (info->notes[i] != NULL) {
      SourceMgr_reportDiagnostic(sm, info->notes[i]);
    }
  }
}

/// Update diagnostic counts based on diagnostic kind.
static void updateDiagnosticCounts(SourceMgr *sm, const DiagnosticInfo *info) {
  switch (info->kind) {
  case DIAG_KIND_ERROR:
    sm->errorCount++;
    break;
  case DIAG_KIND_WARNING:
    sm->warningCount++;
    break;
  case DIAG_KIND_FATAL:
    sm->fatalCount++;
    break;
  case DIAG_KIND_NOTE:
    // Notes don't affect counts
    break;
  }
}

/// Get diagnostic kind name for display.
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

/// Expand tabs in a string for display.
/// Appends the tab-expanded string to the provided StringBuffer.
static void expandTabs(StringBuffer *sb, const char *str, size_t len, unsigned int tabWidth) {
  assert(sb != NULL && "sb cannot be NULL");

  size_t column = 0;
  for (size_t i = 0; i < len; i++) {
    if (str[i] == '\t') {
      size_t spaces = tabWidth - (column % tabWidth);
      for (size_t j = 0; j < spaces; j++) {
        StringBuffer_pushBack(sb, ' ');
        column++;
      }
    } else {
      StringBuffer_pushBack(sb, str[i]);
      column++;
    }
  }
}

/// Calculate display column considering tabs.
static size_t
calculateDisplayColumn(const char *lineStart, const char *pos, unsigned int tabWidth) {
  size_t column = 0;
  for (const char *p = lineStart; p < pos; p++) {
    if (*p == '\t') {
      column += tabWidth - (column % tabWidth);
    } else {
      column++;
    }
  }
  return column;
}

/// Print source line with caret/range indicators.
static void printSourceLine(
    SourceMgr *sm,
    bool useColor,
    StringRef line,
    SMLoc loc,
    SMRange range,
    FILE *stream) {
  // Get terminal width
  TerminalSize termSize = Terminal_getSize();
  unsigned int termWidth = termSize.columns;

  // Expand tabs in the line
  StringBuffer expandedLine;
  StringBuffer_init(&expandedLine);
  expandTabs(&expandedLine, line.data, line.length, sm->diagnosticOptions.tabWidth);
  size_t expandedLen = expandedLine.length;

  // Calculate display column
  size_t displayCol = calculateDisplayColumn(line.data, loc, sm->diagnosticOptions.tabWidth);

  // Determine visible window
  size_t windowStart = 0;
  size_t windowEnd = expandedLen;
  bool truncatedStart = false;
  bool truncatedEnd = false;

  // Reserve space for line prefix and ellipsis
  const size_t prefixWidth = 8; // Space for line number prefix
  const size_t ellipsisWidth = 3; // "..."
  const size_t availableWidth = termWidth > prefixWidth ? termWidth - prefixWidth : 40;

  if (expandedLen > availableWidth) {
    // Center around the error column
    size_t halfWidth = availableWidth / 2;

    if (displayCol > halfWidth + ellipsisWidth) {
      windowStart = displayCol - halfWidth;
      truncatedStart = true;
    }

    if (windowStart + availableWidth < expandedLen) {
      windowEnd = windowStart + availableWidth - (truncatedStart ? ellipsisWidth : 0);
      truncatedEnd = true;
      if (windowEnd > ellipsisWidth)
        windowEnd -= ellipsisWidth;
    }
  }

  // Print the line
  if (truncatedStart) {
    fprintf(stream, "...");
  }
  fprintf(stream, "%.*s", (int)(windowEnd - windowStart), expandedLine.data + windowStart);
  if (truncatedEnd) {
    fprintf(stream, "...");
  }
  fprintf(stream, "\n");

  // Print caret line
  if (sm->diagnosticOptions.showCarets) {
    // Adjust display column for window
    size_t adjustedCol = displayCol - windowStart;
    if (truncatedStart) {
      fprintf(stream, "   "); // Space for "..."
    }

    // Print spaces up to the caret
    for (size_t i = 0; i < adjustedCol; i++) {
      fprintf(stream, " ");
    }

    if (useColor)
      Terminal_setGreen(stream);

    if (range.start != NULL && range.end != NULL && range.end > range.start) {
      // Print caret or range
      // Calculate range start column
      size_t rangeStartCol =
          calculateDisplayColumn(line.data, range.start, sm->diagnosticOptions.tabWidth);

      // Check if range.end is on the same line
      bool multiLineRange = false;
      size_t rangeEndCol;

      // Check if range.end is within the current line bounds
      const char *lineEnd = line.data + line.length;
      if (range.end >= line.data && range.end <= lineEnd) {
        // Range ends on same line
        rangeEndCol = calculateDisplayColumn(line.data, range.end, sm->diagnosticOptions.tabWidth);
      } else {
        // Range spans multiple lines - highlight to end of current line
        multiLineRange = true;
        rangeEndCol = expandedLen; // Use the expanded line length
      }

      if (rangeStartCol >= windowStart && rangeStartCol < windowEnd) {
        // Print tildes for the range
        size_t rangeLen = rangeEndCol - rangeStartCol;
        if (rangeLen == 0)
          rangeLen = 1;

        fprintf(stream, "^");
        for (size_t i = 1; i < rangeLen && rangeStartCol + i < windowEnd; i++) {
          fprintf(stream, "~");
        }

        // If multi-line range and we have room, add indicator
        if (multiLineRange && rangeStartCol + rangeLen < windowEnd) {
          fprintf(stream, ">");
        }
      }
    } else {
      // Single caret
      fprintf(stream, "^");
    }
    if (useColor)
      Terminal_setNormal(stream);
    fprintf(stream, "\n");
  }

  StringBuffer_done(&expandedLine);
}

bool SourceMgr_getLineInfo(SourceMgr *sm, SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info) {
  assert(info != NULL && "lineInfo cannot be NULL");

  if (!sb) {
    BufferID bufferId = SourceMgr_findBufferContainingLoc(sm, loc);
    if (bufferId == INVALID_BUFFER_ID)
      return false;
    sb = SourceMgr_getBuffer(sm, bufferId);
  } else {
    assert(
        SourceBuffer_isValidLocation(sb, loc) && "loc must be a valid location within the buffer");
  }

  // Get line info for the location
  if (!SourceBuffer_getLineInfoForLoc(sb, loc, info))
    return false; // Location not found in buffer

  SMLoc baseLoc = SourceBuffer_getBaseLocation(sb);

  // If logical line info was applied, or if there is no base location, we are done.
  if (SourceBuffer_getLogicalLineInfo(sb, info) || !baseLoc)
    return true;

  BufferID bufferId = SourceMgr_findBufferContainingLoc(sm, baseLoc);
  assert(bufferId != INVALID_BUFFER_ID && "base location must be in a valid buffer");
  if (bufferId == INVALID_BUFFER_ID)
    return true; // Defensive programming.

  SourceBuffer *baseBuffer = SourceMgr_getBuffer(sm, bufferId);
  assert(!SourceBuffer_getBaseLocation(baseBuffer) && "recursive base location not supported");

  SourceBufferLineInfo baseInfo;
  if (!SourceBuffer_getLineInfoForLoc(baseBuffer, baseLoc, &baseInfo)) {
    assert(false && "unexpected - location was valid but line info not found");
    return true;
  }
  SourceBuffer_getLogicalLineInfo(baseBuffer, &baseInfo);

  info->logicalFileName = baseInfo.logicalFileName;
  info->logicalLineNo = baseInfo.logicalLineNo + info->physicalLineNo;
  info->physicalFileName = baseInfo.physicalFileName;
  info->physicalLineNo += baseInfo.physicalLineNo;

  return true;
}

/// Default diagnostic printer implementation.
static void printDefaultDiagnostic(SourceMgr *sm, const DiagnosticInfo *info) {
  FILE *stream = sm->diagnosticStream;
  bool useColor = sm->diagnosticOptions.showColors && isatty(fileno(stream));

  // Get buffer if we have a location
  SourceBuffer *buffer = NULL;
  if (info->primaryLoc != NULL) {
    BufferID bufferId = SourceMgr_findBufferContainingLoc(sm, info->primaryLoc);
    if (bufferId != INVALID_BUFFER_ID)
      buffer = SourceMgr_getBuffer(sm, bufferId);
  }

  // Enable bold for the entire diagnostic line if using color
  if (useColor) {
    Terminal_setBold(stream);
  }

  // Print location info
  SourceBufferLineInfo lineInfo;
  if (buffer != NULL && sm->diagnosticOptions.showLineNumbers &&
      SourceMgr_getLineInfo(sm, buffer, info->primaryLoc, &lineInfo)) {
    // Print filename:
    fprintf(stream, "%s:", lineInfo.logicalFileName ? lineInfo.logicalFileName->data : "<unknown>");
    // Print line:column
    size_t column = info->primaryLoc - lineInfo.lineContents.data;
    fprintf(stream, "%zu:%zu: ", lineInfo.logicalLineNo, column + 1); // Convert to 1-based
  } else {
    fprintf(stream, "<unknown>:");
  }

  // Print diagnostic kind with color (already in bold mode)
  if (useColor) {
    switch (info->kind) {
    case DIAG_KIND_ERROR:
    case DIAG_KIND_FATAL:
      Terminal_setRed(stream);
      break;
    case DIAG_KIND_WARNING:
      Terminal_setGreen(stream);
      break;
    case DIAG_KIND_NOTE:
      Terminal_setGreen(stream);
      break;
    }
  }

  fprintf(stream, "%s: ", getDiagnosticKindName(info->kind));

  // Reset color but keep bold for the message
  if (useColor) {
    Terminal_setNormal(stream);
    Terminal_setBold(stream);
  }

  // Print message (in bold)
  fprintf(stream, "%s", info->message);

  // Reset all formatting
  if (useColor) {
    Terminal_setNormal(stream);
  }

  fprintf(stream, "\n");

  // Print source line and caret
  if (buffer != NULL && sm->diagnosticOptions.showSourceLine)
    printSourceLine(
        sm, useColor, lineInfo.lineContents, info->primaryLoc, info->primaryRange, stream);

  // Print secondary locations
  for (unsigned int i = 0; i < info->secondaryCount; i++) {
    const SecondaryLoc *sec = &info->secondaryLocs[i];
    if (!sec->message)
      continue; // Skip empty secondary locations
    printDefaultDiagnostic(
        sm,
        &(DiagnosticInfo){.kind = DIAG_KIND_NOTE, .message = sec->message, .primaryLoc = sec->loc});
  }
}

// Convenience functions with varargs

void SourceMgr_reportError(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_ERROR;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = loc;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}

void SourceMgr_reportWarning(SourceMgr *sm, SMLoc loc, WarningID id, const char *format, ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_WARNING;
  info.warningId = id;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = loc;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}

void SourceMgr_reportNote(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_NOTE;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = loc;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}

void SourceMgr_reportFatal(SourceMgr *sm, SMLoc loc, const char *format, ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_FATAL;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = loc;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}

void SourceMgr_reportErrorWithRange(SourceMgr *sm, SMRange range, const char *format, ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_ERROR;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = range.start;
  info.primaryRange = range;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}

void SourceMgr_reportWarningWithRange(
    SourceMgr *sm,
    SMRange range,
    WarningID id,
    const char *format,
    ...) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(format != NULL && "format cannot be NULL");

  // Format message using StringBuffer
  StringBuffer sb;
  StringBuffer_init(&sb);

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(&sb, format, args);
  va_end(args);

  // Create diagnostic info
  DiagnosticInfo info = {0};
  info.kind = DIAG_KIND_WARNING;
  info.warningId = id;
  info.message = sb.data; // Use StringBuffer's data directly
  info.primaryLoc = range.start;
  info.primaryRange = range;

  SourceMgr_reportDiagnostic(sm, &info);

  // Clean up
  StringBuffer_done(&sb);
}
