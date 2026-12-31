/// \file SemaInitDesig.c
/// The designators of brace-enclosed initializers, as Clang 18's CheckDesignatedInitializer()
/// takes them: the walk of the check of a list (SemaInitList.c) jumps to the subobject they
/// designate, through the members of anonymous members, the structured lists they cross made or
/// copied, a subobject initialized whole by an expression updated rather than replaced, each
/// element of a GNU range checked in turn; then the walk goes on after the subobject. A designator
/// goes into an atomic structure or union as into one that is not atomic, which Clang rejects and
/// C11 allows.

#include "SemaInitInternal.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// Designators

/// Check the value of a designated item against the subobject its designators reached, as if it
/// were not designated (Clang's DesigIdx == size case of CheckDesignatedInitializer()).
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param item The item.
/// \param type The type of the subobject.
/// \param index The item's index; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
/// \return whether it reported an error.
static bool checkDesignatedValue(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    InitItem *item,
    QualType type,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  bool prev = c->hadError;
  // The walk sees the value alone, as Clang's does.
  InitItem saved = *item;
  item->desigCount = 0;
  item->gnuColon = false;
  InitChecker_checkSubElement(c, ent, il, type, index, sl, si);
  item->desigs = saved.desigs;
  item->desigCount = saved.desigCount;
  item->gnuColon = saved.gnuColon;
  return c->hadError && !prev;
}

/// Look up the member a field designator names (Clang's lookup and typo correction in
/// CheckDesignatedInitializer()): one of an anonymous member is reached through it, the
/// designators sema adds for the path going before it in the item; an unknown name is `field
/// designator 'x' does not refer to any field in type 'T'`, with Clang's typo correction (`;
/// did you mean 'y'?` and the note `'y' declared here`, the walk going on with that member, the
/// error kept).
///
/// \param c The checker.
/// \param il The list.
/// \param item The item.
/// \param desigIdx The designator.
/// \param record The record type.
/// \return false if the member is not found.
static COMPILER_NEVER_INLINE bool
resolveField(InitChecker *c, InitList *il, InitItem *item, unsigned desigIdx, QualType record) {
  InitDesig *d = &item->desigs[desigIdx];
  if (d->resolved)
    return true;
  size_t path[SEMA_INIT_MAX_DEPTH];
  size_t depth = 0;
  uint64_t bits = 0;
  const UniqString *name = d->name->name;
  if (!RecordType_findMember(record, name, path, SEMA_INIT_MAX_DEPTH, &depth, &bits)) {
    TypoCorrection tc;
    if (!Sema_correctDesignator(c->s, record, name, &tc) ||
        !RecordType_findMember(record, tc.member->name, path, SEMA_INIT_MAX_DEPTH, &depth, &bits)) {
      Sema_error(
          c->s,
          d->nameLoc ? d->nameLoc : il->lbrace,
          "field designator '%s' does not refer to any field in type %T",
          name->data,
          record);
      return false;
    }
    Sema_error(
        c->s,
        d->nameLoc,
        "field designator '%s' does not refer to any field in type %T; did you mean '%s'?",
        name->data,
        record,
        tc.name);
    if (tc.member->decl)
      SourceMgr_reportNote(
          c->s->sm, tc.member->decl->nameRange.start, "'%s' declared here", tc.name);
    c->hadError = true;
  }
  if (depth > 1) {
    // Clang's ExpandAnonymousFieldDesignator(): the anonymous members on the path.
    unsigned count = item->desigCount + (unsigned)depth - 1;
    InitDesig *desigs = BumpAlloc_alloc(c->s->cur, count * sizeof(InitDesig));
    memcpy(desigs, item->desigs, desigIdx * sizeof(InitDesig));
    for (size_t i = 0; i + 1 < depth; ++i) {
      InitDesig *a = &desigs[desigIdx + i];
      memset(a, 0, sizeof(*a));
      a->kind = INIT_DESIG_FIELD;
      a->resolved = true;
      a->memberIndex = path[i];
    }
    desigs[desigIdx + depth - 1] = *d;
    memcpy(
        desigs + desigIdx + depth,
        item->desigs + desigIdx + 1,
        (item->desigCount - desigIdx - 1) * sizeof(InitDesig));
    // The first of the path takes the designator's place for the diagnostics.
    desigs[desigIdx].dotLoc = d->dotLoc;
    desigs[desigIdx].nameLoc = d->nameLoc;
    item->desigs = desigs;
    item->desigCount = count;
    d = &desigs[desigIdx + depth - 1];
  }
  d->resolved = true;
  d->memberIndex = path[depth - 1];
  return true;
}

/// A field designator (Clang's CheckDesignatedInitializer(), field part).
///
/// \return whether it reported an error.
static bool checkFieldDesignator(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType *curType,
    size_t *nextField,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool finishSubobject,
    bool topLevel) {
  InitDesig *d = &item->desigs[desigIdx];
  TypeKind k = QualType_kind(*curType);
  if (k != TY_STRUCT && k != TY_UNION) {
    Sema_error(
        c->s,
        d->dotLoc ? d->dotLoc : d->nameLoc,
        "field designator cannot initialize a non-struct, non-union type %T",
        *curType);
    ++*index;
    return true;
  }
  if (!resolveField(c, il, item, desigIdx, *curType)) {
    ++*index;
    return true;
  }
  d = &item->desigs[desigIdx];
  size_t field = d->memberIndex;
  bool isUnion = k == TY_UNION;
  if (isUnion) {
    Init *other = InitChecker_selectMember(c, sl, field);
    if (other)
      InitChecker_diagnoseOverride(c, other, InitDesig_start(d), true);
    Init_release(other);
  }
  const RecordMember *m = RecordType_member(*curType, field);
  InitChecker_useMember(c, m, d->nameLoc);
  InitEntity memberEnt = {INIT_ENTITY_MEMBER, ent, m};
  if (RecordMember_isFlexibleArray(m)) {
    bool invalid = false;
    if (desigIdx + 1 != item->desigCount) {
      InitChecker_reportFlexible(
          c,
          DIAG_KIND_ERROR,
          WARN_NONE,
          InitDesig_start(&item->desigs[desigIdx + 1]),
          "designator into flexible array member subobject",
          m);
      invalid = true;
    }
    if (!c->hadError && !item->list && item->expr->kind != EXPR_STRING_LITERAL) {
      InitChecker_reportFlexible(
          c,
          DIAG_KIND_ERROR,
          WARN_NONE,
          item->expr->range.start,
          "flexible array requires brace-enclosed initializer",
          m);
      invalid = true;
    }
    if (!invalid &&
        InitChecker_checkFlexibleArrayInit(
            c, ent, item->list, InitItem_valueStart(item), m, topLevel))
      invalid = true;
    if (invalid) {
      ++*index;
      return true;
    }
    uint64_t newSi = field;
    if (checkDesignatedValue(c, &memberEnt, il, item, m->type, index, sl, &newSi)) {
      if (nextField)
        *nextField = field + 1;
      *si = field + 1;
      return true;
    }
  } else {
    uint64_t newSi = field;
    QualType fieldType = m->type;
    if (InitChecker_checkDesignated(
            c,
            &memberEnt,
            il,
            item,
            desigIdx + 1,
            &fieldType,
            NULL,
            NULL,
            index,
            sl,
            &newSi,
            finishSubobject,
            false))
      return true;
  }
  ++field;
  size_t n = RecordType_memberCount(*curType);
  if (desigIdx == 0) {
    if (field < n && RecordMember_isUnnamedBitField(RecordType_member(*curType, field)))
      ++field;
    if (nextField)
      *nextField = field;
    *si = field;
    return false;
  }
  if (!finishSubobject)
    return false;
  if (isUnion)
    return c->hadError;
  bool prev = c->hadError;
  uint64_t fieldSi = field;
  InitChecker_checkStructUnion(c, ent, il, *curType, field, false, index, sl, &fieldSi, false);
  return c->hadError && !prev;
}

/// What elements of a GNU range held before it, in any of the arrays the designators before the
/// range reach: with the range's designator, all that what they come out as depends on.
typedef struct RangeKey {
  /// The node they held, or that a hole of an update goes over; NULL for another hole.
  const Init *node;
  /// The range's designator.
  const InitDesig *desig;
  /// Whether they were holes: 0 for no, 1 for yes, 2 if those keep a value (Init::keepHoles). A
  /// whole word: the key, compared as characters, has no padding.
  uintptr_t holes;
} RangeKey;

/// What the elements of a GNU range with one RangeKey come out as (see checkRange()).
typedef struct RangeMemo {
  /// The key of the memo.
  RangeKey key;
  /// The node of the element checked, retained.
  Init *result;
  /// What its check reported, or NULL.
  const DiagRecord *diags;
  /// The item's index after its check.
  size_t index;
  /// What its check added to InitChecker::errorMarks.
  unsigned char errorMarks;
} RangeMemo;

/// Check element \p i of a GNU range: the designators after the range's, then the value.
///
/// \param c The checker.
/// \param elemEnt What an element is.
/// \param il The list.
/// \param item The item.
/// \param desigIdx The range's designator.
/// \param elemType The type of an element.
/// \param oldIndex The item's index.
/// \param index The index; advanced past what the element took.
/// \param sl The structured list of the array.
/// \param i The element.
/// \param finishSubobject Whether the walk goes on in the element after the subobject the
///     designators reach (the last element of the range, when the range's own walk goes on).
/// \return whether it reported an error.
static bool checkRangeElement(
    InitChecker *c,
    const InitEntity *elemEnt,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType elemType,
    size_t oldIndex,
    size_t *index,
    Init *sl,
    uint64_t i,
    bool finishSubobject) {
  *index = oldIndex;
  uint64_t elementSi = i;
  QualType t = elemType;
  return InitChecker_checkDesignated(
      c,
      elemEnt,
      il,
      item,
      desigIdx + 1,
      &t,
      NULL,
      NULL,
      index,
      sl,
      &elementSi,
      finishSubobject,
      false);
}

/// Check the elements \p first to \p last of a GNU range, Clang's way, each in turn, with
/// Clang's diagnostics, but at the cost of the stretches of elements that held one node before
/// it rather than of its elements. The elements of a stretch all come out the same, the same as
/// those of any stretch that held the same node, once the conversions of the value are checked
/// (see InitRange): one of them is checked, what its check reports recorded, and the others take
/// its node as one run, the record reported again for each (up to SEMA_REPEAT_MAX times a
/// stretch). So do the elements of the other arrays the same designator reaches, when a range
/// before it leads to several (InitRange::memos): the nodes many paths lead to stay shared. The
/// first element is checked first; it stands for the others only if it converted nothing (an
/// enclosing range did), else the next one is checked too.
///
/// The items after the value that its elided braces take land in the last element only, where
/// GCC puts them (Clang puts them in each element): the other elements are checked without
/// them, the last alone with them. The last element is also the only one whose walk goes on
/// after the subobject the designators after the range reach, when \p finishSubobject says the
/// range's own does (Clang's): `[0 ... 1].a = 1, 2` puts `2` in the `b` of element 1.
///
/// \param c The checker.
/// \param elemEnt What an element is.
/// \param il The list.
/// \param item The item.
/// \param desigIdx The range's designator.
/// \param elemType The type of an element.
/// \param index The item's index; advanced past what the last element took.
/// \param sl The structured list of the array.
/// \param first The first element.
/// \param last The last element, above \p first.
/// \param finishSubobject Whether the walk of the range's designator goes on after the
///     subobject it designates.
/// \return whether it reported an error.
static COMPILER_NEVER_INLINE bool checkRange(
    InitChecker *c,
    const InitEntity *elemEnt,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType elemType,
    size_t *index,
    Init *sl,
    uint64_t first,
    uint64_t last,
    bool finishSubobject) {
  BumpAlloc *alloc = c->s->cur;
  DiagRecorder *recorder = &c->s->recorder;
  size_t oldIndex = *index;
  size_t count = il->count;
  bool hide = oldIndex + 1 < count && !il->items[oldIndex + 1].desigCount;
  Init_prepareRange(sl, alloc, first, last);
  StringRefVoidTable *memos = &c->range->memos;
  bool error = false;
  for (uint64_t i = first;;) {
    uint64_t end;
    Init *orig = Init_stretch(sl, i, &end);
    // What a union in a hole of an update comes out as depends on what the update goes over.
    RangeKey key = {
        orig ? orig : InitChecker_priorStretch(sl, i, &end),
        &item->desigs[desigIdx],
        orig                ? 0
            : sl->keepHoles ? 2
                            : 1};
    if (end > last)
      end = last;
    if (hide && i == last) {
      error = checkRangeElement(
          c, elemEnt, il, item, desigIdx, elemType, oldIndex, index, sl, i, finishSubobject);
      break;
    }
    if (hide && end == last)
      --end;
    StringRefVoidTableEntry *entry =
        StringRefVoidTable_find(memos, (StringRef){(const char *)&key, sizeof(key)});
    RangeMemo *memo = entry ? entry->value : NULL;
    uint64_t from = i;
    if (!memo) {
      size_t converted = UintptrVoidTable_size(&c->range->leaves);
      unsigned char errorMarks = c->errorMarks;
      c->errorMarks = 0;
      DiagRecorder_begin(recorder, alloc);
      il->count = hide ? oldIndex + 1 : count;
      error = checkRangeElement(
          c, elemEnt, il, item, desigIdx, elemType, oldIndex, index, sl, i, false);
      il->count = count;
      unsigned char added = c->errorMarks;
      c->errorMarks |= errorMarks;
      const DiagRecord *diags = DiagRecorder_end(recorder);
      if (error)
        break;
      ++from;
      if (i == first && UintptrVoidTable_size(&c->range->leaves) != converted) {
        // What it reported is not what the others repeat.
        ++i;
        continue;
      }
      memo = BumpAlloc_alloc(alloc, sizeof(RangeMemo));
      memo->key = key;
      StringRefVoidTable_set(memos, (StringRef){(const char *)&memo->key, sizeof(memo->key)}, memo);
      memo->result = Init_retain(Init_slot(sl, i));
      memo->diags = diags;
      memo->index = *index;
      memo->errorMarks = added;
    }
    // An array in which no element was checked is as one in which they were.
    *index = memo->index;
    c->errorMarks |= memo->errorMarks;
    if (from <= end) {
      Init_setRun(sl, alloc, from, end, memo->result);
      Sema_replayRepeats(c->s, memo->diags, end - from + 1);
    }
    if (end == last)
      break;
    i = end + 1;
  }
  return error;
}

/// checkRange() for the outermost range of an item, which keeps the state of its value (see
/// InitRange) while its elements are checked; the parameters are checkRange()'s.
///
/// \return whether it reported an error.
static COMPILER_NEVER_INLINE bool checkOwnRange(
    InitChecker *c,
    const InitEntity *elemEnt,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType elemType,
    size_t *index,
    Init *sl,
    uint64_t first,
    uint64_t last,
    bool finishSubobject) {
  InitRange range;
  memset(&range, 0, sizeof(range));
  range.item = item;
  UintptrVoidTable_initWithCapacity(&range.leaves, 16);
  StringRefVoidTable_initWithCapacity(&range.memos, 8);
  c->range = &range;
  bool error =
      checkRange(c, elemEnt, il, item, desigIdx, elemType, index, sl, first, last, finishSubobject);
  c->range = NULL;
  StringRefVoidTableIterator it;
  StringRefVoidTable_createIterator(&range.memos, &it);
  for (StringRefVoidTableEntry *entry; (entry = StringRefVoidTable_iteratorNext(&it));)
    Init_release(((RangeMemo *)entry->value)->result);
  StringRefVoidTable_done(&range.memos);
  UintptrVoidTable_done(&range.leaves);
  return error;
}

/// An array designator (Clang's CheckDesignatedInitializer(), array part): of a type that is not
/// an array, `array designator cannot initialize non-array type 'T'` at its `[`; past a known
/// bound, `array designator index (5) exceeds array bounds (4)` at the (last) index; the elements
/// of a range are checked by checkRange(), the outermost range of the item keeping the state of
/// its value (see InitRange).
///
/// \return whether it reported an error.
static bool checkArrayDesignator(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    InitItem *item,
    unsigned desigIdx,
    QualType *curType,
    uint64_t *nextElement,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool finishSubobject) {
  InitDesig *d = &item->desigs[desigIdx];
  if (QualType_kind(*curType) != TY_ARRAY) {
    Sema_error(
        c->s, d->lbracketLoc, "array designator cannot initialize non-array type %T", *curType);
    ++*index;
    return true;
  }
  uint64_t first = d->first;
  uint64_t last = d->kind == INIT_DESIG_RANGE ? d->last : d->first;
  const Expr *indexExpr = d->kind == INIT_DESIG_RANGE ? d->lastExpr : d->firstExpr;
  if (ArrayType_bound(*curType) == ARRAY_BOUND_CONSTANT && last >= ArrayType_size(*curType)) {
    SourceMgr_reportError(
        c->s->sm,
        indexExpr->range.start,
        "array designator index (%llu) exceeds array bounds (%llu)",
        (unsigned long long)last,
        (unsigned long long)ArrayType_size(*curType));
    ++*index;
    return true;
  }
  QualType elemType = ArrayType_elementAsWritten(*curType);
  InitEntity elemEnt = {INIT_ENTITY_ELEMENT, ent, NULL};
  bool error;
  if (first == last) {
    uint64_t elementSi = first;
    QualType t = elemType;
    error = InitChecker_checkDesignated(
        c,
        &elemEnt,
        il,
        item,
        desigIdx + 1,
        &t,
        NULL,
        NULL,
        index,
        sl,
        &elementSi,
        finishSubobject,
        false);
  } else if (c->range) {
    error = checkRange(
        c, &elemEnt, il, item, desigIdx, elemType, index, sl, first, last, finishSubobject);
  } else {
    error = checkOwnRange(
        c, &elemEnt, il, item, desigIdx, elemType, index, sl, first, last, finishSubobject);
  }
  if (error)
    return true;
  // The last element an index can designate makes an array of 2^64 elements (Clang hangs).
  uint64_t next = last;
  if (last == UINT64_MAX)
    c->countOverflow = true;
  else
    ++next;
  if (desigIdx == 0) {
    if (nextElement)
      *nextElement = next;
    *si = next;
    return false;
  }
  if (!finishSubobject)
    return false;
  bool prev = c->hadError;
  uint64_t elementSi = next;
  InitChecker_checkArray(c, ent, il, curType, next, false, index, sl, &elementSi);
  return c->hadError && !prev;
}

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
    bool topLevel) {
  if (desigIdx == item->desigCount)
    return checkDesignatedValue(c, ent, il, item, *curType, index, sl, si);
  InitDesig *d = &item->desigs[desigIdx];
  // The current subobject as one of the type it holds, if it is an atomic structure or union; a
  // designator into another atomic object is an error, which names its type.
  QualType valueType = Sema_isAggregateType(*curType) ? Sema_initializedType(*curType) : *curType;
  Init *parent = NULL;
  uint64_t slot = 0;
  if (desigIdx == 0) {
    sl = c->full;
  } else {
    parent = sl;
    slot = *si;
    // The structured list of the subobject the designators reached so far.
    SMRange range = {InitDesig_start(d), InitItem_end(item)};
    Init *existing = Init_slot(sl, *si), *value = Init_diagNode(existing);
    if (!existing) {
      sl = InitChecker_getStructuredSubobject(c, *curType, sl, *si, range);
    } else {
      // Initialized whole by an expression, what follows updates it; so it is in Clang still for
      // the list of a union that lost the expression.
      if (value->kind != INIT_LIST || value->u.list.overridden)
        InitChecker_diagnoseOverride(c, existing, InitDesig_start(d), false);
      if (value->kind == INIT_LIST || value->kind == INIT_UPDATE)
        sl = InitChecker_ownList(c, sl, *si);
      else if (QualType_kind(valueType) != TY_ATOMIC)
        sl = InitChecker_startUpdate(c, *curType, sl, *si, range, false);
    }
  }
  // An array of unknown bound is completed for the caller; there is none that is atomic.
  if (QualType_kind(*curType) == TY_ATOMIC)
    curType = &valueType;
  if (!InitChecker_enter(c, InitDesig_start(d))) {
    ++*index;
    return true;
  }
  bool error = d->kind == INIT_DESIG_FIELD
      ? checkFieldDesignator(
            c,
            ent,
            il,
            item,
            desigIdx,
            curType,
            nextField,
            index,
            sl,
            si,
            finishSubobject,
            topLevel)
      : checkArrayDesignator(
            c, ent, il, item, desigIdx, curType, nextElement, index, sl, si, finishSubobject);
  --c->depth;
  if (parent && !error)
    InitChecker_dropBase(c, parent, slot);
  return error;
}
