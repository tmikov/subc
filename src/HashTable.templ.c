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
  if (table->count_ * 4 >= table->capacity_ * 3)
    return true;
  // Resize if live + tombstones >= 7/8 of capacity. This guarantees that at least one slot
  // stays empty, which terminates every probe sequence.
  return table->count_ + table->tombstones_ >= table->capacity_ - table->capacity_ / 8;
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
  const size_t mask = table->capacity_ - 1;
  size_t index = HashTableTempl_hashKey(&key) & mask;
  HashTableTemplEntry *firstTombstone = NULL;

  // Quadratic probing with triangular steps visits every slot of a power-of-2 table, and
  // needsResize() keeps at least one slot empty, so this terminates.
  for (;; index = (index + step++) & mask) {
    HashTableTemplEntry *entry = &table->entries_[index];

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
/// \param newCapacity New capacity (must be a power of 2 and greater than table->count_)
static void resizeTable(HashTableTempl *table, size_t newCapacity) {
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");
  assert(newCapacity > table->count_ && "capacity must exceed the entry count");

  HashTableTemplEntry *oldEntries = table->entries_;
  size_t oldCapacity = table->capacity_;

  table->entries_ = xcalloc(newCapacity, sizeof(HashTableTemplEntry));
  table->capacity_ = newCapacity;
  table->tombstones_ = 0;

  for (size_t i = 0; i < oldCapacity; ++i) {
    HashTableTemplEntry *entry = &oldEntries[i];
    if (HashTableTempl_isEmptyKey(&entry->key) || HashTableTempl_isTombstoneKey(&entry->key))
      continue;
    bool found;
    *HashTableTempl_lookupEntryFor(table, entry->key, &found) = *entry;
  }

  free(oldEntries);
}

void HashTableTempl_initWithCapacity(HashTableTempl *table, size_t capacity) {
  assert(table != NULL && "table must not be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  if (capacity < MIN_CAPACITY)
    capacity = MIN_CAPACITY;
  table->capacity_ = capacity;
  table->entries_ = xcalloc(table->capacity_, sizeof(HashTableTemplEntry));
  table->count_ = 0;
  table->tombstones_ = 0;
}

void HashTableTempl_done(HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");

  free(table->entries_);
  table->entries_ = NULL;
  table->capacity_ = 0;
  table->count_ = 0;
  table->tombstones_ = 0;
}

void HashTableTempl_clear(HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");

  table->count_ = 0;
  table->tombstones_ = 0;
  memset(table->entries_, 0, sizeof(HashTableTemplEntry) * table->capacity_);
}

HashTableTemplEntry *HashTableTempl_insertKey(HashTableTempl *table, KEY_TYPE key, bool *inserted) {
  assert(table != NULL && "table must not be NULL");

  if (needsResize(table)) {
    // Grow only if the live entries need the room; if the table is mostly tombstones, rehashing
    // at the same capacity is enough and keeps remove/insert cycles from growing it forever.
    size_t newCapacity =
        table->count_ * 2 >= table->capacity_ ? table->capacity_ * 2 : table->capacity_;
    resizeTable(table, newCapacity);
  }

  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  if (inserted)
    *inserted = !found;
  if (found)
    return entry;

  if (HashTableTempl_isTombstoneKey(&entry->key))
    --table->tombstones_;
  ++table->count_;
  entry->key = key;
  memset(&entry->value, 0, sizeof(entry->value));
  return entry;
}

bool HashTableTempl_remove(HashTableTempl *table, KEY_TYPE key) {
  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  if (!found)
    return false;

  HashTableTempl_replaceWithTombstoneKey(&entry->key);
  --table->count_;
  ++table->tombstones_;
  return true;
}

HashTableTemplEntry *HashTableTempl_find(HashTableTempl *table, KEY_TYPE key) {
  bool found;
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key, &found);
  return found ? entry : NULL;
}

size_t HashTableTempl_size(const HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count_;
}

bool HashTableTempl_isEmpty(const HashTableTempl *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count_ == 0;
}

void HashTableTempl_createIterator(HashTableTempl *table, HashTableTemplIterator *iterator) {
  assert(table != NULL && "table must not be NULL");
  assert(iterator != NULL && "iterator must not be NULL");

  iterator->table_ = table;
  iterator->index_ = 0;
}

HashTableTemplEntry *HashTableTempl_iteratorNext(HashTableTemplIterator *iterator) {
  assert(iterator != NULL && "iterator must not be NULL");
  assert(iterator->table_ != NULL && "iterator must be initialized");

  HashTableTempl *table = iterator->table_;
  while (iterator->index_ < table->capacity_) {
    HashTableTemplEntry *entry = &table->entries_[iterator->index_++];
    if (!HashTableTempl_isEmptyKey(&entry->key) && !HashTableTempl_isTombstoneKey(&entry->key))
      return entry;
  }
  return NULL;
}
