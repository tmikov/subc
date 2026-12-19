/// \file test_file_reader.c
/// Unit tests for file reading utilities.

#include "FileReader.h"
#include "test_common.h"
#include "xmalloc.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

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
  bool success = FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer);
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
  bool success = FileReader_readPath(tempPath, FILE_READER_DEFAULT, &buffer);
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
  bool success = FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer);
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
  bool success = FileReader_readFd(pipefd[0], NULL, FILE_READER_DEFAULT, &buffer);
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
  errno = 0;
  bool success = FileReader_readFd(-1, NULL, FILE_READER_DEFAULT, &buffer);
  TEST_ASSERT(!success, "should fail with invalid fd");
  TEST_ASSERT_INT_EQ(errno, EBADF, "a negative fd should fail with EBADF");

  // Try a closed fd
  int fd = open("/dev/null", O_RDONLY);
  TEST_ASSERT(fd >= 0, "failed to open /dev/null");
  close(fd);

  errno = 0;
  success = FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer);
  TEST_ASSERT(!success, "should fail with closed fd");
  TEST_ASSERT_INT_EQ(errno, EBADF, "a closed fd should fail with EBADF");
}

/// Test error handling for invalid path.
static void testInvalidPath(void) {
  BufferZ buffer;
  errno = 0;
  bool success = FileReader_readPath(NULL, FILE_READER_DEFAULT, &buffer);
  TEST_ASSERT(!success, "should fail with NULL path");
  TEST_ASSERT_INT_EQ(errno, EINVAL, "a NULL path should fail with EINVAL");

  errno = 0;
  success = FileReader_readPath("/this/path/should/not/exist/ever", FILE_READER_DEFAULT, &buffer);
  TEST_ASSERT(!success, "should fail with non-existent path");
  TEST_ASSERT_INT_EQ(errno, ENOENT, "a non-existent path should fail with ENOENT");

  // A directory opens, but reading it fails; errno must survive closing it.
  errno = 0;
  success = FileReader_readPath("/tmp", FILE_READER_DEFAULT, &buffer);
  TEST_ASSERT(!success, "should fail when reading directory");
  TEST_ASSERT_INT_EQ(errno, EISDIR, "reading a directory should fail with EISDIR");
}

/// Returns the byte at offset i of a file created by createPatternFile().
///
/// \param i the offset.
/// \return the byte.
static char patternAt(size_t i) {
  return (char)('a' + i % 26);
}

/// Creates a temporary file of the given size filled with patternAt(). The file position is left
/// at the end of the file.
///
/// \param size the file size.
/// \param path receives the file's path; at least 64 bytes.
/// \return the file descriptor, open for reading and writing.
static int createPatternFile(size_t size, char *path) {
  strcpy(path, "/tmp/test_file_reader_mmap_XXXXXX");
  int fd = mkstemp(path);
  TEST_ASSERT(fd >= 0, "failed to create temp file");

  char *data = xmalloc(size);
  for (size_t i = 0; i < size; ++i)
    data[i] = patternAt(i);
  TEST_ASSERT((size_t)write(fd, data, size) == size, "failed to write test data");
  free(data);
  return fd;
}

/// Checks that a buffer holds exactly a pattern file of the given size, followed by a zero.
///
/// \param buffer the buffer.
/// \param size the expected size.
/// \return true if it matches.
static bool hasPattern(const BufferZ *buffer, size_t size) {
  const char *data = BufferZ_getStart(buffer);
  if ((size_t)(BufferZ_getEnd(buffer) - data) != size || data[size] != '\0')
    return false;
  for (size_t i = 0; i < size; ++i) {
    if (data[i] != patternAt(i))
      return false;
  }
  return true;
}

/// Returns the system page size.
///
/// \return the page size in bytes.
static size_t pageSize(void) {
  long ps = sysconf(_SC_PAGESIZE);
  TEST_ASSERT(ps > 0, "sysconf(_SC_PAGESIZE) failed");
  return (size_t)ps;
}

/// Sleeps for the given number of milliseconds.
///
/// \param ms the time to sleep.
static void sleepMs(long ms) {
  struct timespec ts = {ms / 1000, (ms % 1000) * 1000000L};
  while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
    ;
}

/// Waits until a process is sleeping, which for the parent of forkPatternWriter() means it is
/// blocked reading the pipe. Gives up after about 10 seconds.
///
/// \param pid the process to watch.
static void waitUntilSleeping(pid_t pid) {
  char path[64];
  snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
  for (int i = 0; i < 10000; ++i) {
    FILE *f = fopen(path, "r");
    if (f) {
      char stat[512];
      size_t n = fread(stat, 1, sizeof(stat) - 1, f);
      fclose(f);
      stat[n] = '\0';
      // The state follows the command name, which is in parentheses and may contain anything.
      const char *paren = strrchr(stat, ')');
      if (paren && paren[1] == ' ' && paren[2] == 'S')
        return;
    }
    sleepMs(1);
  }
}

/// Forks a child that writes \p size bytes of patternAt() to a new pipe, then exits.
///
/// \param size the number of bytes to write.
/// \param delayMs if positive, the child first waits until the parent is blocked reading the
///   pipe, sends SIGUSR1 to the parent so that the signal interrupts the read, and sleeps this
///   long before writing.
/// \param pid receives the child's pid.
/// \return the read end of the pipe.
static int forkPatternWriter(size_t size, long delayMs, pid_t *pid) {
  int pipefd[2];
  TEST_ASSERT(pipe(pipefd) == 0, "failed to create pipe");
  fflush(stdout);
  *pid = fork();
  TEST_ASSERT(*pid >= 0, "fork failed");
  if (*pid == 0) {
    close(pipefd[0]);
    if (delayMs > 0) {
      waitUntilSleeping(getppid());
      kill(getppid(), SIGUSR1);
      sleepMs(delayMs);
    }
    char chunk[1000];
    for (size_t done = 0; done < size;) {
      size_t n = size - done < sizeof(chunk) ? size - done : sizeof(chunk);
      for (size_t i = 0; i < n; ++i)
        chunk[i] = patternAt(done + i);
      if (write(pipefd[1], chunk, n) != (ssize_t)n)
        _exit(1);
      done += n;
    }
    _exit(0);
  }
  close(pipefd[1]);
  return pipefd[0];
}

/// Waits for a child started by forkPatternWriter() and checks that it succeeded.
///
/// \param pid the child's pid.
static void waitPatternWriter(pid_t pid) {
  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid should succeed");
  TEST_ASSERT(WIFEXITED(status) && WEXITSTATUS(status) == 0, "writer should succeed");
}

/// Test reading a pipe much larger than the initial stream buffer, so the buffer grows repeatedly.
static void testReadLargePipe(void) {
  const size_t size = 100 * 1000;
  pid_t pid;
  int fd = forkPatternWriter(size, 0, &pid);

  BufferZ buffer;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer), "read should succeed");
  TEST_ASSERT(hasPattern(&buffer, size), "buffer should hold everything written to the pipe");
  BufferZ_done(&buffer);

  close(fd);
  waitPatternWriter(pid);
}

/// Number of SIGUSR1 signals received by onSigusr1().
static volatile sig_atomic_t s_sigusr1Count;

/// Counts SIGUSR1 signals.
///
/// \param sig unused.
static void onSigusr1(int sig) {
  (void)sig;
  ++s_sigusr1Count;
}

/// Test that a read of a pipe interrupted by a signal handler without SA_RESTART is retried.
static void testReadPipeInterrupted(void) {
  struct sigaction sa, prev;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = onSigusr1;
  sa.sa_flags = 0; // No SA_RESTART: the blocked read() fails with EINTR.
  sigemptyset(&sa.sa_mask);
  TEST_ASSERT(sigaction(SIGUSR1, &sa, &prev) == 0, "sigaction should succeed");
  s_sigusr1Count = 0;

  const size_t size = 5000;
  pid_t pid;
  int fd = forkPatternWriter(size, 100, &pid);

  BufferZ buffer;
  TEST_ASSERT(
      FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer), "an interrupted read is retried");
  TEST_ASSERT(s_sigusr1Count == 1, "the read should have been interrupted");
  TEST_ASSERT(hasPattern(&buffer, size), "buffer should hold everything written to the pipe");
  BufferZ_done(&buffer);

  close(fd);
  waitPatternWriter(pid);
  sigaction(SIGUSR1, &prev, NULL);
}

/// Test that a regular file is read from the start, whatever the descriptor's position, and that
/// the position is left alone.
static void testReadIgnoresPosition(void) {
  char path[64];
  const size_t size = 40000;
  int fd = createPatternFile(size, path);
  off_t pos = lseek(fd, 1000, SEEK_SET);

  BufferZ buffer;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer), "read should succeed");
  TEST_ASSERT(hasPattern(&buffer, size), "copy should hold the whole file");
  BufferZ_done(&buffer);

  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_ALLOW_MMAP, &buffer), "map should succeed");
  TEST_ASSERT(hasPattern(&buffer, size), "mapping should hold the whole file");
  BufferZ_done(&buffer);

  TEST_ASSERT(lseek(fd, 0, SEEK_CUR) == pos, "file position should be unchanged");
  close(fd);
  unlink(path);
}

/// Test that a large file is mapped only when FILE_READER_ALLOW_MMAP is passed, and is
/// unregistered when the buffer is destroyed.
static void testMmapLargeFile(void) {
  char path[64];
  const size_t size = 64 * 1024 + 123;
  int fd = createPatternFile(size, path);
  BufferZ buffer;

  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &buffer), "read should succeed");
  TEST_ASSERT(hasPattern(&buffer, size), "copy should match the file");
  TEST_ASSERT(
      FileReader_findMappedFile(BufferZ_getStart(&buffer)) == NULL, "default should not map");
  BufferZ_done(&buffer);

  TEST_ASSERT(FileReader_readFd(fd, "large.c", FILE_READER_ALLOW_MMAP, &buffer), "map");
  TEST_ASSERT(hasPattern(&buffer, size), "mapping should match the file");
  const char *start = BufferZ_getStart(&buffer);
  const char *name = FileReader_findMappedFile(start + size / 2);
  TEST_ASSERT(name && strcmp(name, "large.c") == 0, "mapping should be registered by name");
  TEST_ASSERT(FileReader_findMappedFile(start + size) != NULL, "terminator should be mapped");
  BufferZ_done(&buffer);
  TEST_ASSERT(FileReader_findMappedFile(start) == NULL, "done should unregister the mapping");

  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_ALLOW_MMAP, &buffer), "map unnamed");
  name = FileReader_findMappedFile(BufferZ_getStart(&buffer));
  TEST_ASSERT(name && strcmp(name, "<unnamed file>") == 0, "unnamed mapping gets a placeholder");
  BufferZ_done(&buffer);

  close(fd);
  unlink(path);
}

/// Test that a file whose size is a multiple of the page size is mapped and zero-terminated.
static void testMmapPageMultiple(void) {
  char path[64];
  size_t size = pageSize() * 8;
  int fd = createPatternFile(size, path);

  BufferZ buffer;
  TEST_ASSERT(FileReader_readPath(path, FILE_READER_ALLOW_MMAP, &buffer), "map should succeed");
  TEST_ASSERT(FileReader_findMappedFile(BufferZ_getStart(&buffer)) != NULL, "should be mapped");
  TEST_ASSERT(hasPattern(&buffer, size), "mapping should match and be terminated");
  BufferZ_done(&buffer);

  close(fd);
  unlink(path);
}

/// Test that a small file is copied even when mapping is allowed.
static void testMmapSmallFileCopied(void) {
  char path[64];
  int fd = createPatternFile(1000, path);

  BufferZ buffer;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_ALLOW_MMAP, &buffer), "read should succeed");
  TEST_ASSERT(hasPattern(&buffer, 1000), "copy should match the file");
  TEST_ASSERT(
      FileReader_findMappedFile(BufferZ_getStart(&buffer)) == NULL, "small file should be copied");
  BufferZ_done(&buffer);

  close(fd);
  unlink(path);
}

/// Test that a mapped buffer keeps its contents and terminator when the file grows.
static void testMmapFileGrows(void) {
  char path[64];
  const size_t size = 20000;
  int fd = createPatternFile(size, path);

  BufferZ buffer;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_ALLOW_MMAP, &buffer), "map should succeed");
  TEST_ASSERT(FileReader_findMappedFile(BufferZ_getStart(&buffer)) != NULL, "should be mapped");

  // Fill the rest of the last page, and more, with non-zero bytes.
  char junk[8192];
  memset(junk, 'X', sizeof(junk));
  TEST_ASSERT(write(fd, junk, sizeof(junk)) == (ssize_t)sizeof(junk), "append should succeed");

  TEST_ASSERT(hasPattern(&buffer, size), "buffer should be unaffected by the append");
  BufferZ_done(&buffer);

  close(fd);
  unlink(path);
}

/// Runs a function in a child process with stderr captured.
///
/// \param fn the function to run. It should not return normally.
/// \param arg the argument passed to fn.
/// \param out receives the child's stderr, zero-terminated.
/// \param outSize the size of out.
/// \return the child's wait status.
static int runChild(void (*fn)(const char *), const char *arg, char *out, size_t outSize) {
  int pipefd[2];
  TEST_ASSERT(pipe(pipefd) == 0, "pipe should succeed");
  fflush(stdout);

  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    close(pipefd[0]);
    dup2(pipefd[1], STDERR_FILENO);
    close(pipefd[1]);
    testDisableCoreDumps();
    // A handler that re-executes a fault forever fails the test instead of hanging it.
    alarm(10);
    // Start from the default disposition, so the tests know what a passed-on signal does.
    signal(SIGBUS, SIG_DFL);
    fn(arg);
    _exit(100);
  }

  close(pipefd[1]);
  size_t used = 0;
  ssize_t n;
  while (used + 1 < outSize && (n = read(pipefd[0], out + used, outSize - used - 1)) > 0)
    used += (size_t)n;
  out[used] = '\0';
  close(pipefd[0]);

  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid should succeed");
  return status;
}

/// The kind of mapping in which a page past the end of a truncated file raises SIGBUS. On Linux
/// a private mapping does, like the ones FileReader makes. On macOS (measured on macOS 27, APFS)
/// a private mapping keeps the old contents of the file and only a shared one faults.
#ifdef __APPLE__
#define FAULTING_MAP_KIND MAP_SHARED
#else
#define FAULTING_MAP_KIND MAP_PRIVATE
#endif

/// Maps a file through FileReader, truncates it and touches a page past the new end. Exits the
/// child if any step fails.
///
/// On macOS the pages FileReader mapped are first replaced with a shared mapping of the same
/// file at the same address, since its private mapping would not fault (see FAULTING_MAP_KIND):
/// the fault is then in the range FileReader registered, which is all the handler looks at.
///
/// \param path the file to map, of 40000 bytes.
static void touchTruncatedMappedFile(const char *path) {
  BufferZ buffer;
  if (!FileReader_readPath(path, FILE_READER_ALLOW_MMAP, &buffer))
    _exit(102);
#ifdef __APPLE__
  int fd = open(path, O_RDONLY);
  if (fd < 0)
    _exit(104);
  void *start = (void *)(uintptr_t)BufferZ_getStart(&buffer);
  if (mmap(start, 40000, PROT_READ, MAP_SHARED | MAP_FIXED, fd, 0) != start)
    _exit(105);
  close(fd);
#endif
  if (truncate(path, 0) != 0)
    _exit(103);
  volatile char c = BufferZ_getStart(&buffer)[20000];
  (void)c;
}

/// Child: installs the fault handler, then runs touchTruncatedMappedFile().
///
/// \param path the file to map.
static void childTruncateMappedFile(const char *path) {
  if (!FileReader_installMmapFaultHandler())
    _exit(101);
  touchTruncatedMappedFile(path);
}

/// Maps a file directly, bypassing FileReader, truncates it and touches a page past the new end.
/// Exits the child if any step fails.
///
/// \param path the file to map.
static void touchTruncatedForeignMapping(const char *path) {
  int fd = open(path, O_RDONLY);
  if (fd < 0)
    _exit(102);
  volatile const char *p = mmap(NULL, 40000, PROT_READ, FAULTING_MAP_KIND, fd, 0);
  if (p == MAP_FAILED)
    _exit(103);
  if (truncate(path, 0) != 0)
    _exit(104);
  char c = p[20000];
  (void)c;
}

/// Child: touches a truncated foreign mapping with the fault handler installed. FileReader's
/// handler must not claim the fault.
///
/// \param path the file to map.
static void childTruncateForeignMapping(const char *path) {
  if (!FileReader_installMmapFaultHandler())
    _exit(101);
  touchTruncatedForeignMapping(path);
}

/// Child: ignores SIGBUS, installs the fault handler (which must then restart system calls) and
/// sends itself SIGBUS twice, which must be dropped without uninstalling the handler. A truncated
/// mapped file must then still be reported.
///
/// \param path the file to map.
static void childIgnoredSigbusKeepsHandler(const char *path) {
  // Not signal(), which sets SA_RESTART on glibc.
  struct sigaction ign;
  memset(&ign, 0, sizeof(ign));
  ign.sa_handler = SIG_IGN;
  sigemptyset(&ign.sa_mask);
  sigaction(SIGBUS, &ign, NULL);
  if (!FileReader_installMmapFaultHandler())
    _exit(101);
  // The SIGBUS that used to be ignored must not make restartable calls fail with EINTR.
  struct sigaction cur;
  if (sigaction(SIGBUS, NULL, &cur) != 0 || !(cur.sa_flags & SA_RESTART))
    _exit(102);
  raise(SIGBUS);
  raise(SIGBUS);
  touchTruncatedMappedFile(path);
}

/// Child: ignores SIGBUS, installs the fault handler and touches a truncated foreign mapping. The
/// fault cannot be ignored and must kill the child with SIGBUS.
///
/// \param path the file to map.
static void childIgnoredForeignFault(const char *path) {
  signal(SIGBUS, SIG_IGN);
  if (!FileReader_installMmapFaultHandler())
    _exit(101);
  touchTruncatedForeignMapping(path);
}

/// Number of calls to prevResetHandler().
static volatile sig_atomic_t s_prevResetCalls;

/// A previous SIGBUS handler installed with SA_RESETHAND. Counts its calls.
///
/// \param sig unused.
static void prevResetHandler(int sig) {
  (void)sig;
  ++s_prevResetCalls;
}

/// Tells whether sigaction() reports SA_RESETHAND in the previous action after a handler was
/// installed with it. Linux does, and so does macOS on x86-64 (under Rosetta); macOS on arm64
/// does not. SIGBUS's disposition is restored.
static bool sigactionReportsResetHand(void) {
  struct sigaction sa, saved, probed;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = prevResetHandler;
  sa.sa_flags = SA_RESETHAND;
  sigemptyset(&sa.sa_mask);
  TEST_ASSERT(sigaction(SIGBUS, &sa, &saved) == 0, "installing a SIGBUS handler should work");
  TEST_ASSERT(sigaction(SIGBUS, NULL, &probed) == 0, "querying SIGBUS should work");
  TEST_ASSERT(sigaction(SIGBUS, &saved, NULL) == 0, "restoring SIGBUS should work");
  return (probed.sa_flags & SA_RESETHAND) != 0;
}

/// Installs prevResetHandler() with SA_RESETHAND, then FileReader's handler, and sends SIGBUS
/// once, which must reach prevResetHandler(). Exits the child if any step fails.
static void installPrevResetHandlerAndRaise(void) {
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = prevResetHandler;
  sa.sa_flags = SA_RESETHAND;
  sigemptyset(&sa.sa_mask);
  if (sigaction(SIGBUS, &sa, NULL) != 0 || !FileReader_installMmapFaultHandler())
    _exit(101);
  raise(SIGBUS);
  if (s_prevResetCalls != 1)
    _exit(102);
}

/// Child: after a previous SA_RESETHAND handler got one SIGBUS, the next gets the default action.
///
/// \param arg unused.
static void childPrevResetHandlerOnce(const char *arg) {
  (void)arg;
  installPrevResetHandlerAndRaise();
  raise(SIGBUS);
  _exit(s_prevResetCalls == 1 ? 103 : 104);
}

/// Child: after a previous SA_RESETHAND handler got one SIGBUS, a truncated mapped file must still
/// be reported.
///
/// \param path the file to map.
static void childPrevResetKeepsHandler(const char *path) {
  installPrevResetHandlerAndRaise();
  touchTruncatedMappedFile(path);
}

/// Child: sends itself SIGBUS. FileReader's handler must pass it on.
///
/// \param arg unused.
static void childRaiseSigbus(const char *arg) {
  (void)arg;
  if (!FileReader_installMmapFaultHandler())
    _exit(101);
  raise(SIGBUS);
}

/// Checks that a child exited with status 1 after reporting a truncated mapped file.
///
/// \param status the child's wait status.
/// \param out the child's stderr.
/// \param path the truncated file.
static void checkTruncationReported(int status, const char *out, const char *path) {
  TEST_ASSERT(WIFEXITED(status) && WEXITSTATUS(status) == 1, "child should exit with status 1");
  char expected[256];
  snprintf(
      expected,
      sizeof(expected),
      "fatal error: %s: file was truncated or could not be read while in use\n",
      path);
  TEST_ASSERT(strcmp(out, expected) == 0, "handler should name the truncated file");
}

/// Test that the fault handler reports a truncated mapped file, and passes on other SIGBUS.
static void testMmapFaultHandler(void) {
  char path[64];
  char out[512];

  int fd = createPatternFile(40000, path);
  close(fd);
  int status = runChild(childTruncateMappedFile, path, out, sizeof(out));
  checkTruncationReported(status, out, path);
  unlink(path);

  fd = createPatternFile(40000, path);
  close(fd);
  status = runChild(childTruncateForeignMapping, path, out, sizeof(out));
  TEST_ASSERT(
      WIFSIGNALED(status) && WTERMSIG(status) == SIGBUS, "foreign fault should kill with SIGBUS");
  TEST_ASSERT(out[0] == '\0', "foreign fault should not be reported");
  unlink(path);

  status = runChild(childRaiseSigbus, NULL, out, sizeof(out));
  TEST_ASSERT(
      WIFSIGNALED(status) && WTERMSIG(status) == SIGBUS, "raised SIGBUS should be passed on");
}

/// Test that passing on a SIGBUS under SIG_IGN or to an SA_RESETHAND handler keeps the fault
/// handler installed, and that the previous disposition still takes effect.
static void testMmapFaultHandlerStaysInstalled(void) {
  char path[64];
  char out[512];

  int fd = createPatternFile(40000, path);
  close(fd);
  int status = runChild(childIgnoredSigbusKeepsHandler, path, out, sizeof(out));
  checkTruncationReported(status, out, path);
  unlink(path);

  fd = createPatternFile(40000, path);
  close(fd);
  status = runChild(childIgnoredForeignFault, path, out, sizeof(out));
  TEST_ASSERT(
      WIFSIGNALED(status) && WTERMSIG(status) == SIGBUS,
      "an ignored foreign fault should still kill with SIGBUS");
  TEST_ASSERT(out[0] == '\0', "foreign fault should not be reported");
  unlink(path);

  status = runChild(childPrevResetHandlerOnce, NULL, out, sizeof(out));
  if (!sigactionReportsResetHand()) {
    // This sigaction() (macOS on arm64) does not report SA_RESETHAND in the previous action, so
    // FileReader cannot know that the handler was meant to run once: it is called again, and the
    // child reports the second call with its exit status.
    TEST_ASSERT(
        WIFEXITED(status) && WEXITSTATUS(status) == 104,
        "without SA_RESETHAND in the previous action the handler is called for the second SIGBUS");
  } else {
    TEST_ASSERT(
        WIFSIGNALED(status) && WTERMSIG(status) == SIGBUS,
        "SIGBUS after an SA_RESETHAND handler ran should get the default action");
  }

  fd = createPatternFile(40000, path);
  close(fd);
  status = runChild(childPrevResetKeepsHandler, path, out, sizeof(out));
  checkTruncationReported(status, out, path);
  unlink(path);
}

/// Address of the foreign mapping touched by childForeignFaultToPrevHandler().
static volatile const char *s_foreignAddr;

/// A previous SIGBUS handler for the chaining tests. It exits with 0 if it received the expected
/// signal information: a sigqueue() value of 42, or a fault at s_foreignAddr.
///
/// \param sig the signal number.
/// \param info details of the signal.
/// \param ucontext unused.
static void prevSigbusHandler(int sig, siginfo_t *info, void *ucontext) {
  (void)sig;
  (void)ucontext;
  if (info->si_code == SI_QUEUE)
    _exit(info->si_value.sival_int == 42 ? 0 : 110);
  // macOS reports such a fault as BUS_ADRALN.
  if (info->si_code == BUS_ADRALN || info->si_code == BUS_ADRERR || info->si_code == BUS_OBJERR)
    _exit(info->si_addr == (void *)s_foreignAddr ? 0 : 111);
  _exit(112);
}

/// A previous SIGBUS handler installed with SIGUSR1 in its mask and SA_NODEFER. It exits with 0 if
/// SIGUSR1 is blocked and SIGBUS is not.
///
/// \param sig the signal number.
/// \param info unused.
/// \param ucontext unused.
static void prevMaskHandler(int sig, siginfo_t *info, void *ucontext) {
  (void)sig;
  (void)info;
  (void)ucontext;
  sigset_t cur;
  sigprocmask(SIG_BLOCK, NULL, &cur);
  _exit(sigismember(&cur, SIGUSR1) == 1 && sigismember(&cur, SIGBUS) == 0 ? 0 : 113);
}

/// Installs prevSigbusHandler() with SA_RESTART, then FileReader's handler.
static void installPrevThenFileReaderHandler(void) {
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_sigaction = prevSigbusHandler;
  sa.sa_flags = SA_SIGINFO | SA_RESTART;
  sigemptyset(&sa.sa_mask);
  if (sigaction(SIGBUS, &sa, NULL) != 0 || !FileReader_installMmapFaultHandler())
    _exit(101);
}

#ifndef __APPLE__
/// Child: checks that a queued SIGBUS reaches the previous handler with its value, and that
/// SA_RESTART was kept. macOS has no sigqueue().
///
/// \param arg unused.
static void childQueuedSigbusToPrevHandler(const char *arg) {
  (void)arg;
  installPrevThenFileReaderHandler();
  struct sigaction cur;
  if (sigaction(SIGBUS, NULL, &cur) != 0 || !(cur.sa_flags & SA_RESTART))
    _exit(102);
  union sigval value;
  value.sival_int = 42;
  sigqueue(getpid(), SIGBUS, value);
}
#endif

/// Child: checks that a SIGBUS under SIG_DFL combined with SA_SIGINFO is passed on as SIG_DFL.
///
/// \param arg unused.
static void childDefaultWithSiginfo(const char *arg) {
  (void)arg;
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = SIG_DFL;
  sa.sa_flags = SA_SIGINFO;
  sigemptyset(&sa.sa_mask);
  if (sigaction(SIGBUS, &sa, NULL) != 0 || !FileReader_installMmapFaultHandler())
    _exit(101);
  raise(SIGBUS);
}

/// Child: checks that the previous action's mask and SA_NODEFER are in effect when the previous
/// handler is called.
///
/// \param arg unused.
static void childPrevMaskAndNodefer(const char *arg) {
  (void)arg;
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_sigaction = prevMaskHandler;
  sa.sa_flags = SA_SIGINFO | SA_NODEFER;
  sigemptyset(&sa.sa_mask);
  sigaddset(&sa.sa_mask, SIGUSR1);
  if (sigaction(SIGBUS, &sa, NULL) != 0 || !FileReader_installMmapFaultHandler())
    _exit(101);
  raise(SIGBUS);
}

/// Child: checks that a fault in a mapping FileReader doesn't own reaches the previous handler
/// with the faulting address.
///
/// \param path a file of at least 40000 bytes.
static void childForeignFaultToPrevHandler(const char *path) {
  installPrevThenFileReaderHandler();
  int fd = open(path, O_RDONLY);
  if (fd < 0)
    _exit(103);
  const char *p = mmap(NULL, 40000, PROT_READ, FAULTING_MAP_KIND, fd, 0);
  if (p == MAP_FAILED)
    _exit(104);
  if (truncate(path, 0) != 0)
    _exit(105);
  s_foreignAddr = p + 20000;
  char c = *s_foreignAddr;
  (void)c;
}

/// Test that SIGBUS signals FileReader doesn't own reach a previous handler function intact.
static void testMmapFaultHandlerChaining(void) {
  char path[64];
  char out[512];

  int status;
#ifndef __APPLE__
  status = runChild(childQueuedSigbusToPrevHandler, NULL, out, sizeof(out));
  TEST_ASSERT(
      WIFEXITED(status) && WEXITSTATUS(status) == 0,
      "queued SIGBUS should reach the previous handler with its value");
#endif

  status = runChild(childDefaultWithSiginfo, NULL, out, sizeof(out));
  TEST_ASSERT(
      WIFSIGNALED(status) && WTERMSIG(status) == SIGBUS,
      "SIG_DFL with SA_SIGINFO should be passed on as SIG_DFL");

  status = runChild(childPrevMaskAndNodefer, NULL, out, sizeof(out));
  TEST_ASSERT(
      WIFEXITED(status) && WEXITSTATUS(status) == 0,
      "previous handler should run with its own mask and SA_NODEFER");

  int fd = createPatternFile(40000, path);
  close(fd);
  status = runChild(childForeignFaultToPrevHandler, path, out, sizeof(out));
  TEST_ASSERT(
      WIFEXITED(status) && WEXITSTATUS(status) == 0,
      "foreign fault should reach the previous handler with its address");
  unlink(path);
}

/// Test that a regular file whose size is reported as 0 is read from the start until EOF,
/// leaving the position alone.
static void testReadZeroSizeRegularFile(void) {
#ifdef __linux__
  int fd = open("/proc/self/cmdline", O_RDONLY);
  TEST_ASSERT(fd >= 0, "should open /proc/self/cmdline");
  struct stat st;
  TEST_ASSERT(fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 0, "zero-size file");

  BufferZ whole;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &whole), "first read");
  size_t len = (size_t)(BufferZ_getEnd(&whole) - BufferZ_getStart(&whole));
  TEST_ASSERT(len > 1, "cmdline should not be empty");

  char c;
  TEST_ASSERT(read(fd, &c, 1) == 1, "should consume one byte");
  BufferZ again;
  TEST_ASSERT(FileReader_readFd(fd, NULL, FILE_READER_DEFAULT, &again), "second read");
  TEST_ASSERT(
      (size_t)(BufferZ_getEnd(&again) - BufferZ_getStart(&again)) == len &&
          memcmp(BufferZ_getStart(&again), BufferZ_getStart(&whole), len) == 0,
      "should read from the start regardless of position");
  TEST_ASSERT(lseek(fd, 0, SEEK_CUR) == 1, "position should be unchanged");

  BufferZ_done(&whole);
  BufferZ_done(&again);
  close(fd);
#endif
}

int test_file_reader_main(void) {
  printf("Running file_reader tests...\n");

  testReadFd();
  printf("✓ Read file descriptor test passed\n");

  testReadPath();
  printf("✓ Read path test passed\n");

  testReadEmptyFile();
  printf("✓ Empty file test passed\n");

  testReadPipe();
  printf("✓ Pipe reading test passed\n");

  testReadLargePipe();
  printf("✓ Large pipe test passed\n");

  testReadPipeInterrupted();
  printf("✓ Interrupted pipe read test passed\n");

  testInvalidFd();
  printf("✓ Invalid file descriptor test passed\n");

  testInvalidPath();
  printf("✓ Invalid path test passed\n");

  testReadIgnoresPosition();
  printf("✓ Read ignores file position test passed\n");

  testMmapLargeFile();
  printf("✓ Mmap large file test passed\n");

  testMmapPageMultiple();
  printf("✓ Mmap page-multiple file test passed\n");

  testMmapSmallFileCopied();
  printf("✓ Mmap small file copied test passed\n");

  testMmapFileGrows();
  printf("✓ Mmap file grows test passed\n");

  testMmapFaultHandler();
  printf("✓ Mmap fault handler test passed\n");

  testMmapFaultHandlerChaining();
  printf("✓ Mmap fault handler chaining test passed\n");

  testMmapFaultHandlerStaysInstalled();
  printf("✓ Mmap fault handler stays installed test passed\n");

  testReadZeroSizeRegularFile();
  printf("✓ Zero-size regular file test passed\n");

  printf("All file_reader tests passed!\n");
  return 0;
}