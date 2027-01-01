#ifndef INIT_H
#define INIT_H

/// \file Init.h
/// Init - the initializers of objects and of compound literals (C11 6.7.9), as written and as
/// sema resolves them.
///
/// The parser makes an InitList of each brace-enclosed initializer: its items in order, each with
/// its designators (`.m`, `[i]`, GNU `[a ... b]` and `m:`) and its value, an expression or a
/// nested list. Sema checks it against the type of the object, as Clang's InitListChecker does,
/// and makes the typed initializer tree (Init): for each object, its subobjects in layout order,
/// the designators resolved and the elided braces made explicit; each leaf an expression
/// converted to the type of its subobject; the subobjects nothing initializes are holes, zero
/// (or, in an update, kept from what is updated). Both live in the arena of the expressions in them
/// (see Sema_setArena()).

#include "BumpAlloc.h"
#include "ConstValue.h"
#include "IdentTable.h"
#include "SourceBuffer.h"
#include "StringBuffer.h"
#include "Type.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct Expr;

// ---------------------------------------------------------------------------------------------
// As written

/// The kind of a designator.
typedef enum InitDesigKind {
  /// `.name`, or GNU `name:`: InitDesig::name.
  INIT_DESIG_FIELD,
  /// `[index]`: InitDesig::first.
  INIT_DESIG_INDEX,
  /// GNU `[first ... last]`: InitDesig::first and InitDesig::last.
  INIT_DESIG_RANGE,
} InitDesigKind;

/// A designator of an item of a brace-enclosed initializer.
typedef struct InitDesig {
  /// The kind.
  InitDesigKind kind;
  /// INIT_DESIG_FIELD: the name; NULL for a designator sema added to reach a member of an
  /// anonymous structure or union through the anonymous member (see \c resolved).
  const Ident *name;
  /// INIT_DESIG_FIELD: the `.`; NULL for GNU `name:` and for a designator sema added.
  SMLoc dotLoc;
  /// INIT_DESIG_FIELD: the name as written; NULL for a designator sema added before the last of
  /// an anonymous member's chain.
  SMLoc nameLoc;
  /// INIT_DESIG_FIELD: whether sema found the member (\c memberIndex), once it looked it up.
  bool resolved;
  /// INIT_DESIG_FIELD, once \c resolved: the index of the member (see RecordType_member()).
  size_t memberIndex;
  /// INIT_DESIG_INDEX and INIT_DESIG_RANGE: the index, or the first of the range: a nonnegative
  /// integer constant expression (the parser checked it).
  uint64_t first;
  /// INIT_DESIG_RANGE: the last index of the range, at least \c first.
  uint64_t last;
  /// INIT_DESIG_INDEX and INIT_DESIG_RANGE: the expression of \c first, as written.
  struct Expr *firstExpr;
  /// INIT_DESIG_RANGE: the expression of \c last, as written.
  struct Expr *lastExpr;
  /// INIT_DESIG_INDEX and INIT_DESIG_RANGE: the `[`.
  SMLoc lbracketLoc;
  /// INIT_DESIG_RANGE: the `...`.
  SMLoc ellipsisLoc;
  /// INIT_DESIG_INDEX and INIT_DESIG_RANGE: the `]`.
  SMLoc rbracketLoc;
} InitDesig;

/// \param d A designator.
/// \return where it starts (Clang's Designator::getBeginLoc()): its `.`, its name without one,
///   or its `[`.
static inline SMLoc InitDesig_start(const InitDesig *d) {
  if (d->kind != INIT_DESIG_FIELD)
    return d->lbracketLoc;
  return d->dotLoc ? d->dotLoc : d->nameLoc;
}

struct InitList;

/// An item of a brace-enclosed initializer as written: designators, perhaps, and a value.
typedef struct InitItem {
  /// The designators, in order, in the arena of the list; NULL if there are none.
  InitDesig *desigs;
  /// The number of \c desigs.
  unsigned desigCount;
  /// Whether it uses GNU `name:` (its one designator is a field without a `.`).
  bool gnuColon;
  /// The value when it is an expression (not converted); NULL for a nested list.
  struct Expr *expr;
  /// The value when it is a nested brace-enclosed list; NULL for an expression.
  struct InitList *list;
} InitItem;

/// A brace-enclosed initializer as written.
typedef struct InitList {
  /// The items, in order, in the arena of the list; NULL if there are none.
  InitItem *items;
  /// The number of \c items.
  size_t count;
  /// The `{`.
  SMLoc lbrace;
  /// The `}`.
  SMLoc rbrace;
  /// The end of the list, past the `}`.
  SMLoc end;
  /// EXPR_FLAG_UNCHECKED, EXPR_FLAG_VALUE_UNKNOWN and EXPR_FLAG_HAS_ERROR, those of its parts
  /// (see Sema_finishInitList()); once it is checked, those of the values it sets: an excess one
  /// and the designators have none.
  unsigned char errorMarks;
  /// Whether an item has a part with EXPR_FLAG_MODIFIES (see Sema_finishInitList()).
  bool modifies;
} InitList;

/// \param item An item.
/// \return where its value starts.
SMLoc InitItem_valueStart(const InitItem *item);

/// \param item An item.
/// \return where it starts (Clang's getBeginLoc() of the item): its first designator, or its
///   value.
SMLoc InitItem_start(const InitItem *item);

/// \param item An item.
/// \return the range of its value.
SMRange InitItem_valueRange(const InitItem *item);

/// Append \p list to \p out as Clang prints an initializer list as written (its StmtPrinter): the
/// items between `{` and `}` separated by `, `, a designator as `.m`, `[i]` or `[a ... b]`
/// followed by ` = ` (GNU `m:` as `m: `), expressions as Expr_print() prints them.
///
/// \param list The list (must not be NULL).
/// \param tt The types of the compilation (must not be NULL).
/// \param canonicalTypes As for Expr_print().
/// \param out Receives the text (initialized, must not be NULL).
void InitList_print(const InitList *list, TypeTable *tt, bool canonicalTypes, StringBuffer *out);

// ---------------------------------------------------------------------------------------------
// As resolved

/// The kind of a node of the typed initializer tree.
typedef enum InitKind {
  /// A subobject initialized by an expression, converted to the subobject's type: a scalar, or a
  /// whole structure or union (`.s = t`), or (GNU) an array by a compound literal of its type:
  /// Init::u.expr.
  INIT_EXPR,
  /// An array of characters initialized by a string literal: Init::u.string.
  INIT_STRING,
  /// A subobject initialized member by member or element by element: Init::u.list. Of a
  /// structure, a slot per member (RecordType_member()), unnamed bit-fields and anonymous
  /// members included; of a union, the same, one at most set (Init::u.list.unionMember); of an
  /// array, a slot per element; of a complex type (GNU `{re, im}`), the real and the imaginary
  /// part; of a scalar type (braces around its expression, `{x}`, or `{}`), one, a hole for the
  /// value zero. An empty slot is a hole: zero (implicitly initialized), or, in a list with
  /// Init::keepHoles, the value the base of an update gives it (Init::u.update.base): an
  /// expression, a string literal, an update or a list. The slots of an array
  /// are dense, or sparse: runs of elements that hold one node (a GNU range is one run, however
  /// many elements it has), when far more elements lie between them than are set or a long range
  /// was set (see INIT_SPARSE_SLACK); Init_slot() reads either form, Init_entryCount() and
  /// Init_entry() walk either in order, a run as one entry.
  INIT_LIST,
  /// A subobject initialized whole, by an expression of its type or a string literal, then partly
  /// by designators that reach into it (`.s = t, .s.a = 3`, Clang's DesignatedInitUpdateExpr) or
  /// by items whose braces around it are elided (`.s = t, .s = 3`): Init::u.update. What the
  /// later items do not initialize keeps its value (C11 6.7.9p19).
  INIT_UPDATE,
  /// An atomic object initialized as an object of the type it holds is by a list or an update of
  /// one: braces around its initializer, designators into an atomic structure, its elided
  /// braces. The type is the atomic type; the node under it, Init::u.atomic, is an INIT_LIST or
  /// an INIT_UPDATE of the type held (AtomicType_value(), unqualified), made and checked as for
  /// an object of that type; there is no atomic array, so no INIT_STRING. An atomic object
  /// initialized by an expression is an INIT_EXPR, whose expression ends in the conversion to
  /// the atomic type. So no list, update or string has an atomic type: whoever looks for one
  /// looks under this node (Init_valueNode()), and a change of a part of the object replaces or
  /// changes the node under it.
  INIT_ATOMIC,
} InitKind;

/// A run of an array list kept sparse: consecutive elements that hold one node, in a skip list
/// ordered by index (in the arena of the list).
typedef struct InitRun {
  /// The first element of the run.
  uint64_t first;
  /// The last element of the run, not below \c first.
  uint64_t last;
  /// The node every element of the run holds, never NULL.
  struct Init *init;
  /// The number of levels of \c next.
  unsigned height;
  /// The next run at each level of the skip list; NULL at the end.
  struct InitRun *next[];
} InitRun;

/// The levels of the skip list of a sparse list.
#define INIT_RUN_LEVELS 32

/// An entry of a list for Init_entry(): a run of elements that hold one node (a slot of a dense
/// list, a run of a sparse one).
typedef struct InitEntry {
  /// The first element.
  uint64_t first;
  /// The last element.
  uint64_t last;
  /// The node; NULL for a hole of a dense list.
  struct Init *init;
} InitEntry;

/// An array list goes sparse when an element would make it hold more slots than 4 times the
/// elements set plus this many: a designator far past the others (`[0x1000000000000000] = 1`)
/// then costs a run, not the slots before it. It goes dense again once its slots would be fewer
/// than twice its runs plus half this many (designators written in reverse), unless a range
/// longer than INIT_RUN_EXPAND was set in it.
#define INIT_SPARSE_SLACK 1024u

/// The longest range a dense list sets slot by slot; a longer one makes it sparse for good, so
/// that the memory of a list is bounded by its items and overrides, not by its elements.
#define INIT_RUN_EXPAND 64u

/// What Init::value and Init::source are in another mode.
typedef struct InitReading {
  /// The next one of the leaf.
  struct InitReading *next;
  /// Init::value.
  const ConstValue *value;
  /// Init::source.
  const ConstAddress *source;
  /// Init::sourceMode.
  unsigned char sourceMode;
  /// The mode (ConstMode).
  unsigned char mode;
} InitReading;

/// A node of the typed initializer tree.
///
/// A node may be held by several slots (or bases and updaters of updates): the elements of a GNU
/// range hold the node of its value, written once for them, whatever follows the range and
/// wherever the value lands in each element: an expression (`[0 ... 2] = f()`), in the element or
/// deeper (braces elided, or designators after the range, `[0 ... 2].s.a = f()`), or a braced
/// list (`[0 ... 2] = {f(), 2}`, `[0 ... 2].s = {f(), 2}`). Elements of a range that come out the
/// same may hold one node for the whole element: one run of a sparse list, or slots of a dense
/// one. The items after the value of a range that its elided braces take (`[0 ... 2] = f(),
/// g()` for an array of structures) are not part of it: each is one node in one place, in the
/// range's last element, where GCC puts it (Clang puts it in each element). So are the items
/// after a value that designators after the range reach (`[0 ... 1].a = 1, 2`): the last element
/// alone goes on after the subobject they designate, as in Clang and GCC (`2` initializes the
/// `b` of element 1, then the walk goes on after the range). A list shared so that a later
/// designator changes is copied for that element, the copy holding the original's children. Such
/// a node is shared (Init_isShared()): a code generator evaluates its expressions once and uses
/// the value for each place that holds it; the nodes under it are evaluated with it.
typedef struct Init {
  /// The kind; selects the member of \c u.
  InitKind kind;
  /// With \c source: the mode (ConstMode) in which that object is read.
  unsigned char sourceMode;
  /// INIT_LIST: whether its holes keep the value the base of an update gives them (the list is the
  /// updater of an INIT_UPDATE, or a list within one that designators made) rather than being
  /// zero. The list of a union is so only while the member it initializes is the one the union
  /// has in that base, or that is not known: once it initializes another, nothing of the base
  /// is left in the union, and what is not in the list is zero (see SemaInitUnion.c).
  bool keepHoles;
  /// INIT_LIST: whether its slots are sparse (Init::u.list.head) rather than dense.
  bool sparse;
  /// The number of slots, bases and updaters of the tree that hold this node, a run of more
  /// than one element counting as two: above 1, it is shared (see Init_isShared()), and a change
  /// to it copies it first.
  unsigned refs;
  /// The type of the subobject; for an array of unknown bound, the type its initializer
  /// completes. As in Clang, the type of a list is unqualified, but for that of an array and that
  /// of a list whose braces are elided.
  QualType type;
  /// Where it is written: the expression; the braces of a list, or, for braces elided or a list
  /// designators made, from its first item or designator; of an update its base's, or with
  /// Init::u.update.elided that of its changes.
  SMRange range;
  /// For a leaf of the initializer of an object of a constant type or of a compound literal,
  /// once the constant evaluator computed it (see Sema_checkStaticInit()): its value, in
  /// the arena of the leaf; NULL otherwise. Of a compound literal the one where a constant is
  /// required (CONST_MODE_REQUIRED).
  const ConstValue *value;
  /// For such a leaf of a structure, union or array type whose expression reads an object (an
  /// lvalue converted, `cs` or `(struct S){1, 2}`), once the constant evaluator found where that
  /// object is: its address, in the arena of the leaf, through which a read of a subobject of the
  /// leaf goes on (Clang evaluates the copy); NULL otherwise.
  const ConstAddress *source;
  /// For a leaf of the initializer of a compound literal: the same in the other modes whose values
  /// were kept, a list.
  InitReading *readings;
  /// What the kind needs.
  union {
    /// INIT_EXPR: the expression, converted to \c type.
    struct Expr *expr;
    /// INIT_STRING.
    struct {
      /// The string literal, as written (in parentheses or selected, perhaps).
      struct Expr *literal;
      /// The number of its characters copied into the array, its NUL included when there is room
      /// for it; the elements after them are zero.
      uint64_t length;
    } string;
    /// INIT_LIST.
    struct {
      /// Dense: the slots, in the arena of the list; NULL entries are holes.
      struct Init **slots;
      /// Dense: the number of slots allocated (those after the last one set are not).
      uint64_t count;
      /// Dense: the room in \c slots.
      uint64_t capacity;
      /// Sparse: the head of the skip list of the runs (its \c next only), in the arena
      /// of the list.
      InitRun *head;
      /// Sparse: the number of runs.
      uint64_t runCount;
      /// Sparse: the highest last element of a run set (it may have become a hole since).
      uint64_t lastIndex;
      /// Sparse: the state of the generator of the heights of new runs.
      uint64_t seed;
      /// Sparse: the arena of the list, for \c entries, which a later read may make.
      BumpAlloc *alloc;
      /// Sparse: the runs in order for Init_entry(), in the arena of the list; made anew by the
      /// first call after a change.
      InitEntry *entries;
      /// Sparse: the room in \c entries.
      uint64_t entryCapacity;
      /// Sparse: whether \c entries is the runs as they are.
      bool entriesValid;
      /// Whether a range longer than INIT_RUN_EXPAND was set: the list stays sparse.
      bool longRun;
      /// Dense: the number of slots that are not holes.
      uint64_t filled;
      /// For a union, the index of the member a slot of which is set; SIZE_MAX for none.
      size_t unionMember;
      /// With Init::keepHoles, for the check of the list alone: the list or string that
      /// initializes the subobject in the expression updated; NULL if it is not known, or a hole.
      const struct Init *prior;
      /// For the diagnostics alone: the base of the update this list was the updater of, until
      /// the list of a union initialized another member than the base had (it is then a list like
      /// any other, no update). It gives nothing to the object, whose value is the list's; but
      /// Clang keeps the update, reports what it reports about its base, and evaluates no
      /// constant from it. NULL otherwise.
      struct Init *overridden;
    } list;
    /// INIT_UPDATE.
    struct {
      /// The initializer of the whole subobject: an INIT_EXPR or INIT_STRING. Of an update under
      /// an INIT_ATOMIC, the INIT_EXPR of the atomic type that initialized the atomic object:
      /// other elements of a range may hold the node too, and its expression is evaluated once.
      /// With \c elided, also what designators had made of one: an INIT_UPDATE that is not
      /// \c elided, or for a union the INIT_LIST left of one.
      struct Init *base;
      /// The changes made after it: an INIT_LIST of \c type with \c keepHoles.
      struct Init *updater;
      /// Whether the changes began with an item whose braces around the subobject are elided. In
      /// Clang the subobject then has the list of the changes alone, the base is gone: so the
      /// diagnostics have it (see Init_diagNode()), but for the value of the object, which the
      /// base is part of.
      bool elided;
    } update;
    /// INIT_ATOMIC.
    struct {
      /// The initializer of the value: an INIT_LIST or an INIT_UPDATE.
      struct Init *value;
    } atomic;
  } u;
} Init;

/// \param init A node (must not be NULL).
/// \return whether more than one place of the tree holds it: its expressions are evaluated once.
static inline bool Init_isShared(const Init *init) {
  return init->refs > 1;
}

/// \param init A node (must not be NULL).
/// \return where the diagnostics say it starts: its range's start, or for a list whose base was
///   overridden (Init::u.list.overridden) that of the base, as that of the update it was.
static inline SMLoc Init_start(const Init *init) {
  bool wasUpdate = init->kind == INIT_LIST && init->u.list.overridden;
  return (wasUpdate ? init->u.list.overridden : init)->range.start;
}

/// \param init A node, or NULL.
/// \return the node that initializes the object as one of a type that is not atomic: under an
///   INIT_ATOMIC the list or update of the type held, else \p init itself.
static inline Init *Init_valueNode(const Init *init) {
  return init && init->kind == INIT_ATOMIC ? init->u.atomic.value : (Init *)init;
}

/// \param init A node, or NULL.
/// \return the node Clang has for what \p init initializes, which the diagnostics are about:
///   Init_valueNode(), but for an update that elided braces made the list of its changes.
static inline Init *Init_diagNode(const Init *init) {
  Init *value = Init_valueNode(init);
  return value && value->kind == INIT_UPDATE && value->u.update.elided ? value->u.update.updater
                                                                       : value;
}

/// Allocate a node of kind \p kind in \p alloc, every field zero but those given (and, for a
/// list, no member of a union set).
///
/// \param alloc The arena, that of its expressions or one given back before it (must not be NULL).
/// \param kind The kind.
/// \param type The type.
/// \param range Where it is written.
/// \return the node.
Init *Init_create(BumpAlloc *alloc, InitKind kind, QualType type, SMRange range);

/// \param init A list (must not be NULL).
/// \param i A slot index.
/// \return the slot, NULL for a hole.
Init *Init_slot(const Init *init, uint64_t i);

/// \param init A list (must not be NULL).
/// \return the number of its entries for Init_entry(): of a dense list its slots allocated, of a
///   sparse one its runs.
static inline uint64_t Init_entryCount(const Init *init) {
  return init->sparse ? init->u.list.runCount : init->u.list.count;
}

/// Make the entries of a sparse list for Init_entry() anew, in O(n). Init_entry() calls it.
///
/// \param init A sparse list (must not be NULL).
void Init_makeEntries(Init *init);

/// The entries of a list in the order of their slots: a slot of a dense list (a hole NULL), a
/// run of a sparse one. The first call after a change of a sparse list makes its entries anew
/// (a cache, not the list, so the list is const): walk a list once it is built, not while it
/// changes.
///
/// \param init A list (must not be NULL).
/// \param k An entry, below Init_entryCount().
/// \param first Receives the first element of the entry (may be NULL).
/// \param last Receives the last element of the entry (may be NULL).
/// \return its node, NULL for a hole.
static inline Init *Init_entry(const Init *init, uint64_t k, uint64_t *first, uint64_t *last) {
  if (init->sparse) {
    if (!init->u.list.entriesValid)
      Init_makeEntries((Init *)init);
    const InitEntry *e = &init->u.list.entries[k];
    if (first)
      *first = e->first;
    if (last)
      *last = e->last;
    return e->init;
  }
  if (first)
    *first = k;
  if (last)
    *last = k;
  return init->u.list.slots[k];
}

/// \param init A list (must not be NULL).
/// \param i An element.
/// \param last Receives the last element of the stretch from \p i on that holds the same node
///   (a hole for a hole): of a run of a sparse list, or the gap up to the next run (UINT64_MAX if
///   none); of a dense list, \p i (one slot at a time).
/// \return the node at \p i, NULL for a hole.
Init *Init_stretch(const Init *init, uint64_t i, uint64_t *last);

/// Make room in a dense list for the slots up to \p count, new ones holes (a structure's or
/// union's slots for its members).
///
/// \param init A dense list (must not be NULL).
/// \param alloc The arena of the list.
/// \param count The number of slots wanted.
void Init_reserve(Init *init, BumpAlloc *alloc, uint64_t count);

/// Set slot \p i of a list: the node held there before loses a holder, \p value gains one. A
/// dense array list goes sparse when \p i lies too far past the elements set (see
/// INIT_SPARSE_SLACK).
///
/// \param init A list (must not be NULL).
/// \param alloc The arena of the list.
/// \param i The slot.
/// \param value Its value, or NULL for a hole.
void Init_setSlot(Init *init, BumpAlloc *alloc, uint64_t i, Init *value);

/// Set elements \p first to \p last of an array list to one node, as one run of a sparse list
/// (the runs it overlaps split), or slot by slot in a dense list for a short range (see
/// INIT_RUN_EXPAND); in O(log n) for a sparse list.
///
/// \param init An array list (must not be NULL).
/// \param alloc The arena of the list.
/// \param first The first element.
/// \param last The last element, not below \p first.
/// \param value Their value, or NULL for holes.
void Init_setRun(Init *init, BumpAlloc *alloc, uint64_t first, uint64_t last, Init *value);

/// Prepare an array list for a range of elements: one longer than INIT_RUN_EXPAND makes it
/// sparse for good, so that the range is one run.
///
/// \param init An array list (must not be NULL).
/// \param alloc The arena of the list.
/// \param first The first element of the range.
/// \param last The last element of the range.
void Init_prepareRange(Init *init, BumpAlloc *alloc, uint64_t first, uint64_t last);

/// Record that one more place holds \p init.
///
/// \param init A node, or NULL.
/// \return \p init.
static inline Init *Init_retain(Init *init) {
  if (init)
    ++init->refs;
  return init;
}

/// Record that one place less holds \p init; a node no place holds any more lets go of its
/// children in turn.
///
/// \param init A node, or NULL.
void Init_release(Init *init);

/// A shallow copy of a list, an update or an INIT_ATOMIC, held by no place yet, whose children
/// gain a holder: the copy and the original share them.
///
/// \param init A list, an update or an INIT_ATOMIC (must not be NULL).
/// \param alloc The arena of the list.
/// \return the copy.
Init *Init_copy(const Init *init, BumpAlloc *alloc);

#endif // INIT_H
