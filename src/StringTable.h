#ifndef STRINGTABLE_H
#define STRINGTABLE_H

/// \file StringTable.h
/// StringTable - A string interning table that returns unique string instances.
///
/// StringTable provides efficient string interning, ensuring that identical strings
/// are stored only once in memory. It returns UniqString pointers that contain
/// both a StringRef and the actual string data.
///
/// Key features:
/// - String deduplication: identical strings share the same memory
/// - Lookup takes O(key length) on average: StringTable_getString() hashes the key and compares
///   it with the stored strings, even for a string that was interned before
/// - Uses external BumpAlloc for efficient memory allocation
/// - Non-owning: does not manage the BumpAlloc lifetime
///
/// Usage:
/// \code
/// BumpAlloc alloc;
/// BumpAlloc_init(&alloc, 4096, 65536, 1024);
///
/// StringTable table;
/// StringTable_init(&table, &alloc);
///
/// StringRef input = StringRef_fromCString("hello");
/// const UniqString *str1 = StringTable_getString(&table, input);
/// const UniqString *str2 = StringTable_getString(&table, input);
/// assert(str1 == str2); // Same pointer returned
///
/// StringTable_done(&table);
/// BumpAlloc_done(&alloc);
/// \endcode

#include "BumpAlloc.h"
#include "StringRef.h"
#include "StringRefVoidTable.h"

#include <stddef.h>

/// Unique interned string structure.
/// The actual string data follows immediately after this struct in memory.
typedef struct UniqStringM {
  /// StringRef pointing to the data array below
  StringRef str;
  /// Flexible array member containing the null-terminated string data
  char data[];
} UniqStringM;

/// Consumers of this type should use const pointers to ensure immutability.
typedef const UniqStringM UniqString;

/// String interning table. All fields are private.
typedef struct StringTable {
  /// Hash table mapping StringRef to UniqString*
  StringRefVoidTable table_;
  /// External allocator for UniqString instances
  BumpAlloc *allocator_;
} StringTable;

/// Initialize a string table with default capacity.
/// \param table Table to initialize (must not be NULL)
/// \param allocator External BumpAlloc to use for string allocation (must not be NULL)
void StringTable_init(StringTable *table, BumpAlloc *allocator);

/// Initialize a string table with specified capacity.
/// \param table Table to initialize (must not be NULL)
/// \param allocator External BumpAlloc to use for string allocation (must not be NULL)
/// \param capacity Initial hash table capacity (must be a power of 2; values below 8 are rounded
///     up to 8)
void StringTable_initWithCapacity(StringTable *table, BumpAlloc *allocator, size_t capacity);

/// Finalize a string table.
/// This frees the hash table but does NOT free the BumpAlloc memory, so the interned strings
/// stay valid until the allocator is finalized. Calling done() again afterwards is harmless.
/// \param table Table to finalize (must not be NULL)
void StringTable_done(StringTable *table);

/// Get or create an interned string.
/// If the string already exists in the table, returns the existing UniqString.
/// Otherwise, creates a new UniqString, adds it to the table, and returns it.
/// \param table String table (must not be NULL)
/// \param key String to intern; it is copied. key.data must not be NULL, even for a zero-length
///     string (use StringRef_fromCString("") rather than StringRef_empty()).
/// \return Pointer to the interned UniqString (never NULL)
const UniqString *StringTable_getString(StringTable *table, StringRef key);

#endif // STRINGTABLE_H
