/// \file IdentTable.c
/// Implementation of the compiler proper's identifier table and of the keywords.

#include "IdentTable.h"

#include <assert.h>

_Static_assert(IDENT_TABLE_SLOT < STRING_TABLE_USER_SLOTS, "the slot must exist");

/// The spelling of each keyword, indexed by Keyword; NULL for KW_NONE.
static const char *const kSpellings[KW_NUM_KEYWORDS] = {
    NULL,
#define C_KW(name, spelling, canonical) spelling,
#include "c-kw.def"
};

/// The keyword each keyword stands for, indexed by Keyword.
static const Keyword kCanonical[KW_NUM_KEYWORDS] = {
    KW_NONE,
#define C_KW(name, spelling, canonical) KW_##canonical,
#include "c-kw.def"
};

void IdentTable_init(IdentTable *table, StringTable *strings, BumpAlloc *alloc) {
  assert(table != NULL && "table cannot be NULL");
  assert(strings != NULL && "strings cannot be NULL");
  assert(alloc != NULL && "alloc cannot be NULL");
  StringTable_claimUserData(strings, IDENT_TABLE_SLOT, table);
  table->strings_ = strings;
  table->alloc_ = alloc;
  VoidVector_initCapacity(&table->idents_, 128);
  for (unsigned kw = KW_NONE + 1; kw < KW_NUM_KEYWORDS; ++kw) {
    const UniqString *name = StringTable_getString(strings, StringRef_fromCString(kSpellings[kw]));
    Ident *ident = IdentTable_get(table, name);
    ident->keyword = (Keyword)kw;
    ident->canonical = kCanonical[kw];
  }
}

void IdentTable_done(IdentTable *table) {
  assert(table != NULL && "table cannot be NULL");
  for (size_t i = 0, e = table->idents_.size; i != e; ++i) {
    Ident *ident = *VoidVector_at(&table->idents_, i);
    ((UniqStringM *)ident->name)->userData[IDENT_TABLE_SLOT] = NULL;
  }
  VoidVector_done(&table->idents_);
  StringTable_releaseUserData(table->strings_, IDENT_TABLE_SLOT, table);
  table->strings_ = NULL;
}

Ident *IdentTable_get(IdentTable *table, const UniqString *name) {
  assert(table != NULL && "table cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  Ident *ident = name->userData[IDENT_TABLE_SLOT];
  if (ident != NULL)
    return ident;
  ident = BumpAlloc_alloc(table->alloc_, sizeof(Ident));
  ident->name = name;
  ident->keyword = KW_NONE;
  ident->canonical = KW_NONE;
  ident->ordinary = NULL;
  ident->linked = NULL;
  ident->tag = NULL;
  ident->label = NULL;
  ((UniqStringM *)name)->userData[IDENT_TABLE_SLOT] = ident;
  VoidVector_pushBack(&table->idents_, ident);
  return ident;
}

Keyword Keyword_canonical(Keyword kw) {
  assert((unsigned)kw < KW_NUM_KEYWORDS && "not a keyword");
  return kCanonical[kw];
}

const char *Keyword_spelling(Keyword kw) {
  assert(kw != KW_NONE && (unsigned)kw < KW_NUM_KEYWORDS && "not a keyword");
  return kSpellings[kw];
}
