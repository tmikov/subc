#include "test_common.h"

#include "StringRef.h"
#include "StringRefVoidTable.h"

#include <string.h>

/// Test table creation and basic properties
static void testTableCreation(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);

  TEST_ASSERT(StringRefVoidTable_size(&table) == 0, "New table should be empty");
  TEST_ASSERT(StringRefVoidTable_isEmpty(&table), "New table should report as empty");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test basic insertion and lookup
static void testBasicInsertAndFind(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  // Test insertion
  const char *str1 = "hello";
  const char *str2 = "world";
  StringRef key1 = StringRef_fromCString(str1);
  StringRef key2 = StringRef_fromCString(str2);
  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;

  StringRefVoidTable_set(&table, key1, value1);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be 1 after insert");
  TEST_ASSERT(!StringRefVoidTable_isEmpty(&table), "Table should not be empty");

  StringRefVoidTable_set(&table, key2, value2);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 2, "Size should be 2 after two inserts");

  // Test lookup
  TEST_ASSERT((entry = StringRefVoidTable_find(&table, key1)) != NULL, "Should find first key");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Found value should match inserted value");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, key2)) != NULL, "Should find second key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Found value should match inserted value");

  // Test non-existent key
  StringRef key3 = StringRef_fromCString("nonexistent");
  TEST_ASSERT(StringRefVoidTable_find(&table, key3) == NULL, "Should not find non-existent key");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test insertKey function with inserted parameter
static void testInsertKey(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;
  bool inserted;

  const char *str = "test_key";
  StringRef key = StringRef_fromCString(str);
  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;

  // Test first insertion
  entry = StringRefVoidTable_insertKey(&table, key, &inserted);
  TEST_ASSERT(entry != NULL, "insertKey should return valid entry");
  TEST_ASSERT(inserted, "First insertion should set inserted to true");
  entry->value = value1;
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be 1 after first insert");

  // Test second insertion with same key
  entry = StringRefVoidTable_insertKey(&table, key, &inserted);
  TEST_ASSERT(entry != NULL, "insertKey should return valid entry for existing key");
  TEST_ASSERT(!inserted, "Second insertion should set inserted to false");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Entry should have previous value");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should still be 1");

  // Update the value
  entry->value = value2;
  entry = StringRefVoidTable_find(&table, key);
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Value should be updated");

  // Test insertKey without inserted parameter
  const char *str2 = "another_key";
  StringRef key2 = StringRef_fromCString(str2);
  entry = StringRefVoidTable_insertKey(&table, key2, NULL);
  TEST_ASSERT(entry != NULL, "insertKey should work with NULL inserted parameter");
  entry->value = value1;
  TEST_ASSERT(StringRefVoidTable_size(&table) == 2, "Size should be 2");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test with substrings (non-null-terminated strings)
static void testSubstrings(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  const char *fullString = "Hello, World!";

  // Create substring references
  StringRef hello = StringRef_fromData(fullString, 5); // "Hello"
  StringRef world = StringRef_fromData(fullString + 7, 5); // "World"
  StringRef comma = StringRef_fromData(fullString + 5, 1); // ","

  void *value1 = (void *)0x1111;
  void *value2 = (void *)0x2222;
  void *value3 = (void *)0x3333;

  // Insert substrings
  StringRefVoidTable_set(&table, hello, value1);
  StringRefVoidTable_set(&table, world, value2);
  StringRefVoidTable_set(&table, comma, value3);

  TEST_ASSERT(StringRefVoidTable_size(&table) == 3, "Should have 3 entries");

  // Verify lookups
  TEST_ASSERT((entry = StringRefVoidTable_find(&table, hello)) != NULL, "Should find 'Hello'");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Value for 'Hello' should match");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, world)) != NULL, "Should find 'World'");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Value for 'World' should match");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, comma)) != NULL, "Should find ','");
  TEST_ASSERT_PTR_EQ(entry->value, value3, "Value for ',' should match");

  // Test that different StringRef to same content finds the entry
  StringRef hello2 = StringRef_fromCString("Hello");
  TEST_ASSERT(
      (entry = StringRefVoidTable_find(&table, hello2)) != NULL,
      "Should find entry with different StringRef to same content");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Value should match original");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test updating existing keys
static void testUpdateExisting(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  const char *str = "update_me";
  StringRef key = StringRef_fromCString(str);
  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;

  // Insert initial value
  StringRefVoidTable_set(&table, key, value1);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be 1");

  // Update with new value
  StringRefVoidTable_set(&table, key, value2);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should still be 1 after update");

  // Verify updated value
  TEST_ASSERT((entry = StringRefVoidTable_find(&table, key)) != NULL, "Should find updated key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Found value should be updated value");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test removal and tombstones
static void testRemoval(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  const char *str1 = "remove_me";
  const char *str2 = "keep_me";
  StringRef key1 = StringRef_fromCString(str1);
  StringRef key2 = StringRef_fromCString(str2);
  void *value1 = (void *)0x1234;
  void *value2 = (void *)0x5678;

  // Insert two values
  StringRefVoidTable_set(&table, key1, value1);
  StringRefVoidTable_set(&table, key2, value2);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 2, "Size should be 2");

  // Remove first key
  TEST_ASSERT(StringRefVoidTable_remove(&table, key1), "Remove should succeed");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be 1 after removal");

  // Verify removal
  TEST_ASSERT(StringRefVoidTable_find(&table, key1) == NULL, "Should not find removed key");
  TEST_ASSERT(
      (entry = StringRefVoidTable_find(&table, key2)) != NULL, "Should still find second key");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Second value should be unchanged");

  // Remove non-existent key
  StringRef key3 = StringRef_fromCString("nonexistent");
  TEST_ASSERT(!StringRefVoidTable_remove(&table, key3), "Removing non-existent key should fail");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be unchanged");

  // Test tombstone reuse by inserting new key
  const char *str3 = "new_key";
  StringRef key3_new = StringRef_fromCString(str3);
  void *value3 = (void *)0x9ABC;
  StringRefVoidTable_set(&table, key3_new, value3);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 2, "Size should be 2");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test with empty strings
static void testEmptyStrings(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  // Test with empty string
  StringRef empty = StringRef_fromCString("");
  void *emptyValue = (void *)0xEEEE;

  StringRefVoidTable_set(&table, empty, emptyValue);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Should be able to insert empty string");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, empty)) != NULL, "Should find empty string");
  TEST_ASSERT_PTR_EQ(entry->value, emptyValue, "Empty string value should match");

  // Test removal of empty string
  TEST_ASSERT(StringRefVoidTable_remove(&table, empty), "Should be able to remove empty string");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 0, "Table should be empty after removal");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test that a zero-length key is not confused with the empty or tombstone sentinel, whose
/// length is also 0.
static void testEmptyStringSentinels(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRef empty = StringRef_fromCString("");

  TEST_ASSERT(StringRefVoidTable_find(&table, empty) == NULL, "\"\" should not be found");
  TEST_ASSERT(!StringRefVoidTable_remove(&table, empty), "\"\" should not be removed");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 0, "Size should stay 0");

  // Find a key whose home slot is the home slot of "", so that a tombstone ends up in front of
  // "" on its probe sequence.
  size_t mask = table.capacity_ - 1;
  char buf[32];
  StringRef other;
  for (unsigned i = 0;; ++i) {
    snprintf(buf, sizeof(buf), "k%u", i);
    other = StringRef_fromCString(buf);
    if ((StringRefKey_hashKey(&other) & mask) == (StringRefKey_hashKey(&empty) & mask))
      break;
  }

  StringRefVoidTable_set(&table, other, (void *)0x1);
  StringRefVoidTable_set(&table, empty, (void *)0x2);
  TEST_ASSERT(StringRefVoidTable_remove(&table, other), "Remove should succeed");
  TEST_ASSERT(StringRefVoidTable_find(&table, other) == NULL, "Removed key should be gone");

  bool inserted;
  StringRefVoidTableEntry *entry = StringRefVoidTable_insertKey(&table, empty, &inserted);
  TEST_ASSERT(!inserted, "\"\" should be found past the tombstone, not inserted again");
  TEST_ASSERT_PTR_EQ(entry->value, (void *)0x2, "\"\" should keep its value");
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Size should be 1");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test table growth and rehashing
static void testTableGrowth(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  // Insert enough keys to trigger growth
  // Initial capacity is 256, so insert 200+ keys to ensure growth
  const size_t numKeys = 300;
  char keys[300][32];
  void *values[300];

  // Generate unique keys and values
  for (size_t i = 0; i < numKeys; i++) {
    snprintf(keys[i], sizeof(keys[i]), "key_%zu", i);
    values[i] = (void *)(uintptr_t)(0x1000 + i);
  }

  // Insert all keys
  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(keys[i]);
    StringRefVoidTable_set(&table, key, values[i]);
  }
  TEST_ASSERT(StringRefVoidTable_size(&table) == numKeys, "All keys should be inserted");

  // Verify all keys are still findable after potential growth
  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(keys[i]);
    TEST_ASSERT(
        (entry = StringRefVoidTable_find(&table, key)) != NULL, "Should find key after growth");
    TEST_ASSERT_PTR_EQ(entry->value, values[i], "Value should be preserved after growth");
  }

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test case sensitivity
static void testCaseSensitivity(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);

  StringRef lower = StringRef_fromCString("hello");
  StringRef upper = StringRef_fromCString("HELLO");
  StringRef mixed = StringRef_fromCString("HeLLo");

  void *value1 = (void *)0x1111;
  void *value2 = (void *)0x2222;
  void *value3 = (void *)0x3333;

  // StringRef comparison should be case-sensitive
  StringRefVoidTable_set(&table, lower, value1);
  StringRefVoidTable_set(&table, upper, value2);
  StringRefVoidTable_set(&table, mixed, value3);

  TEST_ASSERT(StringRefVoidTable_size(&table) == 3, "All three keys should be distinct");

  StringRefVoidTableEntry *entry;
  TEST_ASSERT((entry = StringRefVoidTable_find(&table, lower)) != NULL, "Should find lowercase");
  TEST_ASSERT_PTR_EQ(entry->value, value1, "Lowercase value should match");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, upper)) != NULL, "Should find uppercase");
  TEST_ASSERT_PTR_EQ(entry->value, value2, "Uppercase value should match");

  TEST_ASSERT((entry = StringRefVoidTable_find(&table, mixed)) != NULL, "Should find mixed case");
  TEST_ASSERT_PTR_EQ(entry->value, value3, "Mixed case value should match");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test with NULL value
static void testNullValue(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  StringRef key = StringRef_fromCString("null_value_key");

  // Test with NULL value (should be allowed)
  StringRefVoidTable_set(&table, key, NULL);
  TEST_ASSERT(
      (entry = StringRefVoidTable_find(&table, key)) != NULL, "Should find key with NULL value");
  TEST_ASSERT_PTR_EQ(entry->value, NULL, "NULL value should be preserved");

  // Update to non-NULL value
  void *newValue = (void *)0xABCD;
  StringRefVoidTable_set(&table, key, newValue);
  TEST_ASSERT(
      (entry = StringRefVoidTable_find(&table, key)) != NULL, "Should find key after update");
  TEST_ASSERT_PTR_EQ(entry->value, newValue, "Updated value should match");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test iterator functionality
static void testIterator(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);

  // Test iterator on empty table
  StringRefVoidTableIterator iterator;
  StringRefVoidTable_createIterator(&table, &iterator);
  TEST_ASSERT(
      StringRefVoidTable_iteratorNext(&iterator) == NULL,
      "Empty table iterator should return NULL");

  // Insert some test data
  const char *keys[] = {"first", "second", "third", "fourth", "fifth"};
  void *values[] = {(void *)0x1, (void *)0x2, (void *)0x3, (void *)0x4, (void *)0x5};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(keys[i]);
    StringRefVoidTable_set(&table, key, values[i]);
  }

  // Test iteration over populated table
  StringRefVoidTable_createIterator(&table, &iterator);

  bool foundKeys[5] = {false, false, false, false, false};
  size_t entryCount = 0;

  StringRefVoidTableEntry *entry;
  while ((entry = StringRefVoidTable_iteratorNext(&iterator)) != NULL) {
    entryCount++;

    // Find which key this is
    bool keyFound = false;
    for (size_t i = 0; i < numKeys; i++) {
      if (StringRef_equals(entry->key, StringRef_fromCString(keys[i]))) {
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

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test iterator with tombstones
static void testIteratorWithTombstones(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);

  // Insert keys
  const char *keys[] = {"a", "b", "c", "d", "e"};
  void *values[] = {(void *)0xA, (void *)0xB, (void *)0xC, (void *)0xD, (void *)0xE};
  size_t numKeys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(keys[i]);
    StringRefVoidTable_set(&table, key, values[i]);
  }

  // Remove some keys to create tombstones
  StringRef keyB = StringRef_fromCString(keys[1]);
  StringRef keyD = StringRef_fromCString(keys[3]);
  TEST_ASSERT(StringRefVoidTable_remove(&table, keyB), "Remove should succeed"); // Remove b
  TEST_ASSERT(StringRefVoidTable_remove(&table, keyD), "Remove should succeed"); // Remove d

  // Test that iterator skips tombstones
  StringRefVoidTableIterator iterator;
  StringRefVoidTable_createIterator(&table, &iterator);

  const char *expectedKeys[] = {"a", "c", "e"}; // Keys that should remain
  void *expectedValues[] = {(void *)0xA, (void *)0xC, (void *)0xE};
  size_t expectedCount = 3;

  bool foundKeys[3] = {false, false, false};
  size_t entryCount = 0;

  StringRefVoidTableEntry *entry;
  while ((entry = StringRefVoidTable_iteratorNext(&iterator)) != NULL) {
    entryCount++;

    bool keyFound = false;
    for (size_t i = 0; i < expectedCount; i++) {
      if (StringRef_equals(entry->key, StringRef_fromCString(expectedKeys[i]))) {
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

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test with very long strings
static void testLongStrings(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  // Create a very long string
  char longStr[1024];
  memset(longStr, 'x', sizeof(longStr) - 1);
  longStr[sizeof(longStr) - 1] = '\0';

  StringRef longKey = StringRef_fromCString(longStr);
  void *longValue = (void *)0x10000;

  StringRefVoidTable_set(&table, longKey, longValue);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 1, "Should handle long string");

  TEST_ASSERT(
      (entry = StringRefVoidTable_find(&table, longKey)) != NULL, "Should find long string");
  TEST_ASSERT_PTR_EQ(entry->value, longValue, "Long string value should match");

  // Test with a slightly different long string, in its own buffer: the table refers to the
  // characters of longStr, so they must not change.
  char otherStr[1024];
  memcpy(otherStr, longStr, sizeof(otherStr));
  otherStr[500] = 'y'; // Change one character
  StringRef differentLongKey = StringRef_fromCString(otherStr);
  void *differentValue = (void *)0x20000;

  StringRefVoidTable_set(&table, differentLongKey, differentValue);
  TEST_ASSERT(StringRefVoidTable_size(&table) == 2, "Should have two distinct long strings");
  TEST_ASSERT(
      StringRefVoidTable_find(&table, longKey)->value == longValue &&
          StringRefVoidTable_find(&table, differentLongKey)->value == differentValue,
      "Both long strings should be found with their values");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test collision handling with similar strings
static void testCollisions(void) {
  StringRefVoidTable table;
  StringRefVoidTable_init(&table);
  StringRefVoidTableEntry *entry;

  // These strings are designed to potentially have similar hash values
  const char *similarKeys[] = {
      "abc", "bac", "cab", "acb", "bca", "cba", "xyz", "xzy", "yxz", "yzx", "zxy", "zyx"};
  size_t numKeys = sizeof(similarKeys) / sizeof(similarKeys[0]);

  // Insert all keys
  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(similarKeys[i]);
    void *value = (void *)(uintptr_t)(0x100 + i);
    StringRefVoidTable_set(&table, key, value);
  }

  TEST_ASSERT(StringRefVoidTable_size(&table) == numKeys, "All keys should be inserted");

  // Verify all keys can be found
  for (size_t i = 0; i < numKeys; i++) {
    StringRef key = StringRef_fromCString(similarKeys[i]);
    TEST_ASSERT(
        (entry = StringRefVoidTable_find(&table, key)) != NULL,
        "Should find key despite potential collisions");
    void *expectedValue = (void *)(uintptr_t)(0x100 + i);
    TEST_ASSERT_PTR_EQ(entry->value, expectedValue, "Value should match");
  }

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

/// Test clear() on a populated table: the StringRef keys are gone, and the same strings can be
/// inserted again.
static void testClearPopulated(void) {
  StringRefVoidTable table;
  StringRefVoidTable_initWithCapacity(&table, 8);
  const char *words[] = {"alpha", "beta", "gamma", "delta", "epsilon", "zeta", "eta", "theta"};
  size_t n = sizeof(words) / sizeof(words[0]);

  for (size_t i = 0; i < n; ++i)
    StringRefVoidTable_set(&table, StringRef_fromCString(words[i]), (void *)(uintptr_t)(i + 1));
  StringRefVoidTable_remove(&table, StringRef_fromCString("beta"));

  StringRefVoidTable_clear(&table);
  TEST_ASSERT(StringRefVoidTable_isEmpty(&table), "clear should empty the table");
  for (size_t i = 0; i < n; ++i) {
    TEST_ASSERT(
        StringRefVoidTable_find(&table, StringRef_fromCString(words[i])) == NULL,
        "cleared keys should be gone");
  }
  bool inserted;
  StringRefVoidTable_insertKey(&table, StringRef_fromCString("gamma"), &inserted);
  TEST_ASSERT(inserted && StringRefVoidTable_size(&table) == 1, "insert after clear");

  StringRefVoidTable_done(&table);
  TEST_PASS();
}

int test_stringref_void_table_main(void) {
  testTableCreation();
  testBasicInsertAndFind();
  testInsertKey();
  testSubstrings();
  testUpdateExisting();
  testRemoval();
  testEmptyStrings();
  testEmptyStringSentinels();
  testTableGrowth();
  testCaseSensitivity();
  testNullValue();
  testIterator();
  testIteratorWithTombstones();
  testClearPopulated();
  testLongStrings();
  testCollisions();

  return 0;
}