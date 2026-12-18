/// \file test_xmalloc.c
/// Unit tests for xmalloc memory allocation wrappers.

#include "test_common.h"
#include "xmalloc.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/// Test basic xmalloc functionality.
static void testXmalloc(void) {
  // Test normal allocation
  void *ptr = xmalloc(100);
  TEST_ASSERT_PTR_NE(ptr, NULL, "xmalloc should never return NULL");

  // Write to the memory to ensure it's valid
  memset(ptr, 0x42, 100);
  char *bytes = (char *)ptr;
  TEST_ASSERT_INT_EQ(bytes[0], 0x42, "memory should be writable");
  TEST_ASSERT_INT_EQ(bytes[99], 0x42, "memory should be writable");

  free(ptr);
}

/// Call xcalloc with a size that overflows size_t. It must abort instead of returning.
static void callOverflowingXcalloc(void) {
  free(xcalloc(SIZE_MAX / 2 + 1, 4));
}

/// Run a function in a child process, capturing what it writes to stderr.
///
/// \param fn the function to run; it is expected to abort
/// \param out receives the child's stderr output, zero-terminated (must not be NULL)
/// \param outSize the size of \p out in bytes (at least 1)
/// \return true if the child was killed by SIGABRT
static bool runCapturingStderr(void (*fn)(void), char *out, size_t outSize) {
  int fds[2];
  TEST_ASSERT(pipe(fds) == 0, "pipe should succeed");
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    close(fds[0]);
    if (dup2(fds[1], STDERR_FILENO) < 0)
      _exit(2);
    testDisableCoreDumps();
    alarm(TEST_ABORT_TIMEOUT);
    fn();
    _exit(0);
  }
  close(fds[1]);
  size_t len = 0;
  ssize_t n;
  while (len + 1 < outSize && (n = read(fds[0], out + len, outSize - 1 - len)) > 0)
    len += (size_t)n;
  out[len] = '\0';
  close(fds[0]);
  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid should succeed");
  return WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT;
}

/// Test xcalloc functionality.
static void testXcalloc(void) {
  // Test normal allocation
  int *arr = xcalloc(10, sizeof(int));
  TEST_ASSERT_PTR_NE(arr, NULL, "xcalloc should never return NULL");

  // Verify zero initialization
  for (int i = 0; i < 10; i++) {
    TEST_ASSERT_INT_EQ(arr[i], 0, "xcalloc should zero-initialize memory");
  }

  // Write to the memory to ensure it's valid
  for (int i = 0; i < 10; i++) {
    arr[i] = i + 1;
  }

  for (int i = 0; i < 10; i++) {
    TEST_ASSERT_INT_EQ(arr[i], i + 1, "memory should be writable");
  }

  free(arr);

  // Check the message too: when calloc() itself rejects the size, xcalloc also aborts, but
  // reports a failed allocation instead.
  char message[256];
  TEST_ASSERT(
      runCapturingStderr(callOverflowingXcalloc, message, sizeof(message)),
      "xcalloc should abort when the size overflows");
  TEST_ASSERT(
      strstr(message, "xcalloc: size of") != NULL && strstr(message, "overflows") != NULL,
      "xcalloc should report the overflow itself");
}

/// Test xrealloc functionality.
static void testXrealloc(void) {
  // Start with a small allocation
  char *ptr = xmalloc(50);
  strcpy(ptr, "Hello, World!");

  // Expand the allocation
  ptr = xrealloc(ptr, 100);
  TEST_ASSERT_PTR_NE(ptr, NULL, "xrealloc should never return NULL");
  TEST_ASSERT(strcmp(ptr, "Hello, World!") == 0, "data should be preserved");

  // Write to the new space
  strcat(ptr, " Extended!");
  TEST_ASSERT(strcmp(ptr, "Hello, World! Extended!") == 0, "expanded memory should work");

  // Shrink the allocation
  ptr = xrealloc(ptr, 30);
  TEST_ASSERT_PTR_NE(ptr, NULL, "xrealloc shrink should work");
  ptr[29] = '\0'; // Ensure null termination after shrink
  TEST_ASSERT(
      strncmp(ptr, "Hello, World! Extended!", 29) == 0, "data should be preserved when shrinking");

  free(ptr);
}

/// Test xrealloc with NULL pointer (should behave like malloc).
static void testXreallocFromNull(void) {
  char *ptr = xrealloc(NULL, 50);
  TEST_ASSERT_PTR_NE(ptr, NULL, "xrealloc from NULL should work like malloc");

  strcpy(ptr, "Created from NULL");
  TEST_ASSERT(strcmp(ptr, "Created from NULL") == 0, "memory should be valid");

  free(ptr);
}

/// Test xstrdup functionality.
static void testXstrdup(void) {
  const char *original = "Test string for duplication";
  char *copy = xstrdup(original);

  TEST_ASSERT_PTR_NE(copy, NULL, "xstrdup should never return NULL");
  TEST_ASSERT_PTR_NE(copy, original, "xstrdup should return different pointer");
  TEST_ASSERT(strcmp(copy, original) == 0, "duplicated string should match original");

  // Modify the copy to ensure it's independent
  copy[0] = 'X';
  TEST_ASSERT_INT_EQ(original[0], 'T', "original should be unchanged");
  TEST_ASSERT_INT_EQ(copy[0], 'X', "copy should be modified");

  free(copy);
}

/// Test that zero-size requests still return distinct, usable, non-NULL blocks.
///
/// This is a contract test: common C libraries already return unique non-NULL pointers for
/// zero-size requests, so it only catches a regression where malloc(0) returns NULL.
static void testZeroSize(void) {
  char *ptr1 = xmalloc(0);
  char *ptr2 = xcalloc(0, 1);
  char *ptr3 = xcalloc(1, 0);
  char *ptr4 = xrealloc(NULL, 0);
  TEST_ASSERT_PTR_NE(ptr1, NULL, "xmalloc(0) must not return NULL");
  TEST_ASSERT_PTR_NE(ptr2, NULL, "xcalloc(0, 1) must not return NULL");
  TEST_ASSERT_PTR_NE(ptr3, NULL, "xcalloc(1, 0) must not return NULL");
  TEST_ASSERT_PTR_NE(ptr4, NULL, "xrealloc(NULL, 0) must not return NULL");
  TEST_ASSERT(
      ptr1 != ptr2 && ptr1 != ptr3 && ptr1 != ptr4 && ptr2 != ptr3 && ptr2 != ptr4 && ptr3 != ptr4,
      "zero-size blocks must be distinct");
  TEST_ASSERT_INT_EQ(ptr2[0], 0, "xcalloc(0, 1) must return a zeroed byte");
  TEST_ASSERT_INT_EQ(ptr3[0], 0, "xcalloc(1, 0) must return a zeroed byte");

  // At least one byte must be usable.
  ptr1[0] = 'a';
  ptr4[0] = 'd';
  TEST_ASSERT_INT_EQ(ptr1[0], 'a', "xmalloc(0) block must hold one byte");
  TEST_ASSERT_INT_EQ(ptr4[0], 'd', "xrealloc(NULL, 0) block must hold one byte");

  free(ptr1);
  free(ptr2);
  free(ptr3);
  free(ptr4);
}

/// Test that xrealloc(p, 0) keeps a valid block instead of freeing it.
static void testXreallocToZero(void) {
  char *ptr = xmalloc(100);
  ptr[0] = 'x';
  ptr = xrealloc(ptr, 0);
  TEST_ASSERT_PTR_NE(ptr, NULL, "xrealloc(p, 0) must not return NULL");
  TEST_ASSERT_INT_EQ(ptr[0], 'x', "xrealloc(p, 0) must preserve the first byte");

  // The block can be grown again.
  ptr = xrealloc(ptr, 10);
  TEST_ASSERT_INT_EQ(ptr[0], 'x', "data should be preserved after growing from size 0");
  free(ptr);
}

/// Test xmallocArray/xreallocArray, including aborting when the size overflows.
static void testArrays(void) {
  int *arr = xmallocArray(10, sizeof(int));
  for (int i = 0; i < 10; ++i)
    arr[i] = i;
  arr = xreallocArray(arr, 20, sizeof(int));
  arr[19] = 19;
  TEST_ASSERT_INT_EQ(arr[9], 9, "xreallocArray should preserve the contents");
  free(arr);

  void *empty = xmallocArray(0, sizeof(int));
  TEST_ASSERT_PTR_NE(empty, NULL, "a zero-sized array should still be a block");
  free(empty);

  TEST_ASSERT_ABORTS(
      xmallocArray(SIZE_MAX / 4 + 1, 4), "xmallocArray should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      xreallocArray(NULL, SIZE_MAX / 2 + 1, 2),
      "xreallocArray should abort when the size overflows");
}

int test_xmalloc_main(void) {
  printf("Running xmalloc tests...\n");

  testXmalloc();
  printf("✓ xmalloc test passed\n");

  testXcalloc();
  printf("✓ xcalloc test passed\n");

  testXrealloc();
  printf("✓ xrealloc test passed\n");

  testXreallocFromNull();
  printf("✓ xrealloc from NULL test passed\n");

  testXstrdup();
  printf("✓ xstrdup test passed\n");

  testZeroSize();
  printf("✓ Zero size allocation test passed\n");

  testXreallocToZero();
  printf("✓ xrealloc to zero test passed\n");

  testArrays();
  printf("✓ Array allocation test passed\n");

  printf("All xmalloc tests passed!\n");
  return 0;
}
