/// Generated from HashTable.templ.c.
/// hash: ddcc7e20ae96b0ff3ecbc7683be29444
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=1
/// -DHASHTABLE_TEMPL_SIMPLE_VALUE=1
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

/// Check if table needs to grow due to load factor
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(UintptrVoidTable *table) {
  // Resize if valid entries > 3/4 of capacity
  if (table->count * 4 >= table->capacity * 3) {
    return true;
  }
  // Resize if valid + tombstones > 7/8 of capacity
  if ((table->count + table->tombstones) >= table->capacity - table->capacity / 8) {
    return true;
  }
  return false;
}

/// Find the entry for a given key (core lookup function)
/// \param table Hash table to search
/// \param key Key to search for (must not be 0 or ~0)
/// \return Pointer to entry where key should be or is located
static UintptrVoidTableEntry *UintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && "table cannot be NULL");
  assert(!UintptrVoidTable_isEmptyKey(&key) && "key cannot be 0");
  assert(!UintptrVoidTable_isTombstoneKey(&key) && "key cannot be tombstone value");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = UintptrVoidTable_hashKey(&key) & mask;
  UintptrVoidTableEntry *firstTombstone = NULL;

  while (true) {
    UintptrVoidTableEntry *entry = &table->entries[index];

    if (UintptrVoidTable_equalKey(&entry->key, &key)) {
      // Found the key
      return entry;
    }

    if (UintptrVoidTable_isTombstoneKey(&entry->key)) {
      // Remember first tombstone encountered
      if (firstTombstone == NULL)
        firstTombstone = entry;
    } else if (UintptrVoidTable_isEmptyKey(&entry->key)) {
      // Found empty slot - key not in table
      // Return first tombstone if we found one, otherwise this empty slot
      return firstTombstone != NULL ? firstTombstone : entry;
    }

    // Continue quadratic probing
    index = (index + step) & mask;
    step++;
  }
}

/// Resize table to new capacity and rehash all entries
/// \param table Hash table to resize
/// \param newCapacity New capacity (must be power of 2)
static void resizeTable(UintptrVoidTable *table, size_t newCapacity) {
  assert(table != NULL && "table cannot be NULL");
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");

  // Save old table state
  UintptrVoidTableEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  // Initialize new table
  table->entries = xcalloc(newCapacity, sizeof(UintptrVoidTableEntry));
  table->capacity = newCapacity;
  table->count = 0;
  table->tombstones = 0;

  // Rehash all valid entries from old table
  for (size_t i = 0; i < oldCapacity; i++) {
    UintptrVoidTableEntry *entry = &oldEntries[i];
    if (!UintptrVoidTable_isEmptyKey(&entry->key) && !UintptrVoidTable_isTombstoneKey(&entry->key)) {
      UintptrVoidTableEntry *newEntry = UintptrVoidTable_lookupEntryFor(table, entry->key);
      newEntry->key = entry->key;
      newEntry->value = entry->value;
      table->count++;
    }
  }

  free(oldEntries);
}

void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, void *context, size_t capacity) {
  assert(table != NULL && "table cannot be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(UintptrVoidTableEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void UintptrVoidTable_done(UintptrVoidTable *table) {
  if (table->entries == NULL)
    return;

#if UintptrVoidTable_CallDone
  for (UintptrVoidTableEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    UintptrVoidTable_doneKey(&p->key, table->context);
    UintptrVoidTable_doneValue(&p->value, table->context);
  }
#endif
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void UintptrVoidTable_clear(UintptrVoidTable *table) {
#if UintptrVoidTable_CallDone
  for (UintptrVoidTableEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    UintptrVoidTable_doneKey(&p->key, table->context);
    UintptrVoidTable_doneValue(&p->value, table->context);
  }
#endif
  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(UintptrVoidTableEntry) * table->capacity);
}

UintptrVoidTableEntry *UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted) {
  assert(table != NULL && !UintptrVoidTable_isEmptyKey(&key) && !UintptrVoidTable_isTombstoneKey(&key));

  // Check if we need to resize before insertion
  if (needsResize(table)) {
    resizeTable(table, table->capacity * 2);
  }

  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);

  if (UintptrVoidTable_isEmptyKey(&entry->key)) {
    // New entry
    entry->key = key;
    table->count++;
    if (inserted)
      *inserted = true;
  } else if (UintptrVoidTable_isTombstoneKey(&entry->key)) {
    // Reusing tombstone
    entry->key = key;
    table->count++;
    table->tombstones--;
    if (inserted)
      *inserted = true;
  } else {
    // Updating existing entry
    if (inserted)
      *inserted = false;
  }
  return entry;
}

bool UintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && !UintptrVoidTable_isEmptyKey(&key) && !UintptrVoidTable_isTombstoneKey(&key));

  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);

  if (UintptrVoidTable_equalKey(&entry->key, &key)) {
    // Found the key - replace with tombstone
    UintptrVoidTable_replaceWithTombstoneKey(&entry->key, table->context);
#if UintptrVoidTable_CallDone
    UintptrVoidTable_doneValue(&entry->value, table->context);
#endif
    table->count--;
    table->tombstones++;
    return true;
  }

  // Key not found
  return false;
}

UintptrVoidTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && !UintptrVoidTable_isEmptyKey(&key) && !UintptrVoidTable_isTombstoneKey(&key));
  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);
  return UintptrVoidTable_equalKey(&entry->key, &key) ? entry : NULL;
}

size_t UintptrVoidTable_size(UintptrVoidTable *table) {
  return (table != NULL) ? table->count : 0;
}

bool UintptrVoidTable_isEmpty(UintptrVoidTable *table) {
  return (table == NULL) || (table->count == 0);
}

bool UintptrVoidTable_createIterator(UintptrVoidTable *table, UintptrVoidTableIterator *iterator) {
  if (table == NULL || iterator == NULL) {
    return false;
  }

  iterator->table = table;
  iterator->index = 0;

  return true;
}

UintptrVoidTableEntry *UintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator) {
  if (iterator == NULL || iterator->table == NULL) {
    return NULL;
  }

  UintptrVoidTable *table = iterator->table;

  // Search for next valid entry starting from current index
  while (iterator->index < table->capacity) {
    UintptrVoidTableEntry *entry = &table->entries[iterator->index];
    iterator->index++; // Advance for next call

    // Return entry if it's valid (not empty and not tombstone)
    if (!UintptrVoidTable_isEmptyKey(&entry->key) && !UintptrVoidTable_isTombstoneKey(&entry->key)) {
      return entry;
    }
  }

  // No more valid entries
  return NULL;
}
