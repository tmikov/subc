/// Generated from HashTable.templ.h.
/// hash: a96c0a06c20cd19acdb801f461bd80b1
/// -DHASHTABLE_TEMPL=UINTPTR_VOID_TABLE
/// -DHashTable.templ.h=UintptrVoidTable.h
/// -DELEMENT_TYPE_DECL=#import <UintptrKey.templ.inc>
/// -DKEY_TYPE=uintptr_t
/// -DVALUE_TYPE=void *
/// -DHashTableTempl=UintptrVoidTable

// clang-format off

#line 1 "HashTable.templ.h"
#ifndef UINTPTR_VOID_TABLE_H
#define UINTPTR_VOID_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file UintptrVoidTable.h
/// Hash table with uintptr_t keys and void * values using open addressing and quadratic
/// probing.
///
/// Two key values are reserved as sentinels: the "empty" key, whose representation must be all
/// zero bits (the entry array is zero-initialized), and the "tombstone" key that marks a removed
/// entry. Neither may be used as a real key.
///
/// The table stores keys and values by value and never releases them. If a key owns resources,
/// release them only after its entry is gone (after remove()), or when the whole table is about
/// to be cleared or finalized with no lookups in between (e.g. while iterating before done()):
/// insertKey(), set(), remove() and find() compare the stored keys on the probe sequence, which
/// for some key types (StringRef) reads the memory the key refers to.
///
/// Entry pointers returned by insertKey() and find() stay valid until the next insertKey() or
/// set() (which may rehash the table), clear() or done(). remove() does not move other entries.

// The key and value types and the key functions isEmptyKey, isTombstoneKey,
// replaceWithTombstoneKey, equalKey and hashKey.

#line 1 "UintptrKey.templ.inc"
// Define templated aliases for the UintptrKey functions.

#include "UintptrKey.h"

#define UintptrVoidTable_isEmptyKey UintptrKey_isEmptyKey
#define UintptrVoidTable_isTombstoneKey UintptrKey_isTombstoneKey
#define UintptrVoidTable_replaceWithTombstoneKey UintptrKey_replaceWithTombstoneKey
#define UintptrVoidTable_equalKey UintptrKey_equalKey
#define UintptrVoidTable_hashKey UintptrKey_hashKey
#line 29 "HashTable.templ.h"
















/// Entry in the hash table
typedef struct {
  /// Key; the empty key marks an unused slot, the tombstone key a removed entry
  uintptr_t key;
  /// Value associated with the key
  void * value;
} UintptrVoidTableEntry;

/// Hash table with uintptr_t keys and void * values
typedef struct {
  /// Array of capacity_ entries
  UintptrVoidTableEntry *entries_;
  /// Current capacity (always a power of 2, at least 8)
  size_t capacity_;
  /// Number of live entries
  size_t count_;
  /// Number of tombstone entries
  size_t tombstones_;
} UintptrVoidTable;

/// Initialize a new hash table.
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be a power of 2; values below 8 are rounded up to 8)
void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, size_t capacity);

/// Initialize a new hash table with capacity 256.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void UintptrVoidTable_init(UintptrVoidTable *table) {
  UintptrVoidTable_initWithCapacity(table, 256);
}

/// Finalize a hash table and free its entry array. Keys and values are not released. Calling
/// done() again afterwards is harmless; any other use requires re-initialization.
/// \param table Table to finalize (must not be NULL)
void UintptrVoidTable_done(UintptrVoidTable *table);

/// Remove all entries, keeping the capacity. Invalidates all entry pointers.
/// \param table Hash table (must not be NULL)
void UintptrVoidTable_clear(UintptrVoidTable *table);

/// Find a key, inserting it if it is not present. A newly inserted entry's value is zeroed.
/// May rehash the table, which invalidates all previously returned entry pointers.
/// \param table Hash table (must not be NULL)
/// \param key Key to insert (must not be the empty or tombstone key)
/// \param inserted Optional pointer to store whether the key was just inserted.
/// \return Pointer to the entry containing the key (never NULL).
UintptrVoidTableEntry *UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted);

/// Set the value for a key, inserting the key if it does not exist.
/// May rehash the table, which invalidates all previously returned entry pointers.
/// \param table Hash table (must not be NULL)
/// \param key Key (must not be the empty or tombstone key)
/// \param value Value to store
static inline void UintptrVoidTable_set(UintptrVoidTable *table, uintptr_t key, void * value) {
  UintptrVoidTable_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair. \p key is hashed and compared with the stored keys on its probe
/// sequence, including the one being removed, so the memory those keys refer to must still be
/// valid.
/// \param table Hash table (must not be NULL)
/// \param key Key to remove (must not be the empty or tombstone key)
/// \return true if the key was found and removed, false if the key was not found.
bool UintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key);

/// Find a key.
/// \param table Hash table (must not be NULL)
/// \param key Key to search for (must not be the empty or tombstone key)
/// \return Pointer to the entry with the key, or NULL if not found.
UintptrVoidTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key);

/// Get the number of entries in the table.
/// \param table Hash table (must not be NULL)
/// \return Number of live entries
size_t UintptrVoidTable_size(const UintptrVoidTable *table);

/// Check if the table is empty.
/// \param table Hash table (must not be NULL)
/// \return true if the table has no live entries
bool UintptrVoidTable_isEmpty(const UintptrVoidTable *table);

/// Iterator for enumerating table entries. Inserting into or clearing the table invalidates it;
/// removing entries does not.
typedef struct {
  /// Table being iterated
  UintptrVoidTable *table_;
  /// Index of the next entry to examine
  size_t index_;
} UintptrVoidTableIterator;

/// Initialize an iterator positioned before the first entry of the table.
/// \param table Hash table to iterate over (must not be NULL)
/// \param iterator Iterator to initialize (must not be NULL)
void UintptrVoidTable_createIterator(UintptrVoidTable *table, UintptrVoidTableIterator *iterator);

/// Get the next entry from the iterator. Entries are returned in unspecified order.
/// \param iterator Iterator to advance (must not be NULL)
/// \return Pointer to the next live entry, or NULL if there are no more entries
UintptrVoidTableEntry *UintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator);

#endif // UINTPTR_VOID_TABLE_H
