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

/// SourceBuffer_getPhysicalLineNumberAfter() searches linearly from the previous location when the
/// distance in bytes is less than this; otherwise it does a full search.
#define NEARBY_SEARCH_MAX_DISTANCE 4096

/// Fill the empty physicalLines_ vector by scanning the buffer for newlines.
///
/// \param sb The SourceBuffer
static void populatePhysicalLines(SourceBuffer *sb) {
  assert(sb->physicalLines_.size == 0 && "physical lines are already populated");

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  // First line always starts at buffer beginning
  SmallVoidVector_pushBack(&sb->physicalLines_, (void *)start);

  // Scan for newlines and add pointers to characters after each '\n'
  for (const char *p = start; (p = memchr(p, '\n', end - p)) != NULL;) {
    ++p;
    if (p < end)
      SmallVoidVector_pushBack(&sb->physicalLines_, (void *)p);
  }

  // We have tons of buffers. Don't waste memory on unused capacity.
  SmallVoidVector_shrinkToFit(&sb->physicalLines_);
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
/// \param lineStartPtr Pointer to an element of the physicalLines_ array
/// \param context Unused
/// \return true if the location is before the start of the line
static bool compareLocToLineStart(const void *locPtr, const void *lineStartPtr, void *context) {
  (void)context;
  // The elements are stored as void *: read them with that type, then convert the value.
  return *(const SMLoc *)locPtr < (SMLoc)(*(void *const *)lineStartPtr);
}

/// Find the last logical line descriptor whose start location is <= \p loc.
///
/// \param sb The SourceBuffer
/// \param loc A valid location in \p sb
/// \return Pointer to the LogicalLineDescriptor, or NULL if no mapping covers \p loc
static const LogicalLineDescriptor *findLogicalLineDescriptor(const SourceBuffer *sb, SMLoc loc) {
  if (sb->logicalLineDescriptors_.size == 0)
    return NULL;

  const void *upperBound = Algo_upperBound(
      sb->logicalLineDescriptors_.data,
      sb->logicalLineDescriptors_.size,
      sb->logicalLineDescriptors_.elementWidth,
      loc,
      compareLocToDescriptor,
      NULL);

  // If upper bound is at the beginning, no mapping applies
  if (upperBound == sb->logicalLineDescriptors_.data)
    return NULL;

  // The descriptor we want is the one before the upper bound
  return (const LogicalLineDescriptor *)((const char *)upperBound -
                                         sb->logicalLineDescriptors_.elementWidth);
}

/// Linear search for the physical line containing \p loc, starting at line \p from.
///
/// \param sb The SourceBuffer
/// \param loc A valid location in \p sb
/// \param from A line whose start is <= \p loc
/// \return the physical line number containing \p loc
static size_t findLineFrom(const SourceBuffer *sb, SMLoc loc, size_t from) {
  size_t count = sb->physicalLines_.size;
  assert(from < count && (SMLoc)sb->physicalLines_.data[from] <= loc && "invalid start line");

  size_t i = from + 1;
  while (i < count && loc >= (SMLoc)sb->physicalLines_.data[i])
    ++i;
  return i - 1;
}

/// Initialize every field except \c buffer to an empty state, without physical lines.
///
/// \param sb The SourceBuffer
/// \param filename The physical file name
static void initFields(SourceBuffer *sb, UniqString *filename) {
  sb->filename = filename;
  sb->baseBuffer_ = NULL;
  sb->baseLocation_ = NULL;
  SmallVoidVector_initInline(
      &sb->physicalLines_,
      sb->physicalLinesInlineStorage_,
      COUNT_OF(sb->physicalLinesInlineStorage_));
  VarSizeVector_initInline(
      &sb->logicalLineDescriptors_,
      sizeof(LogicalLineDescriptor),
      sb->logicalLineDescriptorInlineStorage_,
      COUNT_OF(sb->logicalLineDescriptorInlineStorage_));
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
  SmallVoidVector_move(&sb->physicalLines_, linePointers);
}

void SourceBuffer_moveInit(SourceBuffer *dest, SourceBuffer *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");
  assert(dest != src && "dest and src cannot be the same");

  BufferZ_moveInit(&dest->buffer, &src->buffer);
  initFields(dest, src->filename);
  dest->baseBuffer_ = src->baseBuffer_;
  dest->baseLocation_ = src->baseLocation_;
  SmallVoidVector_move(&dest->physicalLines_, &src->physicalLines_);
  VarSizeVector_move(&dest->logicalLineDescriptors_, &src->logicalLineDescriptors_);

  // The vectors of src are already empty; clear the rest.
  src->filename = NULL;
  src->baseBuffer_ = NULL;
  src->baseLocation_ = NULL;
}

void SourceBuffer_done(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");

  BufferZ_done(&sb->buffer);
  SmallVoidVector_done(&sb->physicalLines_);
  VarSizeVector_done(&sb->logicalLineDescriptors_);
  sb->baseBuffer_ = NULL;
  sb->baseLocation_ = NULL;
}

void SourceBuffer_appendPhysicalLine(SourceBuffer *sb, SMLoc lineStart) {
  assert(sb != NULL && "sb cannot be NULL");
#ifndef NDEBUG
  SMLoc lastStart = (SMLoc)*SmallVoidVector_back(&sb->physicalLines_);
  assert(
      (uintptr_t)lineStart > (uintptr_t)lastStart &&
      (uintptr_t)lineStart < (uintptr_t)BufferZ_getEnd(&sb->buffer) &&
      "the new line must start after the last line and before the end of the buffer");
  assert(
      memchr(lastStart, '\n', (size_t)(lineStart - lastStart)) == lineStart - 1 &&
      "the last line must end with the only new-line before the new line");
#endif
  SmallVoidVector_pushBack(&sb->physicalLines_, (void *)lineStart);
}

void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(filename != NULL && "filename cannot be NULL");
  assert(logicalLine > 0 && "logical line must be 1-based");
  assert(logicalLine <= SOURCEBUFFER_MAX_LOGICAL_LINE && "logical line is too large");
  assert(
      SourceBuffer_isValidLocation(sb, startLoc) &&
      "startLoc must be a valid location within the buffer");

  // Verify that mappings are added in increasing order
#ifndef NDEBUG
  if (sb->logicalLineDescriptors_.size > 0) {
    const LogicalLineDescriptor *lastDesc = VarSizeVector_back(&sb->logicalLineDescriptors_);
    assert(
        startLoc >= lastDesc->startLoc &&
        "logical line mappings must be added in increasing location order");
  }
#endif

  *(LogicalLineDescriptor *)VarSizeVector_pushBack(&sb->logicalLineDescriptors_) =
      (LogicalLineDescriptor){
          .startLoc = startLoc,
          .physicalLineNo = SourceBuffer_getPhysicalLineNumber(sb, startLoc),
          .logicalLineNo = logicalLine,
          .filename = filename};
}

size_t SourceBuffer_getPhysicalLineNumber(const SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc))
    return SIZE_MAX;

  if (sb->physicalLines_.size <= LINEAR_SEARCH_MAX_LINES)
    return findLineFrom(sb, loc, 0);

  // Find the first line start > loc. The line containing loc is the one before it.
  const void *upperBound = Algo_upperBound(
      sb->physicalLines_.data,
      sb->physicalLines_.size,
      sizeof(void *),
      &loc,
      compareLocToLineStart,
      NULL);
  return (size_t)((void *const *)upperBound - sb->physicalLines_.data) - 1;
}

size_t SourceBuffer_getPhysicalLineNumberAfter(
    const SourceBuffer *sb,
    SMLoc loc,
    size_t prevIndex,
    SMLoc prevLoc) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(SourceBuffer_isValidLocation(sb, loc) && "loc must be a valid location within the buffer");

  // Fall back to a full search if there is no usable previous result.
  if (!prevLoc || loc < prevLoc || loc - prevLoc >= NEARBY_SEARCH_MAX_DISTANCE)
    return SourceBuffer_getPhysicalLineNumber(sb, loc);

  assert(
      SourceBuffer_isValidLocation(sb, prevLoc) &&
      "prevLoc must be a valid location within the buffer");
  return findLineFrom(sb, loc, prevIndex);
}

bool SourceBuffer_getLineInfo(const SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info) {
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

  if (!sb->baseBuffer_) {
    info->physicalLineNo = lineNo;
    info->physicalFileName = sb->filename;
    info->logicalFileName = sb->filename;
    info->logicalLineNo = lineNo + 1;
  } else {
    // The lines of this buffer continue from the line containing the base location.
    SourceBufferLineInfo baseInfo;
    bool found = SourceBuffer_getLineInfo(sb->baseBuffer_, sb->baseLocation_, &baseInfo);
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

StringRef SourceBuffer_getPhysicalLineContents(const SourceBuffer *sb, size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  if (physicalLine >= sb->physicalLines_.size)
    return StringRef_empty();

  const char *lineStart = sb->physicalLines_.data[physicalLine];
  // The line ends at the start of the next line, or at the end of the buffer.
  const char *lineEnd = physicalLine + 1 < sb->physicalLines_.size
      ? sb->physicalLines_.data[physicalLine + 1]
      : BufferZ_getEnd(&sb->buffer);

  // Exclude the newline: a '\n', and a single '\r' before it.
  if (lineEnd > lineStart && lineEnd[-1] == '\n') {
    --lineEnd;
    if (lineEnd > lineStart && lineEnd[-1] == '\r')
      --lineEnd;
  }

  return StringRef_fromData(lineStart, lineEnd - lineStart);
}
