/// \file test_small_vector.c
/// Tests for the SmallVector template implementation

#include "test_common.h"

#include "StringRefVector.h"
#include "small_vector.templ.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Test basic initialization and properties
static void testInit(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  TEST_ASSERT(vec.size == 0, "Initial size should be 0");
  TEST_ASSERT(vec.capacity == 4, "Initial capacity should match inline capacity");
  TEST_ASSERT(vec.inlineCapacity == 4, "Inline capacity should be 4");
  TEST_ASSERT(vec.data == inlineStorage, "Should use inline storage initially");
  TEST_ASSERT(vec.inlineStorage == inlineStorage, "Inline storage pointer should be set");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test initCapacity, which uses no inline storage. The vector is first filled with garbage:
/// initCapacity used to allocate based on the not-yet-assigned capacity field.
static void testInitCapacity(void) {
  SmallVectorTempl vec;
  memset(&vec, 0xA5, sizeof(vec));
  SmallVectorTempl_initCapacity(&vec, 16);

  TEST_ASSERT(vec.size == 0, "Initial size should be 0");
  TEST_ASSERT(vec.capacity == 16, "Capacity should be the requested one");
  TEST_ASSERT(vec.inlineStorage == NULL, "There should be no inline storage");
  TEST_ASSERT(vec.inlineCapacity == 0, "Inline capacity should be 0");
  TEST_ASSERT(vec.data != NULL, "Data should be allocated");

  // Fill the whole requested capacity without growing.
  void **data = vec.data;
  for (int i = 0; i < 16; ++i)
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)(i + 1));
  TEST_ASSERT(vec.data == data, "Filling the initial capacity should not reallocate");
  for (int i = 0; i < 16; ++i)
    TEST_ASSERT_PTR_EQ((void *)(intptr_t)(i + 1), *SmallVectorTempl_at(&vec, i), "Element");

  SmallVectorTempl_done(&vec);
  TEST_ASSERT(vec.data == NULL && vec.size == 0 && vec.capacity == 0, "done should reset");
  // A second done is harmless.
  SmallVectorTempl_done(&vec);

  // The default init allocates a default capacity.
  SmallVectorTempl_init(&vec);
  TEST_ASSERT(vec.capacity == 8, "Default capacity should be 8");
  TEST_ASSERT(vec.data != NULL, "Data should be allocated");
  for (int i = 0; i < 20; ++i)
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)i);
  TEST_ASSERT(vec.size == 20, "Size should be 20");
  TEST_ASSERT_PTR_EQ((void *)(intptr_t)19, *SmallVectorTempl_back(&vec), "Last element");
  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test a vector without inline storage and with zero capacity (data is NULL): growing, shrinking
/// and moving it must not pass NULL to memcpy.
static void testZeroCapacityNoInline(void) {
  SmallVectorTempl vec;
  SmallVectorTempl_initCapacity(&vec, 0);
  TEST_ASSERT(vec.data == NULL && vec.capacity == 0, "Nothing should be allocated");

  SmallVectorTempl_pushBack(&vec, (void *)0x1);
  SmallVectorTempl_pushBack(&vec, (void *)0x2);
  TEST_ASSERT(vec.size == 2, "Size should be 2");
  TEST_ASSERT_PTR_EQ((void *)0x2, *SmallVectorTempl_at(&vec, 1), "Element should match");

  // Shrinking an empty heap vector without inline storage frees the block.
  SmallVectorTempl_clear(&vec);
  SmallVectorTempl_shrinkToFit(&vec);
  TEST_ASSERT(vec.data == NULL && vec.capacity == 0, "Shrinking an empty vector frees it");

  // Moving between vectors without inline storage.
  SmallVectorTempl dest;
  SmallVectorTempl_initCapacity(&dest, 0);
  SmallVectorTempl_move(&dest, &vec);
  TEST_ASSERT(dest.data == NULL && dest.size == 0, "Moving an empty vector keeps dest empty");

  SmallVectorTempl_pushBack(&vec, (void *)0x3);
  void **heap = vec.data;
  SmallVectorTempl_move(&dest, &vec);
  TEST_ASSERT(dest.data == heap, "dest should take over the heap block");
  TEST_ASSERT(dest.size == 1 && dest.capacity == 1, "dest should take size and capacity");
  TEST_ASSERT(vec.data == NULL && vec.size == 0 && vec.capacity == 0, "src should be empty");

  SmallVectorTempl_done(&dest);
  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test pushBack with inline storage
static void testPushBackInline(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  // Add elements within inline capacity
  void *elem1 = (void *)0x1234;
  void *elem2 = (void *)0x5678;
  void *elem3 = (void *)0x9ABC;
  void *elem4 = (void *)0xDEF0;

  SmallVectorTempl_pushBack(&vec, elem1);
  TEST_ASSERT(vec.size == 1, "Size should be 1 after first push");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 0), "First element should match");

  SmallVectorTempl_pushBack(&vec, elem2);
  SmallVectorTempl_pushBack(&vec, elem3);
  SmallVectorTempl_pushBack(&vec, elem4);

  TEST_ASSERT(vec.size == 4, "Size should be 4");
  TEST_ASSERT(vec.capacity == 4, "Capacity should still be 4");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage at capacity");

  // Verify all elements
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 0), "Element 0 should match");
  TEST_ASSERT_PTR_EQ(elem2, *SmallVectorTempl_at(&vec, 1), "Element 1 should match");
  TEST_ASSERT_PTR_EQ(elem3, *SmallVectorTempl_at(&vec, 2), "Element 2 should match");
  TEST_ASSERT_PTR_EQ(elem4, *SmallVectorTempl_at(&vec, 3), "Element 3 should match");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test transition from inline to heap storage
static void testTransitionToHeap(void) {
  SmallVectorTempl vec;
  void *inlineStorage[2];

  SmallVectorTempl_initInline(&vec, inlineStorage, 2);

  void *elem1 = (void *)0x1111;
  void *elem2 = (void *)0x2222;
  void *elem3 = (void *)0x3333;

  // Fill inline storage
  SmallVectorTempl_pushBack(&vec, elem1);
  SmallVectorTempl_pushBack(&vec, elem2);
  TEST_ASSERT(vec.data == inlineStorage, "Should use inline storage");

  // This should trigger transition to heap
  SmallVectorTempl_pushBack(&vec, elem3);
  TEST_ASSERT(vec.size == 3, "Size should be 3");
  TEST_ASSERT(vec.capacity > 2, "Capacity should have grown");
  TEST_ASSERT(vec.data != inlineStorage, "Should have transitioned to heap storage");

  // Verify all elements were copied correctly
  TEST_ASSERT_PTR_EQ(
      elem1, *SmallVectorTempl_at(&vec, 0), "Element 0 should match after transition");
  TEST_ASSERT_PTR_EQ(
      elem2, *SmallVectorTempl_at(&vec, 1), "Element 1 should match after transition");
  TEST_ASSERT_PTR_EQ(
      elem3, *SmallVectorTempl_at(&vec, 2), "Element 2 should match after transition");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test front and back accessors
static void testFrontBack(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  void *elem1 = (void *)0xAAAA;
  void *elem2 = (void *)0xBBBB;
  void *elem3 = (void *)0xCCCC;

  SmallVectorTempl_pushBack(&vec, elem1);
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_front(&vec), "Front should be first element");
  TEST_ASSERT_PTR_EQ(
      elem1, *SmallVectorTempl_back(&vec), "Back should be first element when size=1");

  SmallVectorTempl_pushBack(&vec, elem2);
  SmallVectorTempl_pushBack(&vec, elem3);

  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_front(&vec), "Front should still be first element");
  TEST_ASSERT_PTR_EQ(elem3, *SmallVectorTempl_back(&vec), "Back should be last element");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test popBack operation
static void testPopBack(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  void **result;
#ifndef NDEBUG
  // Popping an empty vector is a precondition violation.
  TEST_ASSERT_ABORTS(SmallVectorTempl_popBack(&vec), "Pop from an empty vector should assert");
#endif

  // Add elements and pop them
  void *elem1 = (void *)0x1001;
  void *elem2 = (void *)0x2002;
  void *elem3 = (void *)0x3003;

  SmallVectorTempl_pushBack(&vec, elem1);
  SmallVectorTempl_pushBack(&vec, elem2);
  SmallVectorTempl_pushBack(&vec, elem3);

  result = SmallVectorTempl_popBack(&vec);
  TEST_ASSERT(result != NULL, "Pop should succeed");
  TEST_ASSERT_PTR_EQ(elem3, *result, "Popped element should be the last one");
  TEST_ASSERT(vec.size == 2, "Size should decrease after pop");

  result = SmallVectorTempl_popBack(&vec);
  TEST_ASSERT_PTR_EQ(elem2, *result, "Second pop should return second element");

  result = SmallVectorTempl_popBack(&vec);
  TEST_ASSERT_PTR_EQ(elem1, *result, "Third pop should return first element");

  TEST_ASSERT(vec.size == 0, "Size should be 0 after popping all elements");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test reserve functionality
static void testReserve(void) {
  SmallVectorTempl vec;
  void *inlineStorage[2];

  SmallVectorTempl_initInline(&vec, inlineStorage, 2);

  // Reserve within inline capacity
  SmallVectorTempl_reserve(&vec, 2);
  TEST_ASSERT(vec.capacity == 2, "Capacity should remain at inline capacity");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");

  // Reserve beyond inline capacity
  SmallVectorTempl_reserve(&vec, 10);
  TEST_ASSERT(vec.capacity >= 10, "Capacity should be at least 10");
  TEST_ASSERT(vec.data != inlineStorage, "Should have transitioned to heap storage");
  TEST_ASSERT(vec.size == 0, "Size should remain 0 after reserve");

  // Add elements and verify they work after reserve
  void *elem = (void *)0xFEED;
  SmallVectorTempl_pushBack(&vec, elem);
  TEST_ASSERT_PTR_EQ(
      elem, *SmallVectorTempl_at(&vec, 0), "Element should be accessible after reserve");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test resize functionality
static void testResize(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  void *fillValue = (void *)0xF111;

  // Resize to grow within inline capacity
  SmallVectorTempl_resize(&vec, 3, fillValue);
  TEST_ASSERT(vec.size == 3, "Size should be 3");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");

  // Check all elements are fillValue
  for (size_t i = 0; i < 3; ++i) {
    TEST_ASSERT_PTR_EQ(fillValue, *SmallVectorTempl_at(&vec, i), "Element should be fillValue");
  }

  // Resize to shrink
  SmallVectorTempl_resize(&vec, 1, NULL);
  TEST_ASSERT(vec.size == 1, "Size should be 1 after shrinking");
  TEST_ASSERT_PTR_EQ(fillValue, *SmallVectorTempl_at(&vec, 0), "First element should remain");

  // Resize to grow beyond inline capacity
  void *newFillValue = (void *)0xF222;
  SmallVectorTempl_resize(&vec, 10, newFillValue);
  TEST_ASSERT(vec.size == 10, "Size should be 10");
  TEST_ASSERT(vec.capacity >= 10, "Capacity should be at least 10");
  TEST_ASSERT(vec.data != inlineStorage, "Should have transitioned to heap storage");

  // Check original element is preserved and new elements are newFillValue
  TEST_ASSERT_PTR_EQ(
      fillValue, *SmallVectorTempl_at(&vec, 0), "Original element should be preserved");
  for (size_t i = 1; i < 10; ++i) {
    TEST_ASSERT_PTR_EQ(
        newFillValue, *SmallVectorTempl_at(&vec, i), "New elements should be newFillValue");
  }

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test shrinkToFit functionality
static void testShrinkToFit(void) {
  SmallVectorTempl vec;
  void *inlineStorage[2];

  SmallVectorTempl_initInline(&vec, inlineStorage, 2);

  // Test 1: shrinkToFit on inline storage (should do nothing)
  void *elem1 = (void *)0x1234;
  SmallVectorTempl_pushBack(&vec, elem1);
  SmallVectorTempl_shrinkToFit(&vec);
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");
  TEST_ASSERT(vec.capacity == 2, "Capacity should remain at inline capacity");

  // Test 2: Grow beyond inline, then shrink back to inline
  SmallVectorTempl_reserve(&vec, 10);
  TEST_ASSERT(vec.data != inlineStorage, "Should have transitioned to heap");

  SmallVectorTempl_shrinkToFit(&vec);
  TEST_ASSERT(vec.data == inlineStorage, "Should have moved back to inline storage");
  TEST_ASSERT(vec.capacity == 2, "Capacity should be back to inline capacity");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 0), "Element should be preserved");

  // Test 3: Grow beyond inline with more elements than inline capacity
  void *elem2 = (void *)0x5678;
  void *elem3 = (void *)0x9ABC;
  SmallVectorTempl_pushBack(&vec, elem2);
  SmallVectorTempl_pushBack(&vec, elem3);

  SmallVectorTempl_reserve(&vec, 20);
  TEST_ASSERT(vec.capacity >= 20, "Should have large capacity");

  SmallVectorTempl_shrinkToFit(&vec);
  TEST_ASSERT(vec.data != inlineStorage, "Should still use heap (too many elements for inline)");
  TEST_ASSERT(vec.capacity == vec.size, "Capacity should match size");
  TEST_ASSERT(vec.size == 3, "Size should be preserved");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test clear functionality
static void testClear(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  // Add elements
  for (int i = 0; i < 4; ++i) {
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)i);
  }

  TEST_ASSERT(vec.size == 4, "Size should be 4");

  SmallVectorTempl_clear(&vec);
  TEST_ASSERT(vec.size == 0, "Size should be 0 after clear");
  TEST_ASSERT(vec.capacity == 4, "Capacity should remain unchanged");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test insert functionality
static void testInsert(void) {
  SmallVectorTempl vec;
  void *inlineStorage[8];

  SmallVectorTempl_initInline(&vec, inlineStorage, 8);

  void *elem1 = (void *)0x1111;
  void *elem2 = (void *)0x2222;
  void *elem3 = (void *)0x3333;
  void *elem4 = (void *)0x4444;

  // Insert at beginning (empty vector)
  SmallVectorTempl_insert(&vec, 0, elem1);
  TEST_ASSERT(vec.size == 1, "Size should be 1");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 0), "First element should match");

  // Insert at end
  SmallVectorTempl_insert(&vec, 1, elem3);
  TEST_ASSERT(vec.size == 2, "Size should be 2");
  TEST_ASSERT_PTR_EQ(elem3, *SmallVectorTempl_at(&vec, 1), "Last element should match");

  // Insert in middle
  SmallVectorTempl_insert(&vec, 1, elem2);
  TEST_ASSERT(vec.size == 3, "Size should be 3");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 0), "First element should still be elem1");
  TEST_ASSERT_PTR_EQ(elem2, *SmallVectorTempl_at(&vec, 1), "Middle element should be elem2");
  TEST_ASSERT_PTR_EQ(elem3, *SmallVectorTempl_at(&vec, 2), "Last element should be elem3");

  // Insert at beginning (non-empty)
  SmallVectorTempl_insert(&vec, 0, elem4);
  TEST_ASSERT(vec.size == 4, "Size should be 4");
  TEST_ASSERT_PTR_EQ(elem4, *SmallVectorTempl_at(&vec, 0), "First element should be elem4");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&vec, 1), "Second element should be elem1");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test insert into a full inline vector, which must move the elements to the heap in order.
static void testInsertToHeap(void) {
  SmallVectorTempl vec;
  void *inlineStorage[3];
  SmallVectorTempl_initInline(&vec, inlineStorage, 3);
  SmallVectorTempl_pushBack(&vec, (void *)0x1);
  SmallVectorTempl_pushBack(&vec, (void *)0x2);
  SmallVectorTempl_pushBack(&vec, (void *)0x3);
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");

  // Insert an element read from the vector itself, in the middle.
  SmallVectorTempl_insert(&vec, 1, *SmallVectorTempl_back(&vec));
  TEST_ASSERT(vec.data != inlineStorage, "Should have moved to the heap");
  TEST_ASSERT(vec.size == 4, "Size should be 4");
  void *expected[] = {(void *)0x1, (void *)0x3, (void *)0x2, (void *)0x3};
  for (size_t i = 0; i < 4; ++i)
    TEST_ASSERT_PTR_EQ(expected[i], *SmallVectorTempl_at(&vec, i), "Element should match");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test erase functionality
static void testErase(void) {
  SmallVectorTempl vec;
  void *inlineStorage[8];

  SmallVectorTempl_initInline(&vec, inlineStorage, 8);

  // Test erase on empty vector
  void *removedValue;
  bool result = SmallVectorTempl_erase(&vec, 0, &removedValue);
  TEST_ASSERT(!result, "Erase on empty vector should fail");

  // Add elements
  void *elems[5];
  for (int i = 0; i < 5; ++i) {
    elems[i] = (void *)(intptr_t)(0x1000 + i);
    SmallVectorTempl_pushBack(&vec, elems[i]);
  }

  // Erase from middle
  result = SmallVectorTempl_erase(&vec, 2, &removedValue);
  TEST_ASSERT(result, "Erase should succeed");
  TEST_ASSERT_PTR_EQ(elems[2], removedValue, "Removed value should match");
  TEST_ASSERT(vec.size == 4, "Size should be 4");
  TEST_ASSERT_PTR_EQ(elems[3], *SmallVectorTempl_at(&vec, 2), "Element should have shifted");

  // Erase from beginning
  result = SmallVectorTempl_erase(&vec, 0, NULL);
  TEST_ASSERT(result, "Erase from beginning should succeed");
  TEST_ASSERT(vec.size == 3, "Size should be 3");
  TEST_ASSERT_PTR_EQ(
      elems[1], *SmallVectorTempl_at(&vec, 0), "First element should be original second");

  // Erase from end
  result = SmallVectorTempl_erase(&vec, 2, &removedValue);
  TEST_ASSERT(result, "Erase from end should succeed");
  TEST_ASSERT_PTR_EQ(elems[4], removedValue, "Removed value should be last element");
  TEST_ASSERT(vec.size == 2, "Size should be 2");

  // Test invalid index
  result = SmallVectorTempl_erase(&vec, 5, NULL);
  TEST_ASSERT(!result, "Erase with invalid index should fail");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test erase whose output points into the vector itself.
static void testEraseIntoSelf(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];
  SmallVectorTempl_initInline(&vec, inlineStorage, 4);
  SmallVectorTempl_pushBack(&vec, (void *)0xA);
  SmallVectorTempl_pushBack(&vec, (void *)0xB);
  SmallVectorTempl_pushBack(&vec, (void *)0xC);

  // Erase A into the last slot: C must be shifted down before A is stored there, giving [B, C]
  // with A left in the slot past the end (storing first gave [B, A]).
  TEST_ASSERT(SmallVectorTempl_erase(&vec, 0, &vec.data[2]), "Erase should succeed");
  TEST_ASSERT(vec.size == 2, "Size should be 2");
  TEST_ASSERT_PTR_EQ((void *)0xB, *SmallVectorTempl_at(&vec, 0), "Element 0 should be B");
  TEST_ASSERT_PTR_EQ((void *)0xC, *SmallVectorTempl_at(&vec, 1), "Element 1 should be C");
  TEST_ASSERT_PTR_EQ((void *)0xA, vec.data[2], "The removed element should be stored");

  // Erase B into the first slot: the shift gives [C, D], then B is stored over C (storing first
  // gave [C, D]).
  SmallVectorTempl_pushBack(&vec, (void *)0xD);
  TEST_ASSERT(SmallVectorTempl_erase(&vec, 0, &vec.data[0]), "Erase should succeed");
  TEST_ASSERT(vec.size == 2, "Size should be 2");
  TEST_ASSERT_PTR_EQ((void *)0xB, *SmallVectorTempl_at(&vec, 0), "Output should get the element");
  TEST_ASSERT_PTR_EQ((void *)0xD, *SmallVectorTempl_at(&vec, 1), "Element 1 should be D");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test eraseRange functionality
static void testEraseRange(void) {
  SmallVectorTempl vec;
  void *inlineStorage[10];

  SmallVectorTempl_initInline(&vec, inlineStorage, 10);

  // Test eraseRange on empty vector
  bool result = SmallVectorTempl_eraseRange(&vec, 0, 0);
  TEST_ASSERT(result, "Empty range on empty vector should succeed");

  // Add elements
  for (int i = 0; i < 8; ++i) {
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)(i + 1));
  }

  // Test empty range
  result = SmallVectorTempl_eraseRange(&vec, 3, 3);
  TEST_ASSERT(result, "Empty range should succeed");
  TEST_ASSERT(vec.size == 8, "Size should remain unchanged");

  // Erase range from middle [2, 5)
  result = SmallVectorTempl_eraseRange(&vec, 2, 5);
  TEST_ASSERT(result, "EraseRange should succeed");
  TEST_ASSERT(vec.size == 5, "Size should be 5 (removed 3 elements)");

  // Check remaining elements: 1, 2, 6, 7, 8
  TEST_ASSERT_INT_EQ(1, (int)(intptr_t)*SmallVectorTempl_at(&vec, 0), "Element 0");
  TEST_ASSERT_INT_EQ(2, (int)(intptr_t)*SmallVectorTempl_at(&vec, 1), "Element 1");
  TEST_ASSERT_INT_EQ(6, (int)(intptr_t)*SmallVectorTempl_at(&vec, 2), "Element 2");
  TEST_ASSERT_INT_EQ(7, (int)(intptr_t)*SmallVectorTempl_at(&vec, 3), "Element 3");
  TEST_ASSERT_INT_EQ(8, (int)(intptr_t)*SmallVectorTempl_at(&vec, 4), "Element 4");

  // Erase range at end
  result = SmallVectorTempl_eraseRange(&vec, 3, 5);
  TEST_ASSERT(result, "EraseRange at end should succeed");
  TEST_ASSERT(vec.size == 3, "Size should be 3");

  // Test invalid ranges
  result = SmallVectorTempl_eraseRange(&vec, 2, 1);
  TEST_ASSERT(!result, "Invalid range (first > last) should fail");

  result = SmallVectorTempl_eraseRange(&vec, 0, 10);
  TEST_ASSERT(!result, "Range beyond size should fail");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test move() into an empty inline destination, from an inline and from a heap source.
/// Test that moving into a vector without inline storage takes over the heap block of the source,
/// even an empty one, like VoidVector_move().
static void testMoveEmptyHeap(void) {
  SmallVectorTempl src, dest;
  SmallVectorTempl_init(&src);
  SmallVectorTempl_initCapacity(&dest, 0);
  void **block = src.data;
  SmallVectorTempl_move(&dest, &src);
  TEST_ASSERT(dest.data == block && dest.capacity == 8, "dest should take over the heap block");
  TEST_ASSERT(src.data == NULL && src.capacity == 0, "src should have no storage");

  // A source using its inline storage is copied to the heap; an empty one gives no storage.
  void *srcInline[2];
  SmallVectorTempl inl;
  SmallVectorTempl_initInline(&inl, srcInline, 2);
  SmallVectorTempl_move(&dest, &inl);
  TEST_ASSERT(dest.data == NULL && dest.size == 0, "dest should have no storage");
  SmallVectorTempl_pushBack(&inl, (void *)0x1001);
  SmallVectorTempl_pushBack(&inl, (void *)0x2002);
  SmallVectorTempl_move(&dest, &inl);
  TEST_ASSERT(dest.size == 2 && dest.data != srcInline, "dest should get a heap copy");
  TEST_ASSERT(dest.data[0] == (void *)0x1001 && dest.data[1] == (void *)0x2002, "Wrong elements");
  TEST_ASSERT(inl.size == 0 && inl.data == srcInline, "src should be empty and inline");
  SmallVectorTempl_done(&dest);
  TEST_PASS();
}

static void testMove(void) {
  SmallVectorTempl src;
  void *srcInlineStorage[3];

  SmallVectorTempl_initInline(&src, srcInlineStorage, 3);

  // Test 1: Move with inline storage
  void *elem1 = (void *)0xABCD;
  void *elem2 = (void *)0xDCBA;
  SmallVectorTempl_pushBack(&src, elem1);
  SmallVectorTempl_pushBack(&src, elem2);

  SmallVectorTempl dest1;
  void *destInlineStorage1[3];

  SmallVectorTempl_initInline(&dest1, destInlineStorage1, 3);
  SmallVectorTempl_move(&dest1, &src);

  // Check destination
  TEST_ASSERT(dest1.size == 2, "Dest size should be 2");
  TEST_ASSERT(dest1.capacity == 3, "Dest capacity should be 3");
  TEST_ASSERT(dest1.inlineCapacity == 3, "Dest inline capacity should be 3");
  TEST_ASSERT(dest1.data == destInlineStorage1, "Dest should use its own inline storage");
  TEST_ASSERT(dest1.inlineStorage == destInlineStorage1, "Dest inline storage should be set");
  TEST_ASSERT_PTR_EQ(elem1, *SmallVectorTempl_at(&dest1, 0), "First element should match");
  TEST_ASSERT_PTR_EQ(elem2, *SmallVectorTempl_at(&dest1, 1), "Second element should match");

  // Check source is empty
  TEST_ASSERT(src.size == 0, "Source size should be 0");
  TEST_ASSERT(src.data == srcInlineStorage, "Source should use inline storage");
  TEST_ASSERT(src.capacity == 3, "Source capacity should be inline capacity");

  SmallVectorTempl_done(&dest1);

  // Test 2: Move with heap storage
  // Force transition to heap
  SmallVectorTempl_pushBack(&src, elem1);
  SmallVectorTempl_pushBack(&src, elem2);
  void *elem3 = (void *)0x3333;
  void *elem4 = (void *)0x4444;
  SmallVectorTempl_pushBack(&src, elem3);
  SmallVectorTempl_pushBack(&src, elem4);

  TEST_ASSERT(src.data != srcInlineStorage, "Source should use heap storage");
  void *srcHeapData = src.data;

  SmallVectorTempl dest2;
  void *destInlineStorage2[2]; // Smaller inline storage

  SmallVectorTempl_initInline(&dest2, destInlineStorage2, 2);
  SmallVectorTempl_move(&dest2, &src);

  // Check destination took over heap storage
  TEST_ASSERT(dest2.size == 4, "Dest size should be 4");
  TEST_ASSERT(dest2.data == srcHeapData, "Dest should take over heap storage");
  TEST_ASSERT(
      dest2.inlineStorage == destInlineStorage2, "Dest should have its own inline storage pointer");
  TEST_ASSERT(dest2.inlineCapacity == 2, "Dest should keep its own inline capacity");

  // Check source is empty
  TEST_ASSERT(src.size == 0, "Source size should be 0 after move");
  TEST_ASSERT(src.data == srcInlineStorage, "Source should revert to inline storage");

  SmallVectorTempl_done(&dest2);
  SmallVectorTempl_done(&src);
  TEST_PASS();
}

/// Test the move() cases that copy: an inline source too large for the destination's inline
/// storage (heap copy), a heap source that fits it (copied in, source block freed), and a
/// destination that was on the heap (its block is freed). Leaks show up under ASan.
static void testMoveCopies(void) {
  void *expected[] = {(void *)0x1, (void *)0x2, (void *)0x3};

  // Inline source with more elements than the destination's inline capacity.
  SmallVectorTempl src;
  void *srcInline[3];
  SmallVectorTempl_initInline(&src, srcInline, 3);
  for (size_t i = 0; i < 3; ++i)
    SmallVectorTempl_pushBack(&src, expected[i]);
  SmallVectorTempl dest;
  void *destInline[2];
  SmallVectorTempl_initInline(&dest, destInline, 2);
  SmallVectorTempl_move(&dest, &src);
  TEST_ASSERT(dest.data != destInline && dest.data != srcInline, "Dest should get a heap copy");
  TEST_ASSERT(dest.size == 3 && dest.capacity == 3, "Dest should hold exactly the elements");
  for (size_t i = 0; i < 3; ++i)
    TEST_ASSERT_PTR_EQ(expected[i], *SmallVectorTempl_at(&dest, i), "Element should match");
  TEST_ASSERT(src.size == 0 && src.data == srcInline, "Source should be empty and inline");
  TEST_ASSERT(src.capacity == 3, "Source capacity should be its inline capacity");

  // dest is now on the heap. Move a heap source that fits dest's inline storage into it: dest's
  // old block and src's block must both be freed.
  SmallVectorTempl_pushBack(&src, expected[0]);
  SmallVectorTempl_pushBack(&src, expected[1]);
  SmallVectorTempl_reserve(&src, 10);
  TEST_ASSERT(src.data != srcInline, "Source should be on the heap");
  SmallVectorTempl_move(&dest, &src);
  TEST_ASSERT(dest.data == destInline, "Dest should copy into its inline storage");
  TEST_ASSERT(dest.size == 2 && dest.capacity == 2, "Dest should be back to inline capacity");
  for (size_t i = 0; i < 2; ++i)
    TEST_ASSERT_PTR_EQ(expected[i], *SmallVectorTempl_at(&dest, i), "Element should match");
  TEST_ASSERT(src.size == 0 && src.data == srcInline, "Source should be empty and inline");
  TEST_ASSERT(src.capacity == 3, "Source capacity should be its inline capacity");

  // The source remains usable.
  SmallVectorTempl_pushBack(&src, expected[2]);
  TEST_ASSERT_PTR_EQ(expected[2], *SmallVectorTempl_at(&src, 0), "Source should be reusable");

  SmallVectorTempl_done(&dest);
  SmallVectorTempl_done(&src);
  TEST_PASS();
}

/// Test with larger inline storage
static void testLargeInlineStorage(void) {
  SmallVectorTempl vec;
  void *inlineStorage[64];

  SmallVectorTempl_initInline(&vec, inlineStorage, 64);

  TEST_ASSERT(vec.capacity == 64, "Initial capacity should be 64");
  TEST_ASSERT(vec.inlineCapacity == 64, "Inline capacity should be 64");

  // Fill up inline storage
  for (int i = 0; i < 64; ++i) {
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)i);
  }

  TEST_ASSERT(vec.size == 64, "Size should be 64");
  TEST_ASSERT(vec.data == inlineStorage, "Should still use inline storage");

  // One more should trigger heap allocation
  SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)64);
  TEST_ASSERT(vec.size == 65, "Size should be 65");
  TEST_ASSERT(vec.data != inlineStorage, "Should have moved to heap");
  TEST_ASSERT(vec.capacity > 64, "Capacity should have grown");

  // Verify all elements are still correct
  for (int i = 0; i < 65; ++i) {
    TEST_ASSERT_INT_EQ(i, (int)(intptr_t)*SmallVectorTempl_at(&vec, i), "Element should match");
  }

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test edge case: inline capacity of 1
static void testMinimalInlineStorage(void) {
  SmallVectorTempl vec;
  void *inlineStorage[1];

  SmallVectorTempl_initInline(&vec, inlineStorage, 1);

  TEST_ASSERT(vec.capacity == 1, "Initial capacity should be 1");

  void *elem1 = (void *)0xFF00;
  SmallVectorTempl_pushBack(&vec, elem1);
  TEST_ASSERT(vec.data == inlineStorage, "Should use inline storage for one element");

  void *elem2 = (void *)0x00FF;
  SmallVectorTempl_pushBack(&vec, elem2);
  TEST_ASSERT(vec.data != inlineStorage, "Should move to heap for second element");
  TEST_ASSERT(vec.size == 2, "Size should be 2");

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Check that \p vec holds exactly the \p size elements of \p model.
/// \param vec Vector to check
/// \param model Expected elements
/// \param size Expected size
static void checkAgainstModel(SmallVectorTempl *vec, const intptr_t *model, size_t size) {
  TEST_ASSERT(vec->size == size, "Size should match the model");
  for (size_t i = 0; i < size; ++i)
    TEST_ASSERT_INT_EQ(model[i], (intptr_t)*SmallVectorTempl_at(vec, i), "Element should match");
}

/// Stress test with many operations, checked against a plain array.
static void testStress(void) {
  SmallVectorTempl vec;
  void *inlineStorage[8];
  intptr_t model[200];
  size_t modelSize = 0;

  SmallVectorTempl_initInline(&vec, inlineStorage, 8);

  for (int round = 0; round < 5; ++round) {
    // Push many elements
    for (int i = 0; i < 100; ++i) {
      intptr_t value = round * 1000 + i;
      SmallVectorTempl_pushBack(&vec, (void *)value);
      model[modelSize++] = value;
    }
    checkAgainstModel(&vec, model, modelSize);

    // Remove some from the middle
    for (int i = 0; i < 20; ++i) {
      size_t pos = vec.size / 2;
      void *removed;
      TEST_ASSERT(SmallVectorTempl_erase(&vec, pos, &removed), "Erase should succeed");
      TEST_ASSERT_INT_EQ(model[pos], (intptr_t)removed, "Removed element should match");
      memmove(&model[pos], &model[pos + 1], (modelSize - pos - 1) * sizeof(model[0]));
      --modelSize;
    }
    checkAgainstModel(&vec, model, modelSize);

    // Insert some at various positions
    for (int i = 0; i < 10; ++i) {
      size_t pos = (size_t)i * vec.size / 10;
      SmallVectorTempl_insert(&vec, pos, (void *)(intptr_t)(9000 + i));
      memmove(&model[pos + 1], &model[pos], (modelSize - pos) * sizeof(model[0]));
      model[pos] = 9000 + i;
      ++modelSize;
    }
    checkAgainstModel(&vec, model, modelSize);

    // Clear every other round
    if (round % 2 == 1) {
      SmallVectorTempl_clear(&vec);
      modelSize = 0;
    }
  }

  // Round 4 started empty: 100 pushed, 20 erased, 10 inserted.
  TEST_ASSERT(vec.size == 90, "Final size should be 90");
  checkAgainstModel(&vec, model, modelSize);

  SmallVectorTempl_done(&vec);
  TEST_PASS();
}

/// Test a generated instance with a struct element type, StringRefVector.
static void testStringRefVector(void) {
  StringRefVector vec;
  StringRef inlineStorage[2];
  StringRefVector_initInline(&vec, inlineStorage, 2);

  StringRefVector_pushBack(&vec, StringRef_fromCString("a"));
  StringRefVector_pushBack(&vec, StringRef_fromCString("bb"));
  StringRefVector_insert(&vec, 1, StringRef_fromCString("ccc"));
  TEST_ASSERT(vec.data != inlineStorage, "Should have moved to the heap");
  TEST_ASSERT(vec.size == 3, "Size should be 3");
  const char *expected[] = {"a", "ccc", "bb"};
  for (size_t i = 0; i < 3; ++i) {
    StringRef ref = *StringRefVector_at(&vec, i);
    TEST_ASSERT(ref.length == strlen(expected[i]), "Length should match");
    TEST_ASSERT(memcmp(ref.data, expected[i], ref.length) == 0, "Contents should match");
  }

  // Erase into the vector's own last slot.
  TEST_ASSERT(StringRefVector_erase(&vec, 0, &vec.data[2]), "Erase should succeed");
  TEST_ASSERT(vec.size == 2, "Size should be 2");
  TEST_ASSERT(vec.data[0].length == 3 && vec.data[1].length == 2, "Elements should shift");
  TEST_ASSERT(vec.data[2].length == 1 && vec.data[2].data[0] == 'a', "Removed element stored");

  // Shrinking back into the inline storage.
  StringRefVector_shrinkToFit(&vec);
  TEST_ASSERT(vec.data == inlineStorage, "Should be back in inline storage");
  TEST_ASSERT(vec.data[1].length == 2 && vec.data[1].data[0] == 'b', "Elements should be kept");

  StringRefVector_done(&vec);
  TEST_PASS();
}

/// Test potential bug in done()
static void testDoneBug(void) {
  SmallVectorTempl vec;
  void *inlineStorage[4];

  SmallVectorTempl_initInline(&vec, inlineStorage, 4);

  // Force heap allocation
  for (int i = 0; i < 10; ++i) {
    SmallVectorTempl_pushBack(&vec, (void *)(intptr_t)i);
  }

  TEST_ASSERT(vec.data != inlineStorage, "Should use heap storage");

  // Call done - there was a bug where it would free inline storage
  SmallVectorTempl_done(&vec);

  // Check that vector is in valid empty state
  TEST_ASSERT(vec.size == 0, "Size should be 0 after done");
  TEST_ASSERT(vec.data == inlineStorage, "Should point to inline storage after done");
  TEST_ASSERT(vec.capacity == 4, "Capacity should be inline capacity after done");

  TEST_PASS();
}

/// Test that capacities whose size in bytes overflows abort instead of allocating a wrapped-around
/// size. Nothing is allocated before the check, so this is safe to run.
static void testCapacityOverflow(void) {
  TEST_ASSERT_ABORTS(
      {
        SmallVectorTempl v;
        SmallVectorTempl_initCapacity(&v, SIZE_MAX / sizeof(void *) + 1);
      },
      "initCapacity should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      {
        SmallVectorTempl v;
        void *inlineStorage[2];
        SmallVectorTempl_initInline(&v, inlineStorage, 2);
        SmallVectorTempl_reserve(&v, SIZE_MAX / sizeof(void *) + 1);
      },
      "reserve from inline storage should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      {
        SmallVectorTempl v;
        SmallVectorTempl_init(&v);
        SmallVectorTempl_reserve(&v, SIZE_MAX / sizeof(void *) + 1);
      },
      "reserve on the heap should abort when the size overflows");
  TEST_PASS();
}

int test_small_vector_main(void) {
  printf("Testing SmallVector implementation...\n");

  testInit();
  testInitCapacity();
  testZeroCapacityNoInline();
  testPushBackInline();
  testTransitionToHeap();
  testFrontBack();
  testPopBack();
  testReserve();
  testResize();
  testShrinkToFit();
  testClear();
  testInsert();
  testInsertToHeap();
  testErase();
  testEraseIntoSelf();
  testEraseRange();
  testMove();
  testMoveEmptyHeap();
  testMoveCopies();
  testLargeInlineStorage();
  testMinimalInlineStorage();
  testStress();
  testStringRefVector();
  testDoneBug();

  printf("All SmallVector tests passed!\n");
  testCapacityOverflow();
  return 0;
}
