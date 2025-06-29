/// \file BumpAlloc.c
/// Implementation of bump pointer allocator.

#include "BumpAlloc.h"

#include "xmalloc.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

void BumpAlloc_init(
    BumpAlloc *alloc,
    size_t initialSegmentSize,
    size_t maxSegmentSize,
    size_t separateThreshold) {
  assert(alloc && "alloc cannot be NULL");
  assert(initialSegmentSize > 0 && "initialSegmentSize must be positive");
  assert(maxSegmentSize >= initialSegmentSize && "maxSegmentSize must be >= initialSegmentSize");
  assert(separateThreshold > 0 && "separateThreshold must be positive");

  VoidVector_init(&alloc->segments);
  alloc->initialSegmentSize = initialSegmentSize;
  alloc->maxSegmentSize = maxSegmentSize;
  alloc->separateThreshold = separateThreshold;
  alloc->curSegmentSize = initialSegmentSize;

  // Always allocate the first segment
  void *segment = xmalloc(initialSegmentSize);
  VoidVector_pushBack(&alloc->segments, segment);
  alloc->current = (char *)segment;
  alloc->end = alloc->current + initialSegmentSize;
}

void BumpAlloc_done(BumpAlloc *alloc) {
  if (!alloc) {
    return;
  }

  for (size_t i = 0; i < alloc->segments.size; ++i) {
    void *segment = *VoidVector_at(&alloc->segments, i);
    free(segment);
  }
  VoidVector_done(&alloc->segments);
}

void *BumpAlloc_allocSlow(BumpAlloc *alloc, size_t alignedSize) {
  // Handle large allocations separately
  if (alignedSize >= alloc->separateThreshold) {
    // Note that this doesn't touch the current segment, so future allocations can still use it.
    void *segment = xmalloc(alignedSize);
    VoidVector_pushBack(&alloc->segments, segment);
    return segment;
  }

  // Need a new segment - double the current size up to max
  size_t newSegmentSize = alloc->curSegmentSize * 2;
  if (newSegmentSize > alloc->maxSegmentSize) {
    newSegmentSize = alloc->maxSegmentSize;
  }

  // Ensure the segment is large enough for this allocation
  if (newSegmentSize < alignedSize) {
    newSegmentSize = alignedSize;
  }

  void *segment = xmalloc(newSegmentSize);
  VoidVector_pushBack(&alloc->segments, segment);

  // Update segment pointers and size
  alloc->current = (char *)segment;
  alloc->end = alloc->current + newSegmentSize;
  alloc->curSegmentSize = newSegmentSize;

  // Allocate from the new segment
  void *result = alloc->current;
  alloc->current += alignedSize;
  return result;
}
