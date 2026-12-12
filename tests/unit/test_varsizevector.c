#include "test_common.h"

#include "VarSizeVector.h"

#include <stdint.h>
#include <string.h>

/// Test struct for multi-byte element testing
typedef struct {
  int value;
  char padding[6];
} TestStruct;

/// Test vector creation and basic properties
static void testVectorCreation(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(char));

  TEST_ASSERT(vector.size == 0, "New vector should be empty");
  TEST_ASSERT(vector.elementWidth == sizeof(char), "Element width should match");

  VarSizeVector_done(&vector);

  // Test creation with specific capacity
  VarSizeVector vector2;
  VarSizeVector_initCapacity(&vector2, sizeof(int), 16);
  TEST_ASSERT(vector2.capacity == 16, "Vector should have requested capacity");
  TEST_ASSERT(vector2.size == 0, "New vector should be empty");
  TEST_ASSERT(vector2.elementWidth == sizeof(int), "Element width should match");

  VarSizeVector_done(&vector2);
  TEST_PASS();
}

/// Test push_back and basic access with single-byte elements
static void testPushBackAndAccessChar(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(char));

  char value1 = 'A';
  char value2 = 'B';
  char value3 = 'C';

  // Test push_back
  memcpy(VarSizeVector_pushBack(&vector), &value1, vector.elementWidth);
  TEST_ASSERT(vector.size == 1, "Size should be 1 after push");

  memcpy(VarSizeVector_pushBack(&vector), &value2, vector.elementWidth);
  TEST_ASSERT(vector.size == 2, "Size should be 2 after second push");

  memcpy(VarSizeVector_pushBack(&vector), &value3, vector.elementWidth);
  TEST_ASSERT(vector.size == 3, "Size should be 3 after third push");

  // Test access
  char *retrieved;
  retrieved = (char *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(*retrieved == value1, "First element should match");

  retrieved = (char *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*retrieved == value2, "Second element should match");

  retrieved = (char *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == value3, "Third element should match");

  // Test front and back
  retrieved = (char *)VarSizeVector_front(&vector);
  TEST_ASSERT(*retrieved == value1, "Front should return first element");

  retrieved = (char *)VarSizeVector_back(&vector);
  TEST_ASSERT(*retrieved == value3, "Back should return last element");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test push_back and basic access with struct elements
static void testPushBackAndAccessStruct(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(TestStruct));

  TestStruct value1 = {42, "test1"};
  TestStruct value2 = {84, "test2"};
  TestStruct value3 = {126, "test3"};

  // Test push_back
  memcpy(VarSizeVector_pushBack(&vector), &value1, vector.elementWidth);
  TEST_ASSERT(vector.size == 1, "Size should be 1 after push");

  memcpy(VarSizeVector_pushBack(&vector), &value2, vector.elementWidth);
  TEST_ASSERT(vector.size == 2, "Size should be 2 after second push");

  memcpy(VarSizeVector_pushBack(&vector), &value3, vector.elementWidth);
  TEST_ASSERT(vector.size == 3, "Size should be 3 after third push");

  // Test access
  TestStruct *retrieved;
  retrieved = (TestStruct *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(retrieved->value == value1.value, "First element value should match");
  TEST_ASSERT(
      memcmp(retrieved->padding, value1.padding, 6) == 0, "First element padding should match");

  retrieved = (TestStruct *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(retrieved->value == value2.value, "Second element value should match");
  TEST_ASSERT(
      memcmp(retrieved->padding, value2.padding, 6) == 0, "Second element padding should match");

  retrieved = (TestStruct *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(retrieved->value == value3.value, "Third element value should match");
  TEST_ASSERT(
      memcmp(retrieved->padding, value3.padding, 6) == 0, "Third element padding should match");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test pop_back functionality
static void testPopBack(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(int));

  int value1 = 10;
  int value2 = 20;
  int value3 = 30;

  memcpy(VarSizeVector_pushBack(&vector), &value1, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &value2, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &value3, vector.elementWidth);

  TEST_ASSERT(vector.size == 3, "Size should be 3 before pop");

  // popBack returns a pointer to the removed element, just past the new end.
  int *popped = VarSizeVector_popBack(&vector);
  TEST_ASSERT(*popped == value3, "Popped value should match last pushed");
  TEST_ASSERT(vector.size == 2, "Size should be 2 after pop");
  TEST_ASSERT(popped == VarSizeVector_end(&vector), "Popped element should be just past the end");

  popped = VarSizeVector_popBack(&vector);
  TEST_ASSERT(*popped == value2, "Popped value should match");
  TEST_ASSERT(vector.size == 1, "Size should be 1 after second pop");

  popped = VarSizeVector_popBack(&vector);
  TEST_ASSERT(*popped == value1, "Popped value should be the first element");
  TEST_ASSERT(vector.size == 0, "Vector should be empty after final pop");

#ifndef NDEBUG
  // Popping an empty vector is a precondition violation.
  TEST_ASSERT_ABORTS(VarSizeVector_popBack(&vector), "Pop from an empty vector should assert");
#endif

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test insert and erase functionality
static void testInsertAndErase(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(char));

  char a = 'A', b = 'B', c = 'C', d = 'D';

  // Build initial vector: [A, B, C]
  memcpy(VarSizeVector_pushBack(&vector), &a, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &b, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &c, vector.elementWidth);

  // Insert D at position 1: [A, D, B, C]
  VarSizeVector_insert(&vector, 1, &d);
  TEST_ASSERT(vector.size == 4, "Size should be 4 after insert");

  char *retrieved = (char *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(*retrieved == 'A', "Element 0 should be A");
  retrieved = (char *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*retrieved == 'D', "Element 1 should be D");
  retrieved = (char *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == 'B', "Element 2 should be B");
  retrieved = (char *)VarSizeVector_at(&vector, 3);
  TEST_ASSERT(*retrieved == 'C', "Element 3 should be C");

  // Erase element at position 1: [A, B, C]
  char erased;
  bool result = VarSizeVector_erase(&vector, 1, &erased);
  TEST_ASSERT(result == true, "Erase should succeed");
  TEST_ASSERT(erased == 'D', "Erased element should be D");
  TEST_ASSERT(vector.size == 3, "Size should be 3 after erase");

  retrieved = (char *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(*retrieved == 'A', "Element 0 should be A");
  retrieved = (char *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*retrieved == 'B', "Element 1 should be B");
  retrieved = (char *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == 'C', "Element 2 should be C");

  TEST_ASSERT(!VarSizeVector_erase(&vector, 3, &erased), "Erase past the end should fail");
  TEST_ASSERT(VarSizeVector_erase(&vector, 2, NULL), "Erase without output should succeed");
  TEST_ASSERT(vector.size == 2, "Size should be 2");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test resize functionality
static void testResize(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(int));

  int value1 = 10;
  int value2 = 20;
  int fillValue = 99;

  // Start with 2 elements
  memcpy(VarSizeVector_pushBack(&vector), &value1, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &value2, vector.elementWidth);

  // Resize to 5 elements with fill value
  VarSizeVector_resize(&vector, 5, &fillValue);
  TEST_ASSERT(vector.size == 5, "Size should be 5 after resize");

  int *retrieved = (int *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(*retrieved == value1, "First element should remain unchanged");
  retrieved = (int *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*retrieved == value2, "Second element should remain unchanged");
  retrieved = (int *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == fillValue, "Third element should be fill value");
  retrieved = (int *)VarSizeVector_at(&vector, 3);
  TEST_ASSERT(*retrieved == fillValue, "Fourth element should be fill value");
  retrieved = (int *)VarSizeVector_at(&vector, 4);
  TEST_ASSERT(*retrieved == fillValue, "Fifth element should be fill value");

  // Resize to smaller size
  VarSizeVector_resize(&vector, 2, NULL);
  TEST_ASSERT(vector.size == 2, "Size should be 2 after shrinking");

  // Resize with NULL fill (should zero-initialize)
  VarSizeVector_resize(&vector, 4, NULL);
  TEST_ASSERT(vector.size == 4, "Size should be 4 after resize");
  retrieved = (int *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == 0, "New element should be zero-initialized");
  retrieved = (int *)VarSizeVector_at(&vector, 3);
  TEST_ASSERT(*retrieved == 0, "New element should be zero-initialized");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test clear and reserve functionality
static void testClearAndReserve(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(int));

  int value = 42;
  memcpy(VarSizeVector_pushBack(&vector), &value, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &value, vector.elementWidth);
  memcpy(VarSizeVector_pushBack(&vector), &value, vector.elementWidth);

  TEST_ASSERT(vector.size == 3, "Size should be 3 before clear");

  VarSizeVector_clear(&vector);
  TEST_ASSERT(vector.size == 0, "Size should be 0 after clear");

  // Test reserve
  size_t oldCapacity = vector.capacity;
  VarSizeVector_reserve(&vector, oldCapacity * 2);
  TEST_ASSERT(vector.capacity >= oldCapacity * 2, "Capacity should be increased");
  TEST_ASSERT(vector.size == 0, "Size should remain 0 after reserve");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test erase range functionality
static void testEraseRange(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(char));

  char values[] = {'A', 'B', 'C', 'D', 'E'};
  for (int i = 0; i < 5; ++i) {
    memcpy(VarSizeVector_pushBack(&vector), &values[i], vector.elementWidth);
  }

  // Erase range [1, 3): removes B and C, leaving A, D, E
  bool result = VarSizeVector_eraseRange(&vector, 1, 3);
  TEST_ASSERT(result == true, "Erase range should succeed");
  TEST_ASSERT(vector.size == 3, "Size should be 3 after erase range");

  char *retrieved = (char *)VarSizeVector_at(&vector, 0);
  TEST_ASSERT(*retrieved == 'A', "Element 0 should be A");
  retrieved = (char *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*retrieved == 'D', "Element 1 should be D");
  retrieved = (char *)VarSizeVector_at(&vector, 2);
  TEST_ASSERT(*retrieved == 'E', "Element 2 should be E");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test inline storage initialization and basic operations
static void testInlineStorage(void) {
  // Test with char elements
  VarSizeVector vector;
  char inlineStorage[8];
  VarSizeVector_initInline(&vector, sizeof(char), inlineStorage, 8);

  TEST_ASSERT(vector.size == 0, "New vector should be empty");
  TEST_ASSERT(vector.capacity == 8, "Capacity should match inline capacity");
  TEST_ASSERT(vector.data == inlineStorage, "Should be using inline storage");
  TEST_ASSERT(VarSizeVector_isInlineStorage(&vector), "isInlineStorage should return true");

  // Add elements within inline capacity
  char values[] = {'A', 'B', 'C', 'D'};
  for (int i = 0; i < 4; ++i) {
    memcpy(VarSizeVector_pushBack(&vector), &values[i], vector.elementWidth);
  }

  TEST_ASSERT(vector.size == 4, "Size should be 4");
  TEST_ASSERT(VarSizeVector_isInlineStorage(&vector), "Should still be using inline storage");

  // Verify elements
  for (int i = 0; i < 4; ++i) {
    char *retrieved = (char *)VarSizeVector_at(&vector, i);
    TEST_ASSERT(*retrieved == values[i], "Element should match");
  }

  VarSizeVector_done(&vector);
  TEST_ASSERT(vector.size == 0, "Size should be 0 after done");
  TEST_ASSERT(vector.data == inlineStorage, "Should reset to inline storage");
  TEST_PASS();
}

/// Test transition from inline to heap storage
static void testInlineToHeapTransition(void) {
  VarSizeVector vector;
  int inlineStorage[4];
  VarSizeVector_initInline(&vector, sizeof(int), inlineStorage, 4);

  // Fill inline storage
  for (int i = 0; i < 4; ++i) {
    int value = i * 10;
    memcpy(VarSizeVector_pushBack(&vector), &value, vector.elementWidth);
  }
  TEST_ASSERT(VarSizeVector_isInlineStorage(&vector), "Should be using inline storage");

  // Exceed inline capacity - should transition to heap
  int value5 = 40;
  memcpy(VarSizeVector_pushBack(&vector), &value5, vector.elementWidth);

  TEST_ASSERT(vector.size == 5, "Size should be 5");
  TEST_ASSERT(!VarSizeVector_isInlineStorage(&vector), "Should have transitioned to heap");
  TEST_ASSERT(vector.capacity > 4, "Capacity should have grown");
  TEST_ASSERT(vector.data != inlineStorage, "Data pointer should not be inline storage");

  // Verify all elements
  for (int i = 0; i < 5; ++i) {
    int *retrieved = (int *)VarSizeVector_at(&vector, i);
    TEST_ASSERT(*retrieved == i * 10, "Element should match after transition");
  }

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test shrinkToFit with inline storage
static void testShrinkToFitInline(void) {
  VarSizeVector vector;
  double inlineStorage[3];
  VarSizeVector_initInline(&vector, sizeof(double), inlineStorage, 3);

  // Add many elements to force heap allocation
  for (int i = 0; i < 10; ++i) {
    double value = i * 1.5;
    memcpy(VarSizeVector_pushBack(&vector), &value, vector.elementWidth);
  }
  TEST_ASSERT(!VarSizeVector_isInlineStorage(&vector), "Should be on heap");

  // Remove elements to fit in inline storage
  VarSizeVector_resize(&vector, 2, NULL);
  TEST_ASSERT(vector.size == 2, "Size should be 2");
  TEST_ASSERT(!VarSizeVector_isInlineStorage(&vector), "Should still be on heap");

  // Shrink to fit - should move back to inline storage
  VarSizeVector_shrinkToFit(&vector);
  TEST_ASSERT(VarSizeVector_isInlineStorage(&vector), "Should be back in inline storage");
  TEST_ASSERT(vector.capacity == 3, "Capacity should be inline capacity");

  // Verify data integrity
  double *elem0 = (double *)VarSizeVector_at(&vector, 0);
  double *elem1 = (double *)VarSizeVector_at(&vector, 1);
  TEST_ASSERT(*elem0 == 0.0, "First element should be 0.0");
  TEST_ASSERT(*elem1 == 1.5, "Second element should be 1.5");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test move() into a destination with inline storage.
/// Test that moving into a vector without inline storage takes over the heap block of the source,
/// even an empty one, like VoidVector_move().
static void testMoveEmptyHeap(void) {
  VarSizeVector src, dest;
  VarSizeVector_init(&src, sizeof(int));
  VarSizeVector_initCapacity(&dest, sizeof(int), 0);
  void *block = src.data;
  VarSizeVector_move(&dest, &src);
  TEST_ASSERT(dest.data == block && dest.capacity == 8, "dest should take over the heap block");
  TEST_ASSERT(src.data == NULL && src.capacity == 0, "src should have no storage");

  // A source using its inline storage is copied to the heap; an empty one gives no storage.
  int srcInline[2];
  VarSizeVector inl;
  VarSizeVector_initInline(&inl, sizeof(int), srcInline, 2);
  VarSizeVector_move(&dest, &inl);
  TEST_ASSERT(dest.data == NULL && dest.size == 0, "dest should have no storage");
  *(int *)VarSizeVector_pushBack(&inl) = 1;
  *(int *)VarSizeVector_pushBack(&inl) = 2;
  VarSizeVector_move(&dest, &inl);
  TEST_ASSERT(dest.size == 2 && dest.data != (void *)srcInline, "dest should get a heap copy");
  TEST_ASSERT(
      *(int *)VarSizeVector_at(&dest, 0) == 1 && *(int *)VarSizeVector_at(&dest, 1) == 2,
      "Wrong elements");
  TEST_ASSERT(inl.size == 0 && inl.data == (void *)srcInline, "src should be empty and inline");
  VarSizeVector_done(&dest);
  TEST_PASS();
}

static void testMove(void) {
  // Test 1: Move from inline to inline (fits)
  {
    VarSizeVector src, dst;
    char srcInline[4];
    char dstInline[8];

    VarSizeVector_initInline(&src, sizeof(char), srcInline, 4);

    char values[] = {'X', 'Y', 'Z'};
    for (int i = 0; i < 3; ++i) {
      memcpy(VarSizeVector_pushBack(&src), &values[i], src.elementWidth);
    }

    VarSizeVector_initInline(&dst, sizeof(char), dstInline, 8);
    VarSizeVector_move(&dst, &src);

    TEST_ASSERT(dst.size == 3, "Dst size should be 3");
    TEST_ASSERT(VarSizeVector_isInlineStorage(&dst), "Dst should use inline storage");
    TEST_ASSERT(src.size == 0, "Src size should be 0");
    TEST_ASSERT(src.data == srcInline, "Src should reset to inline storage");

    // Verify data was copied
    for (int i = 0; i < 3; ++i) {
      char *retrieved = (char *)VarSizeVector_at(&dst, i);
      TEST_ASSERT(*retrieved == values[i], "Element should match in dst");
    }

    VarSizeVector_done(&src);
    VarSizeVector_done(&dst);
  }

  // Test 2: Move from heap to vector with inline storage
  {
    VarSizeVector src, dst;
    int dstInline[2];

    VarSizeVector_init(&src, sizeof(int));

    // Add many elements to ensure heap allocation
    for (int i = 0; i < 10; ++i) {
      int value = i * 100;
      memcpy(VarSizeVector_pushBack(&src), &value, src.elementWidth);
    }
    TEST_ASSERT(!VarSizeVector_isInlineStorage(&src), "Src should be on heap");

    void *srcData = src.data;
    VarSizeVector_initInline(&dst, sizeof(int), dstInline, 2);
    VarSizeVector_move(&dst, &src);

    TEST_ASSERT(dst.size == 10, "Dst size should be 10");
    TEST_ASSERT(!VarSizeVector_isInlineStorage(&dst), "Dst should use heap storage");
    TEST_ASSERT(dst.data == srcData, "Dst should have taken src's heap pointer");
    TEST_ASSERT(src.size == 0, "Src size should be 0");
    TEST_ASSERT(src.data == NULL, "Src data should be NULL (no inline storage)");

    VarSizeVector_done(&src);
    VarSizeVector_done(&dst);
  }

  // Test 3: Move from inline storage too large for dst's inline storage (heap copy), then a heap
  // src that fits into dst, which is on the heap at that point. Leaks show up under ASan.
  {
    VarSizeVector src, dst;
    int srcInline[3];
    int dstInline[2];

    VarSizeVector_initInline(&src, sizeof(int), srcInline, 3);
    for (int i = 0; i < 3; ++i)
      *(int *)VarSizeVector_pushBack(&src) = i + 1;
    VarSizeVector_initInline(&dst, sizeof(int), dstInline, 2);
    VarSizeVector_move(&dst, &src);

    TEST_ASSERT(dst.data != dstInline && dst.data != srcInline, "Dst should get a heap copy");
    TEST_ASSERT(dst.size == 3 && dst.capacity == 3, "Dst should hold exactly the elements");
    for (int i = 0; i < 3; ++i)
      TEST_ASSERT(*(int *)VarSizeVector_at(&dst, i) == i + 1, "Element should match in dst");
    TEST_ASSERT(src.size == 0 && src.data == srcInline, "Src should be empty and inline");
    TEST_ASSERT(src.capacity == 3, "Src capacity should be its inline capacity");

    *(int *)VarSizeVector_pushBack(&src) = 7;
    *(int *)VarSizeVector_pushBack(&src) = 8;
    VarSizeVector_reserve(&src, 10);
    TEST_ASSERT(!VarSizeVector_isInlineStorage(&src), "Src should be on the heap");
    VarSizeVector_move(&dst, &src);

    TEST_ASSERT(dst.data == dstInline, "Dst should copy into its inline storage");
    TEST_ASSERT(dst.size == 2 && dst.capacity == 2, "Dst should be back to inline capacity");
    TEST_ASSERT(*(int *)VarSizeVector_at(&dst, 0) == 7, "Element 0 should match in dst");
    TEST_ASSERT(*(int *)VarSizeVector_at(&dst, 1) == 8, "Element 1 should match in dst");
    TEST_ASSERT(src.size == 0 && src.data == srcInline, "Src should be empty and inline");
    TEST_ASSERT(src.capacity == 3, "Src capacity should be its inline capacity");

    VarSizeVector_done(&src);
    VarSizeVector_done(&dst);
  }
  TEST_PASS();
}

/// Read the int at \p index.
static int intAt(VarSizeVector *vector, size_t index) {
  return *(int *)VarSizeVector_at(vector, index);
}

/// Append an int.
static void pushInt(VarSizeVector *vector, int value) {
  *(int *)VarSizeVector_pushBack(vector) = value;
}

/// Test that erase() accepts an output that overlaps the vector's storage, as VoidVector and
/// SmallVector do: the element is stored after the others have been shifted.
static void testEraseOutputOverlap(void) {
  // The vector's storage is the middle of a larger array, so the outputs around it are valid.
  int backing[8] = {0};
  VarSizeVector vector;
  VarSizeVector_initInline(&vector, sizeof(int), &backing[2], 4);
  pushInt(&vector, 1);
  pushInt(&vector, 2);
  pushInt(&vector, 3);

  // Into an element: [1, 2, 3] -> [2, 3], then the erased 1 overwrites the 3.
  TEST_ASSERT(
      VarSizeVector_erase(&vector, 0, VarSizeVector_at(&vector, 1)), "Erase should succeed");
  TEST_ASSERT(vector.size == 2, "Size should be 2");
  TEST_ASSERT(intAt(&vector, 0) == 2 && intAt(&vector, 1) == 1, "Vector should be [2, 1]");

  // Into the spare capacity: [2, 1] -> [1], and the erased 2 lands where the end was.
  TEST_ASSERT(VarSizeVector_erase(&vector, 0, VarSizeVector_end(&vector)), "Erase should succeed");
  TEST_ASSERT(vector.size == 1 && intAt(&vector, 0) == 1, "Vector should be [1]");
  TEST_ASSERT(backing[4] == 2, "The output in the spare capacity should receive the element");

  // Partly overlapping: starts two bytes before the storage and ends inside it.
  pushInt(&vector, 7);
  int erasedValue = 1;
  char *straddling = (char *)&backing[2] - 2;
  TEST_ASSERT(VarSizeVector_erase(&vector, 0, straddling), "Erase should succeed");
  TEST_ASSERT(
      memcmp(straddling, &erasedValue, sizeof(int)) == 0,
      "The partly overlapping output should receive the element");
  TEST_ASSERT(vector.size == 1, "Size should be 1");

  // Partly overlapping the end of the storage: starts inside its last slot.
  VarSizeVector_clear(&vector);
  pushInt(&vector, 1);
  pushInt(&vector, 2);
  pushInt(&vector, 3);
  straddling = (char *)&backing[6] - 2;
  TEST_ASSERT(VarSizeVector_erase(&vector, 0, straddling), "Erase should succeed");
  TEST_ASSERT(
      memcmp(straddling, &erasedValue, sizeof(int)) == 0,
      "The output straddling the end should receive the element");
  TEST_ASSERT(intAt(&vector, 0) == 2 && intAt(&vector, 1) == 3, "Vector should be [2, 3]");

  // Into the erased element itself: [2, 3, 4] -> [2, 4], then the erased 3 is stored where it
  // was.
  pushInt(&vector, 4);
  TEST_ASSERT(
      VarSizeVector_erase(&vector, 1, VarSizeVector_at(&vector, 1)), "Erase should succeed");
  TEST_ASSERT(intAt(&vector, 0) == 2 && intAt(&vector, 1) == 3, "Vector should be [2, 3]");

  // Erasing the last element (nothing is shifted) into the first.
  TEST_ASSERT(
      VarSizeVector_erase(&vector, 1, VarSizeVector_at(&vector, 0)), "Erase should succeed");
  TEST_ASSERT(vector.size == 1 && intAt(&vector, 0) == 3, "Vector should be [3]");

  // Adjacent outputs.
  VarSizeVector_clear(&vector);
  pushInt(&vector, 1);
  pushInt(&vector, 2);
  pushInt(&vector, 3);
  TEST_ASSERT(VarSizeVector_erase(&vector, 0, &backing[1]), "Erase should succeed");
  TEST_ASSERT(backing[1] == 1, "The output before the storage should receive the element");
  TEST_ASSERT(VarSizeVector_erase(&vector, 0, &backing[6]), "Erase should succeed");
  TEST_ASSERT(backing[6] == 2, "The output after the storage should receive the element");
  TEST_ASSERT(vector.size == 1 && intAt(&vector, 0) == 3, "3 should remain");

  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test the preconditions of initInline() and end().
static void testPreconditions(void) {
#ifndef NDEBUG
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        int storage[1];
        VarSizeVector_initInline(&v, sizeof(int), storage, 0);
      },
      "Inline storage with capacity 0 should assert");
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        VarSizeVector_initInline(&v, sizeof(int), NULL, 2);
      },
      "Capacity without inline storage should assert");
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        VarSizeVector_initInline(&v, sizeof(int), NULL, 0);
      },
      "initInline without inline storage should assert");
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector *volatile v = NULL;
        VarSizeVector_end(v);
      },
      "end(NULL) should assert before dereferencing");
#endif
  TEST_PASS();
}

/// Test struct with inline storage
static void testStructInlineStorage(void) {
  // Example of embedding vector with inline storage in a struct
  struct Container {
    VarSizeVector vector;
    TestStruct inlineStorage[3];
  };

  struct Container container;
  VarSizeVector_initInline(&container.vector, sizeof(TestStruct), container.inlineStorage, 3);

  TestStruct values[] = {{100, "one"}, {200, "two"}};
  for (int i = 0; i < 2; ++i) {
    memcpy(VarSizeVector_pushBack(&container.vector), &values[i], container.vector.elementWidth);
  }

  TEST_ASSERT(container.vector.size == 2, "Size should be 2");
  TEST_ASSERT(VarSizeVector_isInlineStorage(&container.vector), "Should use inline storage");

  TestStruct *retrieved = (TestStruct *)VarSizeVector_at(&container.vector, 0);
  TEST_ASSERT(retrieved->value == 100, "First struct value should match");

  VarSizeVector_done(&container.vector);
  TEST_PASS();
}

/// Test insert() with an element that points into the vector itself.
static void testInsertAliased(void) {
  VarSizeVector vector;

  // No growth: shifting the elements up used to overwrite the source before it was copied.
  VarSizeVector_initCapacity(&vector, sizeof(int), 8);
  for (int i = 1; i <= 4; ++i)
    pushInt(&vector, i * 10);
  VarSizeVector_insert(&vector, 0, VarSizeVector_at(&vector, 2));
  TEST_ASSERT(vector.size == 5, "Size should be 5");
  TEST_ASSERT(intAt(&vector, 0) == 30, "Inserted element should be a copy of element 2");
  TEST_ASSERT(intAt(&vector, 3) == 30, "Original element should have moved up");

  // An element popped off the end: the shift overwrites its slot.
  int *popped = VarSizeVector_popBack(&vector);
  TEST_ASSERT(*popped == 40, "Popped element should be 40");
  VarSizeVector_insert(&vector, 1, popped);
  TEST_ASSERT(vector.size == 5, "Size should be 5 after re-inserting the popped element");
  TEST_ASSERT(intAt(&vector, 1) == 40, "Re-inserted element should be the popped one");
  TEST_ASSERT(intAt(&vector, 4) == 30, "Last element should be the old element 3");

  // Growth: the heap block is reallocated while the source points into it.
  VarSizeVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.size == vector.capacity, "Vector should be full");
  VarSizeVector_insert(&vector, 2, VarSizeVector_back(&vector));
  TEST_ASSERT(vector.size == 6, "Size should be 6");
  TEST_ASSERT(intAt(&vector, 2) == 30, "Inserted element should be a copy of the last one");
  VarSizeVector_done(&vector);

  // Appending a copy of an element, with growth from full inline storage to the heap.
  int inlineStorage[2];
  VarSizeVector_initInline(&vector, sizeof(int), inlineStorage, 2);
  pushInt(&vector, 1);
  pushInt(&vector, 2);
  VarSizeVector_insert(&vector, vector.size, VarSizeVector_at(&vector, 0));
  TEST_ASSERT(!VarSizeVector_isInlineStorage(&vector), "Vector should have moved to the heap");
  TEST_ASSERT(vector.size == 3 && intAt(&vector, 2) == 1, "Appended element should be a copy");
  VarSizeVector_done(&vector);

  // A wide element (100 bytes).
  typedef struct {
    char bytes[100];
  } Wide;
  VarSizeVector_initCapacity(&vector, sizeof(Wide), 2);
  for (int i = 0; i < 2; ++i)
    memset(VarSizeVector_pushBack(&vector), 'a' + i, sizeof(Wide));
  VarSizeVector_insert(&vector, 0, VarSizeVector_at(&vector, 1));
  Wide *first = VarSizeVector_at(&vector, 0);
  TEST_ASSERT(first->bytes[0] == 'b' && first->bytes[99] == 'b', "Wide element should be copied");
  TEST_ASSERT(((Wide *)VarSizeVector_at(&vector, 1))->bytes[50] == 'a', "Element 0 moved up");
  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test resize() with a fill element that points into the vector itself.
static void testResizeAliased(void) {
  VarSizeVector vector;
  VarSizeVector_initCapacity(&vector, sizeof(int), 2);
  pushInt(&vector, 7);
  pushInt(&vector, 9);

  // Growing reallocates the heap block while the fill element points into it.
  VarSizeVector_resize(&vector, 6, VarSizeVector_at(&vector, 1));
  TEST_ASSERT(vector.size == 6, "Size should be 6");
  for (size_t i = 1; i < 6; ++i)
    TEST_ASSERT(intAt(&vector, i) == 9, "New elements should be copies of element 1");

  // A popped element lives in the first slot that is refilled.
  int *popped = VarSizeVector_popBack(&vector);
  *popped = 5;
  VarSizeVector_resize(&vector, 8, popped);
  for (size_t i = 5; i < 8; ++i)
    TEST_ASSERT(intAt(&vector, i) == 5, "New elements should be copies of the popped element");
  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test a vector with no storage at all (data is NULL): iterators, growth, shrinking and moving
/// must work without NULL pointer arithmetic or passing NULL to memcpy.
static void testNoStorage(void) {
  VarSizeVector vector;
  VarSizeVector_initCapacity(&vector, sizeof(int), 0);
  TEST_ASSERT(vector.data == NULL, "Nothing should be allocated");
  TEST_ASSERT(VarSizeVector_begin(&vector) == NULL, "begin of an empty vector");
  TEST_ASSERT(VarSizeVector_end(&vector) == NULL, "end of an empty vector");
  TEST_ASSERT(VarSizeVector_atEnd(&vector, 0) == NULL, "atEnd(0) of an empty vector");
  VarSizeVector_resize(&vector, 0, NULL);

  pushInt(&vector, 1);
  pushInt(&vector, 2);
  TEST_ASSERT(intAt(&vector, 1) == 2, "Element should be stored");
  TEST_ASSERT(
      (char *)VarSizeVector_end(&vector) - (char *)VarSizeVector_begin(&vector) == 2 * sizeof(int),
      "end - begin should cover the elements");

  // Shrinking an empty heap vector without inline storage frees the block.
  VarSizeVector_clear(&vector);
  VarSizeVector_shrinkToFit(&vector);
  TEST_ASSERT(vector.data == NULL && vector.capacity == 0, "Shrinking an empty vector frees it");

  VarSizeVector dest;
  VarSizeVector_initCapacity(&dest, sizeof(int), 0);
  VarSizeVector_move(&dest, &vector);
  TEST_ASSERT(dest.data == NULL && dest.size == 0, "Moving an empty vector keeps dest empty");

  pushInt(&vector, 3);
  void *heap = vector.data;
  VarSizeVector_move(&dest, &vector);
  TEST_ASSERT(dest.data == heap && intAt(&dest, 0) == 3, "dest should take over the heap block");
  TEST_ASSERT(vector.data == NULL && vector.size == 0, "src should be empty");

  VarSizeVector_done(&dest);
  VarSizeVector_done(&vector);
  // A second done is harmless.
  VarSizeVector_done(&vector);
  TEST_PASS();
}

/// Test that capacities whose size in bytes overflows abort instead of allocating a wrapped-around
/// size. Nothing is allocated before the check, so this is safe to run.
static void testCapacityOverflow(void) {
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        VarSizeVector_initCapacity(&v, sizeof(int), SIZE_MAX / sizeof(int) + 1);
      },
      "initCapacity should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        int inlineStorage[2];
        VarSizeVector_initInline(&v, sizeof(int), inlineStorage, 2);
        VarSizeVector_reserve(&v, SIZE_MAX / sizeof(int) + 1);
      },
      "reserve from inline storage should abort when the size overflows");
  TEST_ASSERT_ABORTS(
      {
        VarSizeVector v;
        VarSizeVector_init(&v, sizeof(int));
        VarSizeVector_reserve(&v, SIZE_MAX / sizeof(int) + 1);
      },
      "reserve on the heap should abort when the size overflows");
  TEST_PASS();
}

int test_varsizevector_main(void) {
  testVectorCreation();
  testPushBackAndAccessChar();
  testPushBackAndAccessStruct();
  testPopBack();
  testInsertAndErase();
  testEraseOutputOverlap();
  testResize();
  testClearAndReserve();
  testEraseRange();
  testInlineStorage();
  testInlineToHeapTransition();
  testShrinkToFitInline();
  testMove();
  testMoveEmptyHeap();
  testStructInlineStorage();
  testInsertAliased();
  testResizeAliased();
  testNoStorage();
  testPreconditions();

  printf("All VarSizeVector tests passed!\n");
  testCapacityOverflow();
  return 0;
}
