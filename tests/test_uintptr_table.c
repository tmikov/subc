#include "test_common.h"

#include "UintptrVoidTable.h"

#include <stdint.h>

/// Test table creation and basic properties
static void testTableCreation(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);

  TEST_ASSERT(UintptrVoidTable_size(&table) == 0, "New table should be empty");
  TEST_ASSERT(UintptrVoidTable_isEmpty(&table), "New table should report as empty");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test basic insertion and lookup
static void testBasicInsertAndFind(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  // Test insertion
  VALUE_TYPE value1 = (VALUE_TYPE)0x1234;
  VALUE_TYPE value2 = (VALUE_TYPE)0x5678;
  uintptr_t key1 = 42;
  uintptr_t key2 = 100;

  TEST_ASSERT(UintptrVoidTable_insert(&table, key1, value1), "Insert should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1 after insert");
  TEST_ASSERT(!UintptrVoidTable_isEmpty(&table), "Table should not be empty");

  TEST_ASSERT(UintptrVoidTable_insert(&table, key2, value2), "Second insert should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 2, "Size should be 2 after two inserts");

  // Test lookup
  TEST_ASSERT((entry = UintptrVoidTable_find(&table, key1)) != NULL, "Should find first key");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Found value should match inserted value");

  TEST_ASSERT((entry = UintptrVoidTable_find(&table, key2)) != NULL, "Should find second key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Found value should match inserted value");

  // Test non-existent key
  TEST_ASSERT(UintptrVoidTable_find(&table, 999) == NULL, "Should not find non-existent key");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test updating existing keys
static void testUpdateExisting(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  VALUE_TYPE value1 = (VALUE_TYPE)0x1234;
  VALUE_TYPE value2 = (VALUE_TYPE)0x5678;
  uintptr_t key = 42;

  // Insert initial value
  TEST_ASSERT(UintptrVoidTable_insert(&table, key, value1), "Initial insert should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1");

  // Update with new value
  TEST_ASSERT(UintptrVoidTable_insert(&table, key, value2), "Update should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should still be 1 after update");

  // Verify updated value
  TEST_ASSERT((entry = UintptrVoidTable_find(&table, key)) != NULL, "Should find updated key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Found value should be updated value");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test removal and tombstones
static void testRemoval(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  VALUE_TYPE value1 = (VALUE_TYPE)0x1234;
  VALUE_TYPE value2 = (VALUE_TYPE)0x5678;
  uintptr_t key1 = 42;
  uintptr_t key2 = 100;

  // Insert two values
  TEST_ASSERT(UintptrVoidTable_insert(&table, key1, value1), "First insert should succeed");
  TEST_ASSERT(UintptrVoidTable_insert(&table, key2, value2), "Second insert should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 2, "Size should be 2");

  // Remove first key
  TEST_ASSERT(UintptrVoidTable_remove(&table, key1), "Remove should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1 after removal");

  // Verify removal
  TEST_ASSERT(UintptrVoidTable_find(&table, key1) == NULL, "Should not find removed key");
  TEST_ASSERT(
      (entry = UintptrVoidTable_find(&table, key2)) != NULL, "Should still find second key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Second value should be unchanged");

  // Remove non-existent key
  TEST_ASSERT(!UintptrVoidTable_remove(&table, 999), "Removing non-existent key should fail");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be unchanged");

  // Test tombstone reuse by inserting new key
  uintptr_t key3 = 200;
  VALUE_TYPE value3 = (VALUE_TYPE)0x9ABC;
  TEST_ASSERT(UintptrVoidTable_insert(&table, key3, value3), "Insert after removal should succeed");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 2, "Size should be 2");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test quadratic probing with collision patterns
static void testQuadraticProbing(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  // Insert keys that will likely collide in initial positions
  // Using keys that have same low bits to force collisions
  uintptr_t keys[] = {16, 32, 48, 64, 80}; // All have same low 4 bits after masking
  VALUE_TYPE values[] = {
      (VALUE_TYPE)0x1, (VALUE_TYPE)0x2, (VALUE_TYPE)0x3, (VALUE_TYPE)0x4, (VALUE_TYPE)0x5};
  size_t count = sizeof(keys) / sizeof(keys[0]);

  // Insert all keys
  for (size_t i = 0; i < count; i++) {
    TEST_ASSERT(UintptrVoidTable_insert(&table, keys[i], values[i]), "Insert should succeed");
  }
  TEST_ASSERT(UintptrVoidTable_size(&table) == count, "All keys should be inserted");

  // Verify all keys can be found
  for (size_t i = 0; i < count; i++) {
    TEST_ASSERT(
        (entry = UintptrVoidTable_find(&table, keys[i])) != NULL, "Should find inserted key");
    TEST_ASSERT_PTR_EQ(entry->value, values[i], "Found value should match");
  }

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test table growth and rehashing
static void testTableGrowth(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  // Insert enough keys to trigger growth (> 3/4 of initial capacity)
  // Initial capacity is 16, so insert 13+ keys
  const size_t numKeys = 20;
  uintptr_t keys[20];
  VALUE_TYPE values[20];

  // Generate unique keys and values
  for (size_t i = 0; i < numKeys; i++) {
    keys[i] = i + 1; // Start from 1 to avoid empty key
    values[i] = (VALUE_TYPE)(uintptr_t)(0x1000 + i);
  }

  // Insert all keys
  for (size_t i = 0; i < numKeys; i++) {
    TEST_ASSERT(UintptrVoidTable_insert(&table, keys[i], values[i]), "Insert should succeed");
  }
  TEST_ASSERT(UintptrVoidTable_size(&table) == numKeys, "All keys should be inserted");

  // Verify all keys are still findable after potential growth
  for (size_t i = 0; i < numKeys; i++) {
    TEST_ASSERT(
        (entry = UintptrVoidTable_find(&table, keys[i])) != NULL, "Should find key after growth");
    TEST_ASSERT_PTR_EQ(entry->value, values[i], "Value should be preserved after growth");
  }

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test invalid key handling
static void testInvalidKeys(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  VALUE_TYPE dummyValue = (VALUE_TYPE)0x1234;

  // Test empty key (0)
  TEST_ASSERT(
      !UintptrVoidTable_insert(&table, UINTPTR_TABLE_EMPTY_KEY, dummyValue),
      "Insert with empty key should fail");
  TEST_ASSERT(
      UintptrVoidTable_find(&table, UINTPTR_TABLE_EMPTY_KEY) == NULL,
      "Find with empty key should fail");
  TEST_ASSERT(
      !UintptrVoidTable_remove(&table, UINTPTR_TABLE_EMPTY_KEY),
      "Remove with empty key should fail");

  // Test tombstone key (~0)
  TEST_ASSERT(
      !UintptrVoidTable_insert(&table, UINTPTR_TABLE_TOMBSTONE_KEY, dummyValue),
      "Insert with tombstone key should fail");
  TEST_ASSERT(
      UintptrVoidTable_find(&table, UINTPTR_TABLE_TOMBSTONE_KEY) == NULL,
      "Find with tombstone key should fail");
  TEST_ASSERT(
      !UintptrVoidTable_remove(&table, UINTPTR_TABLE_TOMBSTONE_KEY),
      "Remove with tombstone key should fail");

  TEST_ASSERT(UintptrVoidTable_size(&table) == 0, "Table should remain empty");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test NULL parameter handling
static void testNullParameters(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  VALUE_TYPE dummyValue = (VALUE_TYPE)0x1234;

  // Test operations with NULL table
  TEST_ASSERT(!UintptrVoidTable_insert(NULL, 42, dummyValue), "Insert with NULL table should fail");
  TEST_ASSERT(UintptrVoidTable_find(NULL, 42) == NULL, "Find with NULL table should fail");
  TEST_ASSERT(!UintptrVoidTable_remove(NULL, 42), "Remove with NULL table should fail");
  TEST_ASSERT(UintptrVoidTable_size(NULL) == 0, "Size of NULL table should be 0");
  TEST_ASSERT(UintptrVoidTable_isEmpty(NULL), "NULL table should be empty");

  // Test find with NULL output parameter
  UintptrVoidTable_insert(&table, 42, dummyValue);
  // Note: No longer takes output parameter

  // Test done with NULL (should not crash)
  UintptrVoidTable_done(NULL);

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test with extreme values and edge cases
static void testEdgeCases(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  // Test with maximum uintptr_t value (excluding tombstone)
  uintptr_t maxKey = UINTPTR_TABLE_TOMBSTONE_KEY - 1;
  VALUE_TYPE maxValue = (VALUE_TYPE)0xDEADBEEF;

  TEST_ASSERT(
      UintptrVoidTable_insert(&table, maxKey, maxValue), "Insert with max key should succeed");

  TEST_ASSERT((entry = UintptrVoidTable_find(&table, maxKey)) != NULL, "Should find max key");
  TEST_ASSERT_PTR_EQ(entry->value, maxValue, "Max key value should match");

  // Test with NULL value (should be allowed)
  uintptr_t nullValueKey = 123;
  TEST_ASSERT(
      UintptrVoidTable_insert(&table, nullValueKey, NULL), "Insert with NULL value should succeed");
  TEST_ASSERT(
      (entry = UintptrVoidTable_find(&table, nullValueKey)) != NULL,
      "Should find key with NULL value");
  TEST_ASSERT_PTR_EQ(entry->value, NULL, "NULL value should be preserved");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test iterator functionality
static void testIterator(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);

  // Test iterator on empty table
  UintptrVoidTableIterator iterator;
  TEST_ASSERT(
      UintptrVoidTable_createIterator(&table, &iterator), "Iterator creation should succeed");
  TEST_ASSERT(
      UintptrVoidTable_iteratorNext(&iterator) == NULL, "Empty table iterator should return NULL");

  // Insert some test data
  uintptr_t keys[] = {42, 100, 200, 300, 400};
  VALUE_TYPE values[] = {
      (VALUE_TYPE)0x1, (VALUE_TYPE)0x2, (VALUE_TYPE)0x3, (VALUE_TYPE)0x4, (VALUE_TYPE)0x5};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    TEST_ASSERT(UintptrVoidTable_insert(&table, keys[i], values[i]), "Insert should succeed");
  }

  // Test iteration over populated table
  TEST_ASSERT(
      UintptrVoidTable_createIterator(&table, &iterator), "Iterator creation should succeed");

  bool foundKeys[5] = {false, false, false, false, false};
  size_t entryCount = 0;

  UintptrVoidTableEntry *entry;
  while ((entry = UintptrVoidTable_iteratorNext(&iterator)) != NULL) {
    entryCount++;

    // Find which key this is
    bool keyFound = false;
    for (size_t i = 0; i < numKeys; i++) {
      if (entry->key == keys[i]) {
        TEST_ASSERT_PTR_EQ(entry->value, values[i], "Iterator value should match inserted value");
        TEST_ASSERT(!foundKeys[i], "Key should not be found twice");
        foundKeys[i] = true;
        keyFound = true;
        break;
      }
    }
    TEST_ASSERT(keyFound, "Iterator should only return valid keys");
  }

  TEST_ASSERT(entryCount == numKeys, "Iterator should return all entries");
  for (size_t i = 0; i < numKeys; i++) {
    TEST_ASSERT(foundKeys[i], "All keys should be found by iterator");
  }

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test iterator with tombstones
static void testIteratorWithTombstones(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);

  // Insert keys
  uintptr_t keys[] = {10, 20, 30, 40, 50};
  VALUE_TYPE values[] = {
      (VALUE_TYPE)0xA, (VALUE_TYPE)0xB, (VALUE_TYPE)0xC, (VALUE_TYPE)0xD, (VALUE_TYPE)0xE};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    UintptrVoidTable_insert(&table, keys[i], values[i]);
  }

  // Remove some keys to create tombstones
  TEST_ASSERT(UintptrVoidTable_remove(&table, keys[1]), "Remove should succeed"); // Remove 20
  TEST_ASSERT(UintptrVoidTable_remove(&table, keys[3]), "Remove should succeed"); // Remove 40

  // Test that iterator skips tombstones
  UintptrVoidTableIterator iterator;
  UintptrVoidTable_createIterator(&table, &iterator);

  uintptr_t expectedKeys[] = {10, 30, 50}; // Keys that should remain
  VALUE_TYPE expectedValues[] = {(VALUE_TYPE)0xA, (VALUE_TYPE)0xC, (VALUE_TYPE)0xE};
  size_t expectedCount = 3;

  bool foundKeys[3] = {false, false, false};
  size_t entryCount = 0;

  UintptrVoidTableEntry *entry;
  while ((entry = UintptrVoidTable_iteratorNext(&iterator)) != NULL) {
    entryCount++;

    bool keyFound = false;
    for (size_t i = 0; i < expectedCount; i++) {
      if (entry->key == expectedKeys[i]) {
        TEST_ASSERT_PTR_EQ(entry->value, expectedValues[i], "Value should match");
        foundKeys[i] = true;
        keyFound = true;
        break;
      }
    }
    TEST_ASSERT(keyFound, "Iterator should only return remaining valid keys");
  }

  TEST_ASSERT(entryCount == expectedCount, "Iterator should return only non-tombstone entries");
  for (size_t i = 0; i < expectedCount; i++) {
    TEST_ASSERT(foundKeys[i], "All remaining keys should be found");
  }

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test iterator with NULL parameters
static void testIteratorNullParameters(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableIterator iterator;

  // Test createIterator with NULL parameters
  TEST_ASSERT(
      !UintptrVoidTable_createIterator(NULL, &iterator),
      "Create iterator with NULL table should fail");
  TEST_ASSERT(
      !UintptrVoidTable_createIterator(&table, NULL),
      "Create iterator with NULL iterator should fail");

  // Test iteratorNext with NULL parameter
  TEST_ASSERT(
      UintptrVoidTable_iteratorNext(NULL) == NULL, "Iterator next with NULL should return NULL");

  // Test with uninitialized iterator (table = NULL)
  UintptrVoidTableIterator uninitIterator = {NULL, 0};
  TEST_ASSERT(
      UintptrVoidTable_iteratorNext(&uninitIterator) == NULL,
      "Uninitialized iterator should return NULL");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

int main(void) {
  testTableCreation();
  testBasicInsertAndFind();
  testUpdateExisting();
  testRemoval();
  testQuadraticProbing();
  testTableGrowth();
  testInvalidKeys();
  testNullParameters();
  testEdgeCases();
  testIterator();
  testIteratorWithTombstones();
  testIteratorNullParameters();

  return 0;
}
