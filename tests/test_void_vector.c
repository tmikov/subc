#include "test_common.h"

#include "void_vector.h"

/// Test vector creation and basic properties
static void testVectorCreation(void) {
  VoidVector *vector = voidVector_create();

  TEST_ASSERT(vector != NULL, "Vector creation should succeed");
  TEST_ASSERT(vector->size == 0, "New vector should be empty");
  TEST_ASSERT(vector->capacity >= 8, "New vector should have default capacity");
  TEST_ASSERT(vector->size == 0, "New vector should report as empty");

  voidVector_destroy(vector);

  // Test creation with specific capacity
  VoidVector *vector2 = voidVector_createWithCapacity(16);
  TEST_ASSERT(vector2 != NULL, "Vector creation with capacity should succeed");
  TEST_ASSERT(vector2->capacity == 16, "Vector should have requested capacity");
  TEST_ASSERT(vector2->size == 0, "New vector should be empty");

  voidVector_destroy(vector2);
  TEST_PASS();
}

/// Test push_back and basic access
static void testPushBackAndAccess(void) {
  VoidVector *vector = voidVector_create();

  ELEMENT_TYPE value1 = (ELEMENT_TYPE)0x1234;
  ELEMENT_TYPE value2 = (ELEMENT_TYPE)0x5678;
  ELEMENT_TYPE value3 = (ELEMENT_TYPE)0x9ABC;

  // Test push_back
  voidVector_pushBack(vector, value1);
  TEST_ASSERT(vector->size == 1, "Size should be 1 after push");
  TEST_ASSERT(vector->size > 0, "Vector should not be empty");

  voidVector_pushBack(vector, value2);
  TEST_ASSERT(vector->size == 2, "Size should be 2 after second push");

  voidVector_pushBack(vector, value3);
  TEST_ASSERT(vector->size == 3, "Size should be 3 after third push");

  // Test access
  ELEMENT_TYPE retrieved;
  retrieved = *voidVector_at(vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "First element should match");

  retrieved = *voidVector_at(vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value2, "Second element should match");

  retrieved = *voidVector_at(vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Third element should match");

  // Note: Out of bounds access now causes assertion failure rather than returning false

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test front, back, and data access
static void testFrontBackData(void) {
  VoidVector *vector = voidVector_create();

  ELEMENT_TYPE value1 = (ELEMENT_TYPE)0x1111;
  ELEMENT_TYPE value2 = (ELEMENT_TYPE)0x2222;
  ELEMENT_TYPE value3 = (ELEMENT_TYPE)0x3333;

  // Note: Empty vector front/back access now causes assertion failure rather than returning false

  // Add elements
  voidVector_pushBack(vector, value1);
  voidVector_pushBack(vector, value2);
  voidVector_pushBack(vector, value3);

  // Test front and back
  ELEMENT_TYPE retrieved = *voidVector_front(vector);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Front should be first element");

  retrieved = *voidVector_back(vector);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Back should be last element");

  // Test data access
  ELEMENT_TYPE *data = vector->data;
  TEST_ASSERT(data != NULL, "Data should not be NULL");
  TEST_ASSERT_PTR_EQ(data[0], value1, "Data[0] should match first element");
  TEST_ASSERT_PTR_EQ(data[1], value2, "Data[1] should match second element");
  TEST_ASSERT_PTR_EQ(data[2], value3, "Data[2] should match third element");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test pop_back functionality
static void testPopBack(void) {
  VoidVector *vector = voidVector_create();

  ELEMENT_TYPE value1 = (ELEMENT_TYPE)0xAAAA;
  ELEMENT_TYPE value2 = (ELEMENT_TYPE)0xBBBB;

  // Test pop on empty vector
  ELEMENT_TYPE *retrieved;
  TEST_ASSERT((retrieved = voidVector_popBack(vector)) == NULL, "Pop should fail on empty vector");

  // Add elements and test pop
  voidVector_pushBack(vector, value1);
  voidVector_pushBack(vector, value2);
  TEST_ASSERT(vector->size == 2, "Size should be 2");

  TEST_ASSERT((retrieved = voidVector_popBack(vector)) != NULL, "Pop should succeed");
  TEST_ASSERT_PTR_EQ(*retrieved, value2, "Popped value should be last element");
  TEST_ASSERT(vector->size == 1, "Size should be 1 after pop");

  TEST_ASSERT((retrieved = voidVector_popBack(vector)) != NULL, "Second pop should succeed");
  TEST_ASSERT_PTR_EQ(*retrieved, value1, "Popped value should be first element");
  TEST_ASSERT(vector->size == 0, "Size should be 0 after second pop");
  TEST_ASSERT(vector->size == 0, "Vector should be empty");

  // Test pop without retrieving value
  voidVector_pushBack(vector, value1);
  TEST_ASSERT(voidVector_popBack(vector) != NULL, "Pop without retrieve should succeed");
  TEST_ASSERT(vector->size == 0, "Vector should be empty");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test capacity management: reserve and resize
static void testCapacityManagement(void) {
  VoidVector *vector = voidVector_create();

  size_t initialCapacity = vector->capacity;

  // Test reserve
  voidVector_reserve(vector, initialCapacity * 2);
  TEST_ASSERT(vector->capacity >= initialCapacity * 2, "Capacity should be increased");
  TEST_ASSERT(vector->size == 0, "Size should remain 0");

  // Test resize to grow
  ELEMENT_TYPE fillValue = (ELEMENT_TYPE)0xFEED;
  voidVector_resize(vector, 5, fillValue);
  TEST_ASSERT(vector->size == 5, "Size should be 5");

  // Check that new elements are filled with fillValue
  for (size_t i = 0; i < 5; i++) {
    ELEMENT_TYPE retrieved = *voidVector_at(vector, i);
    TEST_ASSERT_PTR_EQ(retrieved, fillValue, "Element should be fill value");
  }

  // Test resize to shrink
  voidVector_resize(vector, 2, NULL);
  TEST_ASSERT(vector->size == 2, "Size should be 2");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test clear functionality
static void testClear(void) {
  VoidVector *vector = voidVector_create();

  // Add some elements
  voidVector_pushBack(vector, (ELEMENT_TYPE)0x1);
  voidVector_pushBack(vector, (ELEMENT_TYPE)0x2);
  voidVector_pushBack(vector, (ELEMENT_TYPE)0x3);

  size_t capacityBeforeClear = vector->capacity;

  voidVector_clear(vector);

  TEST_ASSERT(vector->size == 0, "Size should be 0 after clear");
  TEST_ASSERT(vector->size == 0, "Vector should be empty after clear");
  TEST_ASSERT(vector->capacity == capacityBeforeClear, "Capacity should be preserved");

  // Should be able to add elements after clear
  voidVector_pushBack(vector, (ELEMENT_TYPE)0x999);
  TEST_ASSERT(vector->size == 1, "Size should be 1");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test insert functionality
static void testInsert(void) {
  VoidVector *vector = voidVector_create();

  ELEMENT_TYPE value1 = (ELEMENT_TYPE)0x1111;
  ELEMENT_TYPE value2 = (ELEMENT_TYPE)0x2222;
  ELEMENT_TYPE value3 = (ELEMENT_TYPE)0x3333;
  ELEMENT_TYPE value4 = (ELEMENT_TYPE)0x4444;

  // Test insert at beginning of empty vector
  voidVector_insert(vector, 0, value1);
  TEST_ASSERT(vector->size == 1, "Size should be 1");

  ELEMENT_TYPE retrieved = *voidVector_at(vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element should match");

  // Test insert at end
  voidVector_insert(vector, 1, value2);
  TEST_ASSERT(vector->size == 2, "Size should be 2");

  // Test insert in middle
  voidVector_insert(vector, 1, value3);
  TEST_ASSERT(vector->size == 3, "Size should be 3");

  // Check order: value1, value3, value2
  retrieved = *voidVector_at(vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element 0 should be value1");
  retrieved = *voidVector_at(vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Element 1 should be value3");
  retrieved = *voidVector_at(vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value2, "Element 2 should be value2");

  // Note: Invalid insert indices now cause assertion failures rather than returning false

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test erase functionality
static void testErase(void) {
  VoidVector *vector = voidVector_create();

  ELEMENT_TYPE value1 = (ELEMENT_TYPE)0xAAAA;
  ELEMENT_TYPE value2 = (ELEMENT_TYPE)0xBBBB;
  ELEMENT_TYPE value3 = (ELEMENT_TYPE)0xCCCC;
  ELEMENT_TYPE value4 = (ELEMENT_TYPE)0xDDDD;

  // Add elements
  voidVector_pushBack(vector, value1);
  voidVector_pushBack(vector, value2);
  voidVector_pushBack(vector, value3);
  voidVector_pushBack(vector, value4);

  // Test erase from middle
  ELEMENT_TYPE erased;
  TEST_ASSERT(voidVector_erase(vector, 1, &erased), "Erase should succeed");
  TEST_ASSERT_PTR_EQ(erased, value2, "Erased value should match");
  TEST_ASSERT(vector->size == 3, "Size should be 3");

  // Check remaining elements: value1, value3, value4
  ELEMENT_TYPE retrieved = *voidVector_at(vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element 0 should be value1");
  retrieved = *voidVector_at(vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Element 1 should be value3");
  retrieved = *voidVector_at(vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value4, "Element 2 should be value4");

  // Test erase without retrieving value
  TEST_ASSERT(voidVector_erase(vector, 0, NULL), "Erase without retrieve should succeed");
  TEST_ASSERT(vector->size == 2, "Size should be 2");

  // Test invalid erase
  TEST_ASSERT(!voidVector_erase(vector, 5, &erased), "Erase at invalid index should fail");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test erase range functionality
static void testEraseRange(void) {
  VoidVector *vector = voidVector_create();

  // Add elements 0-9
  for (int i = 0; i < 10; i++) {
    voidVector_pushBack(vector, (ELEMENT_TYPE)(uintptr_t)i);
  }

  // Test erase range [2, 5) - should remove elements 2, 3, 4
  TEST_ASSERT(voidVector_eraseRange(vector, 2, 5), "Erase range should succeed");
  TEST_ASSERT(vector->size == 7, "Size should be 7");

  // Check remaining elements: 0, 1, 5, 6, 7, 8, 9
  int expectedValues[] = {0, 1, 5, 6, 7, 8, 9};
  for (size_t i = 0; i < 7; i++) {
    ELEMENT_TYPE retrieved = *voidVector_at(vector, i);
    TEST_ASSERT_PTR_EQ(
        retrieved, (ELEMENT_TYPE)(uintptr_t)expectedValues[i], "Element should match expected");
  }

  // Test empty range
  size_t sizeBefore = vector->size;
  TEST_ASSERT(voidVector_eraseRange(vector, 3, 3), "Empty range should succeed");
  TEST_ASSERT(vector->size == sizeBefore, "Size should be unchanged");

  // Test invalid ranges
  TEST_ASSERT(!voidVector_eraseRange(vector, 5, 3), "Invalid range should fail");
  TEST_ASSERT(!voidVector_eraseRange(vector, 0, 10), "Range beyond size should fail");

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test NULL parameter handling
static void testNullParameters(void) {
  VoidVector *vector = voidVector_create();
  ELEMENT_TYPE dummy = (ELEMENT_TYPE)0x1234;
  ELEMENT_TYPE retrieved;

  // Note: All operations with NULL vector now cause assertion failures or are not available

  // Note: pushBack, reserve, resize, insert, at, front, back with NULL vector now cause assertion
  // failures
  TEST_ASSERT(voidVector_popBack(NULL) == NULL, "Pop from NULL vector should fail");
  TEST_ASSERT(!voidVector_erase(NULL, 0, &retrieved), "Erase on NULL vector should fail");
  TEST_ASSERT(!voidVector_eraseRange(NULL, 0, 1), "Erase range on NULL vector should fail");

  // Test operations that do work
  voidVector_pushBack(vector, dummy);

  // Test destroy with NULL (should not crash)
  voidVector_destroy(NULL);

  voidVector_destroy(vector);
  TEST_PASS();
}

/// Test vector growth beyond initial capacity
static void testGrowth(void) {
  VoidVector *vector = voidVector_createWithCapacity(2);

  size_t initialCapacity = vector->capacity;
  TEST_ASSERT(initialCapacity == 2, "Initial capacity should be 2");

  // Add elements to trigger growth
  for (int i = 0; i < 10; i++) {
    voidVector_pushBack(vector, (ELEMENT_TYPE)(uintptr_t)i);
  }

  TEST_ASSERT(vector->size == 10, "Size should be 10");
  TEST_ASSERT(vector->capacity > initialCapacity, "Capacity should have grown");

  // Verify all elements are preserved
  for (int i = 0; i < 10; i++) {
    ELEMENT_TYPE retrieved = *voidVector_at(vector, i);
    TEST_ASSERT_PTR_EQ(retrieved, (ELEMENT_TYPE)(uintptr_t)i, "Element should match");
  }

  voidVector_destroy(vector);
  TEST_PASS();
}

int main(void) {
  testVectorCreation();
  testPushBackAndAccess();
  testFrontBackData();
  testPopBack();
  testCapacityManagement();
  testClear();
  testInsert();
  testErase();
  testEraseRange();
  testNullParameters();
  testGrowth();

  return 0;
}
