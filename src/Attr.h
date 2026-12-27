#ifndef ATTR_H
#define ATTR_H

/// \file Attr.h
/// Attr - the GNU attributes (`__attribute__((...))`) the compiler proper knows, and the
/// attributes of a declaration as the parser hands them to sema.
///
/// The table holds every GNU attribute name Clang 18 knows on subc's targets, and what subc
/// does with each (AttrAction): it acts on a few with parsers of their own, drops the others
/// silently (their arguments skipped as balanced tokens), gives Clang's `'x' attribute ignored`
/// for those Clang knows only in other languages, and rejects with an error of its own those
/// that change the layout or the representation of a type and that it does not implement. A
/// name that is not in the table, or that exists only for another architecture, is Clang's
/// `unknown attribute 'x' ignored`.
///
/// A declaration's attributes are kept in AttrList: the `_Alignas` specifiers are among them,
/// as Clang keeps them, so that the attributes of a declaration are handled in Clang's order.

#include "IdentTable.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "Target.h"

#include <stdbool.h>

struct Expr;

/// What an attribute is, for the attributes subc acts on.
typedef enum AttrKind {
  /// A name Clang does not know on the target: `unknown attribute 'x' ignored`.
  ATTR_UNKNOWN,
  /// A known attribute subc does not act on: see AttrInfo::action.
  ATTR_OTHER,
  /// `aligned` or `aligned(N)`: Attr::u.align.
  ATTR_ALIGNED,
  /// `packed`.
  ATTR_PACKED,
  /// `noreturn`.
  ATTR_NORETURN,
  /// `deprecated`, `deprecated("message")`, `deprecated("message", "replacement")`:
  /// Attr::u.message.
  ATTR_DEPRECATED,
  /// `unused`.
  ATTR_UNUSED,
  /// `may_alias`.
  ATTR_MAY_ALIAS,
  /// `transparent_union`.
  ATTR_TRANSPARENT_UNION,
  /// `gnu_inline`: GNU89 `extern inline`.
  ATTR_GNU_INLINE,
  /// `overloadable`: Clang's overloading of functions in C.
  ATTR_OVERLOADABLE,
  /// `mode(M)`: Attr::u.mode.
  ATTR_MODE,
  /// `ms_struct` (ATTR_REJECT): Microsoft's layout of a record, which subc does not implement;
  /// on anything but a record, Clang's warning.
  ATTR_MS_STRUCT,
  /// `_Alignas(N)` or `_Alignas(type-name)` among declaration specifiers: Attr::u.align.
  ATTR_ALIGNAS,
} AttrKind;

/// What subc does with a known attribute.
typedef enum AttrAction {
  /// Parses its arguments with a parser of its own and acts on it (the kinds after ATTR_OTHER).
  ATTR_ACT,
  /// Skips its arguments as balanced tokens and drops it, silently.
  ATTR_DROP,
  /// As ATTR_DROP, with Clang's warning `'x' attribute ignored` where a declaration has it:
  /// Clang knows it only in another language (C++, CUDA, Objective-C, OpenCL, ...).
  ATTR_IGNORE,
  /// An error of subc's own, `'x' attribute is not supported`: it changes the layout or the
  /// representation of a type (vector types, `ms_struct`), and subc does not implement it; the
  /// declaration is invalid. A vector type attribute is reported where it is written,
  /// `ms_struct` where it applies to a record.
  ATTR_REJECT,
} AttrAction;

/// Flags of AttrInfo.
enum {
  /// GCC knows the attribute (Clang's isKnownToGCC(): it has a GCC spelling in Attr.td).
  ATTR_FLAG_GCC = 1,
  /// Clang handles it as a type attribute where a type name has it: no `'x' attribute ignored
  /// when parsing type` there.
  ATTR_FLAG_TYPE = 2,
  /// It exists only on x86-64 (a target-specific attribute).
  ATTR_FLAG_X86_64 = 4,
  /// It exists only on AArch64 (a target-specific attribute).
  ATTR_FLAG_AARCH64 = 8,
  /// Clang keeps it on a function declaration (it is not dropped by its checks there), which
  /// matters to an attribute added after the definition.
  ATTR_FLAG_KEPT_FUNCTION = 16,
  /// Clang keeps it on an object declaration.
  ATTR_FLAG_KEPT_OBJECT = 32,
};

/// An attribute of the table.
typedef struct AttrInfo {
  /// The name, normalized (`packed`, not `__packed__`).
  const char *name;
  /// The kind (AttrKind): ATTR_OTHER, or one of the kinds subc acts on.
  unsigned char kind;
  /// What subc does with it (AttrAction).
  unsigned char action;
  /// ATTR_FLAG_* bits.
  unsigned char flags;
} AttrInfo;

/// \param spelling The name of an attribute as written.
/// \return the name Clang looks up: `__x__` becomes `x` (four characters at least, as in Clang).
StringRef Attr_normalizeName(StringRef spelling);

/// \param spelling The name of an attribute as written (it is normalized, see
///   Attr_normalizeName()).
/// \param target The target (must not be NULL).
/// \return the table's entry for it, or NULL if Clang 18 does not know it on \p target.
const AttrInfo *Attr_lookup(StringRef spelling, const Target *target);

/// \return the number of entries of the table.
size_t Attr_tableSize(void);

/// \param i An index below Attr_tableSize().
/// \return the entry of the table at \p i; the table is sorted by name.
const AttrInfo *Attr_tableEntry(size_t i);

/// One attribute of a declaration as parsed, in the compilation's arena.
typedef struct Attr {
  /// The next one of its list, or NULL.
  struct Attr *next;
  /// The kind; ATTR_UNKNOWN for a name the table does not have.
  AttrKind kind;
  /// Its entry in the table; NULL for ATTR_UNKNOWN and ATTR_ALIGNAS.
  const AttrInfo *info;
  /// The name as written, which Clang's diagnostics show; NULL for ATTR_ALIGNAS.
  const Ident *name;
  /// The name, or the `_Alignas` keyword: where diagnostics about it point.
  SMLoc loc;
  /// The number of arguments written.
  unsigned argCount;
  /// The list of `__attribute__` it was parsed in, numbered from 0 for each declarator: Clang
  /// handles the lists after a declarator from the last to the first (see
  /// Declarator::attrs).
  unsigned batch;
  /// Whether it is among declaration specifiers before any type specifier (GCC applies those
  /// last, see TypeTable_typeAligned()).
  bool beforeTypeSpec;
  /// What the kind needs.
  union {
    /// ATTR_ALIGNED and ATTR_ALIGNAS.
    struct {
      /// The operand, in the compilation's arena; NULL for none (`aligned`, `_Alignas(type-name)`,
      /// a string literal, a use of an invalid declaration).
      struct Expr *expr;
      /// The string literal written as the operand, which is not an integer constant; NULL if
      /// none.
      SMLoc stringLoc;
      /// For `_Alignas(type-name)`: the alignment of the type, 0 if it is incomplete.
      unsigned typeAlign;
      /// For `_Alignas`: whether the operand is a type name.
      bool isType;
    } align;
    /// ATTR_DEPRECATED: the message, in the compilation's arena; {NULL, 0} for none.
    StringRef message;
    /// ATTR_MODE.
    struct {
      /// The first argument if it is an identifier; NULL otherwise.
      const Ident *ident;
    } mode;
  } u;
} Attr;

/// A list of attributes, in order. A list may be shared: the attributes of declaration
/// specifiers belong to every declarator of the declaration.
typedef struct AttrList {
  /// The first one, or NULL.
  Attr *first;
  /// The last one, or NULL.
  Attr *last;
} AttrList;

/// \param list The list to initialize, empty (must not be NULL).
void AttrList_init(AttrList *list);

/// Append an attribute.
///
/// \param list The list (must not be NULL).
/// \param a The attribute, in no list (must not be NULL).
void AttrList_append(AttrList *list, Attr *a);

/// Append the attributes of \p other, which is left empty.
///
/// \param list The list (must not be NULL).
/// \param other The attributes to move (must not be NULL).
void AttrList_appendList(AttrList *list, AttrList *other);

/// \param list A list (must not be NULL).
/// \param kind A kind.
/// \return whether an attribute of \p list is of kind \p kind.
bool AttrList_has(const AttrList *list, AttrKind kind);

/// \param list A list (must not be NULL).
/// \param kind A kind.
/// \return the first attribute of \p list of kind \p kind, or NULL.
const Attr *AttrList_find(const AttrList *list, AttrKind kind);

/// \param list A list (must not be NULL).
/// \return whether an attribute of \p list is one subc rejects where it is written (see
///   ATTR_REJECT).
bool AttrList_hasRejected(const AttrList *list);

#endif // ATTR_H
