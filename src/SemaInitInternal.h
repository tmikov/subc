#ifndef SEMAINITINTERNAL_H
#define SEMAINITINTERNAL_H

/// \file SemaInitInternal.h
/// What the files of initializers share: `SemaInit.c` (the declarations' initializers, string
/// literals into arrays, compound literals, array designators), `SemaInitList.c` (the check of a
/// brace-enclosed list against a type, Clang's InitListChecker), `SemaInitDesig.c` (its
/// designators) and `SemaInitUnion.c` (the member of a union a list initializes). Nothing else may
/// include it.

#include "Init.h"
#include "SemaAvailability.h"
#include "SemaExprInternal.h"
#include "StringRefVoidTable.h"

/// What an initializer initializes, as Clang's InitializedEntity tells it: some diagnostics
/// depend on it.
typedef enum InitEntityKind {
  /// An object of static duration that a declaration declares.
  INIT_ENTITY_VARIABLE,
  /// An automatic object that a declaration declares.
  INIT_ENTITY_AUTOMATIC,
  /// The object of a compound literal.
  INIT_ENTITY_COMPOUND_LITERAL,
  /// A member of a structure or union.
  INIT_ENTITY_MEMBER,
  /// An element of an array.
  INIT_ENTITY_ELEMENT,
  /// The real or imaginary part of a complex number.
  INIT_ENTITY_COMPLEX_ELEMENT,
} InitEntityKind;

/// An entity initialized.
typedef struct InitEntity {
  /// What it is.
  InitEntityKind kind;
  /// The entity it is part of; NULL for an object or a compound literal.
  const struct InitEntity *parent;
  /// INIT_ENTITY_MEMBER: the member.
  const RecordMember *member;
} InitEntity;

/// The most subobjects deep a brace-enclosed initializer may reach, through braces, elided
/// braces and designators: past it, the initializer is subc's error `initializer is nested too
/// deeply`, which keeps the check's recursion bounded.
#define SEMA_INIT_MAX_DEPTH 256

struct InitRange;

/// Check a brace-enclosed list against the type of what it initializes, as Clang's
/// InitListChecker does in its diagnosing pass, and make its typed tree (SemaInitList.c). That
/// of an atomic object, which Clang rejects and C11 allows, is checked against the type the
/// atomic type holds, its tree under an INIT_ATOMIC.
///
/// \param s The state.
/// \param entity What it initializes.
/// \param list The list; its InitList::errorMarks become those of the values it sets.
/// \param type The type; an array of unknown bound is completed (must not be NULL).
/// \param depth The number of subobjects above it, for SEMA_INIT_MAX_DEPTH.
/// \param range The GNU range whose elements it is checked for, if it is part of the item
///   written for them (see InitRange); NULL otherwise.
/// \return the tree, or NULL after an error (reported).
Init *Sema_checkInitList(
    Sema *s,
    const InitEntity *entity,
    InitList *list,
    QualType *type,
    unsigned depth,
    struct InitRange *range);

/// How a string literal can initialize an array (Clang's StringInitFailureKind).
typedef enum StringInitKind {
  /// It can.
  STRING_INIT_OK,
  /// A narrow string literal into an array of a wide character type.
  STRING_INIT_NARROW_INTO_WIDE,
  /// A wide string literal into an array of characters.
  STRING_INIT_WIDE_INTO_CHAR,
  /// A wide string literal of another encoding than the array's element type.
  STRING_INIT_INCOMPATIBLE_WIDE,
  /// It is not a string literal, or the type is not an array of characters (SemaInit.c).
  STRING_INIT_OTHER,
} StringInitKind;

/// Whether \p init, under parentheses or selected (see Expr_ignoreParensAndSelections()), is a
/// string literal that can initialize an array of type \p type (Clang's IsStringInit()): an array
/// of known or unknown bound whose element type is a character type for a narrow literal, or
/// compatible with the target's `wchar_t`, `char16_t` or `char32_t` for an `L`, `u` or `U` literal
/// (SemaInit.c).
///
/// \param s The state.
/// \param init An initializer expression (must not be NULL).
/// \param type A type.
/// \return how.
StringInitKind Sema_isStringInit(Sema *s, const Expr *init, QualType type);

/// The node of a string literal that initializes an array (Clang's CheckStringInit()): it
/// completes an array of unknown bound with its length and its NUL; past a known bound, Clang's
/// warning `initializer-string for char array is too long` at the literal (an exact fit without
/// the NUL is silent) (SemaInit.c).
///
/// \param s The state.
/// \param literal The string literal, under parentheses or selected perhaps.
/// \param type The array type; an array of unknown bound is completed.
/// \return the node.
Init *Sema_stringInit(Sema *s, Expr *literal, QualType *type);

/// \param s The state.
/// \param e An expression (must not be NULL).
/// \param type The type it is converted to.
/// \return a leaf of the tree for it.
Init *Sema_exprInit(Sema *s, Expr *e, QualType type);

/// \param t The type of an object or a subobject.
/// \return the type its initializer is checked against: the type an atomic type holds, else \p t.
static inline QualType Sema_initializedType(QualType t) {
  return QualType_kind(t) == TY_ATOMIC ? QualType_valueType(t) : t;
}

/// \param t A type.
/// \return whether its initializer is that of an aggregate in C: an array, a structure or a union
///   type, or an atomic type that holds a structure or a union.
static inline bool Sema_isAggregateType(QualType t) {
  TypeKind k = QualType_kind(Sema_initializedType(t));
  return k == TY_ARRAY || k == TY_STRUCT || k == TY_UNION;
}

/// \param list A list as written.
/// \return whether an item of it has designators (Clang's hasDesignatedInit()).
static inline bool Sema_hasDesignatedInit(const InitList *list) {
  for (size_t i = 0; i < list->count; ++i) {
    if (list->items[i].desigCount)
      return true;
  }
  return false;
}

// ---------------------------------------------------------------------------------------------
// The check of a list (SemaInitList.c, SemaInitDesig.c)

/// The state of the outermost GNU range whose elements are being checked, shared by the checks
/// of the lists nested in the item written for them. Clang checks the item for each element, but
/// replaces each expression with its conversion the first time (and gives a string literal the
/// type of its array): the diagnostics of the conversions come once, those of the structure of
/// the lists for each element (see checkArrayDesignator()).
typedef struct InitRange {
  /// The item written for the elements.
  InitItem *item;
  /// What each expression checked while the range is became the first time: the leaf, which the
  /// later checks take as it is (Expr * to Init *).
  UintptrVoidTable leaves;
  /// What the elements of the ranges among the designators of \c item, and of the items of the
  /// lists in its value, come out as, by what they held (SemaInitDesig.c).
  StringRefVoidTable memos;
  /// When the value of \c item is a braced list, its node, made by its first check; NULL before.
  Init *list;
  /// Whether a check of the list converted nothing: what it reported is what each check of it
  /// repeats.
  bool listRecorded;
  /// That, which each later check reports again.
  const DiagRecord *listDiags;
} InitRange;

/// The state of the check of one brace-enclosed list.
typedef struct InitChecker {
  /// The state of sema.
  Sema *s;
  /// Whether an error was reported (Clang's hadError): the checks after one are left out where
  /// Clang leaves them out.
  bool hadError;
  /// Whether an item initializes an unavailable member, which is an error.
  bool usesUnavailable;
  /// Whether the error of SEMA_INIT_MAX_DEPTH was reported.
  bool tooDeep;
  /// The structured list of the whole list (Clang's FullyStructuredList).
  Init *full;
  /// The number of subobjects above the one the walk is at.
  unsigned depth;
  /// Whether an element was set at the last index a 64-bit index has: an array of unknown bound
  /// it completes would have 2^64 elements, subc's error `array is too large
  /// (18446744073709551616 elements)` (Clang 18 does not end).
  bool countOverflow;
  /// EXPR_FLAG_VALUE_UNKNOWN and EXPR_FLAG_HAS_ERROR, those of the values set so far, one that
  /// another overrides included, as in Clang.
  unsigned char errorMarks;
  /// While the elements of a GNU range are checked, its state; NULL otherwise.
  InitRange *range;
} InitChecker;

/// \param m A member.
/// \return whether it is a flexible array member.
static inline bool RecordMember_isFlexibleArray(const RecordMember *m) {
  return QualType_kind(m->type) == TY_ARRAY && ArrayType_bound(m->type) == ARRAY_BOUND_UNKNOWN;
}

/// The use of a member that an item initializes, by its place or by a designator.
///
/// \param c The checker.
/// \param m The member.
/// \param loc Where: the start of the value, or the name in the designator.
static inline void InitChecker_useMember(InitChecker *c, const RecordMember *m, SMLoc loc) {
  if (!m->decl)
    return;
  Sema_useDecl(c->s, m->decl, loc);
  if (m->decl->unavailable && Sema_isUnavailableRefused(c->s))
    c->usesUnavailable = true;
}

/// \param item An item.
/// \return where it ends.
static inline SMLoc InitItem_end(const InitItem *item) {
  return InitItem_valueRange(item).end;
}

/// Check the item at \p *index of \p il against a subobject of type \p elemType (Clang's
/// CheckSubElementType()): a nested list (a single string literal in braces for an array of
/// characters is the literal) is checked on its own; a scalar by Clang's CheckScalarType()
/// rules; a string literal into an array of characters; an expression of a compatible structure
/// or union type initializes it whole; otherwise the braces of an aggregate are elided.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param elemType The type of the subobject.
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
void InitChecker_checkSubElement(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType elemType,
    size_t *index,
    Init *sl,
    uint64_t *si);

/// Check a designated item from its designator \p desigIdx on (Clang's
/// CheckDesignatedInitializer()): each designator moves the walk to a member or element of the
/// current subobject (see SemaInitDesig.c), the value is checked against the last; the first
/// designator tells the caller where the walk goes on (\p nextField, \p nextElement); the
/// others, with \p finishSubobject, check the rest of their subobject's items.
///
/// \param c The checker.
/// \param ent What the current subobject is.
/// \param il The list.
/// \param item The item.
/// \param desigIdx The designator.
/// \param curType The type of the current subobject; an array of unknown bound is completed.
/// \param nextField Receives, for the first designator of a structure's item, the member after
///   it; may be NULL.
/// \param nextElement Receives, for the first designator of an array's item, the element after
///   it; may be NULL.
/// \param index The item; advanced.
/// \param sl The structured list of the current subobject.
/// \param si The slot; advanced.
/// \param finishSubobject Whether the rest of the subobject's items are checked after it.
/// \param topLevel Whether the current subobject is the whole object.
/// \return whether it reported an error.
bool InitChecker_checkDesignated(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType *curType,
    size_t *nextField,
    uint64_t *nextElement,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool finishSubobject,
    bool topLevel);

/// Check the items of \p il from \p *index on against a structure or union, from its member
/// \p field on (Clang's CheckStructUnionTypes()): an invalid record takes one item, silently; an
/// empty list for a union initializes its first member; then the members in order, unnamed
/// bit-fields skipped, positionally or by designators (in the designator context only), one
/// for a union, up to a flexible array member, which takes the next item (see
/// InitChecker_checkFlexibleArrayInit()).
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The record type.
/// \param field The first member.
/// \param designatorContext As for InitChecker_checkArray().
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
/// \param topLevel Whether the record is the whole object.
void InitChecker_checkStructUnion(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType type,
    size_t field,
    bool designatorContext,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool topLevel);

/// Check the items of \p il from \p *index on against an array (Clang's CheckArrayType()): a
/// string literal first that can initialize it is its whole initializer (the structured list
/// becomes the string's node); a variable length array is `variable-sized object may not be
/// initialized` at its bound, unless the list is empty; then the elements from \p elementIndex
/// on, positionally or by designators (in the designator context only), up to the bound; an
/// array of unknown bound is completed by the last element initialized (0 is Clang's extension
/// `zero size arrays are an extension` at the list).
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The array type; completed.
/// \param elementIndex The first element.
/// \param designatorContext Whether the list is the one written for the array, whose designators
///   are its own.
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
void InitChecker_checkArray(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType *type,
    uint64_t elementIndex,
    bool designatorContext,
    size_t *index,
    Init *sl,
    uint64_t *si);

/// The structured list of the subobject in slot \p si of \p sl (Clang's
/// getStructuredSubobjectInit()): the list there already, or a new one, which in Clang overrides
/// what was there, and is reported so; here the subobject keeps what the list does not initialize
/// (C11 6.7.9p19): over an expression, a string or an update, the list is the changes of an
/// update (Init::u.update.elided). For an atomic subobject, under an INIT_ATOMIC.
///
/// \param c The checker.
/// \param type The type of the subobject, atomic perhaps.
/// \param sl The structured list.
/// \param si The slot.
/// \param range Where the new list would be written.
/// \return the list.
Init *InitChecker_getStructuredSubobject(
    InitChecker *c,
    QualType type,
    Init *sl,
    uint64_t si,
    SMRange range);

/// The list or update in slot \p i of \p sl, which the walk is about to change: one shared with
/// other slots (a GNU range's) is copied first, as is an INIT_ATOMIC over it.
///
/// \param c The checker.
/// \param sl The structured list.
/// \param i The slot, which holds a list or an update, under an INIT_ATOMIC perhaps.
/// \return the list or update now in the slot, or under its INIT_ATOMIC.
Init *InitChecker_ownSlot(InitChecker *c, Init *sl, uint64_t i);

/// The list Clang has in slot \p i of \p sl, which the walk is about to change, or that of the
/// changes of the update there, a shared node on the way to it copied first as by
/// InitChecker_ownSlot().
///
/// \param c The checker.
/// \param sl The structured list.
/// \param i The slot, which holds a list or an update, under an INIT_ATOMIC perhaps.
/// \return the list.
Init *InitChecker_ownList(InitChecker *c, Init *sl, uint64_t i);

/// Put an update in slot \p si of \p sl, over what initializes the subobject there; for an
/// atomic subobject, under an INIT_ATOMIC.
///
/// \param c The checker.
/// \param type The type of the subobject, atomic perhaps.
/// \param sl The structured list.
/// \param si The slot, not a hole.
/// \param range Where the changes are written.
/// \param elided Whether they begin with an item whose braces are elided (see
///   Init::u.update.elided).
/// \return the list of the changes, empty yet.
Init *InitChecker_startUpdate(
    InitChecker *c,
    QualType type,
    Init *sl,
    uint64_t si,
    SMRange range,
    bool elided);

/// The node a field of an update or of an INIT_ATOMIC holds, which the walk is about to change:
/// one that other places hold too is copied first.
///
/// \param c The checker.
/// \param held The field, which holds a list or an update; receives the copy.
/// \return the node now in the field.
Init *InitChecker_own(InitChecker *c, Init **held);

/// Record what a new list with Init::keepHoles goes over in the expression updated
/// (Init::u.list.prior), and for a union the member it has there, if that is known, as its member
/// so far (SemaInitUnion.c).
///
/// \param c The checker.
/// \param list The list, of the type of the subobject, not an atomic type.
/// \param existing What initialized the whole subobject before it, or NULL.
/// \param parent When \p existing is NULL, the list the subobject is in, with Init::keepHoles.
/// \param slot The slot of the subobject in \p parent.
void InitChecker_findPrior(
    InitChecker *c,
    Init *list,
    const Init *existing,
    const Init *parent,
    uint64_t slot);

/// What a hole of a list with Init::keepHoles goes over in the expression updated
/// (SemaInitUnion.c).
///
/// \param list A list of an array.
/// \param i An element, a hole of \p list.
/// \param last The last element of a stretch of holes from \p i on; lowered to the last one that
///   goes over the same node.
/// \return the node, NULL if it is a hole too, or not known.
Init *InitChecker_priorStretch(const Init *list, uint64_t i, uint64_t *last);

/// Make member \p field the one the list of a union initializes (SemaInitUnion.c). When it had
/// another, all that was in the union before is gone (C11 6.7.9p19 and GCC): what initialized the
/// other member, and what an update keeps of its base (Init::keepHoles). So going back to a member
/// starts it from zero.
///
/// \param c The checker.
/// \param list The list of the union, which the walk may change.
/// \param field The member.
/// \return what initialized the other member in the list, taken out of it but still retained,
///   for the caller to diagnose and then release; NULL if there is none.
Init *InitChecker_selectMember(InitChecker *c, Init *list, size_t field);

/// When what is in slot \p slot of \p parent is the update of a union whose changes initialize
/// another member than its base has, put the list of the changes in its place: the base gives the
/// object nothing. The list remembers it if Clang has the update still (Init::u.list.overridden)
/// (SemaInitUnion.c).
///
/// \param c The checker.
/// \param parent The structured list, which the walk may change.
/// \param slot The slot.
void InitChecker_dropBase(InitChecker *c, Init *parent, uint64_t slot);

/// \param c The checker.
/// \param type The type of a subobject.
/// \param value A list or an update of its Sema_initializedType(), qualified or not.
/// \return the node of the subobject: a new INIT_ATOMIC over \p value for an atomic type, else
///   \p value.
Init *InitChecker_wrap(InitChecker *c, QualType type, Init *value);

/// \param c The checker.
/// \param type The type of the subobject, not an atomic type.
/// \param range Where the list is written.
/// \param keepHoles Whether its holes keep the value of an update.
/// \return a new structured list for a subobject of type \p type, of that type unqualified, but
///   for an array type.
Init *InitChecker_newList(InitChecker *c, QualType type, SMRange range, bool keepHoles);

/// Diagnose that \p old, or part of it, is overridden by an initializer starting at \p loc
/// (Clang's diagnoseInitOverride()): `initializer overrides prior initialization of this
/// subobject` (`partially overrides` when \p fully is false) with the note `previous
/// initialization is here` at the old one (`... with side effects is here (side effects will not
/// occur at run time)`); nothing for an old one not written (an implicit one).
///
/// \param c The checker.
/// \param old What initialized it before.
/// \param loc Where the new initializer starts.
/// \param fully Whether the whole subobject is overridden.
void InitChecker_diagnoseOverride(InitChecker *c, const Init *old, SMLoc loc, bool fully);

/// Report a diagnostic with Clang's note `initialized flexible array member 'd' is here` at the
/// member, attached so that it goes with a warning that is dropped.
///
/// \param c The checker.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param id The warning, or WARN_NONE.
/// \param loc Where.
/// \param message The text.
/// \param m The flexible array member.
void InitChecker_reportFlexible(
    InitChecker *c,
    DiagnosticKind kind,
    WarningID id,
    SMLoc loc,
    const char *message,
    const RecordMember *m);

/// Check a flexible array member's initializer (Clang's CheckFlexibleArrayInit()): `{}` is
/// always the GNU extension `flexible array initialization is a GNU extension`, and so is any
/// initializer of the whole object of static duration that a declaration initializes; that of a
/// subobject, an automatic object or a compound literal is the error `initialization of flexible
/// array member is not allowed`; both with the note at the member, at the start of the initializer.
///
/// \param c The checker.
/// \param ent What the record is.
/// \param list The initializer when it is a list, or NULL.
/// \param loc Where the initializer starts.
/// \param m The member.
/// \param topLevel Whether the record is the whole object.
/// \return whether it is an error.
bool InitChecker_checkFlexibleArrayInit(
    InitChecker *c,
    const InitEntity *ent,
    const InitList *list,
    SMLoc loc,
    const RecordMember *m,
    bool topLevel);

/// Go one subobject deeper, or report SEMA_INIT_MAX_DEPTH at \p loc once.
///
/// \param c The checker.
/// \param loc Where the initializer of the subobject is.
/// \return false past the limit.
bool InitChecker_enter(InitChecker *c, SMLoc loc);

#endif // SEMAINITINTERNAL_H
