/// Generated from HashTable.templ.c.
/// hash: 5fdf8f6b18f044bcf5227917632e3616
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=1
/// -DHASHTABLE_TEMPL=UINTPTR_VOID_TABLE
/// -DHashTable.templ.h=UintptrVoidTable.h
/// -DELEMENT_TYPE_DECL=
/// -DKEY_TYPE=uintptr_t
/// -DVALUE_TYPE=void *
/// -DHashTableTempl=UintptrVoidTable

// clang-format off

#line 1 "HashTable.templ.c"
#include "UintptrVoidTable.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Smallest capacity; below it the 7/8 load limit would leave no empty slot.
#define MIN_CAPACITY 8

/// Check if the table must be rehashed before inserting another entry.
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(const UintptrVoidTable *table) {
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
static UintptrVoidTableEntry *
UintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key, bool *found) {
  assert(table != NULL && "table must not be NULL");
  assert(!UintptrVoidTable_isEmptyKey(&key) && "key must not be the empty key");
  assert(!UintptrVoidTable_isTombstoneKey(&key) && "key must not be the tombstone key");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = UintptrVoidTable_hashKey(&key) & mask;
  UintptrVoidTableEntry *firstTombstone = NULL;

  // Quadratic probing with triangular steps visits every slot of a power-of-2 table, and
  // needsResize() keeps at least one slot empty, so this terminates.
  for (;; index = (index + step++) & mask) {
    UintptrVoidTableEntry *entry = &table->entries[index];

    // The sentinels must be checked before equalKey(), since a real key may compare equal to
    // one of them (e.g. a zero-length StringRef).
    if (UintptrVoidTable_isEmptyKey(&entry->key)) {
      *found = false;
      return firstTombstone != NULL ? firstTombstone : entry;
    }
    if (UintptrVoidTable_isTombstoneKey(&entry->key)) {
      if (firstTombstone == NULL)
        firstTombstone = entry;
      continue;
    }
    if (UintptrVoidTable_equalKey(&entry->key, &key)) {
      *found = true;
      return entry;
    }
  }
}

/// Rehash all live entries into a new array, dropping the tombstones.
/// \param table Hash table to resize
/// \param newCapacity New capacity (must be a power of 2 and greater than table->count)
static void resizeTable(UintptrVoidTable *table, size_t newCapacity) {
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");
  assert(newCapacity > table->count && "capacity must exceed the entry count");

  UintptrVoidTableEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  table->entries = xcalloc(newCapacity, sizeof(UintptrVoidTableEntry));
  table->capacity = newCapacity;
  table->tombstones = 0;

  for (size_t i = 0; i < oldCapacity; ++i) {
    UintptrVoidTableEntry *entry = &oldEntries[i];
    if (UintptrVoidTable_isEmptyKey(&entry->key) || UintptrVoidTable_isTombstoneKey(&entry->key))
      continue;
    bool found;
    *UintptrVoidTable_lookupEntryFor(table, entry->key, &found) = *entry;
  }

  free(oldEntries);
}

void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, void *context, size_t capacity) {
  assert(table != NULL && "table must not be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  if (capacity < MIN_CAPACITY)
    capacity = MIN_CAPACITY;
  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(UintptrVoidTableEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void UintptrVoidTable_done(UintptrVoidTable *table) {
  assert(table != NULL && "table must not be NULL");

  free(table->entries);
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void UintptrVoidTable_clear(UintptrVoidTable *table) {
  assert(table != NULL && "table must not be NULL");

  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(UintptrVoidTableEntry) * table->capacity);
}

UintptrVoidTableEntry *UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted) {
  assert(table != NULL && "table must not be NULL");

  if (needsResize(table)) {
    // Grow only if the live entries need the room; if the table is mostly tombstones, rehashing
    // at the same capacity is enough and keeps remove/insert cycles from growing it forever.
    size_t newCapacity =
        table->count * 2 >= table->capacity ? table->capacity * 2 : table->capacity;
    resizeTable(table, newCapacity);
  }

  bool found;
  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key, &found);
  if (inserted)
    *inserted = !found;
  if (found)
    return entry;

  if (UintptrVoidTable_isTombstoneKey(&entry->key))
    --table->tombstones;
  ++table->count;
  entry->key = key;
  memset(&entry->value, 0, sizeof(entry->value));
  return entry;
}

bool UintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key) {
  bool found;
  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key, &found);
  if (!found)
    return false;

  UintptrVoidTable_replaceWithTombstoneKey(&entry->key, table->context);
  --table->count;
  ++table->tombstones;
  return true;
}

UintptrVoidTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key) {
  bool found;
  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key, &found);
  return found ? entry : NULL;
}

size_t UintptrVoidTable_size(const UintptrVoidTable *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count;
}

bool UintptrVoidTable_isEmpty(const UintptrVoidTable *table) {
  assert(table != NULL && "table must not be NULL");
  return table->count == 0;
}

void UintptrVoidTable_createIterator(UintptrVoidTable *table, UintptrVoidTableIterator *iterator) {
  assert(table != NULL && "table must not be NULL");
  assert(iterator != NULL && "iterator must not be NULL");

  iterator->table = table;
  iterator->index = 0;
}

UintptrVoidTableEntry *UintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator) {
  assert(iterator != NULL && "iterator must not be NULL");
  assert(iterator->table != NULL && "iterator must be initialized");

  UintptrVoidTable *table = iterator->table;
  while (iterator->index < table->capacity) {
    UintptrVoidTableEntry *entry = &table->entries[iterator->index++];
    if (!UintptrVoidTable_isEmptyKey(&entry->key) && !UintptrVoidTable_isTombstoneKey(&entry->key))
      return entry;
  }
  return NULL;
}
