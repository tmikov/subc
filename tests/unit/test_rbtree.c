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
  TEST_ASSERT_ABORTS(RBTree_nodeData(NULL), "nodeData(NULL) should assert");
  RBTree_done(&tree);
#endif

  // Not an assert: works under NDEBUG too.
  TEST_ASSERT_ABORTS(
      RBTree_init(&tree, SIZE_MAX, intCmp, NULL), "a payload too large for a node should abort");
  // The node size fits in size_t, but rounding it up to the alignment wraps.
  TEST_ASSERT_ABORTS(
      RBTree_init(&tree, SIZE_MAX - sizeof(RBTreeNode), intCmp, NULL),
      "a payload whose rounded node size wraps should abort");
  // The rounded node size fits, but a chunk of nodes does not.
  TEST_ASSERT_ABORTS(
      RBTree_init(&tree, SIZE_MAX / 8, intCmp, NULL),
      "a payload too large for a chunk should abort");
}

/// State of the randomized invariant test.
struct InvariantState {
  /// xorshift state.
  uint64_t seed;
  /// The first invariant violation found by checkSubtree(), or NULL.
  const char *broken;
};
typedef struct InvariantState InvariantState;

/// Record an invariant violation, unless an earlier one is already recorded.
/// \param st the test state
/// \param what description of the violation
static void reportBroken(InvariantState *st, const char *what) {
  if (!st->broken)
    st->broken = what;
}

/// Return the next pseudo-random number.
/// \param st the test state
/// \return a pseudo-random number
static unsigned nextRandom(InvariantState *st) {
  st->seed ^= st->seed << 13;
  st->seed ^= st->seed >> 7;
  st->seed ^= st->seed << 17;
  return (unsigned)st->seed;
}

/// Check the red-black and search-tree invariants of a subtree, recording the first violation in
/// \p st->broken.
/// \param st the test state
/// \param node root of the subtree, may be NULL
/// \param parent the expected parent of \p node
/// \param lo if not NULL, every value in the subtree must be greater than *lo
/// \param hi if not NULL, every value in the subtree must be less than *hi
/// \param count incremented for every node
/// \return the black height of the subtree (counting the NULL leaves as 1)
static int checkSubtree(
    InvariantState *st,
    const RBTreeNode *node,
    const RBTreeNode *parent,
    const int *lo,
    const int *hi,
    size_t *count) {
  if (!node)
    return 1;
  if (node->parent_ != parent)
    reportBroken(st, "wrong parent link");
  int v = *(const int *)node->data_;
  if ((lo && v <= *lo) || (hi && v >= *hi))
    reportBroken(st, "values out of order");
  if (node->color_ == RB_RED &&
      ((node->left_ && node->left_->color_ == RB_RED) ||
       (node->right_ && node->right_->color_ == RB_RED)))
    reportBroken(st, "red node with a red child");
  ++*count;
  int left = checkSubtree(st, node->left_, node, lo, &v, count);
  int right = checkSubtree(st, node->right_, node, &v, hi, count);
  if (left != right)
    reportBroken(st, "unequal black heights");
  return left + (node->color_ == RB_BLACK);
}

/// Check the invariants of a whole tree of int payloads and its node count.
/// \param st the test state
/// \param tree the tree
/// \param count the expected number of nodes
/// \param when describes the moment of the check, printed with a violation
static void checkTree(InvariantState *st, const RBTree *tree, size_t count, const char *when) {
  TEST_ASSERT(!tree->root_ || tree->root_->color_ == RB_BLACK, "the root is black");
  size_t seen = 0;
  checkSubtree(st, tree->root_, NULL, NULL, NULL, &seen);
  if (st->broken)
    printf("%s: %s\n", when, st->broken);
  TEST_ASSERT(st->broken == NULL, "red-black invariants hold");
  TEST_ASSERT(seen == count && RBTree_size(tree) == count, "node count matches");
}

/// Check that a tree of int payloads is empty in every way it can be queried, and that it can be
/// inserted into again.
/// \param tree the tree
static void checkEmptyAndReusable(RBTree *tree) {
  int k = 5;
  TEST_ASSERT(RBTree_isEmpty(tree) && RBTree_size(tree) == 0, "the tree is empty");
  TEST_ASSERT(tree->root_ == NULL, "an empty tree has no root");
  TEST_ASSERT(RBTree_first(tree) == NULL && RBTree_last(tree) == NULL, "no first or last node");
  TEST_ASSERT(RBTree_find(tree, &k) == NULL, "find in an empty tree");
  TEST_ASSERT(
      RBTree_lowerBound(tree, &k) == NULL && RBTree_upperBound(tree, &k) == NULL,
      "bounds in an empty tree");

  bool inserted;
  RBTreeNode *node = RBTree_insert(tree, &k, &inserted);
  TEST_ASSERT(inserted && RBTree_size(tree) == 1, "insert into the emptied tree");
  TEST_ASSERT(RBTree_find(tree, &k) == node && RBTree_first(tree) == node, "find it again");
  TEST_ASSERT(node->parent_ == NULL && node->color_ == RB_BLACK, "it is the black root");
}

/// Remove the only node of a tree, then drain a larger tree node by node down to empty.
static void testRemoveLast(void) {
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);
  int one = 1;
  RBTree_removeNode(&tree, RBTree_insert(&tree, &one, NULL));
  checkEmptyAndReusable(&tree);
  RBTree_done(&tree);

  InvariantState st = {12345, NULL};
  RBTree_init(&tree, sizeof(int), intCmp, NULL);
  enum { N = 200 };
  for (int i = 0; i < N; ++i) {
    int v = (i * 73) % N;
    RBTree_insert(&tree, &v, NULL);
  }
  // Remove the first, the last or the root in turn, checking the tree after every removal.
  for (size_t left = N; left > 0; --left) {
    RBTreeNode *victim;
    switch (nextRandom(&st) % 3) {
    case 0:
      victim = RBTree_first(&tree);
      break;
    case 1:
      victim = RBTree_last(&tree);
      break;
    default:
      victim = tree.root_;
      break;
    }
    int v = *(int *)RBTree_nodeData(victim);
    RBTree_removeNode(&tree, victim);
    TEST_ASSERT(RBTree_find(&tree, &v) == NULL, "the removed value is gone");
    checkTree(&st, &tree, left - 1, "draining");
  }
  checkEmptyAndReusable(&tree);
  RBTree_done(&tree);
}

/// Randomized insertions, removals and bound searches against a reference set, checking the
/// red-black invariants, the parent links, and that removing a node does not move the others.
static void testInvariants(void) {
  enum { M = 300, OPS = 60000 };
  InvariantState st = {88172645463325252ULL, NULL};
  bool present[M] = {false};
  size_t count = 0;
  RBTree tree;
  RBTree_init(&tree, sizeof(int), intCmp, NULL);

  for (int op = 0; op < OPS; ++op) {
    int k = (int)(nextRandom(&st) % M);
    unsigned what = nextRandom(&st) % 10;
    if (what < 5) {
      bool inserted;
      RBTreeNode *node = RBTree_insert(&tree, &k, &inserted);
      TEST_ASSERT(inserted == !present[k], "insert reports whether the key was new");
      TEST_ASSERT(*(int *)RBTree_nodeData(node) == k, "insert returns the key's node");
      if (inserted) {
        present[k] = true;
        ++count;
      }
    } else if (what < 9) {
      RBTreeNode *node = RBTree_find(&tree, &k);
      TEST_ASSERT((node != NULL) == present[k], "find agrees with the reference set");
      if (!node)
        continue;
      // Removing a node must leave the other nodes where they are.
      RBTreeNode *prev = RBTree_prev(node);
      RBTreeNode *next = RBTree_next(node);
      int prevValue = prev ? *(int *)RBTree_nodeData(prev) : -1;
      int nextValue = next ? *(int *)RBTree_nodeData(next) : -1;
      RBTree_removeNode(&tree, node);
      present[k] = false;
      --count;
      TEST_ASSERT(!prev || RBTree_find(&tree, &prevValue) == prev, "prev node stays in place");
      TEST_ASSERT(!next || RBTree_find(&tree, &nextValue) == next, "next node stays in place");
      TEST_ASSERT(!prev || RBTree_next(prev) == next, "neighbours are linked after removal");
    } else {
      int lower = -1, upper = -1;
      for (int j = M - 1; j >= k; --j) {
        if (!present[j])
          continue;
        lower = j;
        if (j > k)
          upper = j;
      }
      RBTreeNode *lb = RBTree_lowerBound(&tree, &k);
      RBTreeNode *ub = RBTree_upperBound(&tree, &k);
      TEST_ASSERT((lb ? *(int *)RBTree_nodeData(lb) : -1) == lower, "lowerBound");
      TEST_ASSERT((ub ? *(int *)RBTree_nodeData(ub) : -1) == upper, "upperBound");
    }

    if (op % 37 == 0)
      checkTree(&st, &tree, count, "random operations");
  }

  // Walk backwards over everything that is left.
  size_t seen = 0;
  int prev = M;
  for (RBTreeNode *node = RBTree_last(&tree); node; node = RBTree_prev(node)) {
    int v = *(int *)RBTree_nodeData(node);
    TEST_ASSERT(v < prev && present[v], "backward iteration is in order");
    prev = v;
    ++seen;
  }
  TEST_ASSERT(seen == count, "backward iteration visits every node");

  RBTree_done(&tree);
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
  testInvariants();
  testRemoveLast();

  TEST_PASS();
  return 0;
}