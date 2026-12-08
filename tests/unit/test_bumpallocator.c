/// \file test_bumpallocator.c
/// Unit tests for BumpAlloc.

#include "test_common.h"

#include "BumpAlloc.h"

#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/// Test basic initialization and cleanup.
static int testInit() {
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
  return 0;
}

/// Test basic allocation within a single segment.
static int testBasicAllocation() {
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
  return 0;
}

/// Test segment size cap at maxSegmentSize.
static int testMaxSegmentSize() {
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
  return 0;
}

/// Test separate allocation for large requests.
static int testSeparateAllocation() {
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
  return 0;
}

/// Test allocation when the request is larger than the next segment but below the threshold.
static int testOversizedAllocation() {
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
  return 0;
}

/// Test that an allocation larger than maxSegmentSize is allocated separately and leaves the
/// current segment and the segment size alone. With separateThreshold <= maxSegmentSize, which
/// BumpAlloc_init() asserts, this holds for every such allocation.
static int testLargerThanMaxSegment() {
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
  return 0;
}

/// Test that BumpAlloc_init() rejects separateThreshold > maxSegmentSize. The check is an assert,
/// so it is tested in a child process, and only when asserts are enabled.
static int testThresholdAboveMaxRejected() {
#ifndef NDEBUG
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    // Silence the expected assertion message.
    freopen("/dev/null", "w", stderr);
    BumpAlloc alloc;
    BumpAlloc_init(&alloc, 100, 500, 1000);
    _exit(0);
  }
  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid should succeed");
  TEST_ASSERT(
      WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT,
      "init should assert when separateThreshold > maxSegmentSize");
#endif
  TEST_PASS();
  return 0;
}

/// Test that done leaves the allocator empty, so a second done is harmless.
static int testDoneTwice() {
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
  result |= testLargerThanMaxSegment();
  result |= testDoneTwice();
  result |= testThresholdAboveMaxRejected();
  result |= testMemoryIntegrity();

  return result;
}
