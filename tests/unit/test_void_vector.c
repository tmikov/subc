#include "test_common.h"

#include "VoidVector.h"

#include <stdint.h>

/// Test vector creation and basic properties
static void testVectorCreation(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  TEST_ASSERT(vector.size == 0, "New vector should be empty");
  TEST_ASSERT(vector.capacity >= 8, "New vector should have default capacity");
  TEST_ASSERT(vector.data != NULL, "New vector should have storage");

  VoidVector_done(&vector);

  // Test creation with specific capacity
  VoidVector vector2;
  VoidVector_initCapacity(&vector2, 16);
  TEST_ASSERT(vector2.capacity == 16, "Vector should have requested capacity");
  TEST_ASSERT(vector2.size == 0, "New vector should be empty");

  VoidVector_done(&vector2);
  TEST_PASS();
}

/// Test push_back and basic access
static void testPushBackAndAccess(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;
  void *value3 = (void *)0x9ABC;

  // Test push_back
  VoidVector_pushBack(&vector, value1);
  TEST_ASSERT(vector.size == 1, "Size should be 1 after push");
  TEST_ASSERT(vector.size > 0, "Vector should not be empty");

  VoidVector_pushBack(&vector, value2);
  TEST_ASSERT(vector.size == 2, "Size should be 2 after second push");

  VoidVector_pushBack(&vector, value3);
  TEST_ASSERT(vector.size == 3, "Size should be 3 after third push");

  // Test access
  void *retrieved;
  retrieved = *VoidVector_at(&vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "First element should match");

  retrieved = *VoidVector_at(&vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value2, "Second element should match");

  retrieved = *VoidVector_at(&vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Third element should match");

  // Note: Out of bounds access now causes assertion failure rather than returning false

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test front, back, and data access
static void testFrontBackData(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  void *value1 = (void *)0x1111;
  void *value2 = (void *)0x2222;
  void *value3 = (void *)0x3333;

  // Note: Empty vector front/back access now causes assertion failure rather than returning false

  // Add elements
  VoidVector_pushBack(&vector, value1);
  VoidVector_pushBack(&vector, value2);
  VoidVector_pushBack(&vector, value3);

  // Test front and back
  void *retrieved = *VoidVector_front(&vector);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Front should be first element");

  retrieved = *VoidVector_back(&vector);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Back should be last element");

  // Test data access
  void **data = vector.data;
  TEST_ASSERT(data != NULL, "Data should not be NULL");
  TEST_ASSERT_PTR_EQ(data[0], value1, "Data[0] should match first element");
  TEST_ASSERT_PTR_EQ(data[1], value2, "Data[1] should match second element");
  TEST_ASSERT_PTR_EQ(data[2], value3, "Data[2] should match third element");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test pop_back functionality
static void testPopBack(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  void *value1 = (void *)0xAAAA;
  void *value2 = (void *)0xBBBB;

  void **retrieved;
#ifndef NDEBUG
  // Popping an empty vector is a precondition violation.
  TEST_ASSERT_ABORTS(VoidVector_popBack(&vector), "Pop from an empty vector should assert");
#endif

  // Add elements and test pop
  VoidVector_pushBack(&vector, value1);
  VoidVector_pushBack(&vector, value2);
  TEST_ASSERT(vector.size == 2, "Size should be 2");

  TEST_ASSERT((retrieved = VoidVector_popBack(&vector)) != NULL, "Pop should succeed");
  TEST_ASSERT_PTR_EQ(*retrieved, value2, "Popped value should be last element");
  TEST_ASSERT(vector.size == 1, "Size should be 1 after pop");

  TEST_ASSERT((retrieved = VoidVector_popBack(&vector)) != NULL, "Second pop should succeed");
  TEST_ASSERT_PTR_EQ(*retrieved, value1, "Popped value should be first element");
  TEST_ASSERT(vector.size == 0, "Size should be 0 after second pop");
  TEST_ASSERT(vector.size == 0, "Vector should be empty");

  // Test pop without retrieving value
  VoidVector_pushBack(&vector, value1);
  TEST_ASSERT(VoidVector_popBack(&vector) != NULL, "Pop without retrieve should succeed");
  TEST_ASSERT(vector.size == 0, "Vector should be empty");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test capacity management: reserve and resize
static void testCapacityManagement(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  size_t initialCapacity = vector.capacity;

  // Test reserve
  VoidVector_reserve(&vector, initialCapacity * 2);
  TEST_ASSERT(vector.capacity >= initialCapacity * 2, "Capacity should be increased");
  TEST_ASSERT(vector.size == 0, "Size should remain 0");

  // Test resize to grow
  void *fillValue = (void *)0xFEED;
  VoidVector_resize(&vector, 5, fillValue);
  TEST_ASSERT(vector.size == 5, "Size should be 5");

  // Check that new elements are filled with fillValue
  for (size_t i = 0; i < 5; i++) {
    void *retrieved = *VoidVector_at(&vector, i);
    TEST_ASSERT_PTR_EQ(retrieved, fillValue, "Element should be fill value");
  }

  // Test resize to shrink
  VoidVector_resize(&vector, 2, NULL);
  TEST_ASSERT(vector.size == 2, "Size should be 2");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test shrinkToFit, including on an empty vector (which frees the storage).
static void testShrinkToFit(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  VoidVector_pushBack(&vector, (void *)0x1);
  VoidVector_pushBack(&vector, (void *)0x2);
  VoidVector_reserve(&vector, 64);
  VoidVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.capacity == 2, "Capacity should equal size after shrinkToFit");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 1), (void *)0x2, "Elements should be preserved");

  VoidVector_clear(&vector);
  VoidVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.capacity == 0, "Capacity should be 0 after shrinking an empty vector");
  TEST_ASSERT(vector.data == NULL, "Shrinking an empty vector should free the storage");

  // The vector must remain usable.
  VoidVector_pushBack(&vector, (void *)0x3);
  TEST_ASSERT(vector.size == 1, "Size should be 1");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 0), (void *)0x3, "Element should be stored");

  VoidVector_done(&vector);

  // A vector that never had storage stays without storage.
  VoidVector_initCapacity(&vector, 0);
  VoidVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.data == NULL && vector.capacity == 0, "Empty vector should have no storage");
  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test clear functionality
static void testClear(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  // Add some elements
  VoidVector_pushBack(&vector, (void *)0x1);
  VoidVector_pushBack(&vector, (void *)0x2);
  VoidVector_pushBack(&vector, (void *)0x3);

  size_t capacityBeforeClear = vector.capacity;

  VoidVector_clear(&vector);

  TEST_ASSERT(vector.size == 0, "Size should be 0 after clear");
  TEST_ASSERT(vector.size == 0, "Vector should be empty after clear");
  TEST_ASSERT(vector.capacity == capacityBeforeClear, "Capacity should be preserved");

  // Should be able to add elements after clear
  VoidVector_pushBack(&vector, (void *)0x999);
  TEST_ASSERT(vector.size == 1, "Size should be 1");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test insert functionality
static void testInsert(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  void *value1 = (void *)0x1111;
  void *value2 = (void *)0x2222;
  void *value3 = (void *)0x3333;

  // Test insert at beginning of empty vector
  VoidVector_insert(&vector, 0, value1);
  TEST_ASSERT(vector.size == 1, "Size should be 1");

  void *retrieved = *VoidVector_at(&vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element should match");

  // Test insert at end
  VoidVector_insert(&vector, 1, value2);
  TEST_ASSERT(vector.size == 2, "Size should be 2");

  // Test insert in middle
  VoidVector_insert(&vector, 1, value3);
  TEST_ASSERT(vector.size == 3, "Size should be 3");

  // Check order: value1, value3, value2
  retrieved = *VoidVector_at(&vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element 0 should be value1");
  retrieved = *VoidVector_at(&vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Element 1 should be value3");
  retrieved = *VoidVector_at(&vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value2, "Element 2 should be value2");

  // Note: Invalid insert indices now cause assertion failures rather than returning false

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test insert into a full vector, which must grow the storage and keep the elements in order.
static void testInsertGrows(void) {
  VoidVector vector;
  VoidVector_initCapacity(&vector, 3);
  VoidVector_pushBack(&vector, (void *)0x1);
  VoidVector_pushBack(&vector, (void *)0x2);
  VoidVector_pushBack(&vector, (void *)0x3);
  TEST_ASSERT(vector.size == vector.capacity, "Vector should be full");

  VoidVector_insert(&vector, 1, (void *)0x9);
  TEST_ASSERT(vector.size == 4, "Size should be 4");
  TEST_ASSERT(vector.capacity >= 4, "Capacity should have grown");
  void *expected[] = {(void *)0x1, (void *)0x9, (void *)0x2, (void *)0x3};
  for (size_t i = 0; i < 4; ++i)
    TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, i), expected[i], "Element should match");

  // Inserting an element read from the vector itself is safe even when it grows.
  VoidVector_shrinkToFit(&vector);
  VoidVector_insert(&vector, 0, *VoidVector_back(&vector));
  TEST_ASSERT(vector.size == 5, "Size should be 5");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 0), (void *)0x3, "Inserted copy should match");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 4), (void *)0x3, "Last element should be kept");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test erase functionality
static void testErase(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  void *value1 = (void *)0xAAAA;
  void *value2 = (void *)0xBBBB;
  void *value3 = (void *)0xCCCC;
  void *value4 = (void *)0xDDDD;

  // Add elements
  VoidVector_pushBack(&vector, value1);
  VoidVector_pushBack(&vector, value2);
  VoidVector_pushBack(&vector, value3);
  VoidVector_pushBack(&vector, value4);

  // Test erase from middle
  void *erased;
  TEST_ASSERT(VoidVector_erase(&vector, 1, &erased), "Erase should succeed");
  TEST_ASSERT_PTR_EQ(erased, value2, "Erased value should match");
  TEST_ASSERT(vector.size == 3, "Size should be 3");

  // Check remaining elements: value1, value3, value4
  void *retrieved = *VoidVector_at(&vector, 0);
  TEST_ASSERT_PTR_EQ(retrieved, value1, "Element 0 should be value1");
  retrieved = *VoidVector_at(&vector, 1);
  TEST_ASSERT_PTR_EQ(retrieved, value3, "Element 1 should be value3");
  retrieved = *VoidVector_at(&vector, 2);
  TEST_ASSERT_PTR_EQ(retrieved, value4, "Element 2 should be value4");

  // Test erase without retrieving value
  TEST_ASSERT(VoidVector_erase(&vector, 0, NULL), "Erase without retrieve should succeed");
  TEST_ASSERT(vector.size == 2, "Size should be 2");

  // Test invalid erase
  TEST_ASSERT(!VoidVector_erase(&vector, 5, &erased), "Erase at invalid index should fail");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test erase whose output points into the vector itself.
static void testEraseIntoSelf(void) {
  VoidVector vector;
  VoidVector_init(&vector);
  VoidVector_pushBack(&vector, (void *)0xA);
  VoidVector_pushBack(&vector, (void *)0xB);
  VoidVector_pushBack(&vector, (void *)0xC);

  // Erase A into the last slot: C must be shifted down before A is stored there, giving [B, C]
  // with A left in the slot past the end (storing first gave [B, A]).
  TEST_ASSERT(VoidVector_erase(&vector, 0, &vector.data[2]), "Erase should succeed");
  TEST_ASSERT(vector.size == 2, "Size should be 2");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 0), (void *)0xB, "Element 0 should be B");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 1), (void *)0xC, "Element 1 should be C");
  TEST_ASSERT_PTR_EQ(vector.data[2], (void *)0xA, "The removed element should be stored");

  // Erase B into the first slot: the shift gives [C], then B is stored over it.
  TEST_ASSERT(VoidVector_erase(&vector, 0, VoidVector_front(&vector)), "Erase should succeed");
  TEST_ASSERT(vector.size == 1, "Size should be 1");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&vector, 0), (void *)0xB, "Output should get the element");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test erase range functionality
static void testEraseRange(void) {
  VoidVector vector;
  VoidVector_init(&vector);

  // Add elements 0-9
  for (int i = 0; i < 10; i++) {
    VoidVector_pushBack(&vector, (void *)(uintptr_t)i);
  }

  // Test erase range [2, 5) - should remove elements 2, 3, 4
  TEST_ASSERT(VoidVector_eraseRange(&vector, 2, 5), "Erase range should succeed");
  TEST_ASSERT(vector.size == 7, "Size should be 7");

  // Check remaining elements: 0, 1, 5, 6, 7, 8, 9
  int expectedValues[] = {0, 1, 5, 6, 7, 8, 9};
  for (size_t i = 0; i < 7; i++) {
    void *retrieved = *VoidVector_at(&vector, i);
    TEST_ASSERT_PTR_EQ(
        retrieved, (void *)(uintptr_t)expectedValues[i], "Element should match expected");
  }

  // Test empty range
  size_t sizeBefore = vector.size;
  TEST_ASSERT(VoidVector_eraseRange(&vector, 3, 3), "Empty range should succeed");
  TEST_ASSERT(vector.size == sizeBefore, "Size should be unchanged");

  // Test invalid ranges
  TEST_ASSERT(!VoidVector_eraseRange(&vector, 5, 3), "Invalid range should fail");
  TEST_ASSERT(!VoidVector_eraseRange(&vector, 0, 10), "Range beyond size should fail");

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test moveInit (uninitialized destination) and move (initialized destination).
static void testMove(void) {
  VoidVector src;
  VoidVector_init(&src);
  VoidVector_pushBack(&src, (void *)0x1);
  VoidVector_pushBack(&src, (void *)0x2);
  void **srcData = src.data;

  VoidVector dest;
  VoidVector_moveInit(&dest, &src);
  TEST_ASSERT_PTR_EQ(dest.data, srcData, "moveInit should take over the storage");
  TEST_ASSERT(dest.size == 2, "moveInit should take over the size");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&dest, 1), (void *)0x2, "Elements should be preserved");
  TEST_ASSERT(src.data == NULL && src.size == 0 && src.capacity == 0, "src should be empty");

  // src is still usable: refill it and move it into the already initialized dest.
  VoidVector_pushBack(&src, (void *)0x3);
  srcData = src.data;
  VoidVector_move(&dest, &src);
  TEST_ASSERT_PTR_EQ(dest.data, srcData, "move should take over the storage");
  TEST_ASSERT(dest.size == 1, "move should replace the old contents");
  TEST_ASSERT_PTR_EQ(*VoidVector_at(&dest, 0), (void *)0x3, "Element should be preserved");
  TEST_ASSERT(src.data == NULL && src.size == 0 && src.capacity == 0, "src should be empty");

  VoidVector_done(&src);
  VoidVector_done(&dest);
  // A second done is harmless.
  VoidVector_done(&dest);
  TEST_ASSERT(dest.data == NULL && dest.size == 0 && dest.capacity == 0, "done should reset");
  TEST_PASS();
}

/// Test vector growth beyond initial capacity
static void testGrowth(void) {
  VoidVector vector;
  VoidVector_initCapacity(&vector, 2);

  size_t initialCapacity = vector.capacity;
  TEST_ASSERT(initialCapacity == 2, "Initial capacity should be 2");

  // Add elements to trigger growth
  for (int i = 0; i < 10; i++) {
    VoidVector_pushBack(&vector, (void *)(uintptr_t)i);
  }

  TEST_ASSERT(vector.size == 10, "Size should be 10");
  TEST_ASSERT(vector.capacity > initialCapacity, "Capacity should have grown");

  // Verify all elements are preserved
  for (int i = 0; i < 10; i++) {
    void *retrieved = *VoidVector_at(&vector, i);
    TEST_ASSERT_PTR_EQ(retrieved, (void *)(uintptr_t)i, "Element should match");
  }

  VoidVector_done(&vector);
  TEST_PASS();
}

/// Test that capacities whose size in bytes overflows abort instead of allocating a wrapped-around
/// size. Nothing is allocated before the check, so this is safe to run.
static void testCapacityOverflow(void) {
  TEST_ASSERT_ABORTS(
      {
        VoidVector v;
        VoidVector_initCapacity(&v, SIZE_MAX / sizeof(void *) + 1);
      },
      "initCapacity should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      {
        VoidVector v;
        VoidVector_init(&v);
        VoidVector_reserve(&v, SIZE_MAX / sizeof(void *) + 1);
      },
      "reserve should abort when the size overflows");
  TEST_PASS();
}

int test_void_vector_main(void) {
  testVectorCreation();
  testPushBackAndAccess();
  testFrontBackData();
  testPopBack();
  testCapacityManagement();
  testShrinkToFit();
  testClear();
  testInsert();
  testInsertGrows();
  testErase();
  testEraseIntoSelf();
  testEraseRange();
  testMove();
  testGrowth();

  testCapacityOverflow();
  return 0;
}
