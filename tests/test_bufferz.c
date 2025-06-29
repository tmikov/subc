/// \file test_bufferz.c
/// Unit tests for BufferZ zero-terminated immutable buffer abstraction.

#include "BufferZ.h"
#include "test_common.h"

#include <string.h>

/// Global flag to track if custom destructor was called.
static int destructorCalled = 0;

/// Custom destructor for testing.
///
/// \param buffer The buffer being destroyed
/// \param context Pointer to the data that needs to be freed
static void testDestructor(const BufferZ *buffer, void *context) {
  destructorCalled = 1;
  TEST_ASSERT_PTR_NE(buffer, NULL, "destructor received null buffer");
  free(context);
}

/// Test basic BufferZ creation and accessor functions.
static void testBasicCreation(void) {
  const char *testStr = "Hello, World!";
  size_t len = strlen(testStr);

  // Allocate and copy test string
  char *ownedStr = malloc(len + 1);
  TEST_ASSERT_PTR_NE(ownedStr, NULL, "failed to allocate test string");
  strcpy(ownedStr, testStr);

  // Create BufferZ
  BufferZ *buffer = BufferZ_create(ownedStr, ownedStr + len, testDestructor, ownedStr);
  TEST_ASSERT_PTR_NE(buffer, NULL, "BufferZ_create should succeed");

  // Set ID and name for testing
  BufferZ_setId(buffer, 42);
  BufferZ_setName(buffer, "test buffer");

  // Test accessors
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(buffer), ownedStr, "start pointer should match");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(buffer), ownedStr + len, "end pointer should match");
  TEST_ASSERT_INT_EQ(BufferZ_getId(buffer), 42, "ID should match");
  TEST_ASSERT(strcmp(BufferZ_getName(buffer), "test buffer") == 0, "name should match");

  // Verify buffer content
  size_t bufferLen = BufferZ_getEnd(buffer) - BufferZ_getStart(buffer);
  TEST_ASSERT_INT_EQ(bufferLen, len, "buffer length should match");
  TEST_ASSERT(strncmp(BufferZ_getStart(buffer), testStr, len) == 0, "buffer content should match");

  // Clean up - should call destructor
  destructorCalled = 0;
  BufferZ_destroy(buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "destructor should have been called");
}

/// Test BufferZ with NULL custom destructor.
static void testNullDestructor(void) {
  const char *testStr = "Test";
  size_t len = strlen(testStr);

  // Allocate test string
  char *ownedStr = malloc(len + 1);
  TEST_ASSERT_PTR_NE(ownedStr, NULL, "failed to allocate test string");
  strcpy(ownedStr, testStr);

  // Create BufferZ with NULL destructor
  BufferZ *buffer = BufferZ_create(ownedStr, ownedStr + len, NULL, NULL);
  TEST_ASSERT_PTR_NE(buffer, NULL, "BufferZ_create should succeed with NULL destructor");

  // Test basic functionality with set ID
  BufferZ_setId(buffer, 123);
  TEST_ASSERT_INT_EQ(BufferZ_getId(buffer), 123, "ID should match");

  // Clean up - should not crash even with NULL destructor
  BufferZ_destroy(buffer);

  // We need to manually free since no destructor was called
  free(ownedStr);
}

/// Test BufferZ with invalid parameters.
static void testInvalidParameters(void) {
  char testStr[] = "test";

  // Test NULL start pointer
  BufferZ *buffer = BufferZ_create(NULL, testStr + 4, NULL, NULL);
  TEST_ASSERT_PTR_EQ(buffer, NULL, "should fail with NULL start pointer");

  // Test NULL end pointer
  buffer = BufferZ_create(testStr, NULL, NULL, NULL);
  TEST_ASSERT_PTR_EQ(buffer, NULL, "should fail with NULL end pointer");

  // Test end < start
  buffer = BufferZ_create(testStr + 2, testStr, NULL, NULL);
  TEST_ASSERT_PTR_EQ(buffer, NULL, "should fail when end < start");
}

/// Test accessor functions with NULL buffer.
static void testNullBufferAccessors(void) {
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(NULL), NULL, "getStart should return NULL for NULL buffer");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(NULL), NULL, "getEnd should return NULL for NULL buffer");
  TEST_ASSERT_INT_EQ(BufferZ_getId(NULL), 0, "getId should return 0 for NULL buffer");
  TEST_ASSERT_PTR_EQ(BufferZ_getName(NULL), NULL, "getName should return NULL for NULL buffer");

  // These should not crash
  BufferZ_setId(NULL, 42);
  BufferZ_setName(NULL, "test");
  BufferZ_destroy(NULL);
}

/// Test empty buffer (start == end).
static void testEmptyBuffer(void) {
  // Create a buffer with just null terminator
  char *emptyStr = malloc(1);
  TEST_ASSERT_PTR_NE(emptyStr, NULL, "failed to allocate empty string");
  emptyStr[0] = '\0';

  BufferZ *buffer = BufferZ_create(emptyStr, emptyStr, testDestructor, emptyStr);
  TEST_ASSERT_PTR_NE(buffer, NULL, "should create empty buffer successfully");

  // Test ID on empty buffer
  BufferZ_setId(buffer, 999);
  TEST_ASSERT_INT_EQ(BufferZ_getId(buffer), 999, "ID should be set correctly on empty buffer");

  // Test that it's truly empty
  TEST_ASSERT_INT_EQ(
      BufferZ_getEnd(buffer) - BufferZ_getStart(buffer), 0, "empty buffer should have zero length");
  TEST_ASSERT_PTR_EQ(
      BufferZ_getStart(buffer), BufferZ_getEnd(buffer), "start should equal end for empty buffer");

  destructorCalled = 0;
  BufferZ_destroy(buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "destructor should be called for empty buffer");
}

int main(void) {
  printf("Running BufferZ tests...\n");

  testBasicCreation();
  printf("✓ Basic creation test passed\n");

  testNullDestructor();
  printf("✓ NULL destructor test passed\n");

  testInvalidParameters();
  printf("✓ Invalid parameters test passed\n");

  testNullBufferAccessors();
  printf("✓ NULL buffer accessors test passed\n");

  testEmptyBuffer();
  printf("✓ Empty buffer test passed\n");

  printf("All BufferZ tests passed!\n");
  return 0;
}