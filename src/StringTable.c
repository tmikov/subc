#include "StringTable.h"
#include <assert.h>
#include <string.h>

void StringTable_init(StringTable *table, BumpAlloc *allocator) {
  assert(table != NULL && "Table cannot be NULL");
  assert(allocator != NULL && "Allocator cannot be NULL");

  StringTable_initWithCapacity(table, allocator, 256);
}

void StringTable_initWithCapacity(StringTable *table, BumpAlloc *allocator, size_t capacity) {
  assert(table != NULL && "Table cannot be NULL");
  assert(allocator != NULL && "Allocator cannot be NULL");

  StringRefVoidTable_initWithCapacity(&table->table, NULL, capacity);
  table->allocator = allocator;
}

void StringTable_done(StringTable *table) {
  assert(table != NULL && "Table cannot be NULL");

  // Just clean up the hash table. The BumpAlloc is not owned by us.
  StringRefVoidTable_done(&table->table);
  table->allocator = NULL;
}

const UniqString *StringTable_getString(StringTable *table, StringRef key) {
  assert(table != NULL && "Table cannot be NULL");
  assert(key.data != NULL && "key.data cannot be NULL");

  bool inserted = false;
  StringRefVoidTableEntry *entry = StringRefVoidTable_insertKey(&table->table, key, &inserted);
  assert(entry != NULL && "insertKey should never return NULL for valid keys");

  if (inserted) {
    // This is a new string, we need to allocate and intern it

    // Allocate space for UniqStringM + string data + null terminator
    size_t allocSize = sizeof(UniqStringM) + key.length + 1;
    UniqStringM *uniqStr = BumpAlloc_alloc(table->allocator, allocSize);

    // Copy the string data
    memcpy(uniqStr->data, key.data, key.length);
    uniqStr->data[key.length] = '\0';

    // Set up the StringRef to point to our copy
    uniqStr->str.data = uniqStr->data;
    uniqStr->str.length = key.length;

    // Update the hash table entry to use our interned string
    // This is the key trick: the hash table key now points to the interned data
    entry->key = uniqStr->str;
    entry->value = uniqStr;
  }

  return (UniqString *)entry->value;
}
