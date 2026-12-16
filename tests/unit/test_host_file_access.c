/// \file test_host_file_access.c
/// Unit tests for HostFileAccess, on files in a temporary directory.

#include "HostFileAccess.h"
#include "test_common.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/// The content of the regular file "file".
static const char s_fileContent[] = "first line\nsecond line\n";

/// The names of everything the test makes in its directory, removed in this order.
static const char *const s_names[] = {"file", "other", "link", "fifo", "dir"};

/// Number of entries in s_names.
#define NUM_NAMES (sizeof(s_names) / sizeof(s_names[0]))

/// The first check that failed, or NULL. Checks do not stop the test, so that the temporary
/// files are always removed; the test asserts on this once at the end.
static const char *s_failure;

/// The line of the first check that failed.
static int s_failureLine;

/// Record \p message as the failure unless \p cond holds or a failure was already recorded.
#define CHECK(cond, message)     \
  do {                           \
    if (!(cond) && !s_failure) { \
      s_failure = (message);     \
      s_failureLine = __LINE__;  \
    }                            \
  } while (0)

/// Size of the path buffers.
#define PATH_SIZE 256

/// Fill \p path with the path of \p name in \p dir.
///
/// \param path the buffer to fill, at least PATH_SIZE bytes.
/// \param dir the temporary directory.
/// \param name the name of the entry.
static void makePath(char *path, const char *dir, const char *name) {
  snprintf(path, PATH_SIZE, "%s/%s", dir, name);
}

/// Write \p content to a new regular file at \p path.
///
/// \return true on success.
static bool writeFile(const char *path, const char *content) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  size_t len = strlen(content);
  bool ok = fwrite(content, 1, len, f) == len;
  return fclose(f) == 0 && ok;
}

/// Make every file the test uses in \p dir.
///
/// \return true on success.
static bool makeFiles(const char *dir) {
  char path[PATH_SIZE];
  makePath(path, dir, "file");
  if (!writeFile(path, s_fileContent))
    return false;
  makePath(path, dir, "other");
  if (!writeFile(path, "other\n"))
    return false;
  makePath(path, dir, "link");
  if (symlink("file", path) != 0)
    return false;
  makePath(path, dir, "fifo");
  if (mkfifo(path, 0600) != 0)
    return false;
  makePath(path, dir, "dir");
  return mkdir(path, 0700) == 0;
}

/// Remove everything the test may have made in \p dir, and \p dir itself.
static void removeFiles(const char *dir) {
  char path[PATH_SIZE];
  for (size_t i = 0; i != NUM_NAMES; ++i) {
    makePath(path, dir, s_names[i]);
    if (unlink(path) != 0)
      rmdir(path);
  }
  rmdir(dir);
}

/// Check status() and read() of a regular file.
static void checkRegular(const FileAccess *fa, const char *dir) {
  char path[PATH_SIZE];
  makePath(path, dir, "file");

  FileStatus st = {0};
  CHECK(fa->status(fa->context, path, &st), "status() of a regular file should succeed");
  CHECK(st.kind == FILE_KIND_REGULAR, "a regular file should be FILE_KIND_REGULAR");

  BufferZ first, second;
  const char *error = NULL;
  bool ok1 = fa->read(fa->context, path, &first, &error);
  CHECK(ok1, "read() of a regular file should succeed");
  bool ok2 = fa->read(fa->context, path, &second, &error);
  CHECK(ok2, "a second read() of a regular file should succeed");
  if (ok1) {
    size_t len = sizeof(s_fileContent) - 1;
    CHECK(
        (size_t)(BufferZ_getEnd(&first) - BufferZ_getStart(&first)) == len &&
            memcmp(BufferZ_getStart(&first), s_fileContent, len) == 0,
        "read() should return the bytes of the file");
    CHECK(*BufferZ_getEnd(&first) == '\0', "the content should be followed by a zero byte");
  }
  if (ok1 && ok2)
    CHECK(
        BufferZ_getStart(&first) != BufferZ_getStart(&second),
        "two reads should return two different addresses");
  if (ok1)
    BufferZ_done(&first);
  if (ok2)
    BufferZ_done(&second);
}

/// Check status() and read() of a directory.
static void checkDirectory(const FileAccess *fa, const char *dir) {
  char path[PATH_SIZE];
  makePath(path, dir, "dir");

  FileStatus st = {0};
  CHECK(fa->status(fa->context, path, &st), "status() of a directory should succeed");
  CHECK(st.kind == FILE_KIND_DIRECTORY, "a directory should be FILE_KIND_DIRECTORY");

  BufferZ content;
  const char *error = NULL;
  bool ok = fa->read(fa->context, path, &content, &error);
  CHECK(!ok, "read() of a directory should fail");
  if (ok)
    BufferZ_done(&content);
  else
    CHECK(error && error[0] != '\0', "a failed read() should give a reason");
}

/// Check status() and read() of a path that does not exist.
static void checkMissing(const FileAccess *fa, const char *dir) {
  char path[PATH_SIZE];
  makePath(path, dir, "missing");

  FileStatus st = {0};
  CHECK(!fa->status(fa->context, path, &st), "status() of a missing path should fail");

  BufferZ content;
  const char *error = NULL;
  bool ok = fa->read(fa->context, path, &content, &error);
  CHECK(!ok, "read() of a missing path should fail");
  if (ok)
    BufferZ_done(&content);
  else
    CHECK(
        error && strcmp(error, strerror(ENOENT)) == 0,
        "read() of a missing path should give the reason strerror(ENOENT)");
}

/// Check the identities that status() reports for a symbolic link and a second file.
static void checkIdentity(const FileAccess *fa, const char *dir) {
  char path[PATH_SIZE];
  FileStatus file = {0}, link = {0}, other = {0};

  makePath(path, dir, "file");
  CHECK(fa->status(fa->context, path, &file), "status() of a regular file should succeed");
  makePath(path, dir, "link");
  CHECK(fa->status(fa->context, path, &link), "status() of a symbolic link should succeed");
  makePath(path, dir, "other");
  CHECK(fa->status(fa->context, path, &other), "status() of a second file should succeed");

  CHECK(link.kind == FILE_KIND_REGULAR, "a link to a regular file should be FILE_KIND_REGULAR");
  CHECK(
      link.device == file.device && link.inode == file.inode,
      "a symbolic link should have the identity of its target");
  CHECK(
      !(other.device == file.device && other.inode == file.inode),
      "two files should have different identities");
}

/// Check status() of a FIFO.
static void checkFifo(const FileAccess *fa, const char *dir) {
  char path[PATH_SIZE];
  makePath(path, dir, "fifo");

  FileStatus st = {0};
  CHECK(fa->status(fa->context, path, &st), "status() of a FIFO should succeed");
  CHECK(st.kind == FILE_KIND_OTHER, "a FIFO should be FILE_KIND_OTHER");
}

int test_host_file_access_main(void) {
  printf("Testing HostFileAccess...\n");

  char dir[] = "/tmp/test_host_file_access_XXXXXX";
  TEST_ASSERT(mkdtemp(dir) != NULL, "mkdtemp() should succeed");

  s_failure = NULL;
  if (makeFiles(dir)) {
    HostFileAccess hfa;
    HostFileAccess_init(&hfa);
    FileAccess fa;
    HostFileAccess_getFileAccess(&hfa, &fa);

    checkRegular(&fa, dir);
    checkDirectory(&fa, dir);
    checkMissing(&fa, dir);
    checkIdentity(&fa, dir);
    checkFifo(&fa, dir);

    HostFileAccess_done(&hfa);
  } else {
    s_failure = "the test files should be created";
    s_failureLine = __LINE__;
  }
  removeFiles(dir);

  if (s_failure)
    printf("FAIL: %s:%d: %s\n", __FILE__, s_failureLine, s_failure);
  TEST_ASSERT(s_failure == NULL, "every check should pass");

  TEST_PASS();
  return 0;
}
