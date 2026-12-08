#ifndef FIXEDSIZEPOOL_H
#define FIXEDSIZEPOOL_H

/// \file FixedSizePool.h
/// Fixed-size object pool with free list for efficient allocation and deallocation.
///
/// This module provides a pool allocator for fixed-size objects. Objects are allocated
/// from chunks and freed objects are maintained in a free list for reuse. The pool
/// never shrinks - allocated chunks are retained until FixedSizePool_done() is called.

#include <stddef.h>

/// A chunk of memory containing fixed-size elements. Private to FixedSizePool.c.
typedef struct FixedSizePoolChunk FixedSizePoolChunk;

/// Fixed-size object pool with free list.
///
/// All fields are private.
struct FixedSizePool {
  /// Size of each element in bytes (adjusted for the free list and alignment).
  size_t elementSize_;
  /// Number of elements per chunk.
  size_t elementsPerChunk_;
  /// The most recently allocated chunk, which is the one elements are allocated from. It is the
  /// head of the list of all chunks, linked from newer to older. NULL if no chunk is allocated.
  FixedSizePoolChunk *lastChunk_;
  /// Number of elements already handed out from lastChunk_. Equal to elementsPerChunk_ when
  /// there is no chunk, so the next allocation allocates one.
  size_t lastChunkUsed_;
  /// Head of the free list (points to freed elements).
  void *freeList_;
};
typedef struct FixedSizePool FixedSizePool;

/// Initialize a fixed-size pool. No memory is allocated until the first allocation.
///
/// The elementSize will be adjusted to ensure it can hold a pointer (for the free list)
/// and is aligned to max_align_t.
///
/// \param pool the pool to initialize, must not be NULL
/// \param elementSize size of each element in bytes, must be greater than 0
/// \param elementsPerChunk number of elements per chunk, must be greater than 0. The size of a
///   chunk (adjusted element size times elementsPerChunk, plus a header) must fit in size_t.
void FixedSizePool_init(FixedSizePool *pool, size_t elementSize, size_t elementsPerChunk);

/// Free all allocated chunks, invalidating every element allocated from the pool.
///
/// The pool keeps its element size and number of elements per chunk and is left empty but
/// initialized: it can be allocated from again without calling FixedSizePool_init(), and calling
/// FixedSizePool_done() again is harmless.
///
/// \param pool the pool to finalize, must not be NULL
void FixedSizePool_done(FixedSizePool *pool);

/// Allocate an element from the pool.
///
/// First checks the free list. If empty, allocates from the current chunk.
/// If the current chunk is full, allocates a new chunk.
///
/// \param pool the pool to allocate from, must not be NULL
/// \return pointer to the uninitialized element, aligned to max_align_t (never NULL)
void *FixedSizePool_alloc(FixedSizePool *pool);

/// Allocate a zero-initialized element from the pool.
///
/// Same as FixedSizePool_alloc but zeros out the memory.
///
/// \param pool the pool to allocate from, must not be NULL
/// \return pointer to the allocated and zeroed element (never NULL)
void *FixedSizePool_zalloc(FixedSizePool *pool);

/// Free an element back to the pool.
///
/// Adds the element to the free list for later reuse.
///
/// \param pool the pool that owns the element, must not be NULL
/// \param elem the element to free, must not be NULL and must have been allocated from \p pool
///   and not freed since
void FixedSizePool_free(FixedSizePool *pool, void *elem);

#endif // FIXEDSIZEPOOL_H
