/// \file FixedSizePool.c
/// Implementation of fixed-size object pool.

#include "FixedSizePool.h"

#include "CompilerSupport.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct FixedSizePoolChunk {
  /// Pointer to the previous (older) chunk in the linked list.
  struct FixedSizePoolChunk *prev;
  /// Storage for the elements of the chunk.
  _Alignas(max_align_t) char data[];
};

/// Allocate a new chunk for the pool.
///
/// \param prev the chunk to link the new one to, the pool's current lastChunk_ (may be NULL)
/// \param elementSize the pool's adjusted element size in bytes
/// \param elementsPerChunk number of elements the chunk holds
/// \return the new chunk (never NULL), with its elements uninitialized
static FixedSizePoolChunk *
allocateChunk(FixedSizePoolChunk *prev, size_t elementSize, size_t elementsPerChunk) {
  FixedSizePoolChunk *chunk = xmalloc(sizeof(FixedSizePoolChunk) + elementSize * elementsPerChunk);
  chunk->prev = prev;
  return chunk;
}

/// Get an element at the given index within a chunk.
///
/// \param chunk the chunk containing the element
/// \param elementSize the pool's adjusted element size in bytes
/// \param index index of the element, less than the pool's elementsPerChunk_
/// \return pointer to the element
static inline void *getChunkElement(FixedSizePoolChunk *chunk, size_t elementSize, size_t index) {
  return chunk->data + index * elementSize;
}

void FixedSizePool_init(FixedSizePool *pool, size_t elementSize, size_t elementsPerChunk) {
  assert(pool && "pool must not be NULL");
  assert(elementSize > 0 && "elementSize must be positive");
  assert(elementsPerChunk > 0 && "elementsPerChunk must be positive");

  if (elementSize < sizeof(void *)) {
    // Ensure element size can hold a pointer for the free list.
    // Note that it isn't guaranteed that _Alignof(max_align_t) is larger than sizeof(void *).
    elementSize = sizeof(void *);
  }

  // Round up to the alignment (not the size) of max_align_t. On x86-64 sizeof(max_align_t) is 32
  // while its alignment, which is also all that malloc() guarantees, is 16.
  const size_t alignment = _Alignof(max_align_t);
  assert(elementSize <= SIZE_MAX - (alignment - 1) && "elementSize is too large");
  elementSize = (elementSize + alignment - 1) & ~(alignment - 1);
  assert(
      elementsPerChunk <= (SIZE_MAX - sizeof(FixedSizePoolChunk)) / elementSize &&
      "chunk size overflows size_t");

  pool->elementSize_ = elementSize;
  pool->elementsPerChunk_ = elementsPerChunk;
  pool->lastChunk_ = NULL;
  pool->lastChunkUsed_ = elementsPerChunk;
  pool->freeList_ = NULL;
}

void FixedSizePool_done(FixedSizePool *pool) {
  assert(pool && "pool must not be NULL");

  // Free all chunks
  FixedSizePoolChunk *chunk = pool->lastChunk_;
  while (chunk) {
    FixedSizePoolChunk *prev = chunk->prev;
    free(chunk);
    chunk = prev;
  }

  // Clear the pool state
  pool->lastChunk_ = NULL;
  pool->lastChunkUsed_ = pool->elementsPerChunk_;
  pool->freeList_ = NULL;
}

void *FixedSizePool_alloc(FixedSizePool *pool) {
  assert(pool && "pool must not be NULL");

  // First check the free list
  if (pool->freeList_) {
    void *elem = pool->freeList_;
    pool->freeList_ = *(void **)elem;
    return elem;
  }

  if (LIKELY(pool->lastChunkUsed_ < pool->elementsPerChunk_))
    return getChunkElement(pool->lastChunk_, pool->elementSize_, pool->lastChunkUsed_++);

  // Current chunk is full or doesn't exist. Allocate a new one, add it to the chunk list and
  // make it current.
  pool->lastChunk_ = allocateChunk(pool->lastChunk_, pool->elementSize_, pool->elementsPerChunk_);
  pool->lastChunkUsed_ = 0;

  // Allocate from current chunk
  return getChunkElement(pool->lastChunk_, pool->elementSize_, pool->lastChunkUsed_++);
}

void *FixedSizePool_zalloc(FixedSizePool *pool) {
  void *elem = FixedSizePool_alloc(pool);
  memset(elem, 0, pool->elementSize_);
  return elem;
}

void FixedSizePool_free(FixedSizePool *pool, void *elem) {
  assert(pool && "pool must not be NULL");
  assert(elem && "elem must not be NULL");

  // Add to free list
  *(void **)elem = pool->freeList_;
  pool->freeList_ = elem;
}
