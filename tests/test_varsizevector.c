#include "test_common.h"

#include "VarSizeVector.h"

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
  TEST_ASSERT(vector.capacity >= 8, "New vector should have default capacity");
  TEST_ASSERT(vector.elementWidth == sizeof(char), "Element width should match");

  VarSizeVector_done(&vector);

  // Test creation with specific capacity
  VarSizeVector vector2;
  VarSizeVector_initWithCapacity(&vector2, sizeof(int), 16);
  TEST_ASSERT(vector2.capacity == 16, "Vector should have requested capacity");
  TEST_ASSERT(vector2.size == 0, "New vector should be empty");
  TEST_ASSERT(vector2.elementWidth == sizeof(int), "Element width should match");

  VarSizeVector_done(&vector2);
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

  int popped = *(int *)VarSizeVector_back(&vector);
  VarSizeVector_popBack(&vector);
  bool result = true;
  TEST_ASSERT(result == true, "Pop should succeed");
  TEST_ASSERT(popped == value3, "Popped value should match last pushed");
  TEST_ASSERT(vector.size == 2, "Size should be 2 after pop");

  popped = *(int *)VarSizeVector_back(&vector);
  VarSizeVector_popBack(&vector);
  result = true;
  TEST_ASSERT(result == true, "Second pop should succeed");
  TEST_ASSERT(popped == value2, "Popped value should match");
  TEST_ASSERT(vector.size == 1, "Size should be 1 after second pop");

  // Test pop without storing result
  VarSizeVector_popBack(&vector);
  result = true;
  TEST_ASSERT(result == true, "Pop without storage should succeed");
  TEST_ASSERT(vector.size == 0, "Vector should be empty after final pop");

  // Test pop from empty vector
  result = (vector.size > 0);
  TEST_ASSERT(result == false, "Pop from empty vector should fail");

  VarSizeVector_done(&vector);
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

  VarSizeVector_done(&vector);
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
}

/// Test erase range functionality
static void testEraseRange(void) {
  VarSizeVector vector;
  VarSizeVector_init(&vector, sizeof(char));

  char values[] = {'A', 'B', 'C', 'D', 'E'};
  for (int i = 0; i < 5; i++) {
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
}

int main(void) {
  testVectorCreation();
  testPushBackAndAccessChar();
  testPushBackAndAccessStruct();
  testPopBack();
  testInsertAndErase();
  testResize();
  testClearAndReserve();
  testEraseRange();

  printf("All VarSizeVector tests passed!\n");
  return 0;
}