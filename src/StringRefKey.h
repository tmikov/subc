#ifndef STRINGREFKEY_H
#define STRINGREFKEY_H

/// \file StringRefKey.h
/// Enable using StringRef as a key in HashTable.

#include "StringRef.h"

#include "hashmap_h/crc32.h"

/// Check if a key is empty (0).
static inline bool StringRefKey_isEmptyKey(const StringRef *key) {
  return key->data == 0;
}
/// Replace the key with a tombstone key.
static inline bool StringRefKey_isTombstoneKey(const StringRef *key) {
  return (uintptr_t)key->data == ~(uintptr_t)0;
}
/// Replace a key with a tombstone key. This is used when removing an entry.
static inline void StringRefKey_replaceWithTombstoneKey(StringRef *key, void *context) {
  key->data = (const char *)~(uintptr_t)0;
  key->length = 0;
}
/// Compare two keys for equality. The comparison needs to support tombstone and empty keys.
static inline bool StringRefKey_equalKey(const StringRef *key1, const StringRef *key2) {
  return StringRef_equals(*key1, *key2);
}
/// Hash a key to a 32-bit value.
static inline uint32_t StringRefKey_hashKey(const StringRef *key) {
  return crc32_hash(~(uint32_t)0, key->data, key->length);
}
/// Free a key. Must support tombstone and empty keys.
static inline void StringRefKey_doneKey(StringRef *key, void *context) {}

#endif // STRINGREFKEY_H
