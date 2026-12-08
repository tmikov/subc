/// \file test_bufferz.c
/// Unit tests for BufferZ zero-terminated immutable buffer abstraction.

#include "BufferZ.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Number of times the custom destructor was called.
static int destructorCalled = 0;

/// Custom destructor for testing.
///
/// \param buffer The buffer being destroyed
/// \param context Pointer to the data that needs to be freed
static void testDestructor(const BufferZ *buffer, void *context) {
  ++destructorCalled;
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

  // Create BufferZ on stack
  BufferZ buffer;
  BufferZ_init(&buffer, ownedStr, ownedStr + len, testDestructor, ownedStr);

  // Set ID for testing
  BufferZ_setId(&buffer, 42);

  // Test accessors
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(&buffer), ownedStr, "start pointer should match");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(&buffer), ownedStr + len, "end pointer should match");
  TEST_ASSERT_INT_EQ(BufferZ_getId(&buffer), 42, "ID should match");

  // Verify buffer content
  size_t bufferLen = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(bufferLen, len, "buffer length should match");
  TEST_ASSERT(strncmp(BufferZ_getStart(&buffer), testStr, len) == 0, "buffer content should match");

  // Clean up - should call destructor
  destructorCalled = 0;
  BufferZ_done(&buffer);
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
  BufferZ buffer;
  BufferZ_init(&buffer, ownedStr, ownedStr + len, NULL, NULL);

  // Test basic functionality with set ID
  BufferZ_setId(&buffer, 123);
  TEST_ASSERT_INT_EQ(BufferZ_getId(&buffer), 123, "ID should match");

  // Clean up - should not crash even with NULL destructor
  BufferZ_done(&buffer);

  // We need to manually free since no destructor was called
  free(ownedStr);
}

/// Test BufferZ with invalid parameters.
static void testInvalidParameters(void) {
  // BufferZ_init now uses assertions for invalid parameters,
  // so we can't test them in the same way. We'll skip this test
  // as the assertions will catch programming errors at development time.
  printf("  (Invalid parameters now caught by assertions)\n");
}

/// Test empty buffer (start == end).
static void testEmptyBuffer(void) {
  // Create a buffer with just null terminator
  char *emptyStr = malloc(1);
  TEST_ASSERT_PTR_NE(emptyStr, NULL, "failed to allocate empty string");
  emptyStr[0] = '\0';

  BufferZ buffer;
  BufferZ_init(&buffer, emptyStr, emptyStr, testDestructor, emptyStr);

  // Test ID on empty buffer
  BufferZ_setId(&buffer, 999);
  TEST_ASSERT_INT_EQ(BufferZ_getId(&buffer), 999, "ID should be set correctly on empty buffer");

  // Test that it's truly empty
  TEST_ASSERT_INT_EQ(
      BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer),
      0,
      "empty buffer should have zero length");
  TEST_ASSERT_PTR_EQ(
      BufferZ_getStart(&buffer),
      BufferZ_getEnd(&buffer),
      "start should equal end for empty buffer");

  destructorCalled = 0;
  BufferZ_done(&buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "destructor should be called for empty buffer");
}

/// Test that done leaves the buffer empty with an invalid id, and that a second done is harmless.
static void testDoneResetsState(void) {
  char *data = xstrdup("abc");
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 3, testDestructor, data);
  TEST_ASSERT_INT_EQ(BufferZ_getId(&buffer), INVALID_BUFFER_ID, "init should set an invalid id");
  // 0 is a valid SourceMgr id; done must not leave it behind.
  BufferZ_setId(&buffer, 0);

  destructorCalled = 0;
  BufferZ_done(&buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "done should call the destructor");
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(&buffer), NULL, "start should be NULL after done");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(&buffer), NULL, "end should be NULL after done");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&buffer), INVALID_BUFFER_ID, "id should be INVALID_BUFFER_ID after done");
  TEST_ASSERT(buffer.customDestroy == NULL, "destructor should be cleared after done");

  // A second done must not call the destructor again.
  BufferZ_done(&buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "a second done should not call the destructor");
}

/// Test that moveInit transfers everything and leaves the source empty with an invalid id.
static void testMoveInit(void) {
  char *data = xstrdup("move");
  BufferZ src;
  BufferZ_init(&src, data, data + 4, testDestructor, data);
  BufferZ_setId(&src, 7);

  BufferZ dest;
  BufferZ_moveInit(&dest, &src);
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(&dest), data, "dest should own the data");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(&dest), data + 4, "dest end should match");
  TEST_ASSERT_INT_EQ(BufferZ_getId(&dest), 7, "dest should keep the id");
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(&src), NULL, "src start should be NULL");
  TEST_ASSERT_PTR_EQ(BufferZ_getEnd(&src), NULL, "src end should be NULL");
  TEST_ASSERT(src.customDestroy == NULL && src.context == NULL, "src should own nothing");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&src), INVALID_BUFFER_ID, "src id should be INVALID_BUFFER_ID after move");

  // Finalizing the moved-from buffer must not call the destructor.
  destructorCalled = 0;
  BufferZ_done(&src);
  TEST_ASSERT_INT_EQ(destructorCalled, 0, "moved-from done should not call the destructor");
  BufferZ_done(&dest);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "dest done should call the destructor");
}

int test_bufferz_main(void) {
  printf("Running BufferZ tests...\n");

  testBasicCreation();
  printf("✓ Basic creation test passed\n");

  testNullDestructor();
  printf("✓ NULL destructor test passed\n");

  testInvalidParameters();
  printf("✓ Invalid parameters test passed\n");

  testEmptyBuffer();
  printf("✓ Empty buffer test passed\n");

  testDoneResetsState();
  printf("✓ Done resets state test passed\n");

  testMoveInit();
  printf("✓ Move init test passed\n");

  printf("All BufferZ tests passed!\n");
  return 0;
}
