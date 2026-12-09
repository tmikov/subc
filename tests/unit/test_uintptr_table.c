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
  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;
  uintptr_t key1 = 42;
  uintptr_t key2 = 100;

  UintptrVoidTable_set(&table, key1, value1);
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1 after insert");
  TEST_ASSERT(!UintptrVoidTable_isEmpty(&table), "Table should not be empty");

  UintptrVoidTable_set(&table, key2, value2);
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

/// Test insertKey function with inserted parameter
static void testInsertKey(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;
  bool inserted;

  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;
  uintptr_t key = 42;

  // Test first insertion
  entry = UintptrVoidTable_insertKey(&table, key, &inserted);
  TEST_ASSERT(entry != NULL, "insertKey should return valid entry");
  TEST_ASSERT(inserted, "First insertion should set inserted to true");
  entry->value = value1;
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1 after first insert");

  // Test second insertion with same key
  entry = UintptrVoidTable_insertKey(&table, key, &inserted);
  TEST_ASSERT(entry != NULL, "insertKey should return valid entry for existing key");
  TEST_ASSERT(!inserted, "Second insertion should set inserted to false");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Entry should have previous value");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should still be 1");

  // Update the value
  entry->value = value2;
  entry = UintptrVoidTable_find(&table, key);
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Value should be updated");

  // Test insertKey without inserted parameter
  uintptr_t key2 = 100;
  entry = UintptrVoidTable_insertKey(&table, key2, NULL);
  TEST_ASSERT(entry != NULL, "insertKey should work with NULL inserted parameter");
  entry->value = value1;
  TEST_ASSERT(UintptrVoidTable_size(&table) == 2, "Size should be 2");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test updating existing keys
static void testUpdateExisting(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;
  uintptr_t key = 42;

  // Insert initial value
  UintptrVoidTable_set(&table, key, value1);
  TEST_ASSERT(UintptrVoidTable_size(&table) == 1, "Size should be 1");

  // Update with new value
  UintptrVoidTable_set(&table, key, value2);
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

  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;
  uintptr_t key1 = 42;
  uintptr_t key2 = 100;

  // Insert two values
  UintptrVoidTable_set(&table, key1, value1);
  UintptrVoidTable_set(&table, key2, value2);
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
  void *value3 = (void *)0x9ABC;
  UintptrVoidTable_set(&table, key3, value3);
  TEST_ASSERT(UintptrVoidTable_size(&table) == 2, "Size should be 2");

  // A reinserted key starts with a zero value, not the value it had before removal
  bool inserted;
  entry = UintptrVoidTable_insertKey(&table, key1, &inserted);
  TEST_ASSERT(inserted, "Removed key should be inserted again");
  TEST_ASSERT_PTR_EQ(entry->value, NULL, "Reinserted key should have a zero value");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Count the probes a lookup of an existing key takes, following the table's probe sequence.
/// \param table Table containing the key
/// \param key Key to look up
/// \return Number of slots examined, including the one holding the key
static size_t countProbes(const UintptrVoidTable *table, uintptr_t key);

/// Find keys whose home slot is the same in a table of the given capacity.
/// \param capacity Table capacity (a power of 2)
/// \param keys Receives \p count keys sharing the home slot of the first one
/// \param count Number of keys to find
static void findCollidingKeys(size_t capacity, uintptr_t *keys, size_t count) {
  uintptr_t key = 1;
  size_t home = UintptrVoidTable_hashKey(&key) & (capacity - 1);
  keys[0] = key;
  for (size_t found = 1; found < count;) {
    ++key;
    if ((UintptrVoidTable_hashKey(&key) & (capacity - 1)) == home)
      keys[found++] = key;
  }
}

/// Test quadratic probing with keys that share a home slot, including removing from the middle
/// of a probe chain.
static void testQuadraticProbing(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  enum { COUNT = 5 };
  uintptr_t keys[COUNT];
  findCollidingKeys(table.capacity_, keys, COUNT);
  void *values[] = {(void *)0x1, (void *)0x2, (void *)0x3, (void *)0x4, (void *)0x5};

  for (size_t i = 0; i < COUNT; ++i)
    UintptrVoidTable_set(&table, keys[i], values[i]);
  TEST_ASSERT(UintptrVoidTable_size(&table) == COUNT, "All keys should be inserted");
  TEST_ASSERT(table.capacity_ == 256, "The table should not have grown");

  // The keys really collide: they take 1, 2, ..., COUNT probes.
  for (size_t i = 0; i < COUNT; ++i) {
    TEST_ASSERT(countProbes(&table, keys[i]) == i + 1, "Each key should be one probe further");
    TEST_ASSERT(
        (entry = UintptrVoidTable_find(&table, keys[i])) != NULL, "Should find inserted key");
    TEST_ASSERT_PTR_EQ(entry->value, values[i], "Found value should match");
  }

  // Removing a key in the middle of the chain must not cut off the keys after it.
  TEST_ASSERT(UintptrVoidTable_remove(&table, keys[1]), "Should remove a key in the chain");
  TEST_ASSERT(UintptrVoidTable_find(&table, keys[1]) == NULL, "Removed key should be gone");
  for (size_t i = 2; i < COUNT; ++i) {
    TEST_ASSERT((entry = UintptrVoidTable_find(&table, keys[i])) != NULL, "Keys after it remain");
    TEST_ASSERT_PTR_EQ(entry->value, values[i], "Their values remain");
  }
  // Re-inserting reuses the tombstone.
  UintptrVoidTable_set(&table, keys[1], values[1]);
  TEST_ASSERT(countProbes(&table, keys[1]) == 2, "Re-inserted key should reuse its old slot");
  TEST_ASSERT(table.tombstones_ == 0, "The tombstone should be reused");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test table growth and rehashing
static void testTableGrowth(void) {
  UintptrVoidTable table;
  UintptrVoidTable_initWithCapacity(&table, 16);
  UintptrVoidTableEntry *entry;

  // Insert enough keys to trigger growth (>= 3/4 of capacity)
  const size_t numKeys = 20;
  uintptr_t keys[20];
  void *values[20];

  // Generate unique keys and values
  for (size_t i = 0; i < numKeys; i++) {
    keys[i] = i + 1; // Start from 1 to avoid empty key
    values[i] = (void *)(uintptr_t)(0x1000 + i);
  }

  // Insert all keys
  for (size_t i = 0; i < numKeys; i++) {
    UintptrVoidTable_set(&table, keys[i], values[i]);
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

/// Test that NULL objects and sentinel keys are rejected by assertions.
static void testNullParameters(void) {
#ifndef NDEBUG
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableIterator iterator;

  TEST_ASSERT_ABORTS(UintptrVoidTable_size(NULL), "size(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_isEmpty(NULL), "isEmpty(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_done(NULL), "done(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_clear(NULL), "clear(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_find(NULL, 1), "find(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_remove(NULL, 1), "remove(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_insertKey(NULL, 1, NULL), "insertKey(NULL) should assert");
  TEST_ASSERT_ABORTS(
      UintptrVoidTable_createIterator(NULL, &iterator), "createIterator(NULL table) should assert");
  TEST_ASSERT_ABORTS(
      UintptrVoidTable_createIterator(&table, NULL), "createIterator(NULL iterator) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_iteratorNext(NULL), "iteratorNext(NULL) should assert");
  TEST_ASSERT_ABORTS(UintptrVoidTable_find(&table, 0), "the empty key should assert");
  TEST_ASSERT_ABORTS(
      UintptrVoidTable_insertKey(&table, ~(uintptr_t)0, NULL), "the tombstone key should assert");

  UintptrVoidTable_done(&table);
#endif
  TEST_PASS();
}

/// Test with extreme values and edge cases
static void testEdgeCases(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTableEntry *entry;

  // Test with maximum uintptr_t value (excluding tombstone)
  uintptr_t maxKey = ~(uintptr_t)0 - 1;
  void *maxValue = (void *)0xDEADBEEF;

  UintptrVoidTable_set(&table, maxKey, maxValue);

  TEST_ASSERT((entry = UintptrVoidTable_find(&table, maxKey)) != NULL, "Should find max key");
  TEST_ASSERT_PTR_EQ(entry->value, maxValue, "Max key value should match");

  // Test with NULL value (should be allowed)
  uintptr_t nullValueKey = 123;
  UintptrVoidTable_set(&table, nullValueKey, NULL);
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
  UintptrVoidTable_createIterator(&table, &iterator);
  TEST_ASSERT(
      UintptrVoidTable_iteratorNext(&iterator) == NULL, "Empty table iterator should return NULL");

  // Insert some test data
  uintptr_t keys[] = {42, 100, 200, 300, 400};
  void *values[] = {(void *)0x1, (void *)0x2, (void *)0x3, (void *)0x4, (void *)0x5};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    UintptrVoidTable_set(&table, keys[i], values[i]);
  }

  // Test iteration over populated table
  UintptrVoidTable_createIterator(&table, &iterator);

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
  void *values[] = {(void *)0xA, (void *)0xB, (void *)0xC, (void *)0xD, (void *)0xE};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    UintptrVoidTable_set(&table, keys[i], values[i]);
  }

  // Remove some keys to create tombstones
  TEST_ASSERT(UintptrVoidTable_remove(&table, keys[1]), "Remove should succeed"); // Remove 20
  TEST_ASSERT(UintptrVoidTable_remove(&table, keys[3]), "Remove should succeed"); // Remove 40

  // Test that iterator skips tombstones
  UintptrVoidTableIterator iterator;
  UintptrVoidTable_createIterator(&table, &iterator);

  uintptr_t expectedKeys[] = {10, 30, 50}; // Keys that should remain
  void *expectedValues[] = {(void *)0xA, (void *)0xC, (void *)0xE};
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

/// Test that done() frees the entry array and that a second done() is harmless (the leak is
/// caught by LeakSanitizer).
static void testDoneTwice(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);
  UintptrVoidTable_set(&table, 42, (void *)0x1);

  UintptrVoidTable_done(&table);
  TEST_ASSERT(table.entries_ == NULL, "done should release the entries");
  TEST_ASSERT(table.capacity_ == 0 && table.count_ == 0, "done should reset the table");
  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test that tiny capacities are rounded up, so that a probe for a missing key always reaches an
/// empty slot. With capacity 1, 2 or 4 the table used to fill up completely and loop forever.
static void testSmallCapacity(void) {
  for (size_t capacity = 1; capacity <= 8; capacity *= 2) {
    UintptrVoidTable table;
    UintptrVoidTable_initWithCapacity(&table, capacity);
    TEST_ASSERT(table.capacity_ >= 8, "capacity should be at least 8");

    for (uintptr_t key = 1; key <= 20; ++key) {
      UintptrVoidTable_set(&table, key, (void *)key);
      TEST_ASSERT(UintptrVoidTable_find(&table, 1000) == NULL, "missing key should not be found");
      TEST_ASSERT(table.count_ < table.capacity_, "table should never be full");
    }
    for (uintptr_t key = 1; key <= 20; ++key) {
      UintptrVoidTableEntry *entry = UintptrVoidTable_find(&table, key);
      TEST_ASSERT(entry != NULL && entry->value == (void *)key, "all keys should be found");
    }
    UintptrVoidTable_done(&table);
  }
  TEST_PASS();
}

/// Test that removing and reinserting keys reuses the space of the tombstones instead of growing
/// the table.
static void testTombstoneChurn(void) {
  UintptrVoidTable table;
  UintptrVoidTable_initWithCapacity(&table, 64);

  // A few live keys that must survive the in-place rehashes.
  for (uintptr_t key = 1; key <= 10; ++key)
    UintptrVoidTable_set(&table, key, (void *)key);

  for (uintptr_t key = 1000; key < 101000; ++key) {
    UintptrVoidTable_set(&table, key, (void *)key);
    TEST_ASSERT(UintptrVoidTable_remove(&table, key), "remove should succeed");
  }

  TEST_ASSERT(table.capacity_ == 64, "capacity should not grow with only tombstones added");
  TEST_ASSERT(UintptrVoidTable_size(&table) == 10, "live keys should remain");
  for (uintptr_t key = 1; key <= 10; ++key) {
    UintptrVoidTableEntry *entry = UintptrVoidTable_find(&table, key);
    TEST_ASSERT(entry != NULL && entry->value == (void *)key, "live keys should be found");
  }

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

static size_t countProbes(const UintptrVoidTable *table, uintptr_t key) {
  size_t mask = table->capacity_ - 1;
  size_t index = UintptrVoidTable_hashKey(&key) & mask;
  size_t probes = 1;
  for (size_t step = 1; table->entries_[index].key != key; ++step) {
    index = (index + step) & mask;
    ++probes;
  }
  return probes;
}

/// Test that aligned pointer-like keys spread over the table. The old hash (key * 37) kept the
/// zero low bits of aligned keys, so only 1/alignment of the slots were ever used as home slots.
static void testAlignedKeySpread(void) {
  static const uintptr_t aligns[] = {8, 16, 64, 4096};
  for (size_t a = 0; a < sizeof(aligns) / sizeof(aligns[0]); ++a) {
    UintptrVoidTable table;
    UintptrVoidTable_init(&table);

    const size_t numKeys = 500;
    const uintptr_t base = (uintptr_t)0x10000000;
    for (size_t i = 0; i < numKeys; ++i)
      UintptrVoidTable_set(&table, base + i * aligns[a], NULL);

    size_t probes = 0;
    for (size_t i = 0; i < numKeys; ++i)
      probes += countProbes(&table, base + i * aligns[a]);
    // A well-distributed hash averages about 1.5 probes per lookup at this load (~0.5).
    TEST_ASSERT(probes < numKeys * 2, "aligned keys should average fewer than 2 probes");

    UintptrVoidTable_done(&table);
  }
  TEST_PASS();
}

/// Test clear() on a populated table, with tombstones.
static void testClearPopulated(void) {
  UintptrVoidTable table;
  UintptrVoidTable_init(&table);

  for (uintptr_t key = 1; key <= 300; ++key)
    UintptrVoidTable_set(&table, key, (void *)key);
  for (uintptr_t key = 1; key <= 300; key += 3)
    UintptrVoidTable_remove(&table, key);
  size_t capacity = table.capacity_;

  UintptrVoidTable_clear(&table);
  TEST_ASSERT(UintptrVoidTable_isEmpty(&table), "clear should empty the table");
  TEST_ASSERT(table.capacity_ == capacity && table.tombstones_ == 0, "clear keeps the capacity");
  for (uintptr_t key = 1; key <= 300; ++key)
    TEST_ASSERT(UintptrVoidTable_find(&table, key) == NULL, "cleared keys should be gone");
  UintptrVoidTableIterator iterator;
  UintptrVoidTable_createIterator(&table, &iterator);
  TEST_ASSERT(UintptrVoidTable_iteratorNext(&iterator) == NULL, "a cleared table has no entries");

  bool inserted;
  UintptrVoidTable_insertKey(&table, 7, &inserted)->value = (void *)70;
  TEST_ASSERT(inserted && UintptrVoidTable_size(&table) == 1, "insert after clear");
  TEST_ASSERT(UintptrVoidTable_find(&table, 7)->value == (void *)70, "find after clear");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

/// Test removing entries while iterating, which the iterator allows.
static void testRemoveDuringIteration(void) {
  UintptrVoidTable table;
  UintptrVoidTable_initWithCapacity(&table, 16);

  enum { N = 100 };
  for (uintptr_t key = 1; key <= N; ++key)
    UintptrVoidTable_set(&table, key, (void *)key);

  bool seen[N + 1] = {false};
  size_t visited = 0;
  UintptrVoidTableIterator iterator;
  UintptrVoidTable_createIterator(&table, &iterator);
  UintptrVoidTableEntry *entry;
  while ((entry = UintptrVoidTable_iteratorNext(&iterator)) != NULL) {
    uintptr_t key = entry->key;
    TEST_ASSERT(key >= 1 && key <= N && !seen[key], "each key is visited once");
    TEST_ASSERT(entry->value == (void *)key, "the entry is intact");
    seen[key] = true;
    ++visited;
    // Remove the current entry when it is even, and also an odd key that is ahead of or behind
    // the iterator.
    if (key % 2 == 0)
      TEST_ASSERT(UintptrVoidTable_remove(&table, key), "remove the current entry");
    if (key % 10 == 0)
      UintptrVoidTable_remove(&table, key + 1);
  }
  // Every key is visited, except odd keys removed before the iterator reached them.
  size_t expectedLeft = 0;
  for (uintptr_t key = 1; key <= N; ++key) {
    bool removedOdd = key % 2 == 1 && key % 10 == 1 && key > 1;
    TEST_ASSERT(seen[key] || removedOdd, "keys not removed are visited");
    if (key % 2 == 1 && !removedOdd) {
      ++expectedLeft;
      TEST_ASSERT(UintptrVoidTable_find(&table, key) != NULL, "odd keys remain");
    }
  }
  TEST_ASSERT(visited <= N && UintptrVoidTable_size(&table) == expectedLeft, "sizes agree");

  UintptrVoidTable_done(&table);
  TEST_PASS();
}

int test_uintptr_table_main(void) {
  testTableCreation();
  testBasicInsertAndFind();
  testInsertKey();
  testUpdateExisting();
  testRemoval();
  testQuadraticProbing();
  testTableGrowth();
  testNullParameters();
  testEdgeCases();
  testIterator();
  testIteratorWithTombstones();
  testDoneTwice();
  testSmallCapacity();
  testTombstoneChurn();
  testAlignedKeySpread();
  testClearPopulated();
  testRemoveDuringIteration();

  return 0;
}
