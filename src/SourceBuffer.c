/// \file SourceBuffer.c
/// Implementation of source buffer with line tracking and #line directive support.

#include "SourceBuffer.h"

#include "Algo.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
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
  VoidVector_pushBack(&sb->physicalLines, (void *)start);

  // Scan for newlines and add pointers to characters after each '\n'
  for (const char *p = start; (p = memchr(p, '\n', end - p)) != NULL;) {
    ++p;
    if (p < end)
      VoidVector_pushBack(&sb->physicalLines, (void *)p);
  }

  sb->physicalLinesPopulated = true;
}

/// Comparison function for LogicalLineDescriptor binary search.
/// Compares a physical line number with a descriptor's physical line.
///
/// \param physicalLinePtr Pointer to size_t physical line number
/// \param descriptorPtr Pointer to LogicalLineDescriptor
/// \param context Unused context parameter
/// \return true if physicalLine < descriptor.physicalLine
static bool SourceBuffer_comparePhysicalLine(
    const void *physicalLinePtr,
    const void *descriptorPtr,
    void *context) {
  (void)context; // Unused

  size_t physicalLine = *(const size_t *)physicalLinePtr;
  const LogicalLineDescriptor *desc = (const LogicalLineDescriptor *)descriptorPtr;

  return physicalLine < desc->physicalLine;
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
    size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  if (sb->logicalLineDescriptors.size == 0) {
    return NULL;
  }

  // Find the first descriptor with physicalLine > target
  const void *upperBound = Algo_upperBound(
      sb->logicalLineDescriptors.data,
      sb->logicalLineDescriptors.size,
      sb->logicalLineDescriptors.elementWidth,
      &physicalLine,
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

/// Validate that a location is within the buffer bounds.
///
/// Note: This accepts loc == end (pointing to null terminator) to support
/// half-open ranges where end is an exclusive boundary. This is necessary
/// for validating range endpoints even though the null terminator itself
/// is not part of the source content.
///
/// \param sb The SourceBuffer
/// \param loc Location to validate
/// \return true if location is in range [start, end] where end points to the null terminator
static bool SourceBuffer_isValidLocation(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (loc == NULL) {
    return false;
  }

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  return loc >= start && loc <= end;
}

void SourceBuffer_init(
    SourceBuffer *sb,
    BufferZ *source,
    VoidVector *linePointers,
    size_t firstPhysicalLine) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(source != NULL && "source cannot be NULL");

  // Copy the BufferZ structure (transferring ownership)
  BufferZ_moveInit(&sb->buffer, source);

  // Initialize other fields
  VarSizeVector_init(&sb->logicalLineDescriptors, sizeof(LogicalLineDescriptor));

  if (linePointers != NULL) {
    // Take ownership of pre-existing line pointers
    VoidVector_moveInit(&sb->physicalLines, linePointers);
    sb->physicalLinesPopulated = true;
  } else {
    // Initialize empty vector for lazy population
    VoidVector_init(&sb->physicalLines);
    sb->physicalLinesPopulated = false;
  }

  sb->firstPhysicalLine = firstPhysicalLine;
}

void SourceBuffer_done(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");

  BufferZ_done(&sb->buffer);
  VoidVector_done(&sb->physicalLines);
  VarSizeVector_done(&sb->logicalLineDescriptors);

  sb->physicalLinesPopulated = false;
}

void SourceBuffer_addLogicalLineMapping(
    SourceBuffer *sb,
    size_t physicalLine,
    size_t logicalLine,
    const char *filename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(filename != NULL && "filename cannot be NULL");
  assert(logicalLine > 0 && "logical line must be 1-based");

  // Ensure physical lines are populated to validate physicalLine
  SourceBuffer_populatePhysicalLines(sb);

  // Validate that the physical line is within bounds
  assert(
      physicalLine - sb->firstPhysicalLine < sb->physicalLines.size &&
      "physical line must be within the buffer");

  // Verify that mappings are added in increasing order
#ifndef NDEBUG
  if (sb->logicalLineDescriptors.size > 0) {
    const LogicalLineDescriptor *lastDesc =
        (const LogicalLineDescriptor *)VarSizeVector_back(&sb->logicalLineDescriptors);
    assert(
        physicalLine >= lastDesc->physicalLine &&
        "logical line mappings must be added in increasing physical line order");
  }
#endif

  *(LogicalLineDescriptor *)VarSizeVector_pushBack(&sb->logicalLineDescriptors) =
      (LogicalLineDescriptor){
          .physicalLine = physicalLine, .logicalLine = logicalLine, .filename = filename};
}

size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc)) {
    return SIZE_MAX;
  }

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

  // The line containing loc is at index - 1
  return index - 1 + sb->firstPhysicalLine;
}

bool SourceBuffer_getLineInfoForLoc(SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  // Mark the info as invalid initially.
  info->loc = NULL;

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
  info->physicalLineNo = index - 1 + sb->firstPhysicalLine;
  info->lineContents = SourceBuffer_getPhysicalLineContents(sb, info->physicalLineNo);
  info->physicalFileName = BufferZ_getName(&sb->buffer);

  return true;
}

void SourceBuffer_getLogicalLineInfo(SourceBuffer *sb, SourceBufferLineInfo *info) {
  assert(sb && info && "sb and info cannot be NULL");
  assert(info->loc && "info is not initialized");

  // Ensure physical lines are populated to validate physicalLine
  SourceBuffer_populatePhysicalLines(sb);

  assert(
      info->physicalLineNo - sb->firstPhysicalLine < sb->physicalLines.size &&
      "invalid physical line number");
  size_t physicalLine = info->physicalLineNo;

  // Look for a logical line mapping
  const LogicalLineDescriptor *desc = SourceBuffer_findLogicalLineDescriptor(sb, physicalLine);

  if (desc != NULL) {
    // Apply the mapping
    info->logicalFileName = desc->filename;
    size_t offset = physicalLine - desc->physicalLine;
    info->logicalLineNo = desc->logicalLine + offset;
  } else {
    // Default to physical line + 1 and buffer filename
    info->logicalFileName = BufferZ_getName(&sb->buffer);
    info->logicalLineNo = physicalLine + 1;
  }
}

StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  // Ensure physical lines are populated
  SourceBuffer_populatePhysicalLines(sb);

  physicalLine -= sb->firstPhysicalLine;
  if (physicalLine >= sb->physicalLines.size)
    return StringRef_empty();

  const char *lineStart = *(const char **)VoidVector_at(&sb->physicalLines, physicalLine);
  const char *lineEnd;

  if (physicalLine + 1 < sb->physicalLines.size) {
    // Not the last line - end is the character before the next line start
    const char *nextLineStart = *(const char **)VoidVector_at(&sb->physicalLines, physicalLine + 1);
    lineEnd = nextLineStart - 1;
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
