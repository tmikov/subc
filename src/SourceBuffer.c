/// \file SourceBuffer.c
/// Implementation of source buffer with line tracking and #line directive support.

#include "SourceBuffer.h"

#include "Algo.h"
#include "CompilerSupport.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Number of lines up to which SourceBuffer_getPhysicalLineNumber() uses a linear search.
#define LINEAR_SEARCH_MAX_LINES 16

/// SourceBuffer_getPhysicalLineNumberAfter() searches linearly from the previous location when the
/// distance in bytes is less than this; otherwise it does a full search.
#define NEARBY_SEARCH_MAX_DISTANCE 4096

/// The expansion data of an expansion buffer.
struct SourceExpansionData {
  /// The SourceExpansionLine of each physical line that has an expansion, indexed by line number.
  VarSizeVector lines;
  /// The SourceOriginEntry list of the whole buffer, in address order.
  VarSizeVector entries;
  /// For each element of \c lines, the uint32_t (uintptr_t)invocationEnd -
  /// (uintptr_t)invocationLoc, or END_IN_SIDE_TABLE if that does not fit below it.
  VarSizeVector endDeltas;
  /// The SourceFarEnd of each line whose element of \c endDeltas is END_IN_SIDE_TABLE, in line
  /// order.
  VarSizeVector farEnds;
};

/// What is recorded for one physical line that is an expansion.
typedef struct SourceExpansionLine {
  /// The macro that was expanded (borrowed).
  UniqString *macroName;
  /// The start of the macro name token of the invocation.
  SMLoc invocationLoc;
} SourceExpansionLine;

/// The invocation end of a line that does not fit in SourceExpansionData::endDeltas.
typedef struct SourceFarEnd {
  /// The physical line number.
  uint32_t line;
  /// The invocation end.
  SMLoc end;
} SourceFarEnd;

/// The value of SourceExpansionData::endDeltas that sends the lookup to the side table.
#define END_IN_SIDE_TABLE ((uint32_t)0xFFFFFFFFu)

/// An origin entry: see SourceBuffer_addOriginEntry(). It takes 16 bytes.
typedef struct SourceOriginEntry {
  /// The offset of the start of the entry in the buffer.
  uint32_t start;
  /// The length of the mapping in the low 31 bits, and in the top bit whether the tokens are
  /// argument tokens.
  uint32_t lengthAndFlag;
  /// The location that \c start maps to.
  SMLoc origin;
} SourceOriginEntry;

/// The bit of SourceOriginEntry::lengthAndFlag that is set for argument tokens.
#define ORIGIN_ARGUMENT_FLAG ((uint32_t)0x80000000u)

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

/// Less-than comparator for Algo_upperBound() over the origin entries.
///
/// \param offsetPtr Pointer to the buffer offset (uint32_t) being searched for
/// \param entryPtr Pointer to a SourceOriginEntry
/// \param context Unused
/// \return true if the offset is before the entry's start
static bool compareOffsetToEntry(const void *offsetPtr, const void *entryPtr, void *context) {
  (void)context;
  return *(const uint32_t *)offsetPtr < ((const SourceOriginEntry *)entryPtr)->start;
}

/// Less-than comparator for Algo_lowerBound() over the side table of invocation ends.
///
/// \param entryPtr Pointer to a SourceFarEnd
/// \param linePtr Pointer to the line number (uint32_t) being searched for
/// \param context Unused
/// \return true if the entry's line is before the line searched for
static bool compareFarEndToLine(const void *entryPtr, const void *linePtr, void *context) {
  (void)context;
  return ((const SourceFarEnd *)entryPtr)->line < *(const uint32_t *)linePtr;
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
  sb->expansions_ = NULL;
  sb->operatorLocs_ = NULL;
  sb->includeLoc_ = NULL;
  sb->isSystemHeader_ = false;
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
  dest->expansions_ = src->expansions_;
  dest->operatorLocs_ = src->operatorLocs_;
  dest->includeLoc_ = src->includeLoc_;
  dest->isSystemHeader_ = src->isSystemHeader_;

  // The vectors of src are already empty; clear the rest.
  src->filename = NULL;
  src->baseBuffer_ = NULL;
  src->baseLocation_ = NULL;
  src->expansions_ = NULL;
  src->operatorLocs_ = NULL;
  src->includeLoc_ = NULL;
  src->isSystemHeader_ = false;
}

void SourceBuffer_done(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");

  BufferZ_done(&sb->buffer);
  SmallVoidVector_done(&sb->physicalLines_);
  VarSizeVector_done(&sb->logicalLineDescriptors_);
  if (sb->expansions_) {
    VarSizeVector_done(&sb->expansions_->lines);
    VarSizeVector_done(&sb->expansions_->entries);
    VarSizeVector_done(&sb->expansions_->endDeltas);
    VarSizeVector_done(&sb->expansions_->farEnds);
    free(sb->expansions_);
    sb->expansions_ = NULL;
  }
  if (sb->operatorLocs_) {
    VarSizeVector_done(sb->operatorLocs_);
    free(sb->operatorLocs_);
    sb->operatorLocs_ = NULL;
  }
  sb->baseBuffer_ = NULL;
  sb->baseLocation_ = NULL;
  sb->includeLoc_ = NULL;
  sb->isSystemHeader_ = false;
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

void SourceBuffer_shrinkToFit(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  SmallVoidVector_shrinkToFit(&sb->physicalLines_);
  if (sb->expansions_) {
    VarSizeVector_shrinkToFit(&sb->expansions_->lines);
    VarSizeVector_shrinkToFit(&sb->expansions_->entries);
    VarSizeVector_shrinkToFit(&sb->expansions_->endDeltas);
    VarSizeVector_shrinkToFit(&sb->expansions_->farEnds);
  }
  if (sb->operatorLocs_)
    VarSizeVector_shrinkToFit(sb->operatorLocs_);
}

void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(
      (filename != NULL || sb->filename == NULL) &&
      "filename can be NULL only in a buffer without a name");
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

void SourceBuffer_enableExpansions(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(sb->expansions_ == NULL && "the buffer already has expansion data");
  assert(
      (size_t)(BufferZ_getEnd(&sb->buffer) - BufferZ_getStart(&sb->buffer)) <=
          SOURCEBUFFER_MAX_EXPANSION_SIZE &&
      "the buffer is too large for an expansion buffer");

  sb->expansions_ = xmalloc(sizeof(*sb->expansions_));
  VarSizeVector_init(&sb->expansions_->lines, sizeof(SourceExpansionLine));
  VarSizeVector_init(&sb->expansions_->entries, sizeof(SourceOriginEntry));
  VarSizeVector_init(&sb->expansions_->endDeltas, sizeof(uint32_t));
  VarSizeVector_init(&sb->expansions_->farEnds, sizeof(SourceFarEnd));
}

void SourceBuffer_addExpansion(
    SourceBuffer *sb,
    UniqString *macroName,
    SMLoc invocationLoc,
    SMLoc invocationEnd) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(sb->expansions_ != NULL && "the buffer has no expansion data");
  assert(macroName != NULL && "macroName cannot be NULL");
  assert(invocationEnd != NULL && "invocationEnd cannot be NULL");
  SourceExpansionData *data = sb->expansions_;
  assert(data->lines.size < sb->physicalLines_.size && "every line already has an expansion");

  // Compute on integers: the two locations may be in different buffers. An end before the
  // invocation wraps around to a large difference.
  uintptr_t delta = (uintptr_t)invocationEnd - (uintptr_t)invocationLoc;
  if (LIKELY(delta < END_IN_SIDE_TABLE)) {
    *(uint32_t *)VarSizeVector_pushBack(&data->endDeltas) = (uint32_t)delta;
  } else {
    *(uint32_t *)VarSizeVector_pushBack(&data->endDeltas) = END_IN_SIDE_TABLE;
    // The buffer is at most SOURCEBUFFER_MAX_EXPANSION_SIZE bytes, so a line number fits.
    *(SourceFarEnd *)VarSizeVector_pushBack(&data->farEnds) =
        (SourceFarEnd){.line = (uint32_t)data->lines.size, .end = invocationEnd};
  }

  SourceExpansionLine *line = VarSizeVector_pushBack(&data->lines);
  line->macroName = macroName;
  line->invocationLoc = invocationLoc;
}

void SourceBuffer_addOriginEntry(
    SourceBuffer *sb,
    SMLoc start,
    size_t length,
    SMLoc origin,
    bool isArgument) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(
      sb->expansions_ != NULL && sb->expansions_->lines.size > 0 &&
      "the buffer has no expansion to add an entry to");
  assert(length <= SOURCEBUFFER_MAX_EXPANSION_SIZE && "the length is too large");
  assert(
      SourceBuffer_getPhysicalLineNumber(sb, start) == sb->expansions_->lines.size - 1 &&
      "the entry must be in the line of the last expansion");

  VarSizeVector *entries = &sb->expansions_->entries;
  uint32_t offset = (uint32_t)((uintptr_t)start - (uintptr_t)BufferZ_getStart(&sb->buffer));
  assert(
      (entries->size == 0 ||
       offset > ((const SourceOriginEntry *)VarSizeVector_back(entries))->start) &&
      "the entry must start after the previous entry");

  SourceOriginEntry *entry = VarSizeVector_pushBack(entries);
  entry->start = offset;
  entry->lengthAndFlag = (uint32_t)length | (isArgument ? ORIGIN_ARGUMENT_FLAG : 0);
  entry->origin = origin;
}

size_t SourceBuffer_getOriginEntryCount(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->expansions_ ? sb->expansions_->entries.size : 0;
}

bool SourceBuffer_getExpansionInfo(const SourceBuffer *sb, SMLoc loc, SourceExpansionInfo *info) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(info != NULL && "info cannot be NULL");

  SourceExpansionData *data = sb->expansions_;
  if (!data || !SourceBuffer_isValidLocation(sb, loc))
    return false;

  size_t lineNo = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (lineNo >= data->lines.size)
    return false;

  // Compute on integers: loc may be at the end of the buffer, and origins are in other buffers.
  uintptr_t bufferStart = (uintptr_t)BufferZ_getStart(&sb->buffer);
  uint32_t offset = (uint32_t)((uintptr_t)loc - bufferStart);
  const SourceOriginEntry *upper = Algo_upperBound(
      data->entries.data,
      data->entries.size,
      sizeof(SourceOriginEntry),
      &offset,
      compareOffsetToEntry,
      NULL);
  if (upper == data->entries.data)
    return false;
  const SourceOriginEntry *entry = upper - 1;

  // The entry must belong to the line of loc: the line may have none before loc.
  if ((uintptr_t)entry->start + bufferStart <
      (uintptr_t)SourceBuffer_getPhysicalLineStart(sb, lineNo))
    return false;

  uint32_t k = offset - entry->start;
  uint32_t length = entry->lengthAndFlag & ~ORIGIN_ARGUMENT_FLAG;
  if (k > length)
    k = length;

  // The line ends at its new-line: the one before the next line, or the last byte of the buffer.
  SMLoc lineEnd = lineNo + 1 < sb->physicalLines_.size
      ? SourceBuffer_getPhysicalLineStart(sb, lineNo + 1) - 1
      : BufferZ_getEnd(&sb->buffer);
  if (lineNo + 1 == sb->physicalLines_.size && lineEnd[-1] == '\n')
    --lineEnd;

  const SourceExpansionLine *line = (const SourceExpansionLine *)data->lines.data + lineNo;
  info->line.start = SourceBuffer_getPhysicalLineStart(sb, lineNo);
  info->line.end = lineEnd;
  info->macroName = line->macroName;
  info->invocationLoc = line->invocationLoc;
  info->originLoc = (SMLoc)((uintptr_t)entry->origin + k);
  info->isArgument = (entry->lengthAndFlag & ORIGIN_ARGUMENT_FLAG) != 0;
  return true;
}

SMLoc SourceBuffer_getExpansionEnd(const SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");
  SourceExpansionData *data = sb->expansions_;
  if (!data)
    return NULL;
  size_t lineNo = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (lineNo >= data->lines.size)
    return NULL;

  uint32_t delta = ((const uint32_t *)data->endDeltas.data)[lineNo];
  if (delta != END_IN_SIDE_TABLE) {
    const SourceExpansionLine *line = (const SourceExpansionLine *)data->lines.data + lineNo;
    return (SMLoc)((uintptr_t)line->invocationLoc + delta);
  }
  uint32_t key = (uint32_t)lineNo;
  const SourceFarEnd *farEnd = Algo_lowerBound(
      data->farEnds.data,
      data->farEnds.size,
      sizeof(SourceFarEnd),
      &key,
      compareFarEndToLine,
      NULL);
  assert(
      farEnd != (const SourceFarEnd *)data->farEnds.data + data->farEnds.size &&
      farEnd->line == key && "a line whose end is in the side table must have an entry there");
  return farEnd->end;
}

void SourceBuffer_addOperatorLoc(SourceBuffer *sb, SMLoc operatorLoc) {
  assert(sb != NULL && "sb cannot be NULL");
  if (!sb->operatorLocs_) {
    sb->operatorLocs_ = xmalloc(sizeof(*sb->operatorLocs_));
    VarSizeVector_init(sb->operatorLocs_, sizeof(SMLoc));
  }
  assert(
      sb->operatorLocs_->size < sb->physicalLines_.size &&
      "every line already has an operator location");
  *(SMLoc *)VarSizeVector_pushBack(sb->operatorLocs_) = operatorLoc;
}

SMLoc SourceBuffer_getOperatorLoc(const SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");
  if (!sb->operatorLocs_)
    return NULL;
  size_t lineNo = SourceBuffer_getPhysicalLineNumber(sb, loc);
  if (lineNo >= sb->operatorLocs_->size)
    return NULL;
  return ((const SMLoc *)sb->operatorLocs_->data)[lineNo];
}
