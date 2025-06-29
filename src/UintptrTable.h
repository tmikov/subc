#ifndef UINTPTR_TABLE_H
#define UINTPTR_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with uintptr_t keys and VALUE_TYPE values using open addressing and quadratic
/// probing.

/// Value type for the hash table
typedef void *VALUE_TYPE;

/// Empty entry marker - key value of 0 indicates an empty slot
#define UINTPTR_TABLE_EMPTY_KEY ((uintptr_t)0)

/// Tombstone marker - key value of all 0xF bits indicates a deleted entry
#define UINTPTR_TABLE_TOMBSTONE_KEY (~(uintptr_t)0)

/// Initial table size (must be power of 2)
#define UINTPTR_TABLE_INITIAL_SIZE 256

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  uintptr_t key;
  /// Value associated with the key
  VALUE_TYPE value;
} UintptrTableEntry;

/// Hash table with uintptr_t keys and VALUE_TYPE values
typedef struct {
  /// Array of entries
  UintptrTableEntry *entries;
  /// Current capacity (always power of 2)
  size_t capacity;
  /// Number of valid entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
} UintptrVoidTable;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
void UintptrVoidTable_init(UintptrVoidTable *table);

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (can be NULL)
void UintptrVoidTable_done(UintptrVoidTable *table);

/// Find the entry for a given key (core lookup function)
/// \param table Hash table to search
/// \param key Key to search for (must not be 0 or ~0)
/// \return Pointer to entry where key should be or is located
UintptrTableEntry *UintptrVoidTable_lookupEntryFor(UintptrVoidTable *table, uintptr_t key);

/// Insert or update a key-value pair
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param value Value to associate with key
/// \return true if successfully inserted/updated, false on error
bool UintptrVoidTable_insert(UintptrVoidTable *table, uintptr_t key, VALUE_TYPE value);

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
UintptrTableEntry *UintptrVoidTable_find(UintptrVoidTable *table, uintptr_t key);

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
UintptrTableEntry *UintptrVoidTable_iteratorNext(UintptrVoidTableIterator *iterator);

#endif // UINTPTR_TABLE_H
