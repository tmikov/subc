#ifndef IDENTTABLE_H
#define IDENTTABLE_H

/// \file IdentTable.h
/// IdentTable - the compiler proper's identifiers, and the keywords.
///
/// Each identifier the compiler proper meets gets a record (Ident), made on first use: the
/// keyword it is, if any, and the innermost visible declaration of its name in each name space.
/// The string of an identifier leads to its record through slot IDENT_TABLE_SLOT of
/// UniqString::userData, so finding the record is one load. The table claims that slot of its
/// string table for its whole life, beside the preprocessor's slot PP_IDENT_SLOT: one table and
/// one preprocessor may share a string table, two tables may not. Tables over different string
/// tables are independent.

#include "BumpAlloc.h"
#include "StringTable.h"
#include "VoidVector.h"

/// The slot of UniqString::userData that an identifier table claims: the records.
#define IDENT_TABLE_SLOT 1

/// A keyword of C11 or of the extensions subc accepts (see c-kw.def), or KW_NONE.
typedef enum Keyword {
  KW_NONE,
#define C_KW(name, spelling, canonical) KW_##name,
#include "c-kw.def"
  KW_NUM_KEYWORDS
} Keyword;

struct Decl;

/// The record of the compiler proper for one identifier.
typedef struct Ident {
  /// The identifier.
  const UniqString *name;
  /// The keyword it is, or KW_NONE. An alternative spelling (`__inline__`) has its own value;
  /// \c canonical is the keyword it stands for (KW_inline).
  Keyword keyword;
  /// Keyword_canonical() of \c keyword: the keyword the parser acts on, KW_NONE if it is none.
  Keyword canonical;
  /// The innermost visible declaration in the name space of ordinary identifiers and of tags
  /// (Decl.h); NULL when none is. Each heads a chain through Decl::shadowed, which the scopes
  /// maintain (Scope.h).
  struct Decl *ordinary, *tag;
  /// The label of that name in the function body being parsed (DECL_LABEL), from its first use on,
  /// be it a `goto`; NULL for none, and outside of a body (see Sema_lookupLabel()).
  struct Decl *label;
  /// The first declaration, in a function body, of an object or a function with external linkage
  /// that no declaration before it declared; NULL for none. It stays once its scope is closed:
  /// where nothing of the name is visible, a new declaration with linkage is checked against it
  /// (Clang's findLocallyScopedExternCDecl()).
  struct Decl *linked;
} Ident;

/// The compiler proper's identifiers of one compilation. All fields private.
typedef struct IdentTable {
  /// The strings of the identifiers, whose slot IDENT_TABLE_SLOT this table has claimed.
  StringTable *strings_;
  /// Holds the records.
  BumpAlloc *alloc_;
  /// vector<Ident *>: every record made, so that IdentTable_done() can clear the slot of its
  /// string without walking the whole string table, most of whose strings have no record.
  VoidVector idents_;
} IdentTable;

/// Claim slot IDENT_TABLE_SLOT of \p strings, and record every keyword in it (interning the
/// spellings). \p alloc holds the records; it must outlive the table.
///
/// \param table The table to initialize (must not be NULL).
/// \param strings The strings of the identifiers (must not be NULL). Its slot IDENT_TABLE_SLOT
///   must not be claimed (a debug build asserts it), and it must outlive the table: until
///   IdentTable_done() the slot holds the records, which nothing else may change.
/// \param alloc The allocator of the records (must not be NULL).
void IdentTable_init(IdentTable *table, StringTable *strings, BumpAlloc *alloc);

/// Clear the slot of every string that has a record and release the claim. The records stay
/// valid as long as their allocator, but no string leads to them any more.
///
/// \param table The table (must not be NULL).
void IdentTable_done(IdentTable *table);

/// \param table The table (must not be NULL).
/// \param name An identifier of the string table given to IdentTable_init() (must not be NULL).
/// \return the record of \p name, created on first use.
Ident *IdentTable_get(IdentTable *table, const UniqString *name);

/// \param kw A keyword, or KW_NONE.
/// \return the keyword an alternative spelling stands for; \p kw itself otherwise.
Keyword Keyword_canonical(Keyword kw);

/// \param kw A keyword, not KW_NONE.
/// \return the spelling of \p kw.
const char *Keyword_spelling(Keyword kw);

#endif // IDENTTABLE_H
