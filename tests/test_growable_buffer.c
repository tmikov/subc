/// \file test_growable_buffer.c
/// Unit tests for GrowableBuffer module.

#include "growable_buffer.h"
#include "test_common.h"

#include <string.h>

/// Test basic initialization and cleanup.
static void testInitAndFree(void) {
  GrowableBuffer gb;

  // Test initialization
  growableBuffer_init(&gb, 1024);
  TEST_ASSERT_PTR_NE(gb.data, NULL, "data should be allocated");
  TEST_ASSERT_INT_EQ(gb.capacity, 1024, "capacity should match");
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be zero");

  // Test cleanup
  growableBuffer_free(&gb);
  TEST_ASSERT_PTR_EQ(gb.data, NULL, "data should be NULL after free");
  TEST_ASSERT_INT_EQ(gb.capacity, 0, "capacity should be zero after free");
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be zero after free");
}

/// Test capacity expansion.
static void testEnsureCapacity(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 100);

  // Should not expand if capacity is sufficient
  growableBuffer_ensureCapacity(&gb, 50);
  TEST_ASSERT_INT_EQ(gb.capacity, 100, "capacity should remain unchanged");

  // Should expand when more capacity is needed
  growableBuffer_ensureCapacity(&gb, 500);
  TEST_ASSERT(gb.capacity >= 500, "capacity should be at least 500");
  TEST_ASSERT(gb.capacity >= 200, "capacity should at least double");

  growableBuffer_free(&gb);
}

/// Test appending data.
static void testAppend(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 10);

  const char *data1 = "Hello";
  const char *data2 = ", World!";

  // Append first chunk
  growableBuffer_append(&gb, data1, strlen(data1));
  TEST_ASSERT_INT_EQ(gb.used, 5, "used should be 5");
  TEST_ASSERT(memcmp(gb.data, data1, 5) == 0, "data should match");

  // Append second chunk (should trigger expansion)
  growableBuffer_append(&gb, data2, strlen(data2));
  TEST_ASSERT_INT_EQ(gb.used, 13, "used should be 13");
  TEST_ASSERT(gb.capacity >= 13, "capacity should accommodate data");

  // Verify complete data
  char expected[] = "Hello, World!";
  TEST_ASSERT(memcmp(gb.data, expected, 13) == 0, "combined data should match");

  growableBuffer_free(&gb);
}

/// Test appending single characters.
static void testAppendChar(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 5);

  // Append some characters
  growableBuffer_appendChar(&gb, 'A');
  TEST_ASSERT_INT_EQ(gb.used, 1, "used should be 1");
  TEST_ASSERT_INT_EQ(gb.data[0], 'A', "character should match");

  // Append more characters to trigger expansion
  for (char c = 'B'; c <= 'J'; c++) {
    growableBuffer_appendChar(&gb, c);
  }

  TEST_ASSERT_INT_EQ(gb.used, 10, "used should be 10");
  TEST_ASSERT(gb.capacity >= 10, "capacity should accommodate data");

  // Verify data
  for (int i = 0; i < 10; i++) {
    TEST_ASSERT_INT_EQ(gb.data[i], 'A' + i, "character should match");
  }

  growableBuffer_free(&gb);
}

/// Test clearing the buffer.
static void testClear(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 100);

  // Add some data
  const char *data = "Test data";
  growableBuffer_append(&gb, data, strlen(data));
  TEST_ASSERT_INT_EQ(gb.used, 9, "used should be 9");

  // Clear and verify
  growableBuffer_clear(&gb);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should be 0 after clear");
  TEST_ASSERT_INT_EQ(gb.capacity, 100, "capacity should remain unchanged");
  TEST_ASSERT_PTR_NE(gb.data, NULL, "data pointer should remain valid");

  // Should be able to reuse after clear
  growableBuffer_append(&gb, "New", 3);
  TEST_ASSERT_INT_EQ(gb.used, 3, "should be able to append after clear");

  growableBuffer_free(&gb);
}

/// Test appending zero-length data.
static void testAppendEmpty(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 10);

  // Append zero bytes
  growableBuffer_append(&gb, "test", 0);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should remain 0");

  // Append NULL with zero size
  growableBuffer_append(&gb, NULL, 0);
  TEST_ASSERT_INT_EQ(gb.used, 0, "used should remain 0");

  growableBuffer_free(&gb);
}

/// Test large buffer growth.
static void testLargeGrowth(void) {
  GrowableBuffer gb;
  growableBuffer_init(&gb, 4);

  // Fill with pattern that will require multiple doublings
  const size_t targetSize = 1000;
  for (size_t i = 0; i < targetSize; i++) {
    char byte = (char)(i % 256);
    growableBuffer_appendChar(&gb, byte);
  }

  TEST_ASSERT_INT_EQ(gb.used, targetSize, "used should match target size");
  TEST_ASSERT(gb.capacity >= targetSize, "capacity should accommodate data");

  // Verify pattern
  for (size_t i = 0; i < targetSize; i++) {
    char expected = (char)(i % 256);
    TEST_ASSERT_INT_EQ(gb.data[i], expected, "data pattern should match");
  }

  growableBuffer_free(&gb);
}

/// Test free with NULL or uninitialized buffer.
static void testFreeEdgeCases(void) {
  // Should not crash with NULL
  growableBuffer_free(NULL);

  // Should not crash with uninitialized buffer
  GrowableBuffer gb = {0};
  growableBuffer_free(&gb);
}

int main(void) {
  printf("Running GrowableBuffer tests...\n");

  testInitAndFree();
  printf("✓ Init and free test passed\n");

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

  testFreeEdgeCases();
  printf("✓ Free edge cases test passed\n");

  printf("All GrowableBuffer tests passed!\n");
  return 0;
}