/// Generated from HashTable.templ.c.
/// hash: 45195ac111acc97c6ff487fb52c66651
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=0
/// -DHASHTABLE_TEMPL=STRINGREF_VOID_TABLE
/// -DHashTable.templ.h=StringRefVoidTable.h
/// -DELEMENT_TYPE_DECL=
/// -DKEY_TYPE=StringRef
/// -DVALUE_TYPE=void *
/// -DHashTableTempl=StringRefVoidTable

// clang-format off

#line 1 "HashTable.templ.c"
#include "StringRefVoidTable.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Smallest capacity; below it the 7/8 load limit would leave no empty slot.
#define MIN_CAPACITY 8

/// Check if the table must be rehashed before inserting another entry.
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(const StringRefVoidTable *table) {
  // Resize if live entries >= 3/4 of capacity
  if (table->count * 4 >= table->capacity * 3)
    return true;
  // Resize if live + tombstones >= 7/8 of capacity. This guarantees that at least one slot
  // stays empty, which terminates every probe sequence.
  return table->count + table->tombstones >= table->capacity - table->capacity / 8;
}

/// Find the entry for a given key (core lookup function).
/// \param table Hash table to search
/// \param key Key to search for (must not be the empty or tombstone key)
/// \param found Set to true if the returned entry contains the key
/// \return The entry containing the key if found; otherwise the entry where it should be
///     inserted (the first tombstone on the probe sequence, or the empty slot that ended it).
static StringRefVoidTableEntry *
StringRefVoidTable_lookupEntryFor(StringRefVoidTable *table, StringRef key, bool *found) {
  assert(table != NULL && "table must not be NULL");
  assert(!StringRefVoidTable_isEmptyKey(&key) && "key must not be the empty key");
  assert(!StringRefVoidTable_isTombstoneKey(&key) && "key must not be the tombstone key");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = StringRefVoidTable_hashKey(&key) & mask;
  StringRefVoidTableEntry *firstTombstone = NULL;

  // Quadratic probing with triangular steps visits every slot of a power-of-2 table, and
  // needsResize() keeps at least one slot empty, so this terminates.
  for (;; index = (index + step++) & mask) {
    StringRefVoidTableEntry *entry = &table->entries[index];

    // The sentinels must be checked before equalKey(), since a real key may compare equal to
    // one of them (e.g. a zero-length StringRef).
    if (StringRefVoidTable_isEmptyKey(&entry->key)) {
      *found = false;
      return firstTombstone != NULL ? firstTombstone : entry;
    }
    if (StringRefVoidTable_isTombstoneKey(&entry->key)) {
      if (firstTombstone == NULL)
        firstTombstone = entry;
      continue;
    }
    if (StringRefVoidTable_equalKey(&entry->key, &key)) {
      *found = true;
      return entry;
    }
  }
}

/// Rehash all live entries into a new array, dropping the tombstones.
/// \param table Hash table to resize
/// \param newCapacity New capacity (must be a power of 2 and greater than table->count)
static void resizeTable(StringRefVoidTable *table, size_t newCapacity) {
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");
  assert(newCapacity > table->count && "capacity must exceed the entry count");

  StringRefVoidTableEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  table->entries = xcalloc(newCapacity, sizeof(StringRefVoidTableEntry));
  table->capacity = newCapacity;
  table->tombstones = 0;

  for (size_t i = 0; i < oldCapacity; ++i) {
    StringRefVoidTableEntry *entry = &oldEntries[i];
    if (StringRefVoidTable_isEmptyKey(&entry->key) || StringRefVoidTable_isTombstoneKey(&entry->key))
      continue;
    bool found;
    *StringRefVoidTable_lookupEntryFor(table, entry->key, &found) = *entry;
  }

  free(oldEntries);
}

void StringRefVoidTable_initWithCapacity(StringRefVoidTable *table, void *context, size_t capacity) {
  assert(table != NULL && "table must not be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  if (capacity < MIN_CAPACITY)
    capacity = MIN_CAPACITY;
  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(StringRefVoidTableEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void StringRefVoidTable_done(StringRefVoidTable *table) {
  assert(table != NULL && "table must not be NULL");

  free(table->entries);
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void StringRefVoidTable_clear(StringRefVoidTable *table) {
  assert(table != NULL && "table must not be NULL");

  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(StringRefVoidTableEntry) * table->capacity);
}

StringRefVoidTableEntry *StringRefVoidTable_insertKey(StringRefVoidTable *table, StringRef key, bool *inserted) {
  assert(table != NULL && "table must not be NULL");

  if (needsResize(table)) {
    // Grow only if the live entries need the room; if the table is mostly tombstones, rehashing
    // at the same capacity is enough and keeps remove/insert cycles from growing it forever.
    size_t newCapacity =
        table->count * 2 >= table->capacity ? table->capacity * 2 : table->capacity;
    resizeTable(table, newCapacity);
  }

  bool found;
  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key, &found);
  if (inserted)
    *inserted = !found;
  if (found)
    return entry;

  if (StringRefVoidTable_isTombstoneKey(&entry->key))
    --table->tombstones;
  ++table->count;
  entry->key = key;
  memset(&entry->value, 0, sizeof(entry->value));
  return entry;
}

bool StringRefVoidTable_remove(StringRefVoidTable *table, StringRef key) {
  bool found;
  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key, &found);
  if (!found)
    return false;

  StringRefVoidTable_replaceWithTombstoneKey(&entry->key, table->context);
  --table->count;
  ++table->tombstones;
  return true;
}

StringRefVoidTableEntry *StringRefVoidTable_find(StringRefVoidTable *table, StringRef key) {
  bool found;
  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key, &found);
  return found ? entry : NULL;
}

size_t StringRefVoidTable_size(const StringRefVoidTable *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count;
}

bool StringRefVoidTable_isEmpty(const StringRefVoidTable *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count == 0;
}

void StringRefVoidTable_createIterator(StringRefVoidTable *table, StringRefVoidTableIterator *iterator) {
  assert(table != NULL && "table must not be NULL");
  assert(iterator != NULL && "iterator must not be NULL");

  iterator->table = table;
  iterator->index = 0;
}

StringRefVoidTableEntry *StringRefVoidTable_iteratorNext(StringRefVoidTableIterator *iterator) {
  assert(iterator != NULL && "iterator must not be NULL");
  assert(iterator->table != NULL && "iterator must be initialized");

  StringRefVoidTable *table = iterator->table;
  while (iterator->index < table->capacity) {
    StringRefVoidTableEntry *entry = &table->entries[iterator->index++];
    if (!StringRefVoidTable_isEmptyKey(&entry->key) && !StringRefVoidTable_isTombstoneKey(&entry->key))
      return entry;
  }
  return NULL;
}
