/// \file test_fixedsizepool.c
/// Unit tests for FixedSizePool.

#include "test_common.h"

#include "FixedSizePool.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/// Test basic allocation and initialization.
static void testBasicAllocation() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 8, 10);

  // Allocate some elements
  void *elem1 = FixedSizePool_alloc(&pool);
  void *elem2 = FixedSizePool_alloc(&pool);
  void *elem3 = FixedSizePool_alloc(&pool);

  TEST_ASSERT(elem1 != NULL, "First allocation should succeed");
  TEST_ASSERT(elem2 != NULL, "Second allocation should succeed");
  TEST_ASSERT(elem3 != NULL, "Third allocation should succeed");

  // Elements should be different
  TEST_ASSERT(elem1 != elem2, "Elements should be different");
  TEST_ASSERT(elem2 != elem3, "Elements should be different");
  TEST_ASSERT(elem1 != elem3, "Elements should be different");

  // Elements of a chunk are consecutive, each the adjusted element size apart.
  TEST_ASSERT(pool.elementSize_ >= 8, "The element size should not shrink");
  TEST_ASSERT(
      pool.elementSize_ % _Alignof(max_align_t) == 0,
      "The element size should be a multiple of the alignment");
  TEST_ASSERT(
      (char *)elem2 - (char *)elem1 == (ptrdiff_t)pool.elementSize_ &&
          (char *)elem3 - (char *)elem2 == (ptrdiff_t)pool.elementSize_,
      "Elements should be one element size apart");

  FixedSizePool_done(&pool);
}

/// Test allocation with small element size (should be adjusted to sizeof(void*)).
static void testSmallElementSize() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 1, 10);

  // Pool should work fine even with 1-byte requested size
  void *elem1 = FixedSizePool_alloc(&pool);
  void *elem2 = FixedSizePool_alloc(&pool);

  TEST_ASSERT(elem1 != NULL, "Allocation should succeed");
  TEST_ASSERT(elem2 != NULL, "Allocation should succeed");

  // Elements should be at least sizeof(void*) apart
  size_t spacing = (char *)elem2 - (char *)elem1;
  TEST_ASSERT(spacing >= sizeof(void *), "Elements should be at least pointer-sized");

  FixedSizePool_done(&pool);
}

/// Test free list functionality.
static void testFreeList() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 16, 10);

  // Allocate some elements
  void *elem1 = FixedSizePool_alloc(&pool);
  void *elem2 = FixedSizePool_alloc(&pool);
  void *elem3 = FixedSizePool_alloc(&pool);

  // Free them in a specific order
  FixedSizePool_free(&pool, elem2);
  FixedSizePool_free(&pool, elem1);
  FixedSizePool_free(&pool, elem3);

  // Allocate again - should get them back in LIFO order
  void *realloc3 = FixedSizePool_alloc(&pool);
  void *realloc1 = FixedSizePool_alloc(&pool);
  void *realloc2 = FixedSizePool_alloc(&pool);

  TEST_ASSERT(realloc3 == elem3, "Should get elem3 back first (LIFO)");
  TEST_ASSERT(realloc1 == elem1, "Should get elem1 back second");
  TEST_ASSERT(realloc2 == elem2, "Should get elem2 back third");

  FixedSizePool_done(&pool);
}

/// Test that a new chunk is allocated exactly when the current one is full and the free list is
/// empty, and that elements of the old chunk keep their contents.
static void testChunkOverflow() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 8, 3); // Small chunks of 3 elements

  // Fill the first chunk: all three elements come from the chunk the first allocation added.
  long *elems[4];
  FixedSizePoolChunk *firstChunk = NULL;
  for (int i = 0; i < 3; ++i) {
    elems[i] = FixedSizePool_alloc(&pool);
    *elems[i] = 100 + i;
    if (i == 0) {
      firstChunk = pool.lastChunk_;
      TEST_ASSERT(firstChunk != NULL, "The first allocation should allocate a chunk");
    }
    TEST_ASSERT(pool.lastChunk_ == firstChunk, "A chunk with room should not get a successor");
    TEST_ASSERT(pool.lastChunkUsed_ == (size_t)i + 1, "Each allocation should use the next element");
  }
  TEST_ASSERT(
      elems[0] != elems[1] && elems[1] != elems[2] && elems[0] != elems[2],
      "Elements should be distinct");

  // The chunk is full, but a freed element is reused instead of allocating a new chunk.
  FixedSizePool_free(&pool, elems[1]);
  TEST_ASSERT(FixedSizePool_alloc(&pool) == elems[1], "A freed element should be reused");
  TEST_ASSERT(pool.lastChunk_ == firstChunk, "Reusing a freed element should not add a chunk");
  TEST_ASSERT(pool.lastChunkUsed_ == 3, "Reusing a freed element should not use a new element");
  *elems[1] = 101;

  // The free list is empty now, so the next allocation needs a new chunk.
  elems[3] = FixedSizePool_alloc(&pool);
  *elems[3] = 103;
  TEST_ASSERT(pool.lastChunk_ != firstChunk, "Allocation from a full chunk should add a chunk");
  TEST_ASSERT(pool.lastChunkUsed_ == 1, "The new chunk should have one element in use");
  for (int i = 0; i < 3; ++i)
    TEST_ASSERT(elems[3] != elems[i], "The new element should be distinct from the old ones");
  for (int i = 0; i < 4; ++i)
    TEST_ASSERT(*elems[i] == 100 + i, "Elements should keep their contents");

  FixedSizePool_done(&pool);
}

/// Test zalloc functionality.
static void testZalloc() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 64, 10);

  // Allocate and fill with pattern
  unsigned char *elem1 = FixedSizePool_alloc(&pool);
  memset(elem1, 0xFF, 64);

  // Free it
  FixedSizePool_free(&pool, elem1);

  // Zalloc should give us the same memory, but zeroed
  unsigned char *elem2 = FixedSizePool_zalloc(&pool);
  TEST_ASSERT(elem2 == elem1, "Should reuse freed element");

  // Check that it's zeroed
  int allZero = 1;
  for (int i = 0; i < 64; ++i) {
    if (elem2[i] != 0) {
      allZero = 0;
      break;
    }
  }
  TEST_ASSERT(allZero, "Zalloc should zero the memory");

  FixedSizePool_done(&pool);
}

/// Test allocation pattern with interleaved alloc/free.
static void testInterleavedAllocFree() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 32, 5);

  // Track allocations
  void *elems[10];

  // Allocate 5 elements (fill first chunk)
  for (int i = 0; i < 5; ++i) {
    elems[i] = FixedSizePool_alloc(&pool);
    TEST_ASSERT(elems[i] != NULL, "Allocation should succeed");
  }

  // Free every other element
  FixedSizePool_free(&pool, elems[1]);
  FixedSizePool_free(&pool, elems[3]);

  // Allocate 2 more - should reuse freed slots
  void *reused1 = FixedSizePool_alloc(&pool);
  void *reused2 = FixedSizePool_alloc(&pool);

  TEST_ASSERT(reused1 == elems[3], "Should reuse most recently freed");
  TEST_ASSERT(reused2 == elems[1], "Should reuse second freed");

  // Allocate 3 more - should trigger new chunk
  for (int i = 5; i < 8; ++i) {
    elems[i] = FixedSizePool_alloc(&pool);
    TEST_ASSERT(elems[i] != NULL, "Allocation should succeed");
  }

  FixedSizePool_done(&pool);
}

/// Test with larger element sizes.
static void testLargeElements() {
  typedef struct {
    char data[256];
    int id;
  } LargeElement;

  FixedSizePool pool;
  FixedSizePool_init(&pool, sizeof(LargeElement), 4);

  LargeElement *elem1 = FixedSizePool_alloc(&pool);
  elem1->id = 1;
  strcpy(elem1->data, "Element 1");

  LargeElement *elem2 = FixedSizePool_alloc(&pool);
  elem2->id = 2;
  strcpy(elem2->data, "Element 2");

  // Verify data integrity
  TEST_ASSERT(elem1->id == 1, "Element 1 data should be intact");
  TEST_ASSERT(strcmp(elem1->data, "Element 1") == 0, "Element 1 string should be intact");
  TEST_ASSERT(elem2->id == 2, "Element 2 data should be intact");
  TEST_ASSERT(strcmp(elem2->data, "Element 2") == 0, "Element 2 string should be intact");

  FixedSizePool_done(&pool);
}

/// Test element alignment.
static void testAlignment() {
  FixedSizePool pool;

  // Test various sizes - all should be properly aligned to max_align_t
  size_t testSizes[] = {1, 3, 5, 7, 9, 15, 17, 31, 33, 64, 128};

  for (size_t i = 0; i < sizeof(testSizes) / sizeof(testSizes[0]); ++i) {
    FixedSizePool_init(&pool, testSizes[i], 10);

    void *elem1 = FixedSizePool_alloc(&pool);
    void *elem2 = FixedSizePool_alloc(&pool);

    // Check that elements are aligned to max_align_t
    TEST_ASSERT(
        ((uintptr_t)elem1 % _Alignof(max_align_t)) == 0,
        "Element should be aligned to max_align_t");
    TEST_ASSERT(
        ((uintptr_t)elem2 % _Alignof(max_align_t)) == 0,
        "Element should be aligned to max_align_t");

    FixedSizePool_done(&pool);
  }

  // Test that first element in a new chunk is properly aligned
  FixedSizePool_init(&pool, 8, 2); // Small chunks

  void *chunk1_elem1 = FixedSizePool_alloc(&pool);
  void *chunk1_elem2 = FixedSizePool_alloc(&pool);
  void *chunk2_elem1 = FixedSizePool_alloc(&pool); // Should trigger new chunk

  (void)chunk1_elem2; // Avoid unused variable warning

  TEST_ASSERT(
      ((uintptr_t)chunk1_elem1 % _Alignof(max_align_t)) == 0,
      "First element of chunk1 should be aligned");
  TEST_ASSERT(
      ((uintptr_t)chunk2_elem1 % _Alignof(max_align_t)) == 0,
      "First element of chunk2 should be aligned");

  FixedSizePool_done(&pool);
}

/// Test that a pool can be allocated from again after done, and that done can be repeated.
static void testReuseAfterDone() {
  FixedSizePool pool;
  FixedSizePool_init(&pool, 24, 4);

  // Fill more than one chunk and put something on the free list.
  void *elems[6];
  for (int i = 0; i < 6; ++i)
    elems[i] = FixedSizePool_alloc(&pool);
  ptrdiff_t stride = (char *)elems[1] - (char *)elems[0];
  for (int i = 0; i < 6; ++i)
    memset(elems[i], 0x5A, 24);
  FixedSizePool_free(&pool, elems[2]);

  FixedSizePool_done(&pool);

  // The free list and chunks are gone; allocation starts over with a fresh chunk, so consecutive
  // elements are adjacent again instead of coming from the free list.
  for (int i = 0; i < 6; ++i) {
    elems[i] = FixedSizePool_zalloc(&pool);
    TEST_ASSERT(elems[i] != NULL, "allocation after done should succeed");
    for (int j = 0; j < 24; ++j)
      TEST_ASSERT(((char *)elems[i])[j] == 0, "zalloc after done should zero the element");
  }
  for (int i = 1; i < 4; ++i)
    TEST_ASSERT(
        (char *)elems[i] - (char *)elems[i - 1] == stride,
        "elements after done should come from a fresh chunk");
  for (int i = 0; i < 4; ++i)
    TEST_ASSERT(elems[4] != elems[i] && elems[5] != elems[i], "all elements should be distinct");
  TEST_ASSERT(elems[4] != elems[5], "all elements should be distinct");

  FixedSizePool_done(&pool);
  FixedSizePool_done(&pool);
}

int test_fixedsizepool_main(void) {
  printf("Running FixedSizePool tests...\n");

  testBasicAllocation();
  printf("✓ Basic allocation test passed\n");

  testSmallElementSize();
  printf("✓ Small element size test passed\n");

  testFreeList();
  printf("✓ Free list test passed\n");

  testChunkOverflow();
  printf("✓ Chunk overflow test passed\n");

  testZalloc();
  printf("✓ Zalloc test passed\n");

  testInterleavedAllocFree();
  printf("✓ Interleaved alloc/free test passed\n");

  testLargeElements();
  printf("✓ Large elements test passed\n");

  testAlignment();
  printf("✓ Alignment test passed\n");

  testReuseAfterDone();
  printf("✓ Reuse after done test passed\n");

  printf("All FixedSizePool tests passed!\n");
  return 0;
}
