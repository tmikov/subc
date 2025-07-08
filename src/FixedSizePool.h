#ifndef FIXEDSIZEPOOL_H
#define FIXEDSIZEPOOL_H

/// \file FixedSizePool.h
/// Fixed-size object pool with free list for efficient allocation and deallocation.
///
/// This module provides a pool allocator for fixed-size objects. Objects are allocated
/// from chunks and freed objects are maintained in a free list for reuse. The pool
/// never shrinks - allocated chunks are retained until the pool is destroyed.

#include <stddef.h>

/// Represents a chunk of memory containing fixed-size elements.
struct FixedSizePoolChunk {
  /// Pointer to the previous chunk in the linked list.
  struct FixedSizePoolChunk *prev;
  _Alignas(max_align_t) char data[];
};
typedef struct FixedSizePoolChunk FixedSizePoolChunk;

/// Fixed-size object pool with free list.
struct FixedSizePool {
  /// Size of each element in bytes (adjusted for alignment).
  size_t elementSize;
  /// Number of elements per chunk.
  size_t chunkSize;
  /// Head of the chunk list.
  FixedSizePoolChunk *lastChunk;
  /// Current chunk being allocated from.
  FixedSizePoolChunk *currentChunk;
  /// Number of elements allocated in the current chunk.
  size_t currentLevel;
  /// Head of the free list (points to freed elements).
  void *freeList;
};
typedef struct FixedSizePool FixedSizePool;

/// Initialize a fixed-size pool.
///
/// The elementSize will be adjusted to ensure it can hold a pointer (for the free list)
/// and is properly aligned.
///
/// \param pool the pool to initialize
/// \param elementSize size of each element in bytes
/// \param chunkSize number of elements per chunk
void FixedSizePool_init(FixedSizePool *pool, size_t elementSize, size_t chunkSize);

/// Finalize a fixed-size pool and free all allocated chunks.
///
/// \param pool the pool to finalize
void FixedSizePool_done(FixedSizePool *pool);

/// Allocate an element from the pool.
///
/// First checks the free list. If empty, allocates from the current chunk.
/// If the current chunk is full, allocates a new chunk.
///
/// \param pool the pool to allocate from
/// \return pointer to the allocated element (never fails)
void *FixedSizePool_alloc(FixedSizePool *pool);

/// Allocate a zero-initialized element from the pool.
///
/// Same as FixedSizePool_alloc but zeros out the memory.
///
/// \param pool the pool to allocate from
/// \return pointer to the allocated and zeroed element (never fails)
void *FixedSizePool_zalloc(FixedSizePool *pool);

/// Free an element back to the pool.
///
/// Adds the element to the free list for later reuse.
///
/// \param pool the pool that owns the element
/// \param elem the element to free
void FixedSizePool_free(FixedSizePool *pool, void *elem);

#endif // FIXEDSIZEPOOL_H
