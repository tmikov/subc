#ifndef TEST_COMMON_H
#define TEST_COMMON_H

/// \file test_common.h
/// Common utilities and macros for unit testing.
///
/// This header provides simple testing macros that work with CMake/CTest.
/// Tests should return 0 for success and non-zero for failure.
/// The TEST_* macros handle printing messages and returning appropriate codes.

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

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
/// The statement runs in a forked child with stderr silenced, so the test process survives and
/// sees none of its side effects. Use it for fatal errors that are not assertions (they also
/// abort with NDEBUG), and only for statements that fail before allocating much memory.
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
      /* A hang is a failure too: SIGALRM is not SIGABRT. */                            \
      alarm(TEST_ABORT_TIMEOUT);                                                        \
      statement;                                                                        \
      _exit(0);                                                                         \
    }                                                                                   \
    int testStatus_;                                                                    \
    TEST_ASSERT(waitpid(testPid_, &testStatus_, 0) == testPid_, "waitpid failed");      \
    TEST_ASSERT(WIFSIGNALED(testStatus_) && WTERMSIG(testStatus_) == SIGABRT, message); \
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