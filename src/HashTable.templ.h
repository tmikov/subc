#pragma once

#ifndef HASHTABLE_TEMPL_H
#define HASHTABLE_TEMPL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with KEY_TYPE keys and VALUE_TYPE values using open addressing and quadratic
/// probing. The "empty" KEY_TYPE must naturally be 0, since the table is initialized to 0 on
/// initialization.

/// Value type for the hash table
#ifdef TEMPL_TOOL
ELEMENT_TYPE_DECL
#else

// Required substitutions:
// HASHTABLE_TEMPL
// HashTableTempl.h
// ELEMENT_TYPE_DECL
// KEY_TYPE
// VALUE_TYPE
// HASHTABLE_TEMPL_SIMPLE_KEY
// HASHTABLE_TEMPL_SIMPLE_VALUE
// HashTableTempl

typedef uintptr_t KEY_TYPE;
typedef void *VALUE_TYPE;

#define HASHTABLE_TEMPL_SIMPLE_KEY 1
#define HASHTABLE_TEMPL_SIMPLE_VALUE 1
#endif

/// Functions for handling uintptr_t keys.
#if HASHTABLE_TEMPL_SIMPLE_KEY
/// Check if a key is empty (0).
static inline bool HashTableTempl_isEmptyKey(const uintptr_t *key) {
  return *key == 0;
}
/// Replace the key with a tombstone key.
static inline bool HashTableTempl_isTombstoneKey(const uintptr_t *key) {
  return *key == ~(uintptr_t)0;
}
/// Replace a key with a tombstone key. This is used when removing an entry.
static inline void HashTableTempl_replaceWithTombstoneKey(uintptr_t *key, void *context) {
  *key = ~(uintptr_t)0;
}
/// Compare two keys for equality. The comparison needs to support tombstone and empty keys.
static inline bool HashTableTempl_equalKey(const uintptr_t *key1, const uintptr_t *key2) {
  return *key1 == *key2;
}
/// Hash a key to a 32-bit value.
static inline uint32_t HashTableTempl_hashKey(const uintptr_t *key) {
  uintptr_t res = *key * 37;
  if (sizeof(uintptr_t) <= 4) {
    return (uint32_t)res;
  } else {
    return (uint32_t)(res >> 32) ^ (uint32_t)res;
  }
}
/// Free a key. Must support tombstone and empty keys.
static inline void HashTableTempl_doneKey(KEY_TYPE *key, void *context) {}
#endif

/// Functions for handling trivial values (that don't require cleaning up).
#if HASHTABLE_TEMPL_SIMPLE_VALUE
/// Free a value.
static inline void HashTableTempl_doneValue(VALUE_TYPE *key, void *context) {}
#endif

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  KEY_TYPE key;
  /// Value associated with the key
  VALUE_TYPE value;
} HashTableTemplEntry;

/// Hash table with KEY_TYPE keys and VALUE_TYPE values
typedef struct {
  /// Array of entries
  HashTableTemplEntry *entries;
  /// Current capacity (always power of 2)
  size_t capacity;
  /// Number of valid entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
  /// Context to be passed to key/value functions.
  void *context;
} HashTableTempl;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be power of 2, minimum 1)
void HashTableTempl_initWithCapacity(HashTableTempl *table, void *context, size_t capacity);

/// Initialize a new hash table with default capacity and NULL context.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void HashTableTempl_init(HashTableTempl *table) {
  HashTableTempl_initWithCapacity(table, NULL, 256);
}

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (must not be NULL)
void HashTableTempl_done(HashTableTempl *table);

/// Clear all contents of the hash table, but keep the capacity.
void HashTableTempl_clear(HashTableTempl *table);

/// Insert or find a key.
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param inserted Optional pointer to store whether the key was just inserted or not.
/// \return pointer to entry where key is or was found or just inserted.
HashTableTemplEntry *HashTableTempl_insertKey(HashTableTempl *table, KEY_TYPE key, bool *inserted);

/// Set a value for a key, inserting it if it does not exist.
static inline void HashTableTempl_set(HashTableTempl *table, KEY_TYPE key, VALUE_TYPE value) {
  HashTableTempl_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair
/// \param table Hash table
/// \param key Key to remove
/// \return true if the key was found and removed, false if the key was not found.
bool HashTableTempl_remove(HashTableTempl *table, KEY_TYPE key);

/// Find a value by key
/// \param table Hash table
/// \param key Key to search for
/// \return Pointer to entry with the key, or NULL if not found.
HashTableTemplEntry *HashTableTempl_find(HashTableTempl *table, KEY_TYPE key);

/// Get the number of entries in the table
/// \param table Hash table
/// \return Number of valid entries
size_t HashTableTempl_size(HashTableTempl *table);

/// Check if table is empty
/// \param table Hash table
/// \return true if table has no entries
bool HashTableTempl_isEmpty(HashTableTempl *table);

/// Iterator for enumerating table entries
typedef struct {
  /// Table being iterated
  HashTableTempl *table;
  /// Current index in the entries array
  size_t index;
} HashTableTemplIterator;

/// Create an iterator for the hash table
/// \param table Hash table to iterate over
/// \param iterator Iterator to initialize
/// \return true if successfully initialized, false if table is NULL
bool HashTableTempl_createIterator(HashTableTempl *table, HashTableTemplIterator *iterator);

/// Get the next entry from the iterator
/// \param iterator Iterator to advance
/// \return Pointer to next valid entry, or NULL if no more entries
HashTableTemplEntry *HashTableTempl_iteratorNext(HashTableTemplIterator *iterator);

#endif // HASHTABLE_TEMPL_H
