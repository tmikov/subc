/// \file test_bumpallocator.c
/// Unit tests for BumpAlloc.

#include "test_common.h"

#include "BumpAlloc.h"

#include <stdint.h>
#include <string.h>

/// Test basic initialization and cleanup.
static int testInit() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  TEST_ASSERT(alloc.initialSegmentSize == 1024, "initial segment size should be set");
  TEST_ASSERT(alloc.maxSegmentSize == 8192, "max segment size should be set");
  TEST_ASSERT(alloc.separateThreshold == 512, "separate threshold should be set");
  TEST_ASSERT(alloc.curSegmentSize == 1024, "current segment size should start at initial");
  TEST_ASSERT(alloc.segments.size == 1, "should start with one segment");
  TEST_ASSERT(alloc.current != NULL, "should have current pointer");
  TEST_ASSERT(alloc.end != NULL, "should have end pointer");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test basic allocation within a single segment.
static int testBasicAllocation() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  // Allocate some memory
  void *ptr1 = BumpAlloc_alloc(&alloc, 100);
  TEST_ASSERT(ptr1 != NULL, "allocation should succeed");
  TEST_ASSERT(alloc.segments.size == 1, "should have one segment");

  void *ptr2 = BumpAlloc_alloc(&alloc, 50);
  TEST_ASSERT(ptr2 != NULL, "second allocation should succeed");
  TEST_ASSERT(alloc.segments.size == 1, "should still have one segment");
  TEST_ASSERT(ptr2 > ptr1, "second pointer should be after first");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test alignment requirements.
static int testAlignment() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  // Allocate some memory and check alignment
  void *ptr1 = BumpAlloc_alloc(&alloc, 1);
  void *ptr2 = BumpAlloc_alloc(&alloc, 7);
  void *ptr3 = BumpAlloc_alloc(&alloc, 13);

  // All allocations should be aligned to max_align_t
  const size_t alignment = _Alignof(max_align_t);
  TEST_ASSERT(((uintptr_t)ptr1 % alignment) == 0, "first allocation should be aligned");
  TEST_ASSERT(((uintptr_t)ptr2 % alignment) == 0, "second allocation should be aligned");
  TEST_ASSERT(((uintptr_t)ptr3 % alignment) == 0, "third allocation should be aligned");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test segment growth when current segment is full.
static int testSegmentGrowth() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 1000, 50); // Small segments for testing

  // Fill up the first segment
  BumpAlloc_alloc(&alloc, 90);
  TEST_ASSERT(alloc.segments.size == 1, "should have one segment");
  TEST_ASSERT(alloc.curSegmentSize == 100, "current segment size should still be initial");

  // This should trigger a new segment
  BumpAlloc_alloc(&alloc, 20);
  TEST_ASSERT(alloc.segments.size == 2, "should have two segments");
  TEST_ASSERT(alloc.curSegmentSize == 200, "current segment size should double");

  // Fill up the second segment and trigger a third. The second segment is 200 bytes with 20 (24 or
  // 32 after alignment) already used, so the fourth 48-byte allocation no longer fits. 48 is below
  // the separate threshold and a multiple of any likely alignment.
  for (int i = 0; i < 4; ++i)
    BumpAlloc_alloc(&alloc, 48);
  TEST_ASSERT(alloc.segments.size == 3, "should have three segments");
  TEST_ASSERT(alloc.curSegmentSize == 400, "current segment size should double again");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test segment size cap at maxSegmentSize.
static int testMaxSegmentSize() {
  BumpAlloc alloc;
  // Max segment size is 300. The threshold is above every allocation below, so none of them is
  // allocated separately.
  BumpAlloc_init(&alloc, 100, 300, 1000);

  // Trigger several segment allocations
  BumpAlloc_alloc(&alloc, 90); // First segment: 100
  BumpAlloc_alloc(&alloc, 90); // Second segment: 200, curSegmentSize = 200
  BumpAlloc_alloc(&alloc, 150); // Third segment: 400 -> capped to 300, curSegmentSize = 300
  BumpAlloc_alloc(&alloc, 250); // Fourth segment: should still be 300

  TEST_ASSERT(alloc.curSegmentSize == 300, "current segment size should be capped");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test separate allocation for large requests.
static int testSeparateAllocation() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1000, 8000, 500);

  // Normal allocation
  BumpAlloc_alloc(&alloc, 100);
  TEST_ASSERT(alloc.segments.size == 1, "should have one segment");
  TEST_ASSERT(alloc.current != NULL, "should have current pointer");

  // Large allocation that doesn't fit in the current segment should get a separate segment.
  // (A large allocation that does fit is simply taken from the current segment.)
  BumpAlloc_alloc(&alloc, 950);
  TEST_ASSERT(alloc.segments.size == 2, "should have two segments");
  // Current segment should still be the first one for normal allocations

  // Next normal allocation should continue in the current segment if it fits
  BumpAlloc_alloc(&alloc, 100);
  // Should still fit in the first segment, so no new segment
  TEST_ASSERT(alloc.segments.size == 2, "should still have two segments");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test allocation when requested size is larger than segment size.
static int testOversizedAllocation() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 500, 1000); // threshold > max segment size

  // Request larger than normal segment size but smaller than threshold
  void *ptr = BumpAlloc_alloc(&alloc, 300);
  TEST_ASSERT(ptr != NULL, "oversized allocation should succeed");
  // The allocator always starts with one segment; the oversized allocation adds a second one,
  // sized to fit it.
  TEST_ASSERT(alloc.segments.size == 2, "should have two segments");
  TEST_ASSERT(alloc.curSegmentSize >= 300, "new segment should be large enough");

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

/// Test memory integrity by writing to allocated memory.
static int testMemoryIntegrity() {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  // Allocate and write to memory
  char *ptr1 = (char *)BumpAlloc_alloc(&alloc, 100);
  memset(ptr1, 0xAA, 100);

  char *ptr2 = (char *)BumpAlloc_alloc(&alloc, 50);
  memset(ptr2, 0xBB, 50);

  // Verify memory contents
  for (int i = 0; i < 100; ++i) {
    TEST_ASSERT(ptr1[i] == (char)0xAA, "first allocation memory should be intact");
  }
  for (int i = 0; i < 50; ++i) {
    TEST_ASSERT(ptr2[i] == (char)0xBB, "second allocation memory should be intact");
  }

  BumpAlloc_done(&alloc);
  TEST_PASS();
  return 0;
}

int test_bumpallocator_main(void) {
  int result = 0;

  result |= testInit();
  result |= testBasicAllocation();
  result |= testAlignment();
  result |= testSegmentGrowth();
  result |= testMaxSegmentSize();
  result |= testSeparateAllocation();
  result |= testOversizedAllocation();
  result |= testMemoryIntegrity();

  return result;
}