#include "HashTable.templ.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Check if table needs to grow due to load factor
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(HashTableTempl *table) {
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
static HashTableTemplEntry *HashTableTempl_lookupEntryFor(HashTableTempl *table, KEY_TYPE key) {
  assert(table != NULL && "table cannot be NULL");
  assert(!HashTableTempl_isEmptyKey(&key) && "key cannot be 0");
  assert(!HashTableTempl_isTombstoneKey(&key) && "key cannot be tombstone value");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = HashTableTempl_hashKey(&key) & mask;
  HashTableTemplEntry *firstTombstone = NULL;

  while (true) {
    HashTableTemplEntry *entry = &table->entries[index];

    if (HashTableTempl_equalKey(&entry->key, &key)) {
      // Found the key
      return entry;
    }

    if (HashTableTempl_isTombstoneKey(&entry->key)) {
      // Remember first tombstone encountered
      if (firstTombstone == NULL)
        firstTombstone = entry;
    } else if (HashTableTempl_isEmptyKey(&entry->key)) {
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
static void resizeTable(HashTableTempl *table, size_t newCapacity) {
  assert(table != NULL && "table cannot be NULL");
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");

  // Save old table state
  HashTableTemplEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  // Initialize new table
  table->entries = xcalloc(newCapacity, sizeof(HashTableTemplEntry));
  table->capacity = newCapacity;
  table->count = 0;
  table->tombstones = 0;

  // Rehash all valid entries from old table
  for (size_t i = 0; i < oldCapacity; i++) {
    HashTableTemplEntry *entry = &oldEntries[i];
    if (!HashTableTempl_isEmptyKey(&entry->key) && !HashTableTempl_isTombstoneKey(&entry->key)) {
      HashTableTemplEntry *newEntry = HashTableTempl_lookupEntryFor(table, entry->key);
      newEntry->key = entry->key;
      newEntry->value = entry->value;
      table->count++;
    }
  }

  free(oldEntries);
}

void HashTableTempl_initWithCapacity(HashTableTempl *table, void *context, size_t capacity) {
  assert(table != NULL && "table cannot be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(HashTableTemplEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void HashTableTempl_done(HashTableTempl *table) {
  if (table->entries == NULL)
    return;

#if HashTableTempl_CallDone
  for (HashTableTemplEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    HashTableTempl_doneKey(&p->key, table->context);
    HashTableTempl_doneValue(&p->value, table->context);
  }
#endif
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void HashTableTempl_clear(HashTableTempl *table) {
#if HashTableTempl_CallDone
  for (HashTableTemplEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    HashTableTempl_doneKey(&p->key, table->context);
    HashTableTempl_doneValue(&p->value, table->context);
  }
#endif
  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(HashTableTemplEntry) * table->capacity);
}

HashTableTemplEntry *HashTableTempl_insertKey(HashTableTempl *table, KEY_TYPE key, bool *inserted) {
  assert(table != NULL && !HashTableTempl_isEmptyKey(&key) && !HashTableTempl_isTombstoneKey(&key));

  // Check if we need to resize before insertion
  if (needsResize(table)) {
    resizeTable(table, table->capacity * 2);
  }

  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key);

  if (HashTableTempl_isEmptyKey(&entry->key)) {
    // New entry
    entry->key = key;
    table->count++;
    if (inserted)
      *inserted = true;
  } else if (HashTableTempl_isTombstoneKey(&entry->key)) {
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

bool HashTableTempl_remove(HashTableTempl *table, KEY_TYPE key) {
  assert(table != NULL && !HashTableTempl_isEmptyKey(&key) && !HashTableTempl_isTombstoneKey(&key));

  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key);

  if (HashTableTempl_equalKey(&entry->key, &key)) {
    // Found the key - replace with tombstone
    HashTableTempl_replaceWithTombstoneKey(&entry->key, table->context);
#if HashTableTempl_CallDone
    HashTableTempl_doneValue(&entry->value, table->context);
#endif
    table->count--;
    table->tombstones++;
    return true;
  }

  // Key not found
  return false;
}

HashTableTemplEntry *HashTableTempl_find(HashTableTempl *table, KEY_TYPE key) {
  assert(table != NULL && !HashTableTempl_isEmptyKey(&key) && !HashTableTempl_isTombstoneKey(&key));
  HashTableTemplEntry *entry = HashTableTempl_lookupEntryFor(table, key);
  return HashTableTempl_equalKey(&entry->key, &key) ? entry : NULL;
}

size_t HashTableTempl_size(HashTableTempl *table) {
  return (table != NULL) ? table->count : 0;
}

bool HashTableTempl_isEmpty(HashTableTempl *table) {
  return (table == NULL) || (table->count == 0);
}

bool HashTableTempl_createIterator(HashTableTempl *table, HashTableTemplIterator *iterator) {
  if (table == NULL || iterator == NULL) {
    return false;
  }

  iterator->table = table;
  iterator->index = 0;

  return true;
}

HashTableTemplEntry *HashTableTempl_iteratorNext(HashTableTemplIterator *iterator) {
  if (iterator == NULL || iterator->table == NULL) {
    return NULL;
  }

  HashTableTempl *table = iterator->table;

  // Search for next valid entry starting from current index
  while (iterator->index < table->capacity) {
    HashTableTemplEntry *entry = &table->entries[iterator->index];
    iterator->index++; // Advance for next call

    // Return entry if it's valid (not empty and not tombstone)
    if (!HashTableTempl_isEmptyKey(&entry->key) && !HashTableTempl_isTombstoneKey(&entry->key)) {
      return entry;
    }
  }

  // No more valid entries
  return NULL;
}
