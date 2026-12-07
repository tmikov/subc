/// \file test_file_reader.c
/// Unit tests for file reading utilities.

#include <fcntl.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "FileReader.h"
#include "test_common.h"

/// Creates a temporary file with the given content.
///
/// \param content The content to write to the file
/// \param path Buffer to store the temporary file path
/// \return File descriptor of the created file, or -1 on error
static int createTempFile(const char *content, char *path) {
  strcpy(path, "/tmp/test_file_reader_XXXXXX");
  int fd = mkstemp(path);
  if (fd < 0) {
    return -1;
  }

  size_t len = strlen(content);
  if (write(fd, content, len) != (ssize_t)len) {
    close(fd);
    unlink(path);
    return -1;
  }

  // Rewind to beginning
  lseek(fd, 0, SEEK_SET);
  return fd;
}

/// Test reading a simple file by file descriptor.
static void testReadFd(void) {
  char tempPath[256];
  const char *content = "Hello, file reader!";

  int fd = createTempFile(content, tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  BufferZ buffer;
  bool success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(success, "FileReader_readFd should succeed");

  // Verify content
  const char *data = BufferZ_getStart(&buffer);
  size_t len = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(len, strlen(content), "buffer length should match");
  TEST_ASSERT(strcmp(data, content) == 0, "buffer content should match");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&buffer),
      INVALID_BUFFER_ID,
      "buffer ID should be INVALID_BUFFER_ID by default");

  // Clean up
  BufferZ_done(&buffer);
  close(fd);
  unlink(tempPath);
}

/// Test reading a file by path.
static void testReadPath(void) {
  char tempPath[256];
  const char *content = "Reading by path works!";

  int fd = createTempFile(content, tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");
  close(fd); // Close so we can open by path

  BufferZ buffer;
  bool success = FileReader_readPath(tempPath, &buffer);
  TEST_ASSERT(success, "FileReader_readPath should succeed");

  // Verify content
  const char *data = BufferZ_getStart(&buffer);
  TEST_ASSERT(strcmp(data, content) == 0, "buffer content should match");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&buffer),
      INVALID_BUFFER_ID,
      "buffer ID should be INVALID_BUFFER_ID by default");

  // Clean up
  BufferZ_done(&buffer);
  unlink(tempPath);
}

/// Test reading an empty file.
static void testReadEmptyFile(void) {
  char tempPath[256];
  int fd = createTempFile("", tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  BufferZ buffer;
  bool success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(success, "should read empty file successfully");

  // Verify empty content
  size_t len = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(len, 0, "empty file should have zero length");
  TEST_ASSERT(*BufferZ_getStart(&buffer) == '\0', "empty buffer should start with null");

  // Clean up
  BufferZ_done(&buffer);
  close(fd);
  unlink(tempPath);
}

/// Test reading a large file that requires buffer growth.
static void testReadLargeFile(void) {
  char tempPath[256];
  strcpy(tempPath, "/tmp/test_file_reader_large_XXXXXX");
  int fd = mkstemp(tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  // Write 10KB of data (larger than initial 4KB buffer)
  const int size = 10 * 1024;
  char *largeContent = malloc(size + 1);
  TEST_ASSERT_PTR_NE(largeContent, NULL, "failed to allocate test data");

  // Fill with pattern
  for (int i = 0; i < size; i++) {
    largeContent[i] = 'A' + (i % 26);
  }
  largeContent[size] = '\0';

  ssize_t written = write(fd, largeContent, size);
  TEST_ASSERT_INT_EQ(written, size, "failed to write test data");

  // Rewind and read
  lseek(fd, 0, SEEK_SET);
  BufferZ buffer;
  bool success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(success, "should read large file successfully");

  // Verify content
  size_t len = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(len, (size_t)size, "buffer length should match large file");
  TEST_ASSERT(
      memcmp(BufferZ_getStart(&buffer), largeContent, size) == 0,
      "large file content should match");

  // Clean up
  free(largeContent);
  BufferZ_done(&buffer);
  close(fd);
  unlink(tempPath);
}

/// Test reading from a pipe (non-seekable).
static void testReadPipe(void) {
  int pipefd[2];
  TEST_ASSERT(pipe(pipefd) == 0, "failed to create pipe");

  const char *content = "Data from pipe!";

  // Write to pipe in child process
  pid_t pid = fork();
  if (pid == 0) {
    // Child: write and exit
    close(pipefd[0]);
    ssize_t written = write(pipefd[1], content, strlen(content));
    close(pipefd[1]);
    // _exit() rather than exit(), so the child doesn't flush a copy of the parent's stdout buffer.
    _exit(written == (ssize_t)strlen(content) ? 0 : 1);
  }

  TEST_ASSERT(pid > 0, "fork failed");

  // Parent: read from pipe
  close(pipefd[1]);
  BufferZ buffer;
  bool success = FileReader_readFd(pipefd[0], &buffer);
  TEST_ASSERT(success, "should read from pipe successfully");

  // Verify content
  TEST_ASSERT(strcmp(BufferZ_getStart(&buffer), content) == 0, "pipe content should match");

  // Clean up
  BufferZ_done(&buffer);
  close(pipefd[0]);

  // Wait for child
  int status;
  wait(&status);
}

/// Test error handling for invalid file descriptor.
static void testInvalidFd(void) {
  BufferZ buffer;
  bool success = FileReader_readFd(-1, &buffer);
  TEST_ASSERT(!success, "should fail with invalid fd");

  // Try a closed fd
  int fd = open("/dev/null", O_RDONLY);
  TEST_ASSERT(fd >= 0, "failed to open /dev/null");
  close(fd);

  success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(!success, "should fail with closed fd");
}

/// Test error handling for invalid path.
static void testInvalidPath(void) {
  BufferZ buffer;
  bool success = FileReader_readPath(NULL, &buffer);
  TEST_ASSERT(!success, "should fail with NULL path");

  success = FileReader_readPath("/this/path/should/not/exist/ever", &buffer);
  TEST_ASSERT(!success, "should fail with non-existent path");

  // Try a directory
  success = FileReader_readPath("/tmp", &buffer);
  TEST_ASSERT(!success, "should fail when reading directory");
}

/// Test destructor for test purposes.
///
/// \param buffer The buffer being destroyed (unused)
/// \param context Pointer to the data that needs to be freed
static void testDestructor(const BufferZ *buffer, void *context) {
  (void)buffer; // Unused parameter
  free(context);
}

/// Test memory mapping optimization for non-page-aligned files.
static void testMmapOptimization(void) {
  char tempPath[256];

  // Create content that will likely not be page-aligned
  // Most page sizes are 4KB or larger, so a few hundred bytes should work
  const char *baseContent = "Memory mapping test content for optimization verification. ";
  char *content = malloc(1000);
  TEST_ASSERT_PTR_NE(content, NULL, "failed to allocate test content");

  // Fill with repeated content to create a specific size
  size_t contentLen = 0;
  while (contentLen + strlen(baseContent) < 950) { // Leave room for variation
    strcpy(content + contentLen, baseContent);
    contentLen += strlen(baseContent);
  }
  content[contentLen] = '\0';

  int fd = createTempFile(content, tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  // Verify file size is not page-aligned (requirement for mmap optimization)
  struct stat fileStat;
  TEST_ASSERT(fstat(fd, &fileStat) == 0, "fstat should succeed");
  long pageSize = getpagesize();
  TEST_ASSERT(pageSize > 0, "getpagesize should return positive value");

  // If the file happens to be page-aligned, skip this test
  if (fileStat.st_size % pageSize == 0) {
    printf("   (Skipping mmap test - file is page-aligned)\n");
    close(fd);
    unlink(tempPath);
    free(content);
    return;
  }

  BufferZ buffer;
  bool success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(success, "FileReader_readFd should succeed");

  // Verify exact content match
  const char *data = BufferZ_getStart(&buffer);
  size_t len = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(len, contentLen, "buffer length should exactly match content");
  TEST_ASSERT(strcmp(data, content) == 0, "buffer content should exactly match");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&buffer),
      INVALID_BUFFER_ID,
      "buffer ID should be INVALID_BUFFER_ID by default");

  // Clean up
  BufferZ_done(&buffer);
  close(fd);
  unlink(tempPath);
  free(content);
}

/// Test seekable file optimization with precise size allocation.
static void testSeekableOptimization(void) {
  char tempPath[256];
  // Create a file with exact known content
  const char *content = "Seekable file test content for optimization verification.";
  size_t contentLen = strlen(content);

  int fd = createTempFile(content, tempPath);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  // Verify file is recognized as regular and seekable
  struct stat fileStat;
  TEST_ASSERT(fstat(fd, &fileStat) == 0, "fstat should succeed");
  TEST_ASSERT(S_ISREG(fileStat.st_mode), "should be regular file");
  TEST_ASSERT_INT_EQ((size_t)fileStat.st_size, contentLen, "file size should match content");

  BufferZ buffer;
  bool success = FileReader_readFd(fd, &buffer);
  TEST_ASSERT(success, "FileReader_readFd should succeed");

  // Verify exact content match (ensures optimized path worked correctly)
  const char *data = BufferZ_getStart(&buffer);
  size_t len = BufferZ_getEnd(&buffer) - BufferZ_getStart(&buffer);
  TEST_ASSERT_INT_EQ(len, contentLen, "buffer length should exactly match file size");
  TEST_ASSERT(strcmp(data, content) == 0, "buffer content should exactly match");
  TEST_ASSERT_INT_EQ(
      BufferZ_getId(&buffer),
      INVALID_BUFFER_ID,
      "buffer ID should be INVALID_BUFFER_ID by default");

  // Clean up
  BufferZ_done(&buffer);
  close(fd);
  unlink(tempPath);
}

/// Test that file reader handles destructor correctly.
static void testDestructorHandling(void) {
  // Create a buffer using a test destructor
  char *data = malloc(100);
  TEST_ASSERT_PTR_NE(data, NULL, "allocation should succeed");
  strcpy(data, "Test data");

  BufferZ buffer;
  BufferZ_init(&buffer, data, data + strlen(data), testDestructor, data);

  // Destroy should free the data via test destructor
  BufferZ_done(&buffer);
  // If this doesn't crash, the destructor worked
}

int test_file_reader_main(void) {
  printf("Running file_reader tests...\n");

  testReadFd();
  printf("✓ Read file descriptor test passed\n");

  testReadPath();
  printf("✓ Read path test passed\n");

  testReadEmptyFile();
  printf("✓ Empty file test passed\n");

  testReadLargeFile();
  printf("✓ Large file test passed\n");

  testReadPipe();
  printf("✓ Pipe reading test passed\n");

  testInvalidFd();
  printf("✓ Invalid file descriptor test passed\n");

  testInvalidPath();
  printf("✓ Invalid path test passed\n");

  testMmapOptimization();
  printf("✓ Memory mapping optimization test passed\n");

  testSeekableOptimization();
  printf("✓ Seekable optimization test passed\n");

  testDestructorHandling();
  printf("✓ Destructor handling test passed\n");

  printf("All file_reader tests passed!\n");
  return 0;
}