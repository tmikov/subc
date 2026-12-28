/// \file test_bumpallocator.c
/// Unit tests for BumpAlloc.

#include "test_common.h"

#include "BumpAlloc.h"
#include "CompilerSupport.h"

#include <stdint.h>
#include <string.h>

/// Test basic initialization and cleanup.
static void testInit(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  TEST_ASSERT(alloc.maxSegmentSize_ == 8192, "max segment size should be set");
  TEST_ASSERT(alloc.separateThreshold_ == 512, "separate threshold should be set");
  TEST_ASSERT(alloc.curSegmentSize_ == 1024, "current segment size should start at initial");
  TEST_ASSERT(alloc.segments_.size == 1, "should start with one segment");
  TEST_ASSERT(alloc.current_ != NULL, "should have current pointer");
  TEST_ASSERT(alloc.end_ != NULL, "should have end pointer");
  TEST_ASSERT(alloc.end_ - alloc.current_ == 1024, "first segment should have the initial size");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test basic allocation within a single segment.
static void testBasicAllocation(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 512);

  // Allocate some memory
  void *ptr1 = BumpAlloc_alloc(&alloc, 100);
  TEST_ASSERT(ptr1 != NULL, "allocation should succeed");
  TEST_ASSERT(alloc.segments_.size == 1, "should have one segment");

  void *ptr2 = BumpAlloc_alloc(&alloc, 50);
  TEST_ASSERT(ptr2 != NULL, "second allocation should succeed");
  TEST_ASSERT(alloc.segments_.size == 1, "should still have one segment");
  TEST_ASSERT(ptr2 > ptr1, "second pointer should be after first");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test alignment requirements.
static void testAlignment(void) {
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
}

/// Test segment growth when current segment is full.
static void testSegmentGrowth(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 1000, 50); // Small segments for testing

  // Fill up the first segment
  BumpAlloc_alloc(&alloc, 90);
  TEST_ASSERT(alloc.segments_.size == 1, "should have one segment");
  TEST_ASSERT(alloc.curSegmentSize_ == 100, "current segment size should still be initial");

  // This should trigger a new segment
  BumpAlloc_alloc(&alloc, 20);
  TEST_ASSERT(alloc.segments_.size == 2, "should have two segments");
  TEST_ASSERT(alloc.curSegmentSize_ == 200, "current segment size should double");

  // Fill up the second segment and trigger a third. The second segment is 200 bytes with 20 (24 or
  // 32 after alignment) already used, so the fourth 48-byte allocation no longer fits. 48 is below
  // the separate threshold and a multiple of any likely alignment.
  for (int i = 0; i < 4; ++i)
    BumpAlloc_alloc(&alloc, 48);
  TEST_ASSERT(alloc.segments_.size == 3, "should have three segments");
  TEST_ASSERT(alloc.curSegmentSize_ == 400, "current segment size should double again");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test segment size cap at maxSegmentSize.
static void testMaxSegmentSize(void) {
  BumpAlloc alloc;
  // Max segment size is 300. The threshold is equal to it and above every allocation below, so
  // none of them is allocated separately.
  BumpAlloc_init(&alloc, 100, 300, 300);

  // Trigger several segment allocations
  BumpAlloc_alloc(&alloc, 90); // First segment: 100
  BumpAlloc_alloc(&alloc, 90); // Second segment: 200, curSegmentSize = 200
  BumpAlloc_alloc(&alloc, 150); // Third segment: 400 -> capped to 300, curSegmentSize = 300
  BumpAlloc_alloc(&alloc, 250); // Fourth segment: should still be 300

  TEST_ASSERT(alloc.segments_.size == 4, "the fourth allocation should need a fourth segment");
  TEST_ASSERT(alloc.curSegmentSize_ == 300, "current segment size should be capped");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test separate allocation for large requests.
static void testSeparateAllocation(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1000, 8000, 500);

  // Normal allocation
  BumpAlloc_alloc(&alloc, 100);
  TEST_ASSERT(alloc.segments_.size == 1, "should have one segment");
  TEST_ASSERT(alloc.current_ != NULL, "should have current pointer");

  // Large allocation that doesn't fit in the current segment should get a separate segment.
  // (A large allocation that does fit is simply taken from the current segment.)
  BumpAlloc_alloc(&alloc, 950);
  TEST_ASSERT(alloc.segments_.size == 2, "should have two segments");
  // Current segment should still be the first one for normal allocations

  // Next normal allocation should continue in the current segment if it fits
  BumpAlloc_alloc(&alloc, 100);
  // Should still fit in the first segment, so no new segment
  TEST_ASSERT(alloc.segments_.size == 2, "should still have two segments");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test allocation when the request is larger than the next segment but below the threshold.
static void testOversizedAllocation(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 1000, 800);

  // Request larger than the doubled segment size (200) but smaller than the threshold.
  void *ptr = BumpAlloc_alloc(&alloc, 300);
  TEST_ASSERT(ptr != NULL, "oversized allocation should succeed");
  // The allocator always starts with one segment; the oversized allocation adds a second one,
  // sized to fit it.
  TEST_ASSERT(alloc.segments_.size == 2, "should have two segments");
  const size_t alignment = _Alignof(max_align_t);
  TEST_ASSERT(
      alloc.curSegmentSize_ == ((300 + alignment - 1) & ~(alignment - 1)),
      "new segment should be sized exactly to the request");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that an allocation exactly filling the rest of the current segment is taken from it.
static void testExactFit(void) {
  const size_t alignment = _Alignof(max_align_t);
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4 * alignment, 64 * alignment, 32 * alignment);

  char *start = alloc.current_;
  void *ptr1 = BumpAlloc_alloc(&alloc, alignment);
  void *ptr2 = BumpAlloc_alloc(&alloc, 3 * alignment);
  TEST_ASSERT(ptr1 == start, "the first allocation should start the segment");
  TEST_ASSERT(ptr2 == start + alignment, "an exact fit should come from the current segment");
  TEST_ASSERT(alloc.segments_.size == 1, "an exact fit should not add a segment");
  TEST_ASSERT(alloc.current_ == alloc.end_, "the segment should now be full");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test the separate threshold boundaries: an allocation of exactly the threshold that doesn't fit
/// gets a separate segment, while one at or above the threshold that fits is taken from the
/// current segment.
static void testThresholdBoundary(void) {
  const size_t alignment = _Alignof(max_align_t);
  const size_t threshold = 8 * alignment;
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 20 * alignment, 64 * alignment, threshold);

  // Fits: taken from the current segment even though it is above the threshold.
  char *start = alloc.current_;
  void *ptr = BumpAlloc_alloc(&alloc, threshold + alignment);
  TEST_ASSERT(ptr == start, "a large allocation that fits should come from the current segment");
  TEST_ASSERT(alloc.segments_.size == 1, "a large allocation that fits should not add a segment");

  // Fits: exactly the threshold.
  ptr = BumpAlloc_alloc(&alloc, threshold);
  TEST_ASSERT(ptr == start + threshold + alignment, "the threshold size should fit as well");
  TEST_ASSERT(alloc.segments_.size == 1, "an allocation that fits should not add a segment");

  // 3 * alignment bytes are left; exactly the threshold no longer fits and goes to a separate
  // segment, leaving the current one alone.
  char *current = alloc.current_;
  ptr = BumpAlloc_alloc(&alloc, threshold);
  TEST_ASSERT(alloc.segments_.size == 2, "the threshold size should get a separate segment");
  TEST_ASSERT(alloc.current_ == current, "a separate segment should not replace the current one");
  TEST_ASSERT(alloc.curSegmentSize_ == 20 * alignment, "the segment size should be unchanged");
  TEST_ASSERT(
      ptr == *VoidVector_at(&alloc.segments_, 1), "the result should be the separate segment");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that both slow paths, a separate segment and a new regular segment, return aligned memory,
/// and that allocations from the new regular segment stay aligned.
static void testSlowPathAlignment(void) {
  const size_t alignment = _Alignof(max_align_t);
  BumpAlloc alloc;
  // An initial size that is not a multiple of the alignment.
  BumpAlloc_init(&alloc, 100, 1000, 500);

  void *separate = BumpAlloc_alloc(&alloc, 777);
  TEST_ASSERT(alloc.segments_.size == 2, "777 bytes should get a separate segment");
  TEST_ASSERT((uintptr_t)separate % alignment == 0, "a separate segment should be aligned");

  BumpAlloc_alloc(&alloc, 90);
  void *regular = BumpAlloc_alloc(&alloc, 33);
  TEST_ASSERT(alloc.segments_.size == 3, "33 bytes should need a new regular segment");
  TEST_ASSERT((uintptr_t)regular % alignment == 0, "a new regular segment should be aligned");
  void *next = BumpAlloc_alloc(&alloc, 1);
  TEST_ASSERT(alloc.segments_.size == 3, "1 byte should fit in the new segment");
  TEST_ASSERT((uintptr_t)next % alignment == 0, "the next allocation should be aligned");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that an allocation larger than maxSegmentSize is allocated separately and leaves the
/// current segment and the segment size alone. With separateThreshold <= maxSegmentSize, which
/// BumpAlloc_init() asserts, this holds for every such allocation.
static void testLargerThanMaxSegment(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 500, 500);

  char *start = alloc.current_;
  void *ptr = BumpAlloc_alloc(&alloc, 2000);
  TEST_ASSERT(ptr != NULL, "large allocation should succeed");
  TEST_ASSERT(alloc.segments_.size == 2, "should have a separate segment");
  TEST_ASSERT(alloc.current_ == start, "current segment should be unchanged");
  TEST_ASSERT(alloc.curSegmentSize_ == 100, "segment size should be unchanged");

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that BumpAlloc_init() rejects separateThreshold > maxSegmentSize. The check is an assert,
/// so it is only tested when asserts are enabled.
static void testThresholdAboveMaxRejected(void) {
#ifndef NDEBUG
  BumpAlloc alloc;
  TEST_ASSERT_ABORTS(
      BumpAlloc_init(&alloc, 100, 500, 1000),
      "init should assert when separateThreshold > maxSegmentSize");
#endif
  TEST_PASS();
}

/// Test that done leaves the allocator empty, so a second done is harmless.
static void testDoneTwice(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 100, 1000, 500);
  BumpAlloc_alloc(&alloc, 90);
  BumpAlloc_alloc(&alloc, 90);
  BumpAlloc_alloc(&alloc, 600);

  BumpAlloc_done(&alloc);
  TEST_ASSERT(alloc.segments_.size == 0, "done should release all segments");
  TEST_ASSERT(alloc.current_ == NULL && alloc.end_ == NULL, "done should reset the pointers");
  TEST_ASSERT(alloc.curSegmentSize_ == 0, "done should reset the segment size");
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test memory integrity by writing to allocated memory.
static void testMemoryIntegrity(void) {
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
}

/// Allocate \p size bytes, check their alignment and write to all of them.
///
/// \param alloc The allocator.
/// \param size The size.
/// \return the memory.
static char *allocFilled(BumpAlloc *alloc, size_t size) {
  char *p = BumpAlloc_alloc(alloc, size);
  TEST_ASSERT((uintptr_t)p % _Alignof(max_align_t) == 0, "an allocation should be aligned");
  memset(p, 0xAA, size);
  return p;
}

/// Test BumpAlloc_reset() after allocations that take the first segment, a second one and one of
/// their own, twice: what is allocated next is in the first segment, as after BumpAlloc_init().
static void testReset(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 4096);
  char *first = alloc.current_;
  // What an allocation of 100 bytes takes.
  size_t taken = (100 + _Alignof(max_align_t) - 1) / _Alignof(max_align_t) * _Alignof(max_align_t);

  for (int pass = 0; pass < 2; ++pass) {
    char *p = allocFilled(&alloc, 100);
    TEST_ASSERT(p == *VoidVector_at(&alloc.segments_, 0), "the first segment should come first");
    TEST_ASSERT(COMPILER_ADDRESS_SANITIZER || p == first, "the first segment should be kept");
    allocFilled(&alloc, 5000);
    TEST_ASSERT(alloc.segments_.size == 2, "a large allocation should have its own segment");
    TEST_ASSERT(allocFilled(&alloc, 1) == p + taken, "the first segment should stay in use");
    allocFilled(&alloc, 1000);
    allocFilled(&alloc, 2000);
    TEST_ASSERT(alloc.segments_.size == 4, "the regular segments should grow");
    TEST_ASSERT(alloc.curSegmentSize_ == 4096, "the size of the segments should double");

    BumpAlloc_reset(&alloc);
    TEST_ASSERT(alloc.segments_.size == 1, "only the first segment should be kept");
    TEST_ASSERT(
        alloc.curSegmentSize_ == 1024, "the segments should grow from the first size again");
    TEST_ASSERT(alloc.end_ - alloc.current_ == 1024, "the whole first segment should be free");
  }

  // The whole segment is there to be used.
  allocFilled(&alloc, 1024);
  TEST_ASSERT(alloc.segments_.size == 1, "the first segment should have its whole size");
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test BumpAlloc_reset() with nothing allocated, and after a separate allocation alone.
static void testResetUnused(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 8192, 4096);
  char *first = alloc.current_;
  BumpAlloc_reset(&alloc);
  TEST_ASSERT(alloc.current_ == first, "a reset without allocations should change nothing");
  TEST_ASSERT(alloc.segments_.size == 1, "the first segment should be there");

  allocFilled(&alloc, 5000);
  TEST_ASSERT(alloc.current_ == first, "the first segment should be unused");
  BumpAlloc_reset(&alloc);
  TEST_ASSERT(alloc.segments_.size == 1, "the separate segment should be freed");
  allocFilled(&alloc, 1024);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that the memory BumpAlloc_reset() keeps is overwritten in a build with assertions, where
/// no sanitizer sees a use of it: what was allocated in the first segment, whether it is still the
/// current one or not.
static void testResetOverwrites(void) {
#ifndef NDEBUG
  if (COMPILER_ADDRESS_SANITIZER)
    return;
  static const size_t kLater[] = {16, 2000};
  for (size_t k = 0; k < COUNT_OF(kLater); ++k) {
    BumpAlloc alloc;
    BumpAlloc_init(&alloc, 1024, 8192, 4096);
    char *p = allocFilled(&alloc, 512);
    char *q = allocFilled(&alloc, 496);
    allocFilled(&alloc, kLater[k]);
    BumpAlloc_reset(&alloc);
    size_t left = 0;
    for (size_t i = 0; i < 512; ++i)
      left += p[i] == (char)0xAA;
    for (size_t i = 0; i < 496; ++i)
      left += q[i] == (char)0xAA;
    TEST_ASSERT(left == 0, "nothing that was allocated should be left");
    BumpAlloc_done(&alloc);
  }
  TEST_PASS();
#endif
}

int test_bumpallocator_main(void) {
  testInit();
  testBasicAllocation();
  testAlignment();
  testSegmentGrowth();
  testMaxSegmentSize();
  testSeparateAllocation();
  testOversizedAllocation();
  testExactFit();
  testThresholdBoundary();
  testSlowPathAlignment();
  testLargerThanMaxSegment();
  testDoneTwice();
  testThresholdAboveMaxRejected();
  testMemoryIntegrity();
  testReset();
  testResetUnused();
  testResetOverwrites();
  return 0;
}
