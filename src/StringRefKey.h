#ifndef STRINGREFKEY_H
#define STRINGREFKEY_H

/// \file StringRefKey.h
/// Key functions for using StringRef as the key of a HashTable (see StringRefVoidTable.h).
///
/// A StringRef with NULL data is the empty key and one with data == ~0 is the tombstone key, so
/// real keys must have non-NULL data (a zero-length key such as StringRef_fromCString("") is
/// fine). The table stores the StringRef itself, not a copy of the characters: the referenced
/// data must stay valid and unchanged for as long as the entry is in the table, including
/// during the remove() that takes it out, which compares the stored characters.

#include "StringRef.h"

#include <stdbool.h>
#include <stdint.h>

/// Check if a key is the empty key (NULL data).
static inline bool StringRefKey_isEmptyKey(const StringRef *key) {
  return key->data == NULL;
}
/// Check if a key is the tombstone key (data == ~0).
static inline bool StringRefKey_isTombstoneKey(const StringRef *key) {
  return (uintptr_t)key->data == ~(uintptr_t)0;
}
/// Replace a key with the tombstone key. This is used when removing an entry.
/// \param key Key to overwrite
static inline void StringRefKey_replaceWithTombstoneKey(StringRef *key) {
  key->data = (const char *)~(uintptr_t)0;
  key->length = 0;
}
/// Compare two keys for equality. Only called with real keys, never with the empty or tombstone
/// key.
static inline bool StringRefKey_equalKey(const StringRef *key1, const StringRef *key2) {
  return StringRef_equals(*key1, *key2);
}
/// Hash a key's characters to a 32-bit value.
/// \param key Key to hash (must not be NULL)
/// \return Hash of the key's characters
uint32_t StringRefKey_hashKey(const StringRef *key);

#endif // STRINGREFKEY_H
