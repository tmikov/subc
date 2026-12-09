#ifndef UINTPTRKEY_H
#define UINTPTRKEY_H

/// \file UintptrKey.h
/// Key functions for using uintptr_t as the key of a HashTable (see UintptrVoidTable.h).
///
/// 0 is the empty key and ~0 is the tombstone key; neither may be used as a real key.

#include <stdbool.h>
#include <stdint.h>

/// Check if a key is the empty key (0).
/// \param key Key to check (must not be NULL)
/// \return true if \p key is 0
static inline bool UintptrKey_isEmptyKey(const uintptr_t *key) {
  return *key == 0;
}

/// Check if a key is the tombstone key (~0).
/// \param key Key to check (must not be NULL)
/// \return true if \p key is ~0
static inline bool UintptrKey_isTombstoneKey(const uintptr_t *key) {
  return *key == ~(uintptr_t)0;
}

/// Replace a key with the tombstone key. This is used when removing an entry.
/// \param key Key to overwrite (must not be NULL)
static inline void UintptrKey_replaceWithTombstoneKey(uintptr_t *key) {
  *key = ~(uintptr_t)0;
}

/// Compare two keys for equality. Only called with real keys, never with the empty or tombstone
/// key.
/// \param key1 First key (must not be NULL)
/// \param key2 Second key (must not be NULL)
/// \return true if the keys are equal
static inline bool UintptrKey_equalKey(const uintptr_t *key1, const uintptr_t *key2) {
  return *key1 == *key2;
}

/// Hash a key to a 32-bit value. Uses the MurmurHash3 64-bit finalizer, so that every key bit
/// affects the low bits used to index the table (pointer keys have zero low bits).
/// \param key Key to hash (must not be NULL)
/// \return Hash of the key
static inline uint32_t UintptrKey_hashKey(const uintptr_t *key) {
  uint64_t h = (uint64_t)*key;
  h ^= h >> 33;
  h *= UINT64_C(0xff51afd7ed558ccd);
  h ^= h >> 33;
  h *= UINT64_C(0xc4ceb9fe1a85ec53);
  h ^= h >> 33;
  return (uint32_t)h;
}

#endif // UINTPTRKEY_H
