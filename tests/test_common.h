#ifndef TEST_COMMON_H
#define TEST_COMMON_H

/// \file test_common.h
/// Common utilities and macros for unit testing.
///
/// This header provides simple testing macros that work with CMake/CTest.
/// Tests should return 0 for success and non-zero for failure.
/// The TEST_* macros handle printing messages and returning appropriate codes.

#include <stdio.h>
#include <stdlib.h>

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
/// Indicates successful test completion and exits.
/// This is optional - tests can also just return 0 from main().
#define TEST_PASS()   \
  do {                \
    printf("PASS\n"); \
    exit(0);          \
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