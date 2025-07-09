/// Generated from HashTable.templ.c.
/// hash: 66cd76be7f590d7299844eff05337cc9
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=0
/// -DHASHTABLE_TEMPL_SIMPLE_VALUE=1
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

/// Check if table needs to grow due to load factor
/// \param table Hash table to check
/// \return true if resize is needed
static bool needsResize(StringRefVoidTable *table) {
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
static StringRefVoidTableEntry *StringRefVoidTable_lookupEntryFor(StringRefVoidTable *table, StringRef key) {
  assert(table != NULL && "table cannot be NULL");
  assert(!StringRefVoidTable_isEmptyKey(&key) && "key cannot be 0");
  assert(!StringRefVoidTable_isTombstoneKey(&key) && "key cannot be tombstone value");

  size_t step = 1;
  const size_t mask = table->capacity - 1;
  size_t index = StringRefVoidTable_hashKey(&key) & mask;
  StringRefVoidTableEntry *firstTombstone = NULL;

  while (true) {
    StringRefVoidTableEntry *entry = &table->entries[index];

    if (StringRefVoidTable_equalKey(&entry->key, &key)) {
      // Found the key
      return entry;
    }

    if (StringRefVoidTable_isTombstoneKey(&entry->key)) {
      // Remember first tombstone encountered
      if (firstTombstone == NULL)
        firstTombstone = entry;
    } else if (StringRefVoidTable_isEmptyKey(&entry->key)) {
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
static void resizeTable(StringRefVoidTable *table, size_t newCapacity) {
  assert(table != NULL && "table cannot be NULL");
  assert((newCapacity & (newCapacity - 1)) == 0 && "capacity must be power of 2");

  // Save old table state
  StringRefVoidTableEntry *oldEntries = table->entries;
  size_t oldCapacity = table->capacity;

  // Initialize new table
  table->entries = xcalloc(newCapacity, sizeof(StringRefVoidTableEntry));
  table->capacity = newCapacity;
  table->count = 0;
  table->tombstones = 0;

  // Rehash all valid entries from old table
  for (size_t i = 0; i < oldCapacity; i++) {
    StringRefVoidTableEntry *entry = &oldEntries[i];
    if (!StringRefVoidTable_isEmptyKey(&entry->key) && !StringRefVoidTable_isTombstoneKey(&entry->key)) {
      StringRefVoidTableEntry *newEntry = StringRefVoidTable_lookupEntryFor(table, entry->key);
      newEntry->key = entry->key;
      newEntry->value = entry->value;
      table->count++;
    }
  }

  free(oldEntries);
}

void StringRefVoidTable_initWithCapacity(StringRefVoidTable *table, void *context, size_t capacity) {
  assert(table != NULL && "table cannot be NULL");
  assert(capacity && (capacity & (capacity - 1)) == 0 && "capacity must be power of 2");

  table->capacity = capacity;
  table->entries = xcalloc(table->capacity, sizeof(StringRefVoidTableEntry));
  table->count = 0;
  table->tombstones = 0;
  table->context = context;
}

void StringRefVoidTable_done(StringRefVoidTable *table) {
  if (table->entries == NULL)
    return;

#if StringRefVoidTable_CallDone
  for (StringRefVoidTableEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    StringRefVoidTable_doneKey(&p->key, table->context);
    StringRefVoidTable_doneValue(&p->value, table->context);
  }
#endif
  table->entries = NULL;
  table->capacity = 0;
  table->count = 0;
  table->tombstones = 0;
  table->context = NULL;
}

void StringRefVoidTable_clear(StringRefVoidTable *table) {
#if StringRefVoidTable_CallDone
  for (StringRefVoidTableEntry *p = table->entries, *e = table->entries + table->capacity; p != e;
       ++p) {
    StringRefVoidTable_doneKey(&p->key, table->context);
    StringRefVoidTable_doneValue(&p->value, table->context);
  }
#endif
  table->count = 0;
  table->tombstones = 0;
  memset(table->entries, 0, sizeof(StringRefVoidTableEntry) * table->capacity);
}

StringRefVoidTableEntry *StringRefVoidTable_insertKey(StringRefVoidTable *table, StringRef key, bool *inserted) {
  assert(table != NULL && !StringRefVoidTable_isEmptyKey(&key) && !StringRefVoidTable_isTombstoneKey(&key));

  // Check if we need to resize before insertion
  if (needsResize(table)) {
    resizeTable(table, table->capacity * 2);
  }

  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key);

  if (StringRefVoidTable_isEmptyKey(&entry->key)) {
    // New entry
    entry->key = key;
    table->count++;
    if (inserted)
      *inserted = true;
  } else if (StringRefVoidTable_isTombstoneKey(&entry->key)) {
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

bool StringRefVoidTable_remove(StringRefVoidTable *table, StringRef key) {
  assert(table != NULL && !StringRefVoidTable_isEmptyKey(&key) && !StringRefVoidTable_isTombstoneKey(&key));

  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key);

  if (StringRefVoidTable_equalKey(&entry->key, &key)) {
    // Found the key - replace with tombstone
    StringRefVoidTable_replaceWithTombstoneKey(&entry->key, table->context);
#if StringRefVoidTable_CallDone
    StringRefVoidTable_doneValue(&entry->value, table->context);
#endif
    table->count--;
    table->tombstones++;
    return true;
  }

  // Key not found
  return false;
}

StringRefVoidTableEntry *StringRefVoidTable_find(StringRefVoidTable *table, StringRef key) {
  assert(table != NULL && !StringRefVoidTable_isEmptyKey(&key) && !StringRefVoidTable_isTombstoneKey(&key));
  StringRefVoidTableEntry *entry = StringRefVoidTable_lookupEntryFor(table, key);
  return StringRefVoidTable_equalKey(&entry->key, &key) ? entry : NULL;
}

size_t StringRefVoidTable_size(StringRefVoidTable *table) {
  return (table != NULL) ? table->count : 0;
}

bool StringRefVoidTable_isEmpty(StringRefVoidTable *table) {
  return (table == NULL) || (table->count == 0);
}

bool StringRefVoidTable_createIterator(StringRefVoidTable *table, StringRefVoidTableIterator *iterator) {
  if (table == NULL || iterator == NULL) {
    return false;
  }

  iterator->table = table;
  iterator->index = 0;

  return true;
}

StringRefVoidTableEntry *StringRefVoidTable_iteratorNext(StringRefVoidTableIterator *iterator) {
  if (iterator == NULL || iterator->table == NULL) {
    return NULL;
  }

  StringRefVoidTable *table = iterator->table;

  // Search for next valid entry starting from current index
  while (iterator->index < table->capacity) {
    StringRefVoidTableEntry *entry = &table->entries[iterator->index];
    iterator->index++; // Advance for next call

    // Return entry if it's valid (not empty and not tombstone)
    if (!StringRefVoidTable_isEmptyKey(&entry->key) && !StringRefVoidTable_isTombstoneKey(&entry->key)) {
      return entry;
    }
  }

  // No more valid entries
  return NULL;
}
