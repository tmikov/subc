/// \file test_bufferz.c
/// Unit tests for BufferZ zero-terminated immutable buffer abstraction.

#include "BufferZ.h"
#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Number of times the custom destructor was called.
static int destructorCalled = 0;

/// The fields the custom destructor expects to see in the BufferZ being destroyed.
static BufferZ expectedAtDestroy;

/// Whether the BufferZ passed to the last custom destructor call matched expectedAtDestroy.
static int fieldsIntactAtDestroy = 0;

/// Custom destructor for testing. Records whether the fields match expectedAtDestroy (checked
/// before freeing, so no freed pointer is compared), then frees the context.
///
/// \param buffer The buffer being destroyed
/// \param context Pointer to the data that needs to be freed
static void testDestructor(const BufferZ *buffer, void *context) {
  ++destructorCalled;
  TEST_ASSERT_PTR_NE(buffer, NULL, "destructor received null buffer");
  fieldsIntactAtDestroy = buffer->start == expectedAtDestroy.start &&
      buffer->end == expectedAtDestroy.end && buffer->id == expectedAtDestroy.id &&
      buffer->customDestroy == expectedAtDestroy.customDestroy &&
      buffer->context == expectedAtDestroy.context && context == expectedAtDestroy.context;
  free(context);
}

/// Finalize \p buffer, which must use testDestructor, and check that the destructor ran once and
/// saw the fields the buffer had before BufferZ_done().
///
/// \param buffer The buffer to finalize
static void doneAndCheckDestructor(BufferZ *buffer) {
  expectedAtDestroy = *buffer;
  destructorCalled = 0;
  fieldsIntactAtDestroy = 0;
  BufferZ_done(buffer);
  TEST_ASSERT_INT_EQ(destructorCalled, 1, "destructor should have been called once");
  TEST_ASSERT(fieldsIntactAtDestroy, "destructor should see the fields intact");
}

/// Test basic BufferZ creation and accessor functions.
static void testBasicCreation(void) {
  const char *testStr = "Hello, World!";
  size_t len = strlen(testStr);

  char *ownedStr = xstrdup(testStr);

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
  doneAndCheckDestructor(&buffer);
}

/// Test BufferZ with NULL custom destructor.
static void testNullDestructor(void) {
  const char *testStr = "Test";
  size_t len = strlen(testStr);

  char *ownedStr = xstrdup(testStr);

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

/// Test that the standard malloc destructor frees the data (checked by the sanitizer build).
static void testStandardMallocDestructor(void) {
  char *data = xstrdup("malloced");
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 8, BufferZ_standardMallocDestructor, NULL);
  BufferZ_done(&buffer);
  TEST_ASSERT_PTR_EQ(BufferZ_getStart(&buffer), NULL, "done should leave the buffer empty");
}

/// Test that the asserted preconditions abort. Only when asserts are enabled.
static void testInvalidParameters(void) {
#ifndef NDEBUG
  static const char str[] = "abc";
  BufferZ buffer;
  TEST_ASSERT_ABORTS(
      BufferZ_init(&buffer, NULL, str, NULL, NULL), "init should reject a NULL start");
  TEST_ASSERT_ABORTS(BufferZ_init(&buffer, str, NULL, NULL, NULL), "init should reject a NULL end");
  // Both pointers are at a zero byte, so only the ordering check can reject this.
  static const char twoZeros[2] = {0, 0};
  TEST_ASSERT_ABORTS(
      BufferZ_init(&buffer, twoZeros + 1, twoZeros, NULL, NULL),
      "init should reject end before start");
  TEST_ASSERT_ABORTS(
      BufferZ_init(&buffer, str, str + 2, NULL, NULL),
      "init should reject an end that is not at a zero terminator");

  BufferZ_init(&buffer, str, str + 3, NULL, NULL);
  TEST_ASSERT_ABORTS(BufferZ_moveInit(&buffer, &buffer), "moveInit should reject dest == src");
  TEST_ASSERT_ABORTS(
      BufferZ_standardMallocDestructor(NULL, NULL),
      "the malloc destructor should reject a NULL buffer");
  BufferZ_done(&buffer);
#endif
}

/// Test empty buffer (start == end).
static void testEmptyBuffer(void) {
  // Create a buffer with just null terminator
  char *emptyStr = xstrdup("");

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

  doneAndCheckDestructor(&buffer);
}

/// Test that done leaves the buffer empty with an invalid id, and that a second done is harmless.
static void testDoneResetsState(void) {
  char *data = xstrdup("abc");
  BufferZ buffer;
  BufferZ_init(&buffer, data, data + 3, testDestructor, data);
  TEST_ASSERT_INT_EQ(BufferZ_getId(&buffer), INVALID_BUFFER_ID, "init should set an invalid id");
  // 0 is a valid SourceMgr id; done must not leave it behind.
  BufferZ_setId(&buffer, 0);

  doneAndCheckDestructor(&buffer);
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
  // The destructor sees the moved fields, including the id.
  doneAndCheckDestructor(&dest);
}

int test_bufferz_main(void) {
  printf("Running BufferZ tests...\n");

  testBasicCreation();
  printf("✓ Basic creation test passed\n");

  testNullDestructor();
  printf("✓ NULL destructor test passed\n");

  testStandardMallocDestructor();
  printf("✓ Standard malloc destructor test passed\n");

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
