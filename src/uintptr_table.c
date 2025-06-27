#include "uintptr_table.h"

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

/// Resize table to new capacity and rehash all entries
/// \param table Hash table to resize
/// \param newCapacity New capacity (must be power of 2)
static void resizeTable(UintptrVoidTable *table, size_t newCapacity) {
  assert(table != NULL && "table cannot be NULL");
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");

  // Save old table state
  UintptrTableEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  // Initialize new table
  table->entries = xcalloc(newCapacity, sizeof(UintptrTableEntry));
  table->capacity = newCapacity;
  table->count = 0;
  table->tombstones = 0;

  // Rehash all valid entries from old table
  for (size_t i = 0; i < oldCapacity; i++) {
    UintptrTableEntry *entry = &oldEntries[i];
    if (entry->key != UINTPTR_TABLE_EMPTY_KEY && entry->key != UINTPTR_TABLE_TOMBSTONE_KEY) {
      UintptrTableEntry *newEntry = uintptrVoidTable_lookupEntryFor(table, entry->key);
      newEntry->key = entry->key;
      newEntry->value = entry->value;
      table->count++;
    }
  }

  free(oldEntries);
}

UintptrTableEntry *uintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key) {
  assert(table != NULL && "table cannot be NULL");
  assert(key != UINTPTR_TABLE_EMPTY_KEY && "key cannot be 0");
  assert(key != UINTPTR_TABLE_TOMBSTONE_KEY && "key cannot be tombstone value");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = key & mask;
  UintptrTableEntry *firstTombstone = NULL;

  while (true) {
    UintptrTableEntry *entry = &table->entries[index];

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

UintptrVoidTable *uintptrVoidTable_create(void) {
  UintptrVoidTable *table = xmalloc(sizeof(UintptrVoidTable));

  table->capacity = UINTPTR_TABLE_INITIAL_SIZE;
  table->entries = xcalloc(table->capacity, sizeof(UintptrTableEntry));
  table->count = 0;
  table->tombstones = 0;

  return table;
}

void uintptrVoidTable_destroy(UintptrVoidTable *table) {
  if (table == NULL) {
    return;
  }

  free(table->entries);
  free(table);
}

bool uintptrVoidTable_insert(UintptrVoidTable *table, uintptr_t key, void *value) {
  if (table == NULL || key == UINTPTR_TABLE_EMPTY_KEY || key == UINTPTR_TABLE_TOMBSTONE_KEY) {
    return false;
  }

  // Check if we need to resize before insertion
  if (needsResize(table)) {
    resizeTable(table, table->capacity * 2);
  }

  UintptrTableEntry *entry = uintptrVoidTable_lookupEntryFor(table, key);

  if (entry->key == UINTPTR_TABLE_EMPTY_KEY) {
    // New entry
    entry->key = key;
    entry->value = value;
    table->count++;
    return true;
  } else if (entry->key == UINTPTR_TABLE_TOMBSTONE_KEY) {
    // Reusing tombstone
    entry->key = key;
    entry->value = value;
    table->count++;
    table->tombstones--;
    return true;
  } else {
    // Updating existing entry
    entry->value = value;
    return true;
  }
}

bool uintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key) {
  if (table == NULL || key == UINTPTR_TABLE_EMPTY_KEY || key == UINTPTR_TABLE_TOMBSTONE_KEY) {
    return false;
  }

  UintptrTableEntry *entry = uintptrVoidTable_lookupEntryFor(table, key);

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

bool uintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key, void **value_out) {
  if (table == NULL || key == UINTPTR_TABLE_EMPTY_KEY || key == UINTPTR_TABLE_TOMBSTONE_KEY ||
      value_out == NULL) {
    return false;
  }

  UintptrTableEntry *entry = uintptrVoidTable_lookupEntryFor(table, key);

  if (entry->key == key) {
    *value_out = entry->value;
    return true;
  }

  return false;
}

size_t uintptrVoidTable_size(UintptrVoidTable *table) {
  return (table != NULL) ? table->count : 0;
}

bool uintptrVoidTable_isEmpty(UintptrVoidTable *table) {
  return (table == NULL) || (table->count == 0);
}

bool uintptrVoidTable_createIterator(UintptrVoidTable *table, UintptrVoidTableIterator *iterator) {
  if (table == NULL || iterator == NULL) {
    return false;
  }

  iterator->table = table;
  iterator->index = 0;

  return true;
}

UintptrTableEntry *uintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator) {
  if (iterator == NULL || iterator->table == NULL) {
    return NULL;
  }

  UintptrVoidTable *table = iterator->table;

  // Search for next valid entry starting from current index
  while (iterator->index < table->capacity) {
    UintptrTableEntry *entry = &table->entries[iterator->index];
    iterator->index++; // Advance for next call

    // Return entry if it's valid (not empty and not tombstone)
    if (entry->key != UINTPTR_TABLE_EMPTY_KEY && entry->key != UINTPTR_TABLE_TOMBSTONE_KEY) {
      return entry;
    }
  }

  // No more valid entries
  return NULL;
}
