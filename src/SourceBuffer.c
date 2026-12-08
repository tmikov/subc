/// \file SourceBuffer.c
/// Implementation of source buffer with line tracking and #line directive support.

#include "SourceBuffer.h"

#include "Algo.h"
#include "CompilerSupport.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// Number of lines up to which SourceBuffer_getPhysicalLineNumber() uses a linear search.
#define LINEAR_SEARCH_MAX_LINES 16

/// Fill the empty physicalLines vector by scanning the buffer for newlines.
///
/// \param sb The SourceBuffer
static void populatePhysicalLines(SourceBuffer *sb) {
  assert(sb->physicalLines.size == 0 && "physical lines are already populated");

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  // First line always starts at buffer beginning
  SmallVoidVector_pushBack(&sb->physicalLines, (void *)start);

  // Scan for newlines and add pointers to characters after each '\n'
  for (const char *p = start; (p = memchr(p, '\n', end - p)) != NULL;) {
    ++p;
    if (p < end)
      SmallVoidVector_pushBack(&sb->physicalLines, (void *)p);
  }

  // We have tons of buffers. Don't waste memory on unused capacity.
  SmallVoidVector_shrinkToFit(&sb->physicalLines);
}

/// Less-than comparator for Algo_upperBound() over the logical line descriptors.
///
/// \param loc The SMLoc being searched for
/// \param descriptorPtr Pointer to a LogicalLineDescriptor
/// \param context Unused
/// \return true if \p loc is before the descriptor's start location
static bool compareLocToDescriptor(const void *loc, const void *descriptorPtr, void *context) {
  (void)context;
  return (SMLoc)loc < ((const LogicalLineDescriptor *)descriptorPtr)->startLoc;
}

/// Less-than comparator for Algo_upperBound() over the physical line starts.
///
/// \param locPtr Pointer to the SMLoc being searched for
/// \param lineStartPtr Pointer to an element of the physicalLines array
/// \param context Unused
/// \return true if the location is before the start of the line
static bool compareLocToLineStart(const void *locPtr, const void *lineStartPtr, void *context) {
  (void)context;
  return *(const SMLoc *)locPtr < *(const SMLoc *)lineStartPtr;
}

/// Find the last logical line descriptor whose start location is <= \p loc.
///
/// \param sb The SourceBuffer
/// \param loc A valid location in \p sb
/// \return Pointer to the LogicalLineDescriptor, or NULL if no mapping covers \p loc
static const LogicalLineDescriptor *findLogicalLineDescriptor(SourceBuffer *sb, SMLoc loc) {
  if (sb->logicalLineDescriptors.size == 0)
    return NULL;

  const void *upperBound = Algo_upperBound(
      sb->logicalLineDescriptors.data,
      sb->logicalLineDescriptors.size,
      sb->logicalLineDescriptors.elementWidth,
      loc,
      compareLocToDescriptor,
      NULL);

  // If upper bound is at the beginning, no mapping applies
  if (upperBound == sb->logicalLineDescriptors.data)
    return NULL;

  // The descriptor we want is the one before the upper bound
  return (const LogicalLineDescriptor *)((const char *)upperBound -
                                         sb->logicalLineDescriptors.elementWidth);
}

/// Linear search for the physical line containing \p loc, starting at line \p from.
///
/// \param sb The SourceBuffer
/// \param loc A valid location in \p sb
/// \param from A line whose start is <= \p loc
/// \return the physical line number containing \p loc
static size_t findLineFrom(SourceBuffer *sb, SMLoc loc, size_t from) {
  size_t count = sb->physicalLines.size;
  assert(from < count && (SMLoc)sb->physicalLines.data[from] <= loc && "invalid start line");

  size_t i = from + 1;
  while (i < count && loc >= (SMLoc)sb->physicalLines.data[i])
    ++i;
  return i - 1;
}

/// Initialize every field except \c buffer to an empty state, without physical lines.
///
/// \param sb The SourceBuffer
/// \param filename The physical file name
static void initFields(SourceBuffer *sb, UniqString *filename) {
  sb->filename = filename;
  sb->baseBuffer = NULL;
  sb->baseLocation = NULL;
  SmallVoidVector_initInline(
      &sb->physicalLines,
      sb->_physicalLinesInlineStorage,
      COUNT_OF(sb->_physicalLinesInlineStorage));
  VarSizeVector_initInline(
      &sb->logicalLineDescriptors,
      sizeof(LogicalLineDescriptor),
      sb->_logicalLineDescriptorInlineStorage,
      COUNT_OF(sb->_logicalLineDescriptorInlineStorage));
}

void SourceBuffer_init(
    SourceBuffer *sb,
    BufferZ *source,
    UniqString *filename,
    SmallVoidVector *linePointers) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(source != NULL && "source cannot be NULL");

  BufferZ_moveInit(&sb->buffer, source);
  initFields(sb, filename);

  if (linePointers == NULL) {
    populatePhysicalLines(sb);
    return;
  }

  assert(
      linePointers->size > 0 && linePointers->data[0] == BufferZ_getStart(&sb->buffer) &&
      "the first line must start at the beginning of the buffer");
  SmallVoidVector_move(&sb->physicalLines, linePointers);
}

void SourceBuffer_moveInit(SourceBuffer *dest, SourceBuffer *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  BufferZ_moveInit(&dest->buffer, &src->buffer);
  initFields(dest, src->filename);
  dest->baseBuffer = src->baseBuffer;
  dest->baseLocation = src->baseLocation;
  SmallVoidVector_move(&dest->physicalLines, &src->physicalLines);
  VarSizeVector_move(&dest->logicalLineDescriptors, &src->logicalLineDescriptors);

  // The vectors of src are already empty; clear the rest.
  src->filename = NULL;
  src->baseBuffer = NULL;
  src->baseLocation = NULL;
}

void SourceBuffer_done(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");

  BufferZ_done(&sb->buffer);
  SmallVoidVector_done(&sb->physicalLines);
  VarSizeVector_done(&sb->logicalLineDescriptors);
  sb->baseBuffer = NULL;
  sb->baseLocation = NULL;
}

void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(filename != NULL && "filename cannot be NULL");
  assert(logicalLine > 0 && "logical line must be 1-based");
  assert(
      SourceBuffer_isValidLocation(sb, startLoc) &&
      "startLoc must be a valid location within the buffer");

  // Verify that mappings are added in increasing order
#ifndef NDEBUG
  if (sb->logicalLineDescriptors.size > 0) {
    const LogicalLineDescriptor *lastDesc = VarSizeVector_back(&sb->logicalLineDescriptors);
    assert(
        startLoc >= lastDesc->startLoc &&
        "logical line mappings must be added in increasing location order");
  }
#endif

  *(LogicalLineDescriptor *)VarSizeVector_pushBack(&sb->logicalLineDescriptors) =
      (LogicalLineDescriptor){
          .startLoc = startLoc,
          .physicalLineNo = SourceBuffer_getPhysicalLineNumber(sb, startLoc),
          .logicalLineNo = logicalLine,
          .filename = filename};
}

size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc))
    return SIZE_MAX;

  if (sb->physicalLines.size <= LINEAR_SEARCH_MAX_LINES)
    return findLineFrom(sb, loc, 0);

  // Find the first line start > loc. The line containing loc is the one before it.
  const void *upperBound = Algo_upperBound(
      sb->physicalLines.data,
      sb->physicalLines.size,
      sizeof(void *),
      &loc,
      compareLocToLineStart,
      NULL);
  return (size_t)((void *const *)upperBound - sb->physicalLines.data) - 1;
}

size_t SourceBuffer_getPhysicalLineNumberAfter(
    SourceBuffer *sb,
    SMLoc loc,
    size_t prevIndex,
    SMLoc prevLoc) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(SourceBuffer_isValidLocation(sb, loc) && "loc must be a valid location within the buffer");

  // Fall back to a full search if there is no usable previous result.
  if (!prevLoc || loc < prevLoc || loc - prevLoc >= 4096)
    return SourceBuffer_getPhysicalLineNumber(sb, loc);

  assert(
      SourceBuffer_isValidLocation(sb, prevLoc) &&
      "prevLoc must be a valid location within the buffer");
  return findLineFrom(sb, loc, prevIndex);
}

bool SourceBuffer_getLineInfo(SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  // Mark the info as invalid initially.
  memset(info, 0, sizeof(SourceBufferLineInfo));

  size_t lineNo = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (lineNo == SIZE_MAX)
    return false;

  info->loc = loc;
  info->lineContents = SourceBuffer_getPhysicalLineContents(sb, lineNo);
  const LogicalLineDescriptor *desc = findLogicalLineDescriptor(sb, loc);

  if (!sb->baseBuffer) {
    info->physicalLineNo = lineNo;
    info->physicalFileName = sb->filename;
    info->logicalFileName = sb->filename;
    info->logicalLineNo = lineNo + 1;
  } else {
    // The lines of this buffer continue from the line containing the base location.
    SourceBufferLineInfo baseInfo;
    bool found = SourceBuffer_getLineInfo(sb->baseBuffer, sb->baseLocation, &baseInfo);
    assert(found && "the base location must be valid in the base buffer");
    (void)found;

    info->physicalLineNo = baseInfo.physicalLineNo + lineNo;
    info->physicalFileName = baseInfo.physicalFileName;
    info->logicalFileName = baseInfo.logicalFileName;
    info->logicalLineNo = baseInfo.logicalLineNo + lineNo;
  }

  // A #line mapping in this buffer overrides the default logical line.
  if (desc != NULL) {
    info->logicalFileName = desc->filename;
    info->logicalLineNo = desc->logicalLineNo + (lineNo - desc->physicalLineNo);
  }

  return true;
}

StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  if (physicalLine >= sb->physicalLines.size)
    return StringRef_empty();

  const char *lineStart = sb->physicalLines.data[physicalLine];
  // The line ends at the start of the next line, or at the end of the buffer.
  const char *lineEnd = physicalLine + 1 < sb->physicalLines.size
      ? sb->physicalLines.data[physicalLine + 1]
      : BufferZ_getEnd(&sb->buffer);

  // Skip back over the newline character
  while (lineEnd > lineStart && (lineEnd[-1] == '\n' || lineEnd[-1] == '\r'))
    --lineEnd;

  return StringRef_fromData(lineStart, lineEnd - lineStart);
}
