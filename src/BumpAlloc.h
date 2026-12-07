#ifndef BUMPALLOC_H
#define BUMPALLOC_H

/// \file BumpAlloc.h
/// Bump pointer allocator with configurable segment sizes.
///
/// BumpAlloc provides fast memory allocation using a bump pointer strategy
/// within the current segment. It automatically manages segment growth and handles
/// large allocations separately to minimize fragmentation.

#include "VoidVector.h"

#include <stddef.h>

/// Bump pointer allocator with configurable segment management.
///
/// Allocates memory using a bump pointer strategy within the current segment.
/// Segments start at initialSegmentSize and double up to maxSegmentSize.
/// Large allocations (>= separateThreshold) that don't fit in the current segment get their own
/// segments; the current segment stays in use for later allocations.
/// No segment reuse - allocation only moves forward in the current segment.
/// Always has at least one allocated segment.
struct BumpAlloc {
  /// Vector of segment pointers for cleanup.
  VoidVector segments;
  /// Pointer to next available byte in current segment.
  char *current;
  /// Pointer to end of current segment.
  char *end;
  /// Size of the first segment allocated.
  size_t initialSegmentSize;
  /// Maximum size for regular segments.
  size_t maxSegmentSize;
  /// Threshold for separate allocation.
  size_t separateThreshold;
  /// Size of the current regular segment.
  size_t curSegmentSize;
};
typedef struct BumpAlloc BumpAlloc;

/// Initialize a BumpAlloc allocator.
///
/// \param alloc Pointer to the BumpAlloc structure to initialize
/// \param initialSegmentSize Size of the first segment
/// \param maxSegmentSize Maximum size for regular segments
/// \param separateThreshold Allocations >= this size get separate segments
void BumpAlloc_init(
    BumpAlloc *alloc,
    size_t initialSegmentSize,
    size_t maxSegmentSize,
    size_t separateThreshold);

/// Destroy a BumpAlloc allocator and free all segments.
///
/// \param alloc Pointer to the BumpAlloc structure to destroy
void BumpAlloc_done(BumpAlloc *alloc);

/// Slow path for allocation when current segment is full.
///
/// \param alloc Pointer to the BumpAlloc allocator
/// \param alignedSize Aligned size to allocate
/// \return Pointer to allocated memory, never NULL
void *BumpAlloc_allocSlow(BumpAlloc *alloc, size_t alignedSize);

/// Allocate memory with specified size.
///
/// All allocations are aligned to max_align_t.
///
/// \param alloc Pointer to the BumpAlloc allocator
/// \param size Number of bytes to allocate
/// \return Pointer to allocated memory, never NULL
static inline void *BumpAlloc_alloc(BumpAlloc *alloc, size_t size) {
  assert(alloc && "alloc cannot be NULL");
  assert(size > 0 && "size must be positive");

  // Round up allocation size to max_align_t alignment
  const size_t alignment = _Alignof(max_align_t);
  size_t alignedSize = (size + alignment - 1) & ~(alignment - 1);

  // Fast path: check if allocation fits in current segment
  if (alignedSize <= (size_t)(alloc->end - alloc->current)) {
    void *result = alloc->current;
    alloc->current += alignedSize;
    return result;
  }

  // Slow path: need new segment or separate allocation
  return BumpAlloc_allocSlow(alloc, alignedSize);
}

#endif
