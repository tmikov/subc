/// \file BumpAlloc.c
/// Implementation of bump pointer allocator.

#include "BumpAlloc.h"

#include "CompilerSupport.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

void BumpAlloc_init(
    BumpAlloc *alloc,
    size_t initialSegmentSize,
    size_t maxSegmentSize,
    size_t separateThreshold) {
  assert(alloc && "alloc must not be NULL");
  assert(initialSegmentSize > 0 && "initialSegmentSize must be positive");
  assert(maxSegmentSize >= initialSegmentSize && "maxSegmentSize must be >= initialSegmentSize");
  assert(separateThreshold > 0 && "separateThreshold must be positive");
  assert(separateThreshold <= maxSegmentSize && "separateThreshold must be <= maxSegmentSize");

  VoidVector_init(&alloc->segments_);
  alloc->maxSegmentSize_ = maxSegmentSize;
  alloc->separateThreshold_ = separateThreshold;
  alloc->curSegmentSize_ = initialSegmentSize;
  alloc->firstSegmentSize_ = initialSegmentSize;

  // Always allocate the first segment
  void *segment = xmalloc(initialSegmentSize);
  VoidVector_pushBack(&alloc->segments_, segment);
  alloc->current_ = (char *)segment;
  alloc->end_ = alloc->current_ + initialSegmentSize;
}

void BumpAlloc_done(BumpAlloc *alloc) {
  assert(alloc && "alloc must not be NULL");

  for (size_t i = 0; i < alloc->segments_.size; ++i)
    free(*VoidVector_at(&alloc->segments_, i));
  VoidVector_done(&alloc->segments_);
  alloc->current_ = NULL;
  alloc->end_ = NULL;
  alloc->curSegmentSize_ = 0;
}

void BumpAlloc_reset(BumpAlloc *alloc) {
  assert(alloc && "alloc must not be NULL");
  assert(alloc->current_ && "alloc is not initialized");

  char *first = *VoidVector_at(&alloc->segments_, 0);
  size_t size = alloc->firstSegmentSize_;
  if (alloc->segments_.size == 1 && alloc->current_ == first)
    return;

  if (COMPILER_ADDRESS_SANITIZER) {
    // The new segment comes first, so that it is not the old one's memory.
    char *fresh = xmalloc(size);
    free(first);
    first = fresh;
    *VoidVector_at(&alloc->segments_, 0) = first;
  } else {
#ifndef NDEBUG
    // Of the first segment, what was allocated: all of it if a later one took its place.
    size_t used = alloc->end_ == first + size ? (size_t)(alloc->current_ - first) : size;
    memset(first, 0xDB, used);
#endif
  }
  while (alloc->segments_.size > 1)
    free(*VoidVector_popBack(&alloc->segments_));
  alloc->current_ = first;
  alloc->end_ = first + size;
  alloc->curSegmentSize_ = size;
}

void *BumpAlloc_allocSlow(BumpAlloc *alloc, size_t alignedSize) {
  assert(alloc && "alloc must not be NULL");
  assert(alignedSize > 0 && "alignedSize must be positive");
  assert(alignedSize % _Alignof(max_align_t) == 0 && "alignedSize must be a multiple of alignment");

  // Handle large allocations separately. Since separateThreshold_ <= maxSegmentSize_, this
  // includes every allocation that would not fit in a regular segment.
  if (alignedSize >= alloc->separateThreshold_) {
    // Note that this doesn't touch the current segment, so future allocations can still use it.
    void *segment = xmalloc(alignedSize);
    VoidVector_pushBack(&alloc->segments_, segment);
    return segment;
  }

  // Need a new segment - double the current size up to max
  size_t newSegmentSize = alloc->curSegmentSize_ > alloc->maxSegmentSize_ / 2
      ? alloc->maxSegmentSize_
      : alloc->curSegmentSize_ * 2;

  // Ensure the segment is large enough for this allocation. It still doesn't exceed the maximum,
  // because alignedSize < separateThreshold_ <= maxSegmentSize_.
  if (newSegmentSize < alignedSize)
    newSegmentSize = alignedSize;

  void *segment = xmalloc(newSegmentSize);
  VoidVector_pushBack(&alloc->segments_, segment);

  // Update segment pointers and size
  alloc->current_ = (char *)segment;
  alloc->end_ = alloc->current_ + newSegmentSize;
  alloc->curSegmentSize_ = newSegmentSize;

  // Allocate from the new segment
  void *result = alloc->current_;
  alloc->current_ += alignedSize;
  return result;
}
