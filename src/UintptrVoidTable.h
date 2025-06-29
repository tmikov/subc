/// Generated from UintptrTable.templ.h.
/// hash: a827dd163f1ea0cf2a2125704831a037
/// -DUINTPTR_TABLE_TEMPL=UINTPTR_VOID_TABLE
/// -DVALUE_TYPE_DECL=
/// -DVALUE_TYPE=void *
/// -DUintptrTableTempl=UintptrVoidTable

#line 1 "UintptrTable.templ.h"
#ifndef UINTPTR_VOID_TABLE_H
#define UINTPTR_VOID_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with uintptr_t keys and void * values using open addressing and quadratic
/// probing.

/// Value type for the hash table

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  uintptr_t key;
  /// Value associated with the key
  void *value;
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
} UintptrVoidTable;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be power of 2, minimum 1)
void UintptrVoidTable_initWithCapacity(UintptrVoidTable *table, size_t capacity);

/// Initialize a new hash table with default capacity.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void UintptrVoidTable_init(UintptrVoidTable *table) {
  UintptrVoidTable_initWithCapacity(table, 256);
}

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (can be NULL)
void UintptrVoidTable_done(UintptrVoidTable *table);

/// Find the entry for a given key (core lookup function)
/// \param table Hash table to search
/// \param key Key to search for (must not be 0 or ~0)
/// \return Pointer to entry where key should be or is located
UintptrVoidTableEntry *UintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key);

/// Insert or find a key.
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param inserted Optional pointer to store whether the key was just inserted or not.
/// \return pointer to entry where key is or was found or just inserted.
UintptrVoidTableEntry *
UintptrVoidTable_insertKey(UintptrVoidTable *table, uintptr_t key, bool *inserted);

/// Set a value for a key, inserting it if it does not exist.
static inline void UintptrVoidTable_set(UintptrVoidTable *table, uintptr_t key, void *value) {
  UintptrVoidTable_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair
/// \param table Hash table
/// \param key Key to remove
/// \return true if key was found and removed, false if not found
bool UintptrVoidTable_remove(UintptrVoidTable *table, uintptr_t key);

/// Find a value by key
/// \param table Hash table
/// \param key Key to search for
/// \param value_out Pointer to store found value (if found)
/// \return true if key was found, false otherwise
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
