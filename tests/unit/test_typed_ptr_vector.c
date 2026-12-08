#include "TypedPtrVector.h"
#include "test_common.h"

#include <stdlib.h>
#include <string.h>

// Test structure
typedef struct TestNode {
  int value;
  const char *name;
} TestNode;

// Declare typed vector for TestNode pointers
DECLARE_TYPED_PTR_VECTOR(TestNode, TestNodeVector)

// Helper function to create test nodes
static TestNode *createTestNode(int value, const char *name) {
  TestNode *node = malloc(sizeof(TestNode));
  node->value = value;
  node->name = name;
  return node;
}

// Test basic typed operations
static void test_typed_operations(void) {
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

// Test front/back operations
static void test_front_back_operations(void) {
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

// Test pop and erase operations
static void test_pop_erase_operations(void) {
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

// Test insert and resize operations
static void test_insert_resize_operations(void) {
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

// Test the remaining wrappers: initCapacity, reserve, shrinkToFit, clear, eraseRange, moveInit
// and move.
static void test_remaining_operations(void) {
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
  TEST_ASSERT(TestNodeVector_erase(&vector, 0, NULL), "Erase without value_out should succeed");
  TEST_ASSERT(!TestNodeVector_erase(&vector, 1, NULL), "Erase at invalid index should fail");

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

int test_typed_ptr_vector_main(void) {
  test_typed_operations();
  test_front_back_operations();
  test_pop_erase_operations();
  test_insert_resize_operations();
  test_remaining_operations();

  TEST_PASS();
  return 0;
}