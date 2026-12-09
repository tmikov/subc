/// \file test_algo.c
/// Unit tests for the binary search algorithms.

#include "Algo.h"
#include "test_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // for strcasecmp

/// Simple integer less-than function
static bool lessInt(const void *a, const void *b, void *context) {
  (void)context; // unused
  int ia = *(const int *)a;
  int ib = *(const int *)b;
  return ia < ib;
}

/// String less-than function
static bool lessString(const void *a, const void *b, void *context) {
  (void)context; // unused
  const char *sa = *(const char **)a;
  const char *sb = *(const char **)b;
  return strcmp(sa, sb) < 0;
}

/// Less-than function that uses context for case sensitivity
struct StringCompareContext {
  /// Nonzero for a case-sensitive comparison.
  int caseSensitive;
};
typedef struct StringCompareContext StringCompareContext;

static bool lessStringWithContext(const void *a, const void *b, void *context) {
  StringCompareContext *ctx = (StringCompareContext *)context;
  const char *sa = *(const char **)a;
  const char *sb = *(const char **)b;

  if (ctx->caseSensitive) {
    return strcmp(sa, sb) < 0;
  } else {
    return strcasecmp(sa, sb) < 0;
  }
}

/// Test lower_bound with integers
static void testLowerBoundInt(void) {
  int arr[] = {1, 3, 3, 5, 7, 9};
  size_t nel = sizeof(arr) / sizeof(arr[0]);

  // Test finding existing element
  int val = 3;
  const int *result = (const int *)Algo_lowerBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[1], "Lower bound of 3 should point to first 3");

  // Test finding non-existing element
  val = 4;
  result = (const int *)Algo_lowerBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[3], "Lower bound of 4 should point to 5");

  // Test element smaller than all
  val = 0;
  result = (const int *)Algo_lowerBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[0], "Lower bound of 0 should point to first element");

  // Test element larger than all
  val = 10;
  result = (const int *)Algo_lowerBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == arr + nel, "Lower bound of 10 should point past end");

  // Test empty array
  result = (const int *)Algo_lowerBound(NULL, 0, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == NULL, "Lower bound on empty array should return NULL");
}

/// Test upper_bound with integers
static void testUpperBoundInt(void) {
  int arr[] = {1, 3, 3, 5, 7, 9};
  size_t nel = sizeof(arr) / sizeof(arr[0]);

  // Test finding existing element
  int val = 3;
  const int *result = (const int *)Algo_upperBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[3], "Upper bound of 3 should point after last 3");

  // Test finding non-existing element
  val = 4;
  result = (const int *)Algo_upperBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[3], "Upper bound of 4 should point to 5");

  // Test element smaller than all
  val = 0;
  result = (const int *)Algo_upperBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &arr[0], "Upper bound of 0 should point to first element");

  // Test element larger than all
  val = 10;
  result = (const int *)Algo_upperBound(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == arr + nel, "Upper bound of 10 should point past end");

  // Test empty array
  result = (const int *)Algo_upperBound(NULL, 0, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == NULL, "Upper bound on empty array should return NULL");
}

/// Test equal_range with integers
static void testEqualRangeInt(void) {
  int arr[] = {1, 3, 3, 3, 5, 7, 9};
  size_t nel = sizeof(arr) / sizeof(arr[0]);

  // Test finding range of duplicates
  int val = 3;
  AlgoRange range = Algo_equalRange(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == &arr[1], "Equal range first should point to first 3");
  TEST_ASSERT(range.last == &arr[4], "Equal range last should point after last 3");

  // Test finding single element
  val = 5;
  range = Algo_equalRange(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == &arr[4], "Equal range first should point to 5");
  TEST_ASSERT(range.last == &arr[5], "Equal range last should point after 5");

  // Test non-existing element
  val = 4;
  range = Algo_equalRange(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == range.last, "Equal range should be empty for non-existing element");
  TEST_ASSERT(range.first == &arr[4], "Empty range should be at correct position");

  // Test empty array
  range = Algo_equalRange(NULL, 0, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == NULL && range.last == NULL, "Equal range on empty array is empty");
}

/// Test binary_search with integers
static void testBinarySearchInt(void) {
  int arr[] = {1, 3, 5, 7, 9};
  size_t nel = sizeof(arr) / sizeof(arr[0]);

  // Test finding existing elements
  for (size_t i = 0; i < nel; i++) {
    const int *result =
        (const int *)Algo_binarySearch(arr, nel, sizeof(int), &arr[i], lessInt, NULL);
    TEST_ASSERT(result == &arr[i], "Binary search should find element");
  }

  // Test non-existing elements
  int val = 4;
  const int *result = (const int *)Algo_binarySearch(arr, nel, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == NULL, "Binary search should return NULL for non-existing element");

  // Test empty array
  result = (const int *)Algo_binarySearch(NULL, 0, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == NULL, "Binary search on empty array should return NULL");
}

/// Test with strings
static void testWithStrings(void) {
  const char *arr[] = {"apple", "banana", "cherry", "date", "elderberry"};
  size_t nel = sizeof(arr) / sizeof(arr[0]);

  const char *val = "cherry";
  const char **result =
      (const char **)Algo_binarySearch(arr, nel, sizeof(char *), &val, lessString, NULL);
  TEST_ASSERT(result != NULL && strcmp(*result, val) == 0, "Should find 'cherry'");

  val = "coconut";
  result = (const char **)Algo_lowerBound(arr, nel, sizeof(char *), &val, lessString, NULL);
  TEST_ASSERT(result == &arr[3], "Lower bound of 'coconut' should point to 'date'");
}

/// Test with context
static void testWithContext(void) {
  const char *caseInsensitive[] = {"Apple", "BANANA", "cherry", "DATE", "elderberry"};
  size_t nel = sizeof(caseInsensitive) / sizeof(caseInsensitive[0]);

  StringCompareContext ctx = {.caseSensitive = 0};

  const char *val = "banana";
  const char **result = (const char **)Algo_binarySearch(
      caseInsensitive, nel, sizeof(char *), &val, lessStringWithContext, &ctx);
  TEST_ASSERT(result == &caseInsensitive[1], "Should find 'BANANA' case-insensitively");

  // The same strings, sorted by strcmp(): upper case sorts before lower case.
  const char *caseSensitive[] = {"Apple", "BANANA", "DATE", "cherry", "elderberry"};
  ctx.caseSensitive = 1;
  result = (const char **)Algo_binarySearch(
      caseSensitive, nel, sizeof(char *), &val, lessStringWithContext, &ctx);
  TEST_ASSERT(result == NULL, "Should not find 'banana' case-sensitively");

  val = "DATE";
  result = (const char **)Algo_binarySearch(
      caseSensitive, nel, sizeof(char *), &val, lessStringWithContext, &ctx);
  TEST_ASSERT(result == &caseSensitive[2], "Should find 'DATE' case-sensitively");

  val = "cherry";
  result = (const char **)Algo_lowerBound(
      caseSensitive, nel, sizeof(char *), &val, lessStringWithContext, &ctx);
  TEST_ASSERT(result == &caseSensitive[3], "Lower bound of 'cherry' is after 'DATE'");
}

/// An element whose key is not its first field, searched by a bare int key.
struct KeyedElement {
  /// Data that is not part of the key.
  const char *name;
  /// The sort key.
  int key;
};
typedef struct KeyedElement KeyedElement;

/// Context of the key comparators: where the elements and the key are, to check the argument
/// order.
struct KeySearchContext {
  /// The array being searched.
  const KeyedElement *base;
  /// Number of elements in the array.
  size_t nel;
  /// The key being searched for.
  const int *key;
  /// Set when a comparator gets its arguments in the wrong order.
  bool violated;
};
typedef struct KeySearchContext KeySearchContext;

/// Check that \p elem points to an element of the searched array and \p key is the searched key.
/// Only pointer equality is used, so nothing is cast before it is known to be valid.
static void checkKeyArgs(KeySearchContext *ctx, const void *elem, const void *key) {
  if (key != (const void *)ctx->key) {
    ctx->violated = true;
    return;
  }
  for (size_t i = 0; i < ctx->nel; ++i) {
    if (elem == (const void *)&ctx->base[i])
      return;
  }
  ctx->violated = true;
}

/// Comparator for Algo_lowerBound(): less(element, key).
static bool lessElemKey(const void *elem, const void *key, void *context) {
  KeySearchContext *ctx = (KeySearchContext *)context;
  checkKeyArgs(ctx, elem, key);
  if (ctx->violated)
    return false;
  return ((const KeyedElement *)elem)->key < *(const int *)key;
}

/// Comparator for Algo_upperBound(): less(key, element).
static bool lessKeyElem(const void *key, const void *elem, void *context) {
  KeySearchContext *ctx = (KeySearchContext *)context;
  checkKeyArgs(ctx, elem, key);
  if (ctx->violated)
    return false;
  return *(const int *)key < ((const KeyedElement *)elem)->key;
}

/// Test searching an array of structs by a bare key of a different type, which relies on the
/// documented comparator argument order of lowerBound and upperBound.
static void testHeterogeneousKey(void) {
  KeyedElement arr[] = {{"a", 10}, {"b", 20}, {"c", 20}, {"d", 30}, {"e", 40}};
  size_t nel = sizeof(arr) / sizeof(arr[0]);
  int key = 20;
  KeySearchContext ctx = {arr, nel, &key, false};

  const KeyedElement *result =
      (const KeyedElement *)Algo_lowerBound(arr, nel, sizeof(arr[0]), &key, lessElemKey, &ctx);
  TEST_ASSERT(!ctx.violated, "lowerBound should call less(element, value)");
  TEST_ASSERT(result == &arr[1], "Lower bound of key 20 should be 'b'");

  result = (const KeyedElement *)Algo_upperBound(arr, nel, sizeof(arr[0]), &key, lessKeyElem, &ctx);
  TEST_ASSERT(!ctx.violated, "upperBound should call less(value, element)");
  TEST_ASSERT(result == &arr[3], "Upper bound of key 20 should be 'd'");

  key = 35;
  result = (const KeyedElement *)Algo_upperBound(arr, nel, sizeof(arr[0]), &key, lessKeyElem, &ctx);
  TEST_ASSERT(!ctx.violated, "upperBound should call less(value, element)");
  TEST_ASSERT(result == &arr[4], "Upper bound of key 35 should be 'e'");
}

/// Test empty ranges with a non-NULL base, and searches above the maximum.
static void testEmptyAndEnd(void) {
  int arr[] = {1, 3, 5};
  int val = 3;

  TEST_ASSERT(
      Algo_lowerBound(arr, 0, sizeof(int), &val, lessInt, NULL) == arr,
      "Lower bound on an empty range should return base");
  TEST_ASSERT(
      Algo_upperBound(arr, 0, sizeof(int), &val, lessInt, NULL) == arr,
      "Upper bound on an empty range should return base");
  AlgoRange range = Algo_equalRange(arr, 0, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == arr && range.last == arr, "Equal range on an empty range is base");
  TEST_ASSERT(
      Algo_binarySearch(arr, 0, sizeof(int), &val, lessInt, NULL) == NULL,
      "Binary search on an empty range should return NULL");

  // Search in a prefix, for a value that is present in the full array but above the prefix's
  // maximum: the search must stop at the end of the prefix.
  val = 5;
  TEST_ASSERT(
      Algo_binarySearch(arr, 2, sizeof(int), &val, lessInt, NULL) == NULL,
      "Binary search above the maximum should return NULL");
  range = Algo_equalRange(arr, 2, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == arr + 2 && range.last == arr + 2, "Equal range above the maximum");
  val = 6;
  TEST_ASSERT(
      Algo_binarySearch(arr, 3, sizeof(int), &val, lessInt, NULL) == NULL,
      "Binary search above the maximum should return NULL");
}

/// Test edge cases
static void testEdgeCases(void) {
  // Single element array
  int single = 42;
  int val = 42;
  const int *result = (const int *)Algo_binarySearch(&single, 1, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &single, "Should find element in single-element array");

  val = 41;
  result = (const int *)Algo_lowerBound(&single, 1, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &single, "Lower bound of 41 should point to 42");

  val = 43;
  result = (const int *)Algo_upperBound(&single, 1, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(result == &single + 1, "Upper bound of 43 should point past end");

  // All duplicates
  int dups[] = {5, 5, 5, 5, 5};
  val = 5;
  AlgoRange range = Algo_equalRange(dups, 5, sizeof(int), &val, lessInt, NULL);
  TEST_ASSERT(range.first == &dups[0], "Equal range should start at beginning");
  TEST_ASSERT(range.last == &dups[5], "Equal range should end at array end");
}

int test_algo_main(void) {
  printf("Running Algo module tests...\n\n");

  printf("Testing lower_bound with integers...\n");
  testLowerBoundInt();

  printf("Testing upper_bound with integers...\n");
  testUpperBoundInt();

  printf("Testing equal_range with integers...\n");
  testEqualRangeInt();

  printf("Testing binary_search with integers...\n");
  testBinarySearchInt();

  printf("Testing with strings...\n");
  testWithStrings();

  printf("Testing with context...\n");
  testWithContext();

  printf("Testing a heterogeneous key...\n");
  testHeterogeneousKey();

  printf("Testing empty ranges and the end...\n");
  testEmptyAndEnd();

  printf("Testing edge cases...\n");
  testEdgeCases();

  printf("\nAll Algo tests passed!\n");
  TEST_PASS();
  return 0;
}