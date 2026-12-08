/// \file test_rbtree.c
/// Unit tests for the Red-Black tree implementation.

#include "RBTree.h"
#include "test_common.h"
#include "xmalloc.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Compare two integers.
static int intCmp(const void *a, const void *b, void *context) {
  (void)context;
  int ia = *(const int *)a;
  int ib = *(const int *)b;
  return (ia > ib) - (ia < ib);
}

/// Compare two strings.
static int stringCmp(const void *a, const void *b, void *context) {
  (void)context;
  return strcmp(*(const char **)a, *(const char **)b);
}

/// Context of argOrderCmp().
struct ArgOrderContext {
  /// The pointer expected as the first comparator argument, or NULL to accept any.
  const void *expectedFirst;
  /// Set when the comparator received an unexpected first argument.
  bool violated;
};

/// Compare two integers, recording in the ArgOrderContext whether the first argument is the
/// expected one (the value being searched for).
static int argOrderCmp(const void *a, const void *b, void *context) {
  struct ArgOrderContext *ctx = context;
  if (ctx->expectedFirst && a != ctx->expectedFirst)
    ctx->violated = true;
  return intCmp(a, b, NULL);
}

/// Compare an int key with a payload of two ints, of which only the first is the key. The context
/// points to a call counter.
static int pairKeyCmp(const void *key, const void *payload, void *context) {
  ++*(int *)context;
  return intCmp(key, payload, NULL);
}

/// Test basic insertion and search.
static void testBasicOperations(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  // Test empty tree
  TEST_ASSERT(RBTree_isEmpty(&tree), "Tree should be empty initially");
  TEST_ASSERT(RBTree_size(&tree) == 0, "Tree size should be 0 initially");

  // Insert elements
  int values[] = {5, 3, 7, 1, 9, 4, 6, 8, 2};
  for (int i = 0; i < 9; ++i) {
    bool wasInserted = false;
    RBTreeNode *node = RBTree_insert(&tree, &values[i], &wasInserted);
    TEST_ASSERT(node != NULL, "Insert should succeed");
    TEST_ASSERT(wasInserted, "Element should be newly inserted");
    TEST_ASSERT(*(int *)RBTree_nodeData(node) == values[i], "Inserted value should match");
  }

  TEST_ASSERT(!RBTree_isEmpty(&tree), "Tree should not be empty");
  TEST_ASSERT(RBTree_size(&tree) == 9, "Tree size should be 9 after insertions");

  // Test finding elements
  for (int i = 0; i < 9; ++i) {
    RBTreeNode *found = RBTree_find(&tree, &values[i]);
    TEST_ASSERT(found != NULL, "Should find inserted element");
    TEST_ASSERT(
        *(int *)RBTree_nodeData(found) == values[i], "Found value should match inserted value");
  }

  // Test finding non-existent element
  int notFound = 42;
  TEST_ASSERT(RBTree_find(&tree, &notFound) == NULL, "Should not find non-existent element");

  // Test duplicate insertion
  bool wasInserted = false;
  RBTreeNode *dupNode = RBTree_insert(&tree, &values[0], &wasInserted);
  TEST_ASSERT(dupNode != NULL, "Insert should return existing node");
  TEST_ASSERT(!wasInserted, "Duplicate insert should not insert new node");
  TEST_ASSERT(RBTree_size(&tree) == 9, "Tree size should remain 9");

  RBTree_done(&tree);
}

/// Test deletion operations.
static void testDeletion(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  // Insert elements
  int values[] = {10, 5, 15, 3, 7, 12, 20, 1, 4, 6, 8, 11, 13, 18, 25};
  int n = sizeof(values) / sizeof(values[0]);

  for (int i = 0; i < n; ++i) {
    RBTree_insert(&tree, &values[i], NULL);
  }

  TEST_ASSERT(RBTree_size(&tree) == (size_t)n, "Tree size should be n after insertions");

  // Delete elements in various orders to test different cases
  int toDelete[] = {1, 25, 10, 7, 15, 3, 20};
  for (int i = 0; i < 7; ++i) {
    RBTreeNode *node = RBTree_find(&tree, &toDelete[i]);
    TEST_ASSERT(node != NULL, "Element to delete should exist");
    RBTree_removeNode(&tree, node);
    TEST_ASSERT(
        RBTree_size(&tree) == (size_t)(n - i - 1), "Tree size should decrease after deletion");
    TEST_ASSERT(RBTree_find(&tree, &toDelete[i]) == NULL, "Deleted element should not be found");
  }

  // Try to delete non-existent element
  int notFound = 42;
  RBTreeNode *notFoundNode = RBTree_find(&tree, &notFound);
  TEST_ASSERT(notFoundNode == NULL, "Non-existent element should not be found");

  RBTree_done(&tree);
}

/// Test iterator operations.
static void testIterators(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  // Test iterators on empty tree
  RBTreeNode *first = RBTree_first(&tree);
  TEST_ASSERT(first == NULL, "First should be NULL for empty tree");

  // Insert elements
  int values[] = {5, 3, 7, 1, 9, 4, 6, 8, 2};
  for (int i = 0; i < 9; ++i) {
    RBTree_insert(&tree, &values[i], NULL);
  }

  // Test forward iteration
  int expected[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  int index = 0;
  for (RBTreeNode *node = RBTree_first(&tree); node != NULL; node = RBTree_next(node)) {
    int *data = RBTree_nodeData(node);
    TEST_ASSERT(data != NULL, "Node should have valid data");
    TEST_ASSERT(*data == expected[index], "Elements should be in order");
    ++index;
  }
  TEST_ASSERT(index == 9, "Should have iterated through all 9 elements");

  // Test reverse iteration
  index = 8;
  for (RBTreeNode *node = RBTree_last(&tree); node != NULL; node = RBTree_prev(node)) {
    int *data = RBTree_nodeData(node);
    TEST_ASSERT(*data == expected[index], "Elements should be in order");
    --index;
  }
  TEST_ASSERT(index == -1, "Should have iterated through all elements in reverse");

  RBTree_done(&tree);
}

/// Test lower and upper bound operations.
static void testBounds(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  int values[] = {1, 3, 5, 7, 9};
  for (int i = 0; i < 5; ++i) {
    RBTree_insert(&tree, &values[i], NULL);
  }

  // Test lower_bound
  int search = 0;
  RBTreeNode *node = RBTree_lowerBound(&tree, &search);
  TEST_ASSERT(*(int *)RBTree_nodeData(node) == 1, "Lower bound of 0 should find 1");

  search = 3;
  node = RBTree_lowerBound(&tree, &search);
  TEST_ASSERT(*(int *)RBTree_nodeData(node) == 3, "Lower bound of 3 should find 3");

  search = 4;
  node = RBTree_lowerBound(&tree, &search);
  TEST_ASSERT(*(int *)RBTree_nodeData(node) == 5, "Lower bound of 4 should find 5");

  search = 10;
  node = RBTree_lowerBound(&tree, &search);
  TEST_ASSERT(node == NULL, "Lower bound of 10 should be NULL");

  // Test upper_bound
  search = 0;
  node = RBTree_upperBound(&tree, &search);
  TEST_ASSERT(*(int *)RBTree_nodeData(node) == 1, "Upper bound of 0 should find 1");

  search = 3;
  node = RBTree_upperBound(&tree, &search);
  TEST_ASSERT(*(int *)RBTree_nodeData(node) == 5, "Upper bound of 3 should find 5");

  search = 9;
  node = RBTree_upperBound(&tree, &search);
  TEST_ASSERT(node == NULL, "Upper bound of 9 should be NULL");

  RBTree_done(&tree);
}

/// Test that every search passes the searched value as the first comparator argument.
static void testCmpArgOrder(void) {
  struct ArgOrderContext ctx = {NULL, false};
  RBTree tree;
  RBTree_init(&tree, sizeof(int), argOrderCmp, &ctx);

  for (int i = 0; i < 20; i += 2)
    RBTree_insert(&tree, &i, NULL);

  int search = 7;
  ctx.expectedFirst = &search;
  RBTree_find(&tree, &search);
  TEST_ASSERT(!ctx.violated, "find should pass the searched value first");
  RBTreeNode *node = RBTree_lowerBound(&tree, &search);
  TEST_ASSERT(!ctx.violated, "lowerBound should pass the searched value first");
  TEST_ASSERT(node && *(int *)RBTree_nodeData(node) == 8, "Lower bound of 7 should find 8");
  node = RBTree_upperBound(&tree, &search);
  TEST_ASSERT(!ctx.violated, "upperBound should pass the searched value first");
  TEST_ASSERT(node && *(int *)RBTree_nodeData(node) == 8, "Upper bound of 7 should find 8");
  RBTree_insert(&tree, &search, NULL);
  TEST_ASSERT(!ctx.violated, "insert should pass the inserted value first");

  ctx.expectedFirst = NULL;
  RBTree_done(&tree);
}

/// Test findWithCmp with a key of a different type and a context.
static void testFindWithCmp(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int[2]), intCmp, NULL);

  for (int i = 0; i < 10; ++i) {
    int pair[2] = {i, i * 100};
    RBTree_insert(&tree, pair, NULL);
  }

  int calls = 0;
  int key = 6;
  RBTreeNode *node = RBTree_findWithCmp(&tree, &key, pairKeyCmp, &calls);
  TEST_ASSERT(node != NULL, "findWithCmp should find an existing key");
  TEST_ASSERT(((int *)RBTree_nodeData(node))[1] == 600, "findWithCmp should find the right node");
  TEST_ASSERT(calls > 0, "findWithCmp should pass the context to the comparator");

  key = 42;
  TEST_ASSERT(
      RBTree_findWithCmp(&tree, &key, pairKeyCmp, &calls) == NULL,
      "findWithCmp should not find a missing key");

  RBTree_done(&tree);
}

/// Test that done can be called twice and that NULL arguments are rejected.
static void testContracts(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);
  int value = 1;
  RBTree_insert(&tree, &value, NULL);
  RBTree_done(&tree);
  TEST_ASSERT(RBTree_isEmpty(&tree), "Tree should be empty after done");
  RBTree_done(&tree);

#ifndef NDEBUG
  RBTree_init(&tree, sizeof(int), intCmp, NULL);
  TEST_ASSERT_ABORTS(RBTree_done(NULL), "done(NULL) should assert");
  TEST_ASSERT_ABORTS(RBTree_removeNode(&tree, NULL), "removeNode(NULL node) should assert");
  TEST_ASSERT_ABORTS(RBTree_next(NULL), "next(NULL) should assert");
  TEST_ASSERT_ABORTS(RBTree_prev(NULL), "prev(NULL) should assert");
  RBTree_done(&tree);
#endif

  // Not an assert: works under NDEBUG too.
  TEST_ASSERT_ABORTS(
      RBTree_init(&tree, SIZE_MAX, intCmp, NULL), "a payload too large for a node should abort");
}

/// Test with string payloads.
static void testStringPayloads(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(char *), stringCmp, NULL);

  const char *strings[] = {"zebra", "apple", "mango", "banana", "orange"};
  char *copies[5];

  // Insert strings
  for (int i = 0; i < 5; ++i) {
    copies[i] = xstrdup(strings[i]);
    RBTree_insert(&tree, &copies[i], NULL);
  }

  // Verify sorted order
  const char *expected[] = {"apple", "banana", "mango", "orange", "zebra"};
  int index = 0;
  for (RBTreeNode *node = RBTree_first(&tree); node != NULL; node = RBTree_next(node)) {
    char **data = RBTree_nodeData(node);
    TEST_ASSERT(strcmp(*data, expected[index]) == 0, "Strings should be in sorted order");
    ++index;
  }

  // Clean up
  for (int i = 0; i < 5; ++i) {
    free(copies[i]);
  }
  RBTree_done(&tree);
}

/// Test clear operation.
static void testClear(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  // Insert elements
  for (int i = 0; i < 100; ++i) {
    RBTree_insert(&tree, &i, NULL);
  }

  TEST_ASSERT(RBTree_size(&tree) == 100, "Tree size should be 100");
  TEST_ASSERT(!RBTree_isEmpty(&tree), "Tree should not be empty");

  // Clear the tree
  RBTree_clear(&tree);

  TEST_ASSERT(RBTree_size(&tree) == 0, "Tree size should be 0 after clear");
  TEST_ASSERT(RBTree_isEmpty(&tree), "Tree should be empty after clear");
  TEST_ASSERT(RBTree_first(&tree) == NULL, "First should be NULL after clear");

  // Insert again after clear
  int value = 42;
  RBTree_insert(&tree, &value, NULL);
  TEST_ASSERT(RBTree_size(&tree) == 1, "Tree size should be 1 after inserting to cleared tree");

  RBTree_done(&tree);
}

/// Test embedding RBTree in another structure.
static void testEmbedding(void) {
  struct Container {
    int id;
    RBTree tree;
    char padding[64];
  };

  struct Container container = {.id = 42};
  RBTree_init(&container.tree, sizeof(int), intCmp, NULL);

  // Use the embedded tree
  for (int i = 0; i < 10; ++i) {
    RBTree_insert(&container.tree, &i, NULL);
  }

  TEST_ASSERT(container.id == 42, "Container data should be preserved");
  TEST_ASSERT(RBTree_size(&container.tree) == 10, "Tree size should be 10");

  // Clean up
  RBTree_done(&container.tree);
}

/// Stress test with many elements.
static void testStress(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  // Insert many elements in random order
  int n = 1000;
  for (int i = 0; i < n; ++i) {
    int value = (i * 37 + 17) % n; // Pseudo-random sequence
    RBTree_insert(&tree, &value, NULL);
  }

  TEST_ASSERT(RBTree_size(&tree) == (size_t)n, "Tree size should be n after insertions");

  // Verify all elements are present and in order
  int prev = -1;
  int count = 0;
  for (RBTreeNode *node = RBTree_first(&tree); node != NULL; node = RBTree_next(node)) {
    int *data = RBTree_nodeData(node);
    TEST_ASSERT(*data > prev, "Elements should be in ascending order");
    prev = *data;
    ++count;
  }
  TEST_ASSERT(count == n, "Iterator count should equal tree size");

  // Delete half the elements
  for (int i = 0; i < n / 2; ++i) {
    int value = i * 2;
    RBTreeNode *node = RBTree_find(&tree, &value);
    if (node)
      RBTree_removeNode(&tree, node);
  }

  TEST_ASSERT(
      RBTree_size(&tree) == (size_t)(n - n / 2), "Tree size should be half after deletions");

  RBTree_done(&tree);
}

int test_rbtree_main(void) {
  testBasicOperations();
  testDeletion();
  testIterators();
  testBounds();
  testCmpArgOrder();
  testFindWithCmp();
  testContracts();
  testStringPayloads();
  testClear();
  testEmbedding();
  testStress();

  TEST_PASS();
  return 0;
}