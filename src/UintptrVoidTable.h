/// Generated from HashTable.templ.h.
/// hash: c7379fa547b7dd3e8b9c2b8747a3feb0
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=1
/// -DHASHTABLE_TEMPL_SIMPLE_VALUE=1
/// -DHASHTABLE_TEMPL=UINTPTR_VOID_TABLE
/// -DHashTable.templ.h=UintptrVoidTable.h
/// -DELEMENT_TYPE_DECL=
/// -DKEY_TYPE=uintptr_t
/// -DVALUE_TYPE=void *
/// -DHashTableTempl=UintptrVoidTable

// clang-format off

#line 1 "HashTable.templ.h"
#pragma once

#ifndef UINTPTR_VOID_TABLE_H
#define UINTPTR_VOID_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with uintptr_t keys and void * values using open addressing and quadratic
/// probing. The "empty" uintptr_t must naturally be 0, since the table is initialized to 0 on
/// initialization.

/// Value type for the hash table





















/// Functions for handling uintptr_t keys.
#if 1
/// Check if a key is empty (0).
static inline bool UintptrVoidTable_isEmptyKey(const uintptr_t *key) {
  return *key == 0;
}
/// Replace the key with a tombstone key.
static inline bool UintptrVoidTable_isTombstoneKey(const uintptr_t *key) {
  return *key == ~(uintptr_t)0;
}
/// Replace a key with a tombstone key. This is used when removing an entry.
static inline void UintptrVoidTable_replaceWithTombstoneKey(uintptr_t *key, void *context) {
  *key = ~(uintptr_t)0;
}
/// Compare two keys for equality. The comparison needs to support tombstone and empty keys.
static inline bool UintptrVoidTable_equalKey(const uintptr_t *key1, const uintptr_t *key2) {
  return *key1 == *key2;
}
/// Hash a key to a 32-bit value.
static inline uint32_t UintptrVoidTable_hashKey(const uintptr_t *key) {
  uintptr_t res = *key * 37;
  if (sizeof(uintptr_t) <= 4) {
    return (uint32_t)res;
  } else {
    return (uint32_t)(res >> 32) ^ (uint32_t)res;
  }
}
/// Free a key. Must support tombstone and empty keys.
static inline void UintptrVoidTable_doneKey(uintptr_t *key, void *context) {}
#endif

/// Functions for handling trivial values (that don't require cleaning up).
#if 1
/// Free a value.
static inline void UintptrVoidTable_doneValue(void * *key, void *context) {}
#endif

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  uintptr_t key;
  /// Value associated with the key
  void * value;
} UintptrVoidTableEntry;

/// Hash table with uintptr_t keys and void * values
typedef struct {
  /// Array of entries
  UintptrVoidTableEntry *entries;
  /// Current capacity (always power of 2)
  size_t capacity;
  /// Number of valid entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
  /// Context to be passed to key/value functions.
  void *context;
} UintptrVoidTable;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be power of 2, minimum 1)
void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, void *context, size_t capacity);

/// Initialize a new hash table with default capacity and NULL context.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void UintptrVoidTable_init(UintptrVoidTable *table) {
  UintptrVoidTable_initWithCapacity(table, NULL, 256);
}

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (must not be NULL)
void UintptrVoidTable_done(UintptrVoidTable *table);

/// Clear all contents of the hash table, but keep the capacity.
void UintptrVoidTable_clear(UintptrVoidTable *table);

/// Insert or find a key.
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param inserted Optional pointer to store whether the key was just inserted or not.
/// \return pointer to entry where key is or was found or just inserted.
UintptrVoidTableEntry *UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted);

/// Set a value for a key, inserting it if it does not exist.
static inline void UintptrVoidTable_set(UintptrVoidTable *table, uintptr_t key, void * value) {
  UintptrVoidTable_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair
/// \param table Hash table
/// \param key Key to remove
/// \return true if the key was found and removed, false if the key was not found.
bool UintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key);

/// Find a value by key
/// \param table Hash table
/// \param key Key to search for
/// \return Pointer to entry with the key, or NULL if not found.
UintptrVoidTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key);

/// Get the number of entries in the table
/// \param table Hash table
/// \return Number of valid entries
size_t UintptrVoidTable_size(UintptrVoidTable *table);

/// Check if table is empty
/// \param table Hash table
/// \return true if table has no entries
bool UintptrVoidTable_isEmpty(UintptrVoidTable *table);

/// Iterator for enumerating table entries
typedef struct {
  /// Table being iterated
  UintptrVoidTable *table;
  /// Current index in the entries array
  size_t index;
} UintptrVoidTableIterator;

/// Create an iterator for the hash table
/// \param table Hash table to iterate over
/// \param iterator Iterator to initialize
/// \return true if successfully initialized, false if table is NULL
bool UintptrVoidTable_createIterator(UintptrVoidTable *table, UintptrVoidTableIterator *iterator);

/// Get the next entry from the iterator
/// \param iterator Iterator to advance
/// \return Pointer to next valid entry, or NULL if no more entries
UintptrVoidTableEntry *UintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator);

#endif // UINTPTR_VOID_TABLE_H
