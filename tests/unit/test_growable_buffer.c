/// \file test_growable_buffer.c
/// Unit tests for GrowableBuffer module.

#include "GrowableBuffer.h"
#include "test_common.h"

#include <stdlib.h>
#include <string.h>

/// Test basic initialization and cleanup.
static void testInitAndDone(void) {
  GrowableBuffer gb;

  // Test initialization
  GrowableBuffer_init(&gb, 1024);
  TEST_ASSERT_PTR_NE(gb.data, NULL, "data should be allocated");
  TEST_ASSERT_INT_EQ(gb.capacity, 1024, "capacity should match");
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be zero");

  // Test cleanup
  GrowableBuffer_done(&gb);
  TEST_ASSERT_PTR_EQ(gb.data, NULL, "data should be NULL after done");
  TEST_ASSERT_INT_EQ(gb.capacity, 0, "capacity should be zero after done");
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be zero after done");
}

/// Test capacity expansion.
static void testEnsureCapacity(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 100);

  // Should not expand if capacity is sufficient
  GrowableBuffer_ensureCapacity(&gb, 50);
  TEST_ASSERT_INT_EQ(gb.capacity, 100, "capacity should remain unchanged");

  // Should expand when more capacity is needed
  GrowableBuffer_ensureCapacity(&gb, 500);
  TEST_ASSERT(gb.capacity >= 500, "capacity should be at least 500");
  TEST_ASSERT(gb.capacity >= 200, "capacity should at least double");

  GrowableBuffer_done(&gb);
}

/// Test appending data.
static void testAppend(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 10);

  const char *data1 = "Hello";
  const char *data2 = ", World!";

  // Append first chunk
  GrowableBuffer_append(&gb, data1, strlen(data1));
  TEST_ASSERT_INT_EQ(gb.used, 5, "used should be 5");
  TEST_ASSERT(memcmp(gb.data, data1, 5) == 0, "data should match");

  // Append second chunk (should trigger expansion)
  GrowableBuffer_append(&gb, data2, strlen(data2));
  TEST_ASSERT_INT_EQ(gb.used, 13, "used should be 13");
  TEST_ASSERT(gb.capacity >= 13, "capacity should accommodate data");

  // Verify complete data
  char expected[] = "Hello, World!";
  TEST_ASSERT(memcmp(gb.data, expected, 13) == 0, "combined data should match");

  GrowableBuffer_done(&gb);
}

/// Test appending single characters.
static void testAppendChar(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 5);

  // Append some characters
  GrowableBuffer_appendChar(&gb, 'A');
  TEST_ASSERT_INT_EQ(gb.used, 1, "used should be 1");
  TEST_ASSERT_INT_EQ(gb.data[0], 'A', "character should match");

  // Append more characters to trigger expansion
  for (char c = 'B'; c <= 'J'; c++) {
    GrowableBuffer_appendChar(&gb, c);
  }

  TEST_ASSERT_INT_EQ(gb.used, 10, "used should be 10");
  TEST_ASSERT(gb.capacity >= 10, "capacity should accommodate data");

  // Verify data
  for (int i = 0; i < 10; i++) {
    TEST_ASSERT_INT_EQ(gb.data[i], 'A' + i, "character should match");
  }

  GrowableBuffer_done(&gb);
}

/// Test clearing the buffer.
static void testClear(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 100);

  // Add some data
  const char *data = "Test data";
  GrowableBuffer_append(&gb, data, strlen(data));
  TEST_ASSERT_INT_EQ(gb.used, 9, "used should be 9");

  // Clear and verify
  GrowableBuffer_clear(&gb);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be 0 after clear");
  TEST_ASSERT_INT_EQ(gb.capacity, 100, "capacity should remain unchanged");
  TEST_ASSERT_PTR_NE(gb.data, NULL, "data pointer should remain valid");

  // Should be able to reuse after clear
  GrowableBuffer_append(&gb, "New", 3);
  TEST_ASSERT_INT_EQ(gb.used, 3, "should be able to append after clear");

  GrowableBuffer_done(&gb);
}

/// Test appending zero-length data.
static void testAppendEmpty(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 10);

  // Append zero bytes
  GrowableBuffer_append(&gb, "test", 0);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should remain 0");

  // Append NULL with zero size
  GrowableBuffer_append(&gb, NULL, 0);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should remain 0");

  GrowableBuffer_done(&gb);
}

/// Test large buffer growth.
static void testLargeGrowth(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 4);

  // Fill with pattern that will require multiple doublings
  const size_t targetSize = 1000;
  for (size_t i = 0; i < targetSize; i++) {
    char byte = (char)(i % 256);
    GrowableBuffer_appendChar(&gb, byte);
  }

  TEST_ASSERT_INT_EQ(gb.used, targetSize, "used should match target size");
  TEST_ASSERT(gb.capacity >= targetSize, "capacity should accommodate data");

  // Verify pattern
  for (size_t i = 0; i < targetSize; i++) {
    char expected = (char)(i % 256);
    TEST_ASSERT_INT_EQ(gb.data[i], expected, "data pattern should match");
  }

  GrowableBuffer_done(&gb);
}

/// Test done on a zero-initialized buffer, and done twice.
static void testDoneEdgeCases(void) {
  GrowableBuffer gb = {0};
  GrowableBuffer_done(&gb);

  GrowableBuffer_init(&gb, 16);
  GrowableBuffer_appendChar(&gb, 'x');
  GrowableBuffer_done(&gb);
  GrowableBuffer_done(&gb);
  TEST_ASSERT_PTR_EQ(gb.data, NULL, "data should be NULL after a second done");
}

/// Test growing a buffer with capacity 0 (zero-initialized or after done).
static void testGrowFromZeroCapacity(void) {
  GrowableBuffer gb = {0};
  GrowableBuffer_ensureCapacity(&gb, 10);
  TEST_ASSERT(gb.capacity >= 10, "capacity should grow from 0");
  TEST_ASSERT_PTR_NE(gb.data, NULL, "data should be allocated");

  GrowableBuffer_append(&gb, "abc", 3);
  GrowableBuffer_done(&gb);

  // After done the capacity is 0 again; appending must still work.
  GrowableBuffer_append(&gb, "hello", 5);
  TEST_ASSERT_INT_EQ(gb.used, 5, "used should be 5");
  TEST_ASSERT(gb.capacity >= 5, "capacity should accommodate data");
  TEST_ASSERT(memcmp(gb.data, "hello", 5) == 0, "data should match");
  GrowableBuffer_done(&gb);
}

/// Test that growth at least doubles, but jumps straight to a larger requirement.
static void testGrowthPolicy(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 100);

  GrowableBuffer_ensureCapacity(&gb, 101);
  TEST_ASSERT_INT_EQ(gb.capacity, 200, "capacity should double");

  GrowableBuffer_ensureCapacity(&gb, 1000);
  TEST_ASSERT_INT_EQ(gb.capacity, 1000, "capacity should be the requirement when it is larger");

  GrowableBuffer_done(&gb);
}

/// Test taking ownership of the data.
static void testSteal(void) {
  GrowableBuffer gb;
  GrowableBuffer_init(&gb, 4);
  GrowableBuffer_append(&gb, "steal me", 8);
  // Write a terminator past 'used', as FileReader does before stealing.
  GrowableBuffer_ensureCapacity(&gb, gb.used + 1);
  gb.data[gb.used] = '\0';

  char *original = gb.data;
  size_t size = gb.used;
  char *data = GrowableBuffer_steal(&gb);
  TEST_ASSERT_INT_EQ(size, 8, "size should be 8");
  TEST_ASSERT_PTR_EQ(data, original, "steal should return the buffer's own allocation");
  TEST_ASSERT(memcmp(data, "steal me", 9) == 0, "stolen data should include the terminator");
  TEST_ASSERT_PTR_EQ(gb.data, NULL, "buffer should not own the data any more");
  TEST_ASSERT_INT_EQ(gb.capacity, 0, "capacity should be 0 after steal");
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be 0 after steal");

  // The buffer can be finalized (a no-op) and the data is freed by the caller.
  GrowableBuffer_done(&gb);
  free(data);

  // An allocated buffer with nothing used still hands over its memory.
  GrowableBuffer_init(&gb, 16);
  original = gb.data;
  data = GrowableBuffer_steal(&gb);
  TEST_ASSERT_PTR_EQ(data, original, "stealing an unused buffer should return its allocation");
  TEST_ASSERT_PTR_EQ(gb.data, NULL, "buffer should not own the data any more");
  TEST_ASSERT_INT_EQ(gb.capacity, 0, "capacity should be 0 after steal");
  free(data);

  GrowableBuffer empty = {0};
  TEST_ASSERT_PTR_EQ(GrowableBuffer_steal(&empty), NULL, "stealing from an empty buffer");
}

int test_growable_buffer_main(void) {
  printf("Running GrowableBuffer tests...\n");

  testInitAndDone();
  printf("✓ Init and done test passed\n");

  testEnsureCapacity();
  printf("✓ Ensure capacity test passed\n");

  testAppend();
  printf("✓ Append test passed\n");

  testAppendChar();
  printf("✓ Append char test passed\n");

  testClear();
  printf("✓ Clear test passed\n");

  testAppendEmpty();
  printf("✓ Append empty test passed\n");

  testLargeGrowth();
  printf("✓ Large growth test passed\n");

  testDoneEdgeCases();
  printf("✓ Done edge cases test passed\n");

  testGrowFromZeroCapacity();
  printf("✓ Grow from zero capacity test passed\n");

  testGrowthPolicy();
  printf("✓ Growth policy test passed\n");

  testSteal();
  printf("✓ Steal test passed\n");

  printf("All GrowableBuffer tests passed!\n");
  return 0;
}
