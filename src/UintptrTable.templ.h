#ifndef UINTPTR_TABLE_TEMPL_H
#define UINTPTR_TABLE_TEMPL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// \file
/// Hash table with uintptr_t keys and VALUE_TYPE values using open addressing and quadratic
/// probing.

/// Value type for the hash table
#ifdef TEMPL_TOOL
VALUE_TYPE_DECL
#else
typedef void *VALUE_TYPE;
#endif

/// Entry in the hash table
typedef struct {
  /// Key (already hashed), 0 = empty, ~0 = tombstone
  uintptr_t key;
  /// Value associated with the key
  VALUE_TYPE value;
} UintptrTableTemplEntry;

/// Hash table with uintptr_t keys and VALUE_TYPE values
typedef struct {
  /// Array of entries
  UintptrTableTemplEntry *entries;
  /// Current capacity (always power of 2)
  size_t capacity;
  /// Number of valid entries
  size_t count;
  /// Number of tombstone entries
  size_t tombstones;
} UintptrTableTempl;

/// Initialize a new hash table
/// \param table Pointer to table to initialize (must not be NULL)
/// \param capacity Initial capacity (must be power of 2, minimum 1)
void UintptrTableTempl_initWithCapacity(UintptrTableTempl *table, size_t capacity);

/// Initialize a new hash table with default capacity.
/// \param table Pointer to table to initialize (must not be NULL)
static inline void UintptrTableTempl_init(UintptrTableTempl *table) {
  UintptrTableTempl_initWithCapacity(table, 256);
}

/// Finalize a hash table and free its allocated memory
/// \param table Table to finalize (can be NULL)
void UintptrTableTempl_done(UintptrTableTempl *table);

/// Find the entry for a given key (core lookup function)
/// \param table Hash table to search
/// \param key Key to search for (must not be 0 or ~0)
/// \return Pointer to entry where key should be or is located
UintptrTableTemplEntry *UintptrTableTempl_lookupEntryFor(UintptrTableTempl *table, uintptr_t key);

/// Insert or find a key.
/// \param table Hash table
/// \param key Key to insert (must not be 0 or ~0)
/// \param inserted Optional pointer to store whether the key was just inserted or not.
/// \return pointer to entry where key is or was found or just inserted.
UintptrTableTemplEntry *
UintptrTableTempl_insertKey(UintptrTableTempl *table, uintptr_t key, bool *inserted);

/// Set a value for a key, inserting it if it does not exist.
static inline void
UintptrTableTempl_set(UintptrTableTempl *table, uintptr_t key, VALUE_TYPE value) {
  UintptrTableTempl_insertKey(table, key, NULL)->value = value;
}

/// Remove a key-value pair
/// \param table Hash table
/// \param key Key to remove
/// \return true if key was found and removed, false if not found
bool UintptrTableTempl_remove(UintptrTableTempl *table, uintptr_t key);

/// Find a value by key
/// \param table Hash table
/// \param key Key to search for
/// \param value_out Pointer to store found value (if found)
/// \return true if key was found, false otherwise
UintptrTableTemplEntry *UintptrTableTempl_find(UintptrTableTempl *table, uintptr_t key);

/// Get the number of entries in the table
/// \param table Hash table
/// \return Number of valid entries
size_t UintptrTableTempl_size(UintptrTableTempl *table);

/// Check if table is empty
/// \param table Hash table
/// \return true if table has no entries
bool UintptrTableTempl_isEmpty(UintptrTableTempl *table);

/// Iterator for enumerating table entries
typedef struct {
  /// Table being iterated
  UintptrTableTempl *table;
  /// Current index in the entries array
  size_t index;
} UintptrTableTemplIterator;

/// Create an iterator for the hash table
/// \param table Hash table to iterate over
/// \param iterator Iterator to initialize
/// \return true if successfully initialized, false if table is NULL
bool UintptrTableTempl_createIterator(
    UintptrTableTempl *table,
    UintptrTableTemplIterator *iterator);

/// Get the next entry from the iterator
/// \param iterator Iterator to advance
/// \return Pointer to next valid entry, or NULL if no more entries
UintptrTableTemplEntry *UintptrTableTempl_iteratorNext(UintptrTableTemplIterator *iterator);

#endif // UINTPTR_VOID_TABLE_H
