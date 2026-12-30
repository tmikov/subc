#ifndef TEST_COMMON_H
#define TEST_COMMON_H

/// \file test_common.h
/// Common utilities and macros for unit testing.
///
/// This header provides simple testing macros that work with CMake/CTest.
/// Tests should return 0 for success and non-zero for failure.
/// The TEST_* macros handle printing messages and returning appropriate codes.

#include "CompilerSupport.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __linux__
#include <sys/prctl.h>
#endif

/// Keep a forked child that is expected to die of a signal from dumping core. A limit of 0 on
/// the size of a core file is not enough where the kernel pipes core files to a program (such as
/// apport): it starts the program anyway and waits for it, which costs about a second per death
/// and serializes test runs. On Linux the process is therefore also made not dumpable.
static inline void testDisableCoreDumps(void) {
#ifdef __linux__
  prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
#endif
  struct rlimit rl = {0, 0};
  setrlimit(RLIMIT_CORE, &rl);
}

/// A UTF-8 byte-order mark (the bytes EF BB BF), as a string literal to concatenate with source
/// text.
#define BOM "\xEF\xBB\xBF"

/// The most seconds of processor time a test may take whose time must grow as its input: the search
/// it guards against takes far longer. An address sanitizer makes everything slower, more so on a
/// loaded machine, so that a build with one has 20 seconds.
///
/// \param seconds The limit in any other build, optimized or not.
#define TEST_MAX_SECONDS(seconds) (COMPILER_ADDRESS_SANITIZER ? 20.0 : (double)(seconds))

/// Test assertion macro.
///
/// Checks a condition and fails the test with a message if false.
/// Prints the condition, message, file, and line number on failure.
///
/// \param condition Expression to evaluate
/// \param message String describing what the test expected
#define TEST_ASSERT(condition, message)                           \
  do {                                                            \
    if (!(condition)) {                                           \
      printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, (message)); \
      printf("  Condition failed: %s\n", #condition);             \
      exit(1);                                                    \
    }                                                             \
  } while (0)

/// Explicit test failure macro.
///
/// Immediately fails the test with a message.
///
/// \param message String describing why the test failed
#define TEST_FAIL(message)                                      \
  do {                                                          \
    printf("FAIL: %s:%d: %s\n", __FILE__, __LINE__, (message)); \
    exit(1);                                                    \
  } while (0)

/// Test success macro.
///
/// Reports that the current test function passed. It must not exit: all tests run in a single
/// process (all_tests), so exiting here would silently skip every test after it.
#define TEST_PASS() printf("PASS\n")

/// Seconds a TEST_ASSERT_ABORTS statement may run before it counts as hanging.
#ifndef TEST_ABORT_TIMEOUT
#define TEST_ABORT_TIMEOUT 10
#endif

/// Assert that executing \p statement aborts the process (SIGABRT).
///
/// The statement runs in a forked child with stderr silenced and no core dump (see
/// testDisableCoreDumps()), so the test process survives and sees none of its side effects. Use it
/// for fatal errors that are not assertions (they also abort with NDEBUG), and only for statements
/// that fail before allocating much memory.
///
/// \param statement Statement expected to abort
/// \param message String describing what the test expected
#define TEST_ASSERT_ABORTS(statement, message)                                          \
  do {                                                                                  \
    fflush(stdout);                                                                     \
    pid_t testPid_ = fork();                                                            \
    TEST_ASSERT(testPid_ >= 0, "fork should succeed");                                  \
    if (testPid_ == 0) {                                                                \
      if (!freopen("/dev/null", "w", stderr))                                           \
        _exit(2);                                                                       \
      testDisableCoreDumps();                                                           \
      /* A hang is a failure too: SIGALRM is not SIGABRT. */                            \
      alarm(TEST_ABORT_TIMEOUT);                                                        \
      statement;                                                                        \
      _exit(0);                                                                         \
    }                                                                                   \
    int testStatus_;                                                                    \
    TEST_ASSERT(waitpid(testPid_, &testStatus_, 0) == testPid_, "waitpid failed");      \
    TEST_ASSERT(WIFSIGNALED(testStatus_) && WTERMSIG(testStatus_) == SIGABRT, message); \
  } while (0)

/// Assert that executing \p statement aborts the process (SIGABRT) and that it writes
/// \p expected to stderr first, e.g. the text of the assertion that should fail. This tells
/// the intended abort apart from an unrelated one (say, a failing free() in the C library).
///
/// The statement runs in a forked child like in TEST_ASSERT_ABORTS; at most 4 KiB of its stderr
/// is examined.
///
/// \param statement Statement expected to abort
/// \param expected String that the child's stderr must contain
/// \param message String describing what the test expected
#define TEST_ASSERT_ABORTS_WITH(statement, expected, message)                                      \
  do {                                                                                             \
    int testFds_[2];                                                                               \
    TEST_ASSERT(pipe(testFds_) == 0, "pipe should succeed");                                       \
    fflush(stdout);                                                                                \
    pid_t testPid_ = fork();                                                                       \
    TEST_ASSERT(testPid_ >= 0, "fork should succeed");                                             \
    if (testPid_ == 0) {                                                                           \
      close(testFds_[0]);                                                                          \
      if (dup2(testFds_[1], STDERR_FILENO) < 0)                                                    \
        _exit(2);                                                                                  \
      testDisableCoreDumps();                                                                      \
      alarm(TEST_ABORT_TIMEOUT);                                                                   \
      statement;                                                                                   \
      _exit(0);                                                                                    \
    }                                                                                              \
    close(testFds_[1]);                                                                            \
    char testErr_[4096];                                                                           \
    size_t testLen_ = 0;                                                                           \
    ssize_t testN_;                                                                                \
    while (testLen_ + 1 < sizeof(testErr_) &&                                                      \
           (testN_ = read(testFds_[0], testErr_ + testLen_, sizeof(testErr_) - 1 - testLen_)) > 0) \
      testLen_ += (size_t)testN_;                                                                  \
    testErr_[testLen_] = '\0';                                                                     \
    close(testFds_[0]);                                                                            \
    int testStatus_;                                                                               \
    TEST_ASSERT(waitpid(testPid_, &testStatus_, 0) == testPid_, "waitpid failed");                 \
    if (!(WIFSIGNALED(testStatus_) && WTERMSIG(testStatus_) == SIGABRT) ||                         \
        strstr(testErr_, (expected)) == NULL)                                                      \
      printf("  child stderr: [%s]\n", testErr_);                                                  \
    TEST_ASSERT(WIFSIGNALED(testStatus_) && WTERMSIG(testStatus_) == SIGABRT, message);            \
    TEST_ASSERT(strstr(testErr_, (expected)) != NULL, message);                                    \
  } while (0)

/// Helper macro for testing pointer equality.
///
/// \param expected Expected pointer value
/// \param actual Actual pointer value
/// \param message Description of what was being tested
#define TEST_ASSERT_PTR_EQ(expected, actual, message) TEST_ASSERT((expected) == (actual), message)

/// Helper macro for testing pointer non-equality.
///
/// \param expected Value that should not equal actual
/// \param actual Actual pointer value
/// \param message Description of what was being tested
#define TEST_ASSERT_PTR_NE(expected, actual, message) TEST_ASSERT((expected) != (actual), message)

/// Helper macro for testing integer equality.
///
/// \param expected Expected integer value
/// \param actual Actual integer value
/// \param message Description of what was being tested
#define TEST_ASSERT_INT_EQ(expected, actual, message) TEST_ASSERT((expected) == (actual), message)

#endif // TEST_COMMON_H
