#include "HashTable.templ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Smallest capacity; below it the 7/8 load limit would leave no empty slot.
#define MIN_CAPACITY 8

/// Check if the table must be rehashed before inserting another entry.
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(const HashTableTempl *table) {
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
static HashTableTemplEntry *
HashTableTempl_lookupEntryFor(HashTableTempl *table, KEY_TYPE key, bool *found) {
  assert(table != NULL && "table must not be NULL");
  assert(!HashTableTempl_isEmptyKey(&key) && "key must not be the empty key");
  assert(!HashTableTempl_isTombstoneKey(&key) && "key must not be the tombstone key");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = HashTableTempl_hashKey(&key) & mask;
  HashTableTemplEntry *firstTombstone = NULL;

  // Quadratic probing with triangular steps visits every slot of a power-of-2 table, and
  // needsResize() keeps at least one slot empty, so this terminates.
  for (;; index = (index + step++) & mask) {
    HashTableTemplEntry *entry = &table->entries[index];

    // The sentinels must be checked before equalKey(), since a real key may compare equal to
    // one of them (e.g. a zero-length StringRef).
    if (HashTableTempl_isEmptyKey(&entry->key)) {
      *found = false;
      return firstTombstone != NULL ? firstTombstone : entry;
    }
    if (HashTableTempl_isTombstoneKey(&entry->key)) {
      if (firstTombstone == NULL)
        firstTombstone = entry;
      continue;
    }
    if (HashTableTempl_equalKey(&entry->key, &key)) {
      *found = true;
      return entry;
    }
  }
}

/// Rehash all live entries into a new array, dropping the tombstones.
/// \param table Hash table to resize
/// \param newCapacity New capacity (must be a power of 2 and greater than table->count)
static void resizeTable(HashTableTempl *table, size_t newCapacity) {
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");
  assert(newCapacity > table->count && "capacity must exceed the entry count");

  HashTableTemplEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  table->entries = xcalloc(newCapacity, sizeof(HashTableTemplEntry));
  table->capacity = newCapacity;
  table->tombstones = 0;

  for (size_t i = 0; i < oldCapacity; ++i) {
    HashTableTemplEntry *entry = &oldEntries[i];
    if (HashTableTempl_isEmptyKey(&entry->key) || HashTableTempl_isTombstoneKey(&entry->key))
      continue;
    bool found;
    *HashTableTempl_lookupEntryFor(table, entry->key, &found) = *entry;
  }

  free(oldEntries);
}

void HashTableTempl_initWithCapacity(HashTableTempl *table, void *context, size_t capacity) {
  assert(table != NULL && "table must not be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  if (capacity < MIN_CAPACITY)
    capacity = MIN_CAPACITY;
  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(HashTableTemplEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void HashTableTempl_done(HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");

  free(table->entries);
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void HashTableTempl_clear(HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");

  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(HashTableTemplEntry) * table->capacity);
}

HashTableTemplEntry *HashTableTempl_insertKey(HashTableTempl *table, KEY_TYPE key, bool *inserted) {
  assert(table != NULL && "table must not be NULL");

  if (needsResize(table)) {
    // Grow only if the live entries need the room; if the table is mostly tombstones, rehashing
    // at the same capacity is enough and keeps remove/insert cycles from growing it forever.
    size_t newCapacity =
        table->count * 2 >= table->capacity ? table->capacity * 2 : table->capacity;
    resizeTable(table, newCapacity);
  }

  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  if (inserted)
    *inserted = !found;
  if (found)
    return entry;

  if (HashTableTempl_isTombstoneKey(&entry->key))
    --table->tombstones;
  ++table->count;
  entry->key = key;
  memset(&entry->value, 0, sizeof(entry->value));
  return entry;
}

bool HashTableTempl_remove(HashTableTempl *table, KEY_TYPE key) {
  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  if (!found)
    return false;

  HashTableTempl_replaceWithTombstoneKey(&entry->key, table->context);
  --table->count;
  ++table->tombstones;
  return true;
}

HashTableTemplEntry *HashTableTempl_find(HashTableTempl *table, KEY_TYPE key) {
  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  return found ? entry : NULL;
}

size_t HashTableTempl_size(const HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count;
}

bool HashTableTempl_isEmpty(const HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count == 0;
}

void HashTableTempl_createIterator(HashTableTempl *table, HashTableTemplIterator *iterator) {
  assert(table != NULL && "table must not be NULL");
  assert(iterator != NULL && "iterator must not be NULL");

  iterator->table = table;
  iterator->index = 0;
}

HashTableTemplEntry *HashTableTempl_iteratorNext(HashTableTemplIterator *iterator) {
  assert(iterator != NULL && "iterator must not be NULL");
  assert(iterator->table != NULL && "iterator must be initialized");

  HashTableTempl *table = iterator->table;
  while (iterator->index < table->capacity) {
    HashTableTemplEntry *entry = &table->entries[iterator->index++];
    if (!HashTableTempl_isEmptyKey(&entry->key) && !HashTableTempl_isTombstoneKey(&entry->key))
      return entry;
  }
  return NULL;
}
