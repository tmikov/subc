/// Generated from UintptrTable.templ.c.
/// hash: 9c708c2596e1f4dc4f9f40cd8cfb8a98
/// -DUINTPTR_TABLE_TEMPL=UINTPTR_VOID_TABLE
/// -DVALUE_TYPE_DECL=
/// -DVALUE_TYPE=void *
/// -DUintptrTableTempl=UintptrVoidTable
/// -DUintptrTable.templ.h=UintptrVoidTable.h

#line 1 "UintptrTable.templ.c"
#include "UintptrVoidTable.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Empty entry marker - key value of 0 indicates an empty slot
#define UINTPTR_TABLE_EMPTY_KEY ((uintptr_t)0)

/// Tombstone marker - key value of all 0xF bits indicates a deleted entry
#define UINTPTR_TABLE_TOMBSTONE_KEY (~(uintptr_t)0)

/// Hash a key to a 32-bit value.
static inline uint32_t hashKey(uintptr_t key) {
  uintptr_t res = key * 37;
  if (sizeof(uintptr_t) <= 4) {
    return (uint32_t)res;
  } else {
    return (uint32_t)(res >> 32) ^ (uint32_t)res;
  }
}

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
    if (entry->key != UINTPTR_TABLE_EMPTY_KEY && entry->key != UINTPTR_TABLE_TOMBSTONE_KEY) {
      UintptrVoidTableEntry *newEntry = UintptrVoidTable_lookupEntryFor(table, entry->key);
      newEntry->key = entry->key;
      newEntry->value = entry->value;
      table->count++;
    }
  }

  free(oldEntries);
}

UintptrVoidTableEntry *UintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && "table cannot be NULL");
  assert(key != UINTPTR_TABLE_EMPTY_KEY && "key cannot be 0");
  assert(key != UINTPTR_TABLE_TOMBSTONE_KEY && "key cannot be tombstone value");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = hashKey(key) & mask;
  UintptrVoidTableEntry *firstTombstone = NULL;

  while (true) {
    UintptrVoidTableEntry *entry = &table->entries[index];

    if (entry->key == key) {
      // Found the key
      return entry;
    }

    if (entry->key == UINTPTR_TABLE_TOMBSTONE_KEY) {
      // Remember first tombstone encountered
      if (firstTombstone == NULL)
        firstTombstone = entry;
    } else if (entry->key == UINTPTR_TABLE_EMPTY_KEY) {
      // Found empty slot - key not in table
      // Return first tombstone if we found one, otherwise this empty slot
      return firstTombstone != NULL ? firstTombstone : entry;
    }

    // Continue quadratic probing
    index = (index + step) & mask;
    step++;
  }
}

void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, size_t capacity) {
  assert(table != NULL && "table cannot be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(UintptrVoidTableEntry));
  table->count = 0;
  table->tombstones = 0;
}

void UintptrVoidTable_done(UintptrVoidTable *table) {
  if (table != NULL && table->entries != NULL) {
    free(table->entries);
    table->entries = NULL;
    table->capacity = 0;
    table->count = 0;
    table->tombstones = 0;
  }
}

UintptrVoidTableEntry *
UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted) {
  assert(table != NULL && key != UINTPTR_TABLE_EMPTY_KEY && key != UINTPTR_TABLE_TOMBSTONE_KEY);

  // Check if we need to resize before insertion
  if (needsResize(table)) {
    resizeTable(table, table->capacity * 2);
  }

  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);

  if (entry->key == UINTPTR_TABLE_EMPTY_KEY) {
    // New entry
    entry->key = key;
    table->count++;
    if (inserted)
      *inserted = true;
  } else if (entry->key == UINTPTR_TABLE_TOMBSTONE_KEY) {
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
  assert(table != NULL && key != UINTPTR_TABLE_EMPTY_KEY && key != UINTPTR_TABLE_TOMBSTONE_KEY);

  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);

  if (entry->key == key) {
    // Found the key - replace with tombstone
    entry->key = UINTPTR_TABLE_TOMBSTONE_KEY;
    entry->value = NULL;
    table->count--;
    table->tombstones++;
    return true;
  }

  // Key not found
  return false;
}

UintptrVoidTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && key != UINTPTR_TABLE_EMPTY_KEY && key != UINTPTR_TABLE_TOMBSTONE_KEY);
  UintptrVoidTableEntry *entry = UintptrVoidTable_lookupEntryFor(table, key);
  return entry->key == key ? entry : NULL;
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
    if (entry->key != UINTPTR_TABLE_EMPTY_KEY && entry->key != UINTPTR_TABLE_TOMBSTONE_KEY) {
      return entry;
    }
  }

  // No more valid entries
  return NULL;
}
