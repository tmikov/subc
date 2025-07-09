/// \file SourceBuffer.c
/// Implementation of source buffer with line tracking and #line directive support.

#include "SourceBuffer.h"

#include "Algo.h"

#include <assert.h>
#include <string.h>

/// Populate the physicalLines vector by scanning for newlines.
/// Called lazily when line information is first needed.
///
/// \param sb The SourceBuffer
void SourceBuffer_populatePhysicalLines(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  if (sb->physicalLinesPopulated)
    return;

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

  sb->physicalLinesPopulated = true;
}

/// Comparison function for LogicalLineDescriptor binary search.
/// Compares an SMLoc with a descriptor's start loc.
///
/// \param loc the SMLoc we are comparing
/// \param descriptorPtr Pointer to LogicalLineDescriptor
/// \param context Unused context parameter
/// \return true if physicalLine < descriptor.physicalLine
static bool
SourceBuffer_comparePhysicalLine(const void *loc, const void *descriptorPtr, void *context) {
  (void)context; // Unused

  SMLoc smLoc = loc;
  const LogicalLineDescriptor *desc = descriptorPtr;

  return smLoc < desc->startLoc;
}

/// Comparison function for finding line containing a location.
/// Compares a source location with a line start pointer.
///
/// \param locPtr Pointer to SMLoc (const char*)
/// \param lineStartPtr Pointer to a char* in the physicalLines array
/// \param context Unused context parameter
/// \return true if loc < lineStart
static bool
SourceBuffer_compareLocationToLine(const void *locPtr, const void *lineStartPtr, void *context) {
  (void)context; // Unused

  SMLoc loc = *(SMLoc *)locPtr;
  const char *lineStart = *(const char **)lineStartPtr;

  return loc < lineStart;
}

/// Binary search for logical line descriptor covering a physical line.
/// Uses Algo_upperBound to find the last mapping that applies to this line.
///
/// \param sb The SourceBuffer
/// \param physicalLine Physical line number to search for
/// \return Pointer to LogicalLineDescriptor, or NULL if no mapping found
static const LogicalLineDescriptor *SourceBuffer_findLogicalLineDescriptor(
    SourceBuffer *sb,
    SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (sb->logicalLineDescriptors.size == 0) {
    return NULL;
  }

  // Find the first descriptor with physicalLine > target
  const void *upperBound = Algo_upperBound(
      sb->logicalLineDescriptors.data,
      sb->logicalLineDescriptors.size,
      sb->logicalLineDescriptors.elementWidth,
      loc,
      SourceBuffer_comparePhysicalLine,
      NULL);

  // If upper bound is at the beginning, no mapping applies
  if (upperBound == sb->logicalLineDescriptors.data) {
    return NULL;
  }

  // The descriptor we want is the one before the upper bound
  const char *prevDescriptor = (const char *)upperBound - sb->logicalLineDescriptors.elementWidth;
  return (const LogicalLineDescriptor *)prevDescriptor;
}

void SourceBuffer_init(
    SourceBuffer *sb,
    BufferZ *source,
    UniqString *filename,
    SmallVoidVector *linePointers) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(source != NULL && "source cannot be NULL");

  // Copy the BufferZ structure (transferring ownership)
  BufferZ_moveInit(&sb->buffer, source);

  sb->filename = filename;
  sb->baseLocation = NULL;

  // Initialize other fields
  VarSizeVector_init(&sb->logicalLineDescriptors, sizeof(LogicalLineDescriptor));

  SmallVoidVector_initInline(
      &sb->physicalLines,
      0,
      sb->_physicalLinesInlineStorage,
      COUNT_OF(sb->_physicalLinesInlineStorage));

  if (linePointers != NULL) {
    // Take ownership of pre-existing line pointers
    SmallVoidVector_move(&sb->physicalLines, linePointers);
    sb->physicalLinesPopulated = true;
  } else {
    // Initialize empty vector for lazy population
    sb->physicalLinesPopulated = false;
  }
}

void SourceBuffer_moveInit(SourceBuffer *dest, SourceBuffer *src) {
  assert(dest != NULL && "dest cannot be NULL");
  assert(src != NULL && "src cannot be NULL");

  // Move the BufferZ structure
  BufferZ_moveInit(&dest->buffer, &src->buffer);

  dest->filename = src->filename;
  dest->baseLocation = src->baseLocation;

  // Move the physical lines vector
  SmallVoidVector_initInline(
      &dest->physicalLines,
      0,
      dest->_physicalLinesInlineStorage,
      COUNT_OF(dest->_physicalLinesInlineStorage));
  SmallVoidVector_move(&dest->physicalLines, &src->physicalLines);

  // Move the logical line descriptors vector
  VarSizeVector_initInline(
      &dest->logicalLineDescriptors,
      0,
      sizeof(LogicalLineDescriptor),
      dest->_logicalLineDescriptorInlineStorage,
      COUNT_OF(dest->_logicalLineDescriptorInlineStorage));
  VarSizeVector_move(&dest->logicalLineDescriptors, &src->logicalLineDescriptors);

  // Copy the populated state
  dest->physicalLinesPopulated = src->physicalLinesPopulated;

  src->physicalLinesPopulated = false;
}

void SourceBuffer_done(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");

  BufferZ_done(&sb->buffer);
  SmallVoidVector_done(&sb->physicalLines);
  VarSizeVector_done(&sb->logicalLineDescriptors);

  sb->physicalLinesPopulated = false;
}

void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(filename != NULL && "filename cannot be NULL");
  assert(logicalLine > 0 && "logical line must be 1-based");

  // Ensure physical lines are populated to validate physicalLine
  SourceBuffer_populatePhysicalLines(sb);

  // Validate that the physical line is within bounds
  assert(
      SourceBuffer_isValidLocation(sb, startLoc) &&
      "startLoc must be a valid location within the buffer");

  size_t physicalLine = SourceBuffer_getPhysicalLineNumber(sb, startLoc);
  assert(physicalLine != SIZE_MAX && "physicalLine must be valid if location is valid");

  // Verify that mappings are added in increasing order
#ifndef NDEBUG
  if (sb->logicalLineDescriptors.size > 0) {
    const LogicalLineDescriptor *lastDesc = VarSizeVector_back(&sb->logicalLineDescriptors);
    assert(
        startLoc >= lastDesc->startLoc &&
        "logical line mappings must be added in increasing physical line order");
  }
#endif

  *(LogicalLineDescriptor *)VarSizeVector_pushBack(&sb->logicalLineDescriptors) =
      (LogicalLineDescriptor){
          .startLoc = startLoc,
          .physicalLineNo = physicalLine,
          .logicalLineNo = logicalLine,
          .filename = filename};
}

size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc))
    return SIZE_MAX;

  // Ensure physical lines are populated
  SourceBuffer_populatePhysicalLines(sb);

  // For buffers with small number of lines, use a linear search.
  if (sb->physicalLines.size <= 16) {
    size_t count = sb->physicalLines.size;
    size_t i = 1;
    while (i < count && loc >= (SMLoc)sb->physicalLines.data[i])
      ++i;
    return i - 1;
  }

  // Find the first line start > loc using Algo_upperBound
  const void *upperBound = Algo_upperBound(
      sb->physicalLines.data,
      sb->physicalLines.size,
      sizeof(char *),
      &loc,
      SourceBuffer_compareLocationToLine,
      NULL);

  // Calculate the index from the pointer
  size_t index = ((const char **)upperBound - (const char **)sb->physicalLines.data);

  // The line containing loc is at index - 1
  return index - 1;
}

size_t SourceBuffer_getPhysicalLineNumberAfter(
    SourceBuffer *sb,
    SMLoc loc,
    size_t prevIndex,
    SMLoc prevLoc) {
  if (!prevLoc || loc < prevLoc || loc - prevLoc >= 4096)
    return SourceBuffer_getPhysicalLineNumber(sb, loc);

  assert(SourceBuffer_isValidLocation(sb, loc) && "loc must be a valid location within the buffer");

  // Ensure physical lines are populated
  SourceBuffer_populatePhysicalLines(sb);

  size_t count = SourceBuffer_getPhysicalLineCount(sb);
  size_t i = prevIndex;
  while (i < count && loc >= (SMLoc)sb->physicalLines.data[i])
    ++i;
  return i - 1;
}

bool SourceBuffer_getLineInfoForLoc(SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  // Mark the info as invalid initially.
  memset(info, 0, sizeof(SourceBufferLineInfo));

  if (!SourceBuffer_isValidLocation(sb, loc))
    return false;

  // Ensure physical lines are populated
  SourceBuffer_populatePhysicalLines(sb);

  // Find the first line start > loc using Algo_upperBound
  const void *upperBound = Algo_upperBound(
      sb->physicalLines.data,
      sb->physicalLines.size,
      sizeof(char *),
      &loc,
      SourceBuffer_compareLocationToLine,
      NULL);

  // Calculate the index from the pointer
  size_t index = ((const char **)upperBound - (const char **)sb->physicalLines.data);

  info->loc = loc;
  // The line containing loc is at index - 1
  info->physicalLineNo = index - 1;
  info->lineContents = SourceBuffer_getPhysicalLineContents(sb, info->physicalLineNo);
  info->physicalFileName = sb->filename;

  return true;
}

bool SourceBuffer_getLogicalLineInfo(SourceBuffer *sb, SourceBufferLineInfo *info) {
  assert(sb && info && "sb and info cannot be NULL");
  assert(info->loc && "info is not initialized");

  // Ensure physical lines are populated to validate physicalLine
  SourceBuffer_populatePhysicalLines(sb);

  assert(
      SourceBuffer_isValidLocation(sb, info->loc) &&
      "info->loc must be a valid location within the buffer");

  // Look for a logical line mapping
  const LogicalLineDescriptor *desc = SourceBuffer_findLogicalLineDescriptor(sb, info->loc);

  if (desc != NULL) {
    // Apply the mapping
    info->logicalFileName = desc->filename;
    size_t offset = info->physicalLineNo - desc->physicalLineNo;
    info->logicalLineNo = desc->logicalLineNo + offset;
    return true;
  } else {
    // Default to physical line + 1 and buffer filename
    info->logicalFileName = sb->filename;
    info->logicalLineNo = info->physicalLineNo + 1;
    return false;
  }
}

StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  // Ensure physical lines are populated
  SourceBuffer_populatePhysicalLines(sb);

  if (physicalLine >= sb->physicalLines.size)
    return StringRef_empty();

  const char *lineStart = *(const char **)SmallVoidVector_at(&sb->physicalLines, physicalLine);
  const char *lineEnd;

  if (physicalLine + 1 < sb->physicalLines.size) {
    // Not the last line - end is the character before the next line start
    const char *nextLineStart =
        *(const char **)SmallVoidVector_at(&sb->physicalLines, physicalLine + 1);
    lineEnd = nextLineStart;
  } else {
    // Last line - end is the buffer end
    lineEnd = BufferZ_getEnd(&sb->buffer);
  }
  // Skip back over the newline character
  while (lineEnd > lineStart && (lineEnd[-1] == '\n' || lineEnd[-1] == '\r')) {
    lineEnd--;
  }

  return StringRef_fromData(lineStart, lineEnd - lineStart);
}
