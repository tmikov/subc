/// \file test_typed_ptr_vector.c
/// Tests for TypedPtrVector.

#include "TypedPtrVector.h"

#include "test_common.h"
#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

/// Element type of the test vectors.
typedef struct TestNode {
  /// A value to check.
  int value;
  /// A name to check.
  const char *name;
} TestNode;

DECLARE_TYPED_PTR_VECTOR(TestNode, TestNodeVector)

// A vector of pointers to const objects must compile: the wrappers cast away the const to store
// the pointers as void *, and add it back on access.
DECLARE_TYPED_PTR_VECTOR(const TestNode, ConstTestNodeVector)

/// Allocate a test node, which the caller must free.
/// \param value the node's value
/// \param name the node's name
/// \return the new node
static TestNode *createTestNode(int value, const char *name) {
  TestNode *node = xmalloc(sizeof(TestNode));
  node->value = value;
  node->name = name;
  return node;
}

/// Test basic typed operations.
static void testTypedOperations(void) {
  TestNodeVector vector;
  TestNodeVector_init(&vector);

  // Test pushBack with type safety
  TestNode *node1 = createTestNode(42, "first");
  TestNode *node2 = createTestNode(84, "second");

  TestNodeVector_pushBack(&vector, node1);
  TestNodeVector_pushBack(&vector, node2);

  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 2, "Vector should contain 2 elements");

  // Test at() with type safety
  TestNode *retrieved1 = TestNodeVector_at(&vector, 0);
  TestNode *retrieved2 = TestNodeVector_at(&vector, 1);

  TEST_ASSERT_INT_EQ(retrieved1->value, 42, "First node value should be 42");
  TEST_ASSERT_INT_EQ(retrieved2->value, 84, "Second node value should be 84");
  TEST_ASSERT(strcmp(retrieved1->name, "first") == 0, "First node name should be 'first'");
  TEST_ASSERT(strcmp(retrieved2->name, "second") == 0, "Second node name should be 'second'");

  // Test set()
  TestNodeVector_set(&vector, 0, node2);
  TEST_ASSERT_PTR_EQ(TestNodeVector_at(&vector, 0), node2, "set should replace element 0");
  TEST_ASSERT_PTR_EQ(TestNodeVector_at(&vector, 1), node2, "set should not touch element 1");

  // Clean up
  free(node1);
  free(node2);
  TestNodeVector_done(&vector);
}

/// Test front/back operations.
static void testFrontBackOperations(void) {
  TestNodeVector vector;
  TestNodeVector_init(&vector);

  TestNode *node1 = createTestNode(10, "front");
  TestNode *node2 = createTestNode(20, "back");

  TestNodeVector_pushBack(&vector, node1);
  TestNodeVector_pushBack(&vector, node2);

  // Test front
  TestNode *frontNode = TestNodeVector_front(&vector);
  TEST_ASSERT_INT_EQ(frontNode->value, 10, "Front node should have value 10");
  TEST_ASSERT(strcmp(frontNode->name, "front") == 0, "Front node name should be 'front'");

  // Test back
  TestNode *backNode = TestNodeVector_back(&vector);
  TEST_ASSERT_INT_EQ(backNode->value, 20, "Back node should have value 20");
  TEST_ASSERT(strcmp(backNode->name, "back") == 0, "Back node name should be 'back'");

  // Clean up
  free(node1);
  free(node2);
  TestNodeVector_done(&vector);
}

/// Test pop and erase operations.
static void testPopEraseOperations(void) {
  TestNodeVector vector;
  TestNodeVector_init(&vector);

  TestNode *node1 = createTestNode(100, "first");
  TestNode *node2 = createTestNode(200, "second");
  TestNode *node3 = createTestNode(300, "third");

  TestNodeVector_pushBack(&vector, node1);
  TestNodeVector_pushBack(&vector, node2);
  TestNodeVector_pushBack(&vector, node3);

  // Test popBack
  TestNode *poppedNode = TestNodeVector_popBack(&vector);
  TEST_ASSERT(poppedNode != NULL, "popBack should return the last element");
  TEST_ASSERT_INT_EQ(poppedNode->value, 300, "Popped node should have value 300");
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 2, "Vector should have 2 elements after pop");

  // Test erase
  TestNode *erasedValue;
  bool eraseResult = TestNodeVector_erase(&vector, 0, &erasedValue);
  TEST_ASSERT(eraseResult, "Erase should succeed");
  TEST_ASSERT_INT_EQ(erasedValue->value, 100, "Erased value should be 100");
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 1, "Vector should have 1 element after erase");

  // Verify remaining element
  TestNode *remainingNode = TestNodeVector_at(&vector, 0);
  TEST_ASSERT_INT_EQ(remainingNode->value, 200, "Remaining node should have value 200");

  // Clean up
  free(node1);
  free(node2);
  free(node3);
  TestNodeVector_done(&vector);
}

/// Test insert and resize operations.
static void testInsertResizeOperations(void) {
  TestNodeVector vector;
  TestNodeVector_init(&vector);

  TestNode *node1 = createTestNode(1, "one");
  TestNode *node2 = createTestNode(3, "three");
  TestNode *fillNode = createTestNode(0, "fill");

  TestNodeVector_pushBack(&vector, node1);
  TestNodeVector_pushBack(&vector, node2);

  // Test insert
  TestNode *insertNode = createTestNode(2, "two");
  TestNodeVector_insert(&vector, 1, insertNode);

  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 3, "Vector should have 3 elements after insert");

  // Verify order
  TestNode *first = TestNodeVector_at(&vector, 0);
  TestNode *second = TestNodeVector_at(&vector, 1);
  TestNode *third = TestNodeVector_at(&vector, 2);

  TEST_ASSERT_INT_EQ(first->value, 1, "First element should be 1");
  TEST_ASSERT_INT_EQ(second->value, 2, "Second element should be 2");
  TEST_ASSERT_INT_EQ(third->value, 3, "Third element should be 3");

  // Test resize (grow)
  TestNodeVector_resize(&vector, 5, fillNode);
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 5, "Vector should have 5 elements after resize");

  // Check fill values
  TestNode *fourth = TestNodeVector_at(&vector, 3);
  TestNode *fifth = TestNodeVector_at(&vector, 4);
  TEST_ASSERT_INT_EQ(fourth->value, 0, "Fourth element should be fill value");
  TEST_ASSERT_INT_EQ(fifth->value, 0, "Fifth element should be fill value");

  // Clean up
  free(node1);
  free(node2);
  free(insertNode);
  free(fillNode);
  TestNodeVector_done(&vector);
}

/// Test the remaining wrappers: initCapacity, reserve, shrinkToFit, clear, eraseRange, moveInit
/// and move.
static void testRemainingOperations(void) {
  TestNode nodes[4] = {{0, "a"}, {1, "b"}, {2, "c"}, {3, "d"}};

  TestNodeVector vector;
  TestNodeVector_initCapacity(&vector, 0);
  TEST_ASSERT(vector.vec_.data == NULL, "Nothing should be allocated");
  TestNodeVector_reserve(&vector, 10);
  TEST_ASSERT(vector.vec_.capacity >= 10, "Capacity should be at least 10");
  for (int i = 0; i < 4; ++i)
    TestNodeVector_pushBack(&vector, &nodes[i]);
  TestNodeVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.vec_.capacity == 4, "Capacity should shrink to the size");

  TEST_ASSERT(TestNodeVector_eraseRange(&vector, 1, 3), "Erase range should succeed");
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 2, "Two elements should remain");
  TEST_ASSERT_PTR_EQ(TestNodeVector_back(&vector), &nodes[3], "Back should be node 3");
  TEST_ASSERT(!TestNodeVector_eraseRange(&vector, 1, 3), "Range beyond size should fail");
  TEST_ASSERT(TestNodeVector_erase(&vector, 0, NULL), "Erase without valueOut should succeed");
  TEST_ASSERT(!TestNodeVector_erase(&vector, 1, NULL), "Erase at invalid index should fail");
  TestNode *out = &nodes[0];
  TEST_ASSERT(!TestNodeVector_erase(&vector, 1, &out), "Erase at invalid index should fail");
  TEST_ASSERT_PTR_EQ(out, &nodes[0], "A failed erase should leave valueOut unchanged");

  TestNodeVector other;
  TestNodeVector_moveInit(&other, &vector);
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&other), 1, "moveInit should take the element");
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 0, "moveInit should empty the source");

  TestNodeVector_pushBack(&vector, &nodes[0]);
  TestNodeVector_pushBack(&vector, &nodes[1]);
  TestNodeVector_move(&other, &vector);
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&other), 2, "move should replace the contents");
  TEST_ASSERT_PTR_EQ(TestNodeVector_front(&other), &nodes[0], "Front should be node 0");

  TestNodeVector_popBack(&other);
  TestNodeVector_popBack(&other);
  TEST_ASSERT(TestNodeVector_popBack(&other) == NULL, "popBack of an empty vector is NULL");
  TestNodeVector_pushBack(&other, &nodes[2]);
  TestNodeVector_clear(&other);
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&other), 0, "clear should empty the vector");

  TestNodeVector_done(&other);
  TestNodeVector_done(&vector);
}

/// Test NULL elements: popping a stored NULL removes it but returns NULL, like an empty vector.
static void testNullElements(void) {
  TestNode node = {1, "one"};
  TestNodeVector vector;
  TestNodeVector_init(&vector);
  TestNodeVector_pushBack(&vector, &node);
  TestNodeVector_pushBack(&vector, NULL);

  TEST_ASSERT(TestNodeVector_back(&vector) == NULL, "Back should be the stored NULL");
  TEST_ASSERT(TestNodeVector_popBack(&vector) == NULL, "Popping a stored NULL returns NULL");
  TEST_ASSERT_INT_EQ(TestNodeVector_size(&vector), 1, "The NULL element should be removed");
  TEST_ASSERT_PTR_EQ(TestNodeVector_popBack(&vector), &node, "Pop should return the node");
  TEST_ASSERT(TestNodeVector_popBack(&vector) == NULL, "Popping an empty vector returns NULL");

  TestNodeVector_done(&vector);
}

/// Test a vector of pointers to const objects through every wrapper.
static void testConstElements(void) {
  static const TestNode nodes[3] = {{1, "one"}, {2, "two"}, {3, "three"}};
  ConstTestNodeVector vector;
  ConstTestNodeVector_initCapacity(&vector, 0);
  ConstTestNodeVector_reserve(&vector, 4);
  ConstTestNodeVector_pushBack(&vector, &nodes[2]);
  ConstTestNodeVector_insert(&vector, 0, &nodes[0]);
  ConstTestNodeVector_resize(&vector, 3, &nodes[1]);
  ConstTestNodeVector_set(&vector, 1, &nodes[1]);
  ConstTestNodeVector_shrinkToFit(&vector);

  // [2] -> [0, 2] -> [0, 2, 1] -> [0, 1, 1]
  const TestNode *expected[3] = {&nodes[0], &nodes[1], &nodes[1]};
  TEST_ASSERT_INT_EQ(ConstTestNodeVector_size(&vector), 3, "Size should be 3");
  for (size_t i = 0; i < 3; ++i)
    TEST_ASSERT_PTR_EQ(ConstTestNodeVector_at(&vector, i), expected[i], "Element should match");
  TEST_ASSERT_PTR_EQ(ConstTestNodeVector_back(&vector), &nodes[1], "Back should be node 1");

  const TestNode *erased = NULL;
  TEST_ASSERT(ConstTestNodeVector_erase(&vector, 0, &erased), "Erase should succeed");
  TEST_ASSERT_PTR_EQ(erased, &nodes[0], "Erased element should be node 0");
  TEST_ASSERT_INT_EQ(ConstTestNodeVector_front(&vector)->value, 2, "Front should be node 1");

  ConstTestNodeVector other;
  ConstTestNodeVector_moveInit(&other, &vector);
  TEST_ASSERT_INT_EQ(ConstTestNodeVector_size(&other), 2, "moveInit should take the elements");
  ConstTestNodeVector_done(&vector);
  ConstTestNodeVector_init(&vector);
  ConstTestNodeVector_pushBack(&vector, &nodes[2]);
  ConstTestNodeVector_move(&other, &vector);
  TEST_ASSERT_PTR_EQ(ConstTestNodeVector_popBack(&other), &nodes[2], "Pop should return node 2");

  ConstTestNodeVector_pushBack(&other, &nodes[0]);
  ConstTestNodeVector_pushBack(&other, &nodes[1]);
  TEST_ASSERT(ConstTestNodeVector_eraseRange(&other, 0, 1), "Erase range should succeed");
  TEST_ASSERT_PTR_EQ(ConstTestNodeVector_at(&other, 0), &nodes[1], "Node 1 should remain");
  ConstTestNodeVector_clear(&other);
  TEST_ASSERT_INT_EQ(ConstTestNodeVector_size(&other), 0, "clear should empty the vector");

  ConstTestNodeVector_done(&other);
  ConstTestNodeVector_done(&vector);
}

/// Test that the accessors that read the vector directly assert that it is not NULL.
static void testNullVectorAsserts(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS(
      {
        TestNodeVector *volatile vector = NULL;
        TestNodeVector_size(vector);
      },
      "size(NULL) should assert");
  TEST_ASSERT_ABORTS(
      {
        TestNodeVector *volatile vector = NULL;
        TestNodeVector_back(vector);
      },
      "back(NULL) should assert");
  TEST_ASSERT_ABORTS(
      {
        TestNodeVector *volatile vector = NULL;
        TestNodeVector_at(vector, 0);
      },
      "at(NULL) should assert");
#endif
}

int test_typed_ptr_vector_main(void) {
  testTypedOperations();
  testFrontBackOperations();
  testPopEraseOperations();
  testInsertResizeOperations();
  testRemainingOperations();
  testNullElements();
  testConstElements();
  testNullVectorAsserts();

  TEST_PASS();
  return 0;
}