// Define templated aliases for the UintptrKey functions.

#include "UintptrKey.h"

#define HashTableTempl_isEmptyKey UintptrKey_isEmptyKey
#define HashTableTempl_isTombstoneKey UintptrKey_isTombstoneKey
#define HashTableTempl_replaceWithTombstoneKey UintptrKey_replaceWithTombstoneKey
#define HashTableTempl_equalKey UintptrKey_equalKey
#define HashTableTempl_hashKey UintptrKey_hashKey
