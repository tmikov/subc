/// Generated from HashTable.templ.h.
/// hash: fd6286823861cc0c097a8757eedcdcb6
/// -DHASHTABLE_TEMPL_SIMPLE_KEY=0
/// -DHASHTABLE_TEMPL_SIMPLE_VALUE=1
/// -DHASHTABLE_TEMPL=STRINGREF_VOID_TABLE
/// -DHashTable.templ.h=StringRefVoidTable.h
/// -DELEMENT_TYPE_DECL=#import <StringRefKey.templ.inc>
/// -DKEY_TYPE=StringRef
/// -DVALUE_TYPE=void *
/// -DHashTableTempl=StringRefVoidTable

// clang-format off

#line 1 "HashTable.templ.h"
#pragma once

#ifndef STRINGREF_VOID_TABLE_H
#define STRINGREF_VOID_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with StringRef keys and void * values using open addressing and quadratic
/// probing. The "empty" StringRef must naturally be 0, since the table is initialized to 0 on
/// initialization.

/// Value type for the hash table

#line 1 "/Users/tmikov/prog/c99/src/StringRefKey.templ.inc"
// Define templated aliases for the StringRefKey functions.

#include "StringRefKey.h"

#define StringRefVoidTable_isEmptyKey StringRefKey_isEmptyKey
#define StringRefVoidTable_isTombstoneKey StringRefKey_isTombstoneKey
#define StringRefVoidTable_replaceWithTombstoneKey StringRefKey_replaceWithTombstoneKey
#define StringRefVoidTable_equalKey StringRefKey_equalKey
#define StringRefVoidTable_hashKey StringRefKey_hashKey
#define StringRefVoidTable_doneKey StringRefKey_doneKey
#line 18 "HashTable.templ.h"



















/// Functions for handling uintptr_t keys.
#if 0
/// Check if a key is empty (0).
static inline bool StringRefVoidTable_isEmptyKey(const uintptr_t *key) {
  return *key == 0;
}
/// Replace the key with a tombstone key.
static inline bool StringRefVoidTable_isTombstoneKey(const uintptr_t *key) {
  return *key == ~(uintptr_t)0;
}
/// Replace a key with a tombstone key. This is used when removing an entry.
static inline void StringRefVoidTable_replaceWithTombstoneKey(uintptr_t *key, void *context) {
  *key = ~(uintptr_t)0;
}
/// Compare two keys for equality. The comparison needs to support tombstone and empty keys.
static inline bool StringRefVoidTable_equalKey(const uintptr_t *key1, const uintptr_t *key2) {
  return *key1 == *key2;
}
/// Hash a key to a 32-bit value.
static inline uint32_t StringRefVoidTable_hashKey(const uintptr_t *key) {
  uintptr_t res = *key * 37;
  if (sizeof(uintptr_t) <= 4) {
    return (uint32_t)res;
  } else {
    return (uint32_t)(res >> 32) ^ (uint32_t)res;
  }
}
/// Free a key. Must support tombstone and empty keys.
static inline void StringRefVoidTable_doneKey(StringRef *key, void *context) {}
#endif

/// Functions for handling trivial values (that don't require cleaning up).
#if 1
/// Free a value.
static inline void StringRefVoidTable_doneValue(void * *key, void *context) {}
#endif

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  StringRef key;
  /// Value associated with the key
  void * value;
} StringRefVoidTableEntry;

/// Hash table with StringRef keys and void * values
typedef struct {
  /// Array of entries
  StringRefVoidTableEntry *entries;
  /// Current capacity (always power of 2)
  size_t capacity;
  /// Number of valid entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
  /// Context to be passed to key/value functions.
  void *context;
} StringRefVoidTable;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be power of 2, minimum 1)
void StringRefVoidTable_initWithCapacity(StringRefVoidTable *table, void *context, size_t capacity);

/// Initialize a new hash table with default capacity and NULL context.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void StringRefVoidTable_init(StringRefVoidTable *table) {
  StringRefVoidTable_initWithCapacity(table, NULL, 256);
}

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (must not be NULL)
void StringRefVoidTable_done(StringRefVoidTable *table);

/// Clear all contents of the hash table, but keep the capacity.
void StringRefVoidTable_clear(StringRefVoidTable *table);

/// Insert or find a key.
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param inserted Optional pointer to store whether the key was just inserted or not.
/// \return pointer to entry where key is or was found or just inserted.
StringRefVoidTableEntry *StringRefVoidTable_insertKey(StringRefVoidTable *table, StringRef key, bool *inserted);

/// Set a value for a key, inserting it if it does not exist.
static inline void StringRefVoidTable_set(StringRefVoidTable *table, StringRef key, void * value) {
  StringRefVoidTable_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair
/// \param table Hash table
/// \param key Key to remove
/// \return true if the key was found and removed, false if the key was not found.
bool StringRefVoidTable_remove(StringRefVoidTable *table, StringRef key);

/// Find a value by key
/// \param table Hash table
/// \param key Key to search for
/// \return Pointer to entry with the key, or NULL if not found.
StringRefVoidTableEntry *StringRefVoidTable_find(StringRefVoidTable *table, StringRef key);

/// Get the number of entries in the table
/// \param table Hash table
/// \return Number of valid entries
size_t StringRefVoidTable_size(StringRefVoidTable *table);

/// Check if table is empty
/// \param table Hash table
/// \return true if table has no entries
bool StringRefVoidTable_isEmpty(StringRefVoidTable *table);

/// Iterator for enumerating table entries
typedef struct {
  /// Table being iterated
  StringRefVoidTable *table;
  /// Current index in the entries array
  size_t index;
} StringRefVoidTableIterator;

/// Create an iterator for the hash table
/// \param table Hash table to iterate over
/// \param iterator Iterator to initialize
/// \return true if successfully initialized, false if table is NULL
bool StringRefVoidTable_createIterator(StringRefVoidTable *table, StringRefVoidTableIterator *iterator);

/// Get the next entry from the iterator
/// \param iterator Iterator to advance
/// \return Pointer to next valid entry, or NULL if no more entries
StringRefVoidTableEntry *StringRefVoidTable_iteratorNext(StringRefVoidTableIterator *iterator);

#endif // STRINGREF_VOID_TABLE_H
