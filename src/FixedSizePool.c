/// \file FixedSizePool.c
/// Implementation of fixed-size object pool.

#include "FixedSizePool.h"

#include "CompilerSupport.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Allocate a new chunk for the pool.
static FixedSizePoolChunk *allocateChunk(size_t elementSize, size_t chunkSize) {
  FixedSizePoolChunk *chunk = xmalloc(sizeof(FixedSizePoolChunk) + elementSize * chunkSize);
  chunk->prev = NULL;
  return chunk;
}

/// Get an element at the given index within a chunk.
static inline void *getChunkElement(FixedSizePoolChunk *chunk, size_t elementSize, size_t index) {
  return chunk->data + index * elementSize;
}

void FixedSizePool_init(FixedSizePool *pool, size_t elementSize, size_t chunkSize) {
  assert(pool && "pool must not be NULL");
  assert(elementSize > 0 && "elementSize must be positive");
  assert(chunkSize > 0 && "chunkSize must be positive");

  if (elementSize < sizeof(void *)) {
    // Ensure element size can hold a pointer for the free list.
    // Note that it isn't guaranteed that _Alignof(max_align_t) is larger than sizeof(void *).
    elementSize = sizeof(void *);
  }

  // Round up to the alignment (not the size) of max_align_t. On x86-64 sizeof(max_align_t) is 32
  // while its alignment, which is also all that malloc() guarantees, is 16.
  const size_t alignment = _Alignof(max_align_t);
  elementSize = (elementSize + alignment - 1) & ~(alignment - 1);

  pool->elementSize = elementSize;
  pool->chunkSize = chunkSize;
  pool->lastChunk = NULL;
  pool->currentChunk = NULL;
  pool->currentLevel = chunkSize;
  pool->freeList = NULL;
}

void FixedSizePool_done(FixedSizePool *pool) {
  assert(pool && "pool must not be NULL");

  // Free all chunks
  FixedSizePoolChunk *chunk = pool->lastChunk;
  while (chunk) {
    FixedSizePoolChunk *prev = chunk->prev;
    free(chunk);
    chunk = prev;
  }

  // Clear the pool state
  pool->lastChunk = NULL;
  pool->currentChunk = NULL;
  pool->currentLevel = pool->chunkSize;
  pool->freeList = NULL;
}

void *FixedSizePool_alloc(FixedSizePool *pool) {
  assert(pool && "pool must not be NULL");

  // First check the free list
  if (pool->freeList) {
    void *elem = pool->freeList;
    pool->freeList = *(void **)elem;
    return elem;
  }

  if (LIKELY(pool->currentLevel < pool->chunkSize))
    return getChunkElement(pool->currentChunk, pool->elementSize, pool->currentLevel++);

  // Current chunk is full or doesn't exist. Allocate a new one.
  FixedSizePoolChunk *newChunk = allocateChunk(pool->elementSize, pool->chunkSize);

  // Add to chunk list
  newChunk->prev = pool->lastChunk;
  pool->lastChunk = newChunk;

  // Make it current
  pool->currentChunk = newChunk;
  pool->currentLevel = 0;

  // Allocate from current chunk
  return getChunkElement(pool->currentChunk, pool->elementSize, pool->currentLevel++);
}

void *FixedSizePool_zalloc(FixedSizePool *pool) {
  void *elem = FixedSizePool_alloc(pool);
  memset(elem, 0, pool->elementSize);
  return elem;
}

void FixedSizePool_free(FixedSizePool *pool, void *elem) {
  assert(pool && "pool must not be NULL");
  assert(elem && "elem must not be NULL");

  // Add to free list
  *(void **)elem = pool->freeList;
  pool->freeList = elem;
}
