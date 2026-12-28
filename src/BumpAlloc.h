#ifndef BUMPALLOC_H
#define BUMPALLOC_H

/// \file BumpAlloc.h
/// Bump pointer allocator with configurable segment sizes.
///
/// BumpAlloc provides fast memory allocation using a bump pointer strategy
/// within the current segment. It automatically manages segment growth and handles
/// large allocations separately to minimize fragmentation. Individual allocations
/// cannot be freed; all memory is given back at once, by BumpAlloc_reset() to be allocated again,
/// or by BumpAlloc_done().

#include "VoidVector.h"

#include <assert.h>
#include <stddef.h>

/// Bump pointer allocator with configurable segment management.
///
/// Allocates memory using a bump pointer strategy within the current segment.
/// Segments start at the initial segment size and double up to maxSegmentSize_. When the doubled
/// size is still too small for the allocation that needs the new segment, the segment is sized to
/// that (aligned) allocation instead, and later segments double from there.
/// Large allocations (>= separateThreshold_) that don't fit in the current segment get their own
/// segments; the current segment stays in use for later allocations.
/// Until BumpAlloc_reset(), allocation only moves forward: no segment is used again.
/// An initialized allocator always has at least one allocated segment.
///
/// All fields are private.
struct BumpAlloc {
  /// Vector of segment pointers for cleanup.
  VoidVector segments_;
  /// Pointer to next available byte in current segment.
  char *current_;
  /// Pointer to end of current segment.
  char *end_;
  /// Maximum size for regular segments.
  size_t maxSegmentSize_;
  /// Threshold for separate allocation.
  size_t separateThreshold_;
  /// Size of the current regular segment.
  size_t curSegmentSize_;
  /// Size of the first segment, segments_[0], which BumpAlloc_reset() goes back to.
  size_t firstSegmentSize_;
};
typedef struct BumpAlloc BumpAlloc;

/// Initialize a BumpAlloc allocator and allocate its first segment.
///
/// The sizes must satisfy 0 < initialSegmentSize <= maxSegmentSize and
/// 0 < separateThreshold <= maxSegmentSize, so that every allocation larger than
/// maxSegmentSize is allocated separately and no regular segment exceeds it.
///
/// \param alloc Pointer to the BumpAlloc structure to initialize, must not be NULL
/// \param initialSegmentSize Size of the first segment
/// \param maxSegmentSize Maximum size for regular segments
/// \param separateThreshold Allocations >= this size (after alignment) that don't fit in the
///   current segment get separate segments
void BumpAlloc_init(
    BumpAlloc *alloc,
    size_t initialSegmentSize,
    size_t maxSegmentSize,
    size_t separateThreshold);

/// Destroy a BumpAlloc allocator and free all segments.
///
/// All pointers returned by the allocator become invalid. The allocator is left empty, so
/// calling BumpAlloc_done() again is harmless; it must not be used for allocation until it is
/// initialized again.
///
/// \param alloc Pointer to the BumpAlloc structure to destroy, must not be NULL
void BumpAlloc_done(BumpAlloc *alloc);

/// Give back everything allocated since BumpAlloc_init(), keeping the first segment for what comes
/// next. In a build with assertions the memory kept is overwritten; under AddressSanitizer it is
/// freed and allocated anew, so that a use of it is found.
///
/// All pointers returned by the allocator become invalid. The cost is that of the segments after
/// the first one; without them, and without assertions or a sanitizer, it is constant.
///
/// \param alloc Pointer to the BumpAlloc allocator, must not be NULL
void BumpAlloc_reset(BumpAlloc *alloc);

/// Slow path for allocation when the allocation does not fit in the current segment. Internal to
/// BumpAlloc_alloc().
///
/// \param alloc Pointer to the BumpAlloc allocator, must not be NULL
/// \param alignedSize Size to allocate, a positive multiple of _Alignof(max_align_t)
/// \return Pointer to allocated memory, never NULL
void *BumpAlloc_allocSlow(BumpAlloc *alloc, size_t alignedSize);

/// Allocate memory with specified size.
///
/// All allocations are aligned to max_align_t. The memory is uninitialized and stays valid
/// until BumpAlloc_reset() or BumpAlloc_done().
///
/// \param alloc Pointer to the BumpAlloc allocator, must not be NULL
/// \param size Number of bytes to allocate, must be greater than 0 and must not overflow when
///   rounded up to _Alignof(max_align_t)
/// \return Pointer to allocated memory, never NULL
static inline void *BumpAlloc_alloc(BumpAlloc *alloc, size_t size) {
  assert(alloc && "alloc must not be NULL");
  assert(alloc->current_ && "alloc is not initialized");
  assert(size > 0 && "size must be positive");

  // Round up allocation size to max_align_t alignment
  const size_t alignment = _Alignof(max_align_t);
  assert(size <= (size_t)-1 - (alignment - 1) && "size is too large");
  size_t alignedSize = (size + alignment - 1) & ~(alignment - 1);

  // Fast path: check if allocation fits in current segment
  if (alignedSize <= (size_t)(alloc->end_ - alloc->current_)) {
    void *result = alloc->current_;
    alloc->current_ += alignedSize;
    return result;
  }

  // Slow path: need new segment or separate allocation
  return BumpAlloc_allocSlow(alloc, alignedSize);
}

#endif // BUMPALLOC_H
