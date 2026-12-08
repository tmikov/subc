#include "StringRefKey.h"

#include "hashmap_h/crc32.h"

uint32_t StringRefKey_hashKey(const StringRef *key) {
  return crc32_hash(~(uint32_t)0, key->data, key->length);
}
