#pragma once

#ifndef HASHTABLE_TEMPL_H
#define HASHTABLE_TEMPL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file HashTable.templ.h
/// Hash table with KEY_TYPE keys and VALUE_TYPE values using open addressing and quadratic
/// probing.
///
/// Two key values are reserved as sentinels: the "empty" key, whose representation must be all
/// zero bits (the entry array is zero-initialized), and the "tombstone" key that marks a removed
/// entry. Neither may be used as a real key.
///
/// The table stores keys and values by value and never releases them; if they own resources,
/// the caller must release them before removing the entry or finalizing the table.
///
/// Entry pointers returned by insertKey() and find() stay valid until the next insertKey() or
/// set() (which may rehash the table), clear() or done(). remove() does not move other entries.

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
// HashTableTempl

typedef uintptr_t KEY_TYPE;
typedef void *VALUE_TYPE;

#define HASHTABLE_TEMPL_SIMPLE_KEY 1
#endif

/// Functions for handling uintptr_t keys: 0 is the empty key and ~0 is the tombstone key.
#if HASHTABLE_TEMPL_SIMPLE_KEY
/// Check if a key is the empty key (0).
static inline bool HashTableTempl_isEmptyKey(const uintptr_t *key) {
  return *key == 0;
}
/// Check if a key is the tombstone key (~0).
static inline bool HashTableTempl_isTombstoneKey(const uintptr_t *key) {
  return *key == ~(uintptr_t)0;
}
/// Replace a key with the tombstone key. This is used when removing an entry.
/// \param key Key to overwrite
/// \param context The table's context (unused)
static inline void HashTableTempl_replaceWithTombstoneKey(uintptr_t *key, void *context) {
  *key = ~(uintptr_t)0;
}
/// Compare two keys for equality. Only called with real keys, never with the empty or tombstone
/// key.
static inline bool HashTableTempl_equalKey(const uintptr_t *key1, const uintptr_t *key2) {
  return *key1 == *key2;
}
/// Hash a key to a 32-bit value. Uses the MurmurHash3 64-bit finalizer, so that every key bit
/// affects the low bits used to index the table (pointer keys have zero low bits).
static inline uint32_t HashTableTempl_hashKey(const uintptr_t *key) {
  uint64_t h = (uint64_t)*key;
  h ^= h >> 33;
  h *= UINT64_C(0xff51afd7ed558ccd);
  h ^= h >> 33;
  h *= UINT64_C(0xc4ceb9fe1a85ec53);
  h ^= h >> 33;
  return (uint32_t)h;
}
#endif

/// Entry in the hash table
typedef struct {
  /// Key; the empty key marks an unused slot, the tombstone key a removed entry
  KEY_TYPE key;
  /// Value associated with the key
  VALUE_TYPE value;
} HashTableTemplEntry;

/// Hash table with KEY_TYPE keys and VALUE_TYPE values
typedef struct {
  /// Array of capacity entries
  HashTableTemplEntry *entries;
  /// Current capacity (always a power of 2, at least 8)
  size_t capacity;
  /// Number of live entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
  /// Opaque pointer passed to the key's replaceWithTombstoneKey function.
  void *context;
} HashTableTempl;

/// Initialize a new hash table.
/// \param table Pointer to table to initialize (must not be NULL)
/// \param context Opaque pointer passed to the key's replaceWithTombstoneKey function (may be
///     NULL)
/// \param capacity Initial capacity (must be a power of 2; values below 8 are rounded up to 8)
void HashTableTempl_initWithCapacity(HashTableTempl *table, void *context, size_t capacity);

/// Initialize a new hash table with capacity 256 and NULL context.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void HashTableTempl_init(HashTableTempl *table) {
  HashTableTempl_initWithCapacity(table, NULL, 256);
}

/// Finalize a hash table and free its entry array. Keys and values are not released. Calling
/// done() again afterwards is harmless; any other use requires re-initialization.
/// \param table Table to finalize (must not be NULL)
void HashTableTempl_done(HashTableTempl *table);

/// Remove all entries, keeping the capacity. Invalidates all entry pointers.
/// \param table Hash table (must not be NULL)
void HashTableTempl_clear(HashTableTempl *table);

/// Find a key, inserting it if it is not present. A newly inserted entry's value is zeroed.
/// May rehash the table, which invalidates all previously returned entry pointers.
/// \param table Hash table (must not be NULL)
/// \param key Key to insert (must not be the empty or tombstone key)
/// \param inserted Optional pointer to store whether the key was just inserted.
/// \return Pointer to the entry containing the key (never NULL).
HashTableTemplEntry *HashTableTempl_insertKey(HashTableTempl *table, KEY_TYPE key, bool *inserted);

/// Set the value for a key, inserting the key if it does not exist.
/// May rehash the table, which invalidates all previously returned entry pointers.
/// \param table Hash table (must not be NULL)
/// \param key Key (must not be the empty or tombstone key)
/// \param value Value to store
static inline void HashTableTempl_set(HashTableTempl *table, KEY_TYPE key, VALUE_TYPE value) {
  HashTableTempl_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair.
/// \param table Hash table (must not be NULL)
/// \param key Key to remove (must not be the empty or tombstone key)
/// \return true if the key was found and removed, false if the key was not found.
bool HashTableTempl_remove(HashTableTempl *table, KEY_TYPE key);

/// Find a key.
/// \param table Hash table (must not be NULL)
/// \param key Key to search for (must not be the empty or tombstone key)
/// \return Pointer to the entry with the key, or NULL if not found.
HashTableTemplEntry *HashTableTempl_find(HashTableTempl *table, KEY_TYPE key);

/// Get the number of entries in the table.
/// \param table Hash table (must not be NULL)
/// \return Number of live entries
size_t HashTableTempl_size(const HashTableTempl *table);

/// Check if the table is empty.
/// \param table Hash table (must not be NULL)
/// \return true if the table has no live entries
bool HashTableTempl_isEmpty(const HashTableTempl *table);

/// Iterator for enumerating table entries. Inserting into or clearing the table invalidates it;
/// removing entries does not.
typedef struct {
  /// Table being iterated
  HashTableTempl *table;
  /// Index of the next entry to examine
  size_t index;
} HashTableTemplIterator;

/// Initialize an iterator positioned before the first entry of the table.
/// \param table Hash table to iterate over (must not be NULL)
/// \param iterator Iterator to initialize (must not be NULL)
void HashTableTempl_createIterator(HashTableTempl *table, HashTableTemplIterator *iterator);

/// Get the next entry from the iterator. Entries are returned in unspecified order.
/// \param iterator Iterator to advance (must not be NULL)
/// \return Pointer to the next live entry, or NULL if there are no more entries
HashTableTemplEntry *HashTableTempl_iteratorNext(HashTableTemplIterator *iterator);

#endif // HASHTABLE_TEMPL_H
