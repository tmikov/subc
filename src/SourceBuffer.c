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
static void SourceBuffer_populatePhysicalLines(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(!sb->physicalLinesPopulated && "lines already populated");

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  // First line always starts at buffer beginning
  VoidVector_pushBack(&sb->physicalLines, (void *)start);

  // Scan for newlines and add pointers to characters after each '\n'
  for (const char *p = start; p < end; p++) {
    if (*p == '\n' && p + 1 < end) {
      VoidVector_pushBack(&sb->physicalLines, (void *)(p + 1));
    }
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
/// \param sb The SourceBuffer
/// \param loc Location to validate
/// \return true if location is valid and within buffer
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
    const char *start,
    const char *end,
    BufferZDestructor customDestroy,
    void *context,
    VoidVector *linePointers) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(start != NULL && "start cannot be NULL");
  assert(end != NULL && "end cannot be NULL");

  // Initialize the embedded BufferZ
  BufferZ_init(&sb->buffer, start, end, customDestroy, context);
  VarSizeVector_init(&sb->logicalLineDescriptors, sizeof(LogicalLineDescriptor));

  if (linePointers != NULL) {
    // Take ownership of pre-existing line pointers
    sb->physicalLines = *linePointers;
    sb->physicalLinesPopulated = true;
  } else {
    // Initialize empty vector for lazy population
    VoidVector_init(&sb->physicalLines);
    sb->physicalLinesPopulated = false;
  }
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

  LogicalLineDescriptor desc = {
      .physicalLine = physicalLine, .logicalLine = logicalLine, .filename = filename};

  // Verify that mappings are added in increasing order
  if (sb->logicalLineDescriptors.size > 0) {
    const LogicalLineDescriptor *lastDesc =
        (const LogicalLineDescriptor *)VarSizeVector_back(&sb->logicalLineDescriptors);
    assert(
        physicalLine >= lastDesc->physicalLine &&
        "logical line mappings must be added in increasing physical line order");
  }

  VarSizeVector_pushBack(&sb->logicalLineDescriptors, &desc);
}

size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc)) {
    return SIZE_MAX;
  }

  // Ensure physical lines are populated
  if (!sb->physicalLinesPopulated) {
    SourceBuffer_populatePhysicalLines(sb);
  }

  // Binary search through line start pointers
  size_t left = 0;
  size_t right = sb->physicalLines.size;

  while (left < right) {
    size_t mid = left + (right - left) / 2;
    const char *lineStart = *(const char **)VoidVector_at(&sb->physicalLines, mid);

    if (loc >= lineStart) {
      left = mid + 1;
    } else {
      right = mid;
    }
  }

  // left is now the index of the first line start > loc
  // So the line containing loc is at index left - 1
  if (left == 0) {
    // This shouldn't happen if loc is valid, but handle gracefully
    return SIZE_MAX;
  }

  return left - 1;
}

bool SourceBuffer_getLogicalLineInfo(
    SourceBuffer *sb,
    size_t physicalLine,
    size_t *outLogicalLine,
    const char **outFilename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(outLogicalLine != NULL && "outLogicalLine cannot be NULL");
  assert(outFilename != NULL && "outFilename cannot be NULL");

  // Ensure physical lines are populated to validate physicalLine
  if (!sb->physicalLinesPopulated) {
    SourceBuffer_populatePhysicalLines(sb);
  }

  if (physicalLine >= sb->physicalLines.size) {
    return false;
  }

  // Look for a logical line mapping
  const LogicalLineDescriptor *desc = SourceBuffer_findLogicalLineDescriptor(sb, physicalLine);

  if (desc != NULL) {
    // Apply the mapping
    size_t offset = physicalLine - desc->physicalLine;
    *outLogicalLine = desc->logicalLine + offset;
    *outFilename = desc->filename;
  } else {
    // Default to physical line + 1 and buffer filename
    *outLogicalLine = physicalLine + 1;
    *outFilename = BufferZ_getName(&sb->buffer);
  }

  return true;
}

bool SourceBuffer_getLogicalLineInfoForLoc(
    SourceBuffer *sb,
    SMLoc loc,
    size_t *outLogicalLine,
    const char **outFilename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(outLogicalLine != NULL && "outLogicalLine cannot be NULL");
  assert(outFilename != NULL && "outFilename cannot be NULL");

  size_t physicalLine = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (physicalLine == SIZE_MAX) {
    return false;
  }

  return SourceBuffer_getLogicalLineInfo(sb, physicalLine, outLogicalLine, outFilename);
}

StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine) {
  assert(sb != NULL && "sb cannot be NULL");

  // Ensure physical lines are populated
  if (!sb->physicalLinesPopulated) {
    SourceBuffer_populatePhysicalLines(sb);
  }

  if (physicalLine >= sb->physicalLines.size) {
    return StringRef_empty();
  }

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
  if (lineEnd > lineStart && (lineEnd[-1] == '\n' || lineEnd[-1] == '\r')) {
    lineEnd--;
  }

  return StringRef_fromData(lineStart, lineEnd - lineStart);
}

StringRef SourceBuffer_getLineContentsForLoc(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  size_t physicalLine = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (physicalLine == SIZE_MAX) {
    return StringRef_empty();
  }

  return SourceBuffer_getPhysicalLineContents(sb, physicalLine);
}

size_t SourceBuffer_getColumnNumber(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (!SourceBuffer_isValidLocation(sb, loc)) {
    return SIZE_MAX;
  }

  size_t physicalLine = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (physicalLine == SIZE_MAX) {
    return SIZE_MAX;
  }

  const char *lineStart = *(const char **)VoidVector_at(&sb->physicalLines, physicalLine);
  return loc - lineStart;
}
