/// \file SemaInitList.c
/// The check of a brace-enclosed initializer against the type it initializes, as Clang 18's
/// InitListChecker (SemaInit.cpp) does in its diagnosing pass, function for function: the items
/// are taken in order, each by the subobject the walk is at (brace elision descending into
/// aggregates, designators moving the walk anywhere, GNU ranges repeating the check of their
/// value for each element), and the structured list (the typed tree of Init.h) is built as they
/// go, an item that initializes a subobject again overriding what initialized it before (Clang's
/// `-Winitializer-overrides`). A nested brace-enclosed list is checked on its own, as Clang's
/// nested InitializationSequence does: its errors do not stop the walk of the outer list.
///
/// Clang gives an atomic object no list. Here one, its braces written or elided, is checked
/// against the type the atomic type holds, as C11 has it (6.7.9p11, p16, p20), and the tree of
/// that type goes under an INIT_ATOMIC.
///
/// The walk recurses through braces, elided braces and designators, bounded by
/// SEMA_INIT_MAX_DEPTH. Designators are SemaInitDesig.c's.

#include "SemaInitInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"

#include <string.h>

/// Check the items of \p il from \p *index on against \p type, by its kind (Clang's
/// CheckListElementTypes()): a complex type braced (its parts), a scalar, a structure or union,
/// an array; any other type is `illegal initializer type 'T'` at the list.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The type; completed.
/// \param designatorContext As for InitChecker_checkArray().
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
/// \param topLevel Whether the list is the whole initializer.
static void checkListElementTypes(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType *type,
    bool designatorContext,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool topLevel);

// ---------------------------------------------------------------------------------------------
// Helpers

/// \param t A type, not atomic.
/// \return whether it is a scalar type as Clang's isScalarType() says: arithmetic (complex
///   included; an enumeration if it is complete), a pointer, a block pointer.
static bool isScalar(QualType t) {
  TypeKind k = QualType_kind(t);
  return QualType_isArithmeticType(t) || k == TY_POINTER || k == TY_BLOCK_POINTER;
}

/// \param t A structure or union type.
/// \return the number of its members an initializer list initializes (Clang's
///   numStructUnionElements()): those but unnamed bit-fields and a flexible array member, one
///   at most for a union.
static size_t recordElementCount(QualType t) {
  size_t n = RecordType_memberCount(t), count = 0;
  bool flexible = false;
  for (size_t i = 0; i < n; ++i) {
    const RecordMember *m = RecordType_member(t, i);
    if (RecordMember_isUnnamedBitField(m))
      continue;
    ++count;
    flexible = RecordMember_isFlexibleArray(m);
  }
  if (QualType_kind(t) == TY_UNION)
    return count ? 1 : 0;
  return count - flexible;
}

/// \param il A list.
/// \param i An index.
/// \return the item there.
static InitItem *itemAt(InitList *il, size_t i) {
  return &il->items[i];
}

COMPILER_NEVER_INLINE void InitChecker_reportFlexible(
    InitChecker *c,
    DiagnosticKind kind,
    WarningID id,
    SMLoc loc,
    const char *message,
    const RecordMember *m) {
  StringBuffer note;
  StringBuffer_init(&note);
  StringBuffer_appendSprintf(
      &note, "initialized flexible array member '%s' is here", m->name->data);
  DiagnosticInfo n = {
      .kind = DIAG_KIND_NOTE, .message = note.data, .primaryLoc = m->decl->nameRange.start};
  DiagnosticInfo info = {.kind = kind, .warningId = id, .message = message, .primaryLoc = loc};
  DiagnosticInfo_addNote(&info, &n);
  SourceMgr_reportDiagnostic(c->s->sm, &info);
  StringBuffer_done(&note);
}

COMPILER_NEVER_INLINE void
InitChecker_diagnoseOverride(InitChecker *c, const Init *old, SMLoc loc, bool fully) {
  SMLoc start = Init_start(old);
  if (!start)
    return;
  bool effects = fully &&
      Sema_hasSideEffects(c->s, (TreeRef){.sort = TREE_INIT, .node = old}, SIDE_EFFECTS_POSSIBLE);
  DiagnosticInfo n = {
      .kind = DIAG_KIND_NOTE,
      .message = effects
          ? "previous initialization with side effects is here (side effects will not occur at "
            "run time)"
          : "previous initialization is here",
      .primaryLoc = start};
  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_INITIALIZER_OVERRIDES,
      .message = fully ? "initializer overrides prior initialization of this subobject"
                       : "initializer partially overrides prior initialization of this subobject",
      .primaryLoc = loc};
  DiagnosticInfo_addNote(&info, &n);
  SourceMgr_reportDiagnostic(c->s->sm, &info);
}

/// \param c The checker.
/// \param e An expression as written.
/// \return while the elements of a GNU range are checked, the leaf an earlier check made of
///   \p e, which the others hold too, its conversion not checked again (see InitRange); NULL
///   otherwise.
static Init *rangeLeaf(InitChecker *c, const Expr *e) {
  if (!c->range)
    return NULL;
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(&c->range->leaves, (uintptr_t)e);
  return entry ? entry->value : NULL;
}

/// \param c The checker.
/// \param e An expression as written.
/// \param leaf The leaf just made of it, or NULL.
/// \return \p leaf, kept for the later checks of the elements of a GNU range.
static Init *keepLeaf(InitChecker *c, const Expr *e, Init *leaf) {
  if (c->range && leaf)
    UintptrVoidTable_set(&c->range->leaves, (uintptr_t)e, leaf);
  return leaf;
}

/// Set slot \p *si of \p sl to \p value and step to the next one (Clang's
/// UpdateStructuredListElement()): a value that replaces another overrides it.
///
/// \param c The checker.
/// \param sl The structured list.
/// \param si The slot; incremented.
/// \param value The value, or NULL after an error.
static void updateElement(InitChecker *c, Init *sl, uint64_t *si, Init *value) {
  // The tree replaced is looked at while it is held: its shared nodes once (see
  // Sema_hasSideEffects()).
  Init *prev = Init_slot(sl, *si);
  if (prev && value)
    InitChecker_diagnoseOverride(c, prev, value->range.start, true);
  if (value && value->kind == INIT_EXPR)
    c->errorMarks |= value->u.expr->flags & EXPR_ERROR_MARKS;
  Init_setSlot(sl, c->s->cur, *si, value);
  ++*si;
}

Init *InitChecker_own(InitChecker *c, Init **held) {
  Init *existing = *held;
  if (Init_isShared(existing)) {
    *held = Init_retain(Init_copy(existing, c->s->cur));
    Init_release(existing);
  }
  return *held;
}

Init *InitChecker_ownSlot(InitChecker *c, Init *sl, uint64_t i) {
  Init *existing = Init_slot(sl, i);
  if (Init_isShared(existing)) {
    existing = Init_copy(existing, c->s->cur);
    Init_setSlot(sl, c->s->cur, i, existing);
  }
  return existing->kind == INIT_ATOMIC ? InitChecker_own(c, &existing->u.atomic.value) : existing;
}

Init *InitChecker_ownList(InitChecker *c, Init *sl, uint64_t i) {
  Init *value = InitChecker_ownSlot(c, sl, i);
  return value->kind == INIT_UPDATE ? InitChecker_own(c, &value->u.update.updater) : value;
}

Init *InitChecker_wrap(InitChecker *c, QualType type, Init *value) {
  if (QualType_kind(type) != TY_ATOMIC)
    return value;
  Init *atomic = Init_create(c->s->cur, INIT_ATOMIC, type, value->range);
  atomic->u.atomic.value = Init_retain(value);
  return atomic;
}

/// \param t The type of an object or a subobject, not an atomic one.
/// \return the type of the list that initializes it, a value: unqualified, but an array type as it
///   is, whose elements have the qualifiers.
static QualType listType(QualType t) {
  return QualType_kind(t) == TY_ARRAY ? t : QualType_unqualified(t);
}

Init *InitChecker_newList(InitChecker *c, QualType type, SMRange range, bool keepHoles) {
  Init *list = Init_create(c->s->cur, INIT_LIST, listType(type), range);
  list->keepHoles = keepHoles;
  TypeKind k = QualType_kind(type);
  if (k == TY_STRUCT || k == TY_UNION)
    Init_reserve(list, c->s->cur, RecordType_memberCount(type));
  return list;
}

Init *InitChecker_startUpdate(
    InitChecker *c,
    QualType type,
    Init *sl,
    uint64_t si,
    SMRange range,
    bool elided) {
  Init *existing = Init_slot(sl, si), *base = Init_valueNode(existing);
  QualType valueType = listType(Sema_initializedType(type));
  Init *update = Init_create(c->s->cur, INIT_UPDATE, valueType, existing->range);
  Init *updater = InitChecker_newList(c, valueType, range, true);
  update->u.update.base = Init_retain(base);
  update->u.update.updater = Init_retain(updater);
  update->u.update.elided = elided;
  InitChecker_findPrior(c, updater, base, NULL, 0);
  Init_setSlot(sl, c->s->cur, si, InitChecker_wrap(c, type, update));
  return updater;
}

Init *InitChecker_getStructuredSubobject(
    InitChecker *c,
    QualType type,
    Init *sl,
    uint64_t si,
    SMRange range) {
  Init *existing = Init_slot(sl, si);
  if (!existing) {
    Init *list = InitChecker_newList(c, Sema_initializedType(type), range, sl->keepHoles);
    if (list->keepHoles)
      InitChecker_findPrior(c, list, NULL, sl, si);
    Init_setSlot(sl, c->s->cur, si, InitChecker_wrap(c, type, list));
    return list;
  }
  const Init *list = Init_diagNode(existing);
  if (list->kind == INIT_LIST && !list->u.list.overridden)
    return InitChecker_ownList(c, sl, si);
  // Clang has a new list here, which replaces an expression, a string or an update. The object
  // keeps what the list does not initialize.
  InitChecker_diagnoseOverride(c, existing, range.start, true);
  if (list->kind == INIT_LIST) {
    // Of an update the list of a union is left, and no update any more.
    Init *left = InitChecker_ownSlot(c, sl, si);
    Init_release(left->u.list.overridden);
    left->u.list.overridden = NULL;
  }
  return InitChecker_startUpdate(c, type, sl, si, range, true);
}

bool InitChecker_enter(InitChecker *c, SMLoc loc) {
  if (c->depth < SEMA_INIT_MAX_DEPTH) {
    ++c->depth;
    return true;
  }
  if (!c->tooDeep)
    SourceMgr_reportError(c->s->sm, loc, "initializer is nested too deeply");
  c->tooDeep = c->hadError = true;
  return false;
}

// ---------------------------------------------------------------------------------------------
// Lists

/// Check the items of \p il, written with its braces, against \p type, and report the items
/// left over (Clang's CheckExplicitInitList()): `excess elements in array initializer` (vector,
/// scalar, union, struct; `in char array initializer` after a string literal) at the first one,
/// unless an error was reported; then, for a single expression in braces of a scalar type,
/// Clang's warning `braces around scalar initializer` for an element or a member.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The type; completed.
/// \param sl The structured list.
/// \param topLevel Whether the list is the whole initializer.
static void checkExplicitList(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType *type,
    Init *sl,
    bool topLevel) {
  size_t index = 0;
  uint64_t si = 0;
  checkListElementTypes(c, ent, il, type, true, &index, sl, &si, topLevel);
  sl->type = listType(*type);
  if (c->hadError)
    return;
  TypeKind k = QualType_kind(*type);
  bool incomplete = k != TY_VOID && k != TY_FUNCTION && !QualType_isComplete(*type);
  if (index < il->count && !incomplete) {
    const char *what = k == TY_ARRAY ? "array"
        : isScalar(*type)            ? "scalar"
        : k == TY_UNION              ? "union"
                                     : "struct";
    SMLoc loc = InitItem_start(itemAt(il, index));
    if (sl->kind == INIT_STRING) {
      SourceMgr_reportWarning(
          c->s->sm, loc, WARN_EXCESS_INITIALIZERS, "excess elements in char array initializer");
    } else {
      SourceMgr_reportWarning(
          c->s->sm, loc, WARN_EXCESS_INITIALIZERS, "excess elements in %s initializer", what);
    }
  }
  if (isScalar(*type) && il->count == 1 && !il->items[0].list &&
      (ent->kind == INIT_ENTITY_ELEMENT || ent->kind == INIT_ENTITY_COMPLEX_ELEMENT ||
       ent->kind == INIT_ENTITY_MEMBER)) {
    SourceMgr_reportWarning(
        c->s->sm, il->lbrace, WARN_BRACED_SCALAR_INIT, "braces around scalar initializer");
  }
}

/// Check the items of \p parent from \p *index on against an aggregate of type \p type whose
/// braces are elided (Clang's CheckImplicitInitList()): as many as it takes, into a structured
/// list of its own; an aggregate without elements is `initializer for aggregate with no elements
/// requires explicit braces`.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param parent The list the items are in.
/// \param type The type of the aggregate, an atomic structure or union perhaps.
/// \param index The item; advanced past those taken.
/// \param sl The structured list of the aggregate's parent.
/// \param si The slot of the aggregate in it.
static void checkImplicitList(
    InitChecker *c,
    const InitEntity *ent,
    InitList *parent,
    QualType type,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  QualType t = Sema_initializedType(type);
  uint64_t max = QualType_kind(t) == TY_ARRAY
      ? (ArrayType_bound(t) == ARRAY_BOUND_CONSTANT ? ArrayType_size(t) : 0x7FFFFFFF)
      : recordElementCount(t);
  InitItem *item = itemAt(parent, *index);
  if (max == 0) {
    SourceMgr_reportError(
        c->s->sm,
        InitItem_start(item),
        "initializer for aggregate with no elements requires explicit braces");
    ++*index;
    c->hadError = true;
    return;
  }
  if (!InitChecker_enter(c, InitItem_start(item))) {
    ++*index;
    return;
  }
  SMRange range = {InitItem_start(item), parent->rbrace};
  const Init *before = Init_valueNode(Init_slot(sl, *si));
  QualType typeBefore = before ? before->type : t;
  Init *sub = InitChecker_getStructuredSubobject(c, type, sl, *si, range);
  uint64_t subSi = 0;
  size_t start = *index;
  checkListElementTypes(c, ent, parent, &t, false, index, sub, &subSi, false);
  size_t end = *index == start ? start : *index - 1;
  if (end < parent->count)
    sub->range.end = InitItem_end(itemAt(parent, end));
  if (sub->kind == INIT_STRING) {
    // The whole of a flexible array member: nothing of what was there is left.
    Init_setSlot(sl, c->s->cur, *si, sub);
  } else {
    // An update, or an INIT_ATOMIC, over the list is written where the list is.
    if (QualType_kind(t) == TY_ARRAY && ArrayType_bound(t) == ARRAY_BOUND_CONSTANT &&
        ArrayType_bound(typeBefore) == ARRAY_BOUND_CONSTANT &&
        ArrayType_size(typeBefore) > ArrayType_size(t)) {
      // A flexible array member keeps the elements after those taken.
      t = typeBefore;
    }
    Init *node = Init_slot(sl, *si), *value = Init_valueNode(node);
    node->range = value->range = sub->range;
    // As in Clang, a list without braces of its own keeps the qualifiers of the subobject.
    sub->type = value->type = t;
    InitChecker_dropBase(c, sl, *si);
  }
  --c->depth;
}

/// \param c The checker.
/// \param list A nested brace-enclosed list.
/// \param type The type of the subobject it is for.
/// \return whether it can be checked (see checkNested()); false after an error.
static COMPILER_NEVER_INLINE bool isNestedAllowed(InitChecker *c, InitList *list, QualType type) {
  if (!Sema_isAggregateType(type) && Sema_hasDesignatedInit(list)) {
    Sema_error(
        c->s,
        list->lbrace,
        "initialization of non-aggregate type %T with a designated initializer list",
        type);
    return false;
  }
  // The type of an invalid member, which a designator reaches in an element of an array.
  TypeKind k = QualType_kind(Sema_initializedType(type));
  if ((k == TY_STRUCT || k == TY_UNION) && !QualType_isComplete(type)) {
    Sema_errorIncomplete(c->s, list->lbrace, type, "initialization of incomplete type %T", type);
    return false;
  }
  return true;
}

/// A nested brace-enclosed list for a subobject, checked on its own, as Clang's nested
/// InitializationSequence checks it: of a type that is not an aggregate, a designator in it is
/// `initialization of non-aggregate type 'T' with a designated initializer list`; of an incomplete
/// structure or union, any list is `initialization of incomplete type 'struct S'`; both at its `{`.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param list The list.
/// \param type The type of the subobject.
/// \return its tree, or NULL after an error.
static Init *checkNested(InitChecker *c, const InitEntity *ent, InitList *list, QualType type) {
  if (!isNestedAllowed(c, list, type) || !InitChecker_enter(c, list->lbrace))
    return NULL;
  QualType t = type;
  Init *result = Sema_checkInitList(c->s, ent, list, &t, c->depth, c->range);
  --c->depth;
  return result;
}

/// The braced list written for the elements of a GNU range, checked for one of them: the first
/// check makes its node, which every element holds. Once a check of it, recorded, has converted
/// nothing (see InitRange), what it reported is what each check repeats: the later checks report
/// that again instead of checking the list, so that it costs its items twice per range at most.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param list The list.
/// \param type The type of the subobject.
/// \return its node, or NULL after an error.
static COMPILER_NEVER_INLINE Init *
checkRangeList(InitChecker *c, const InitEntity *ent, InitList *list, QualType type) {
  InitRange *r = c->range;
  if (r->listRecorded) {
    Sema_replayDiags(c->s, r->listDiags, 1);
    return r->list;
  }
  size_t converted = UintptrVoidTable_size(&r->leaves);
  DiagRecorder_begin(&c->s->recorder, c->s->cur);
  Init *node = checkNested(c, ent, list, type);
  const DiagRecord *diags = DiagRecorder_end(&c->s->recorder);
  if (!node)
    return NULL;
  if (UintptrVoidTable_size(&r->leaves) == converted) {
    r->listRecorded = true;
    r->listDiags = diags;
  }
  if (!r->list)
    return r->list = node;
  Init_release(Init_retain(node));
  return r->list;
}

// ---------------------------------------------------------------------------------------------
// Subobjects

/// Check an item against a scalar type (Clang's CheckScalarType()): none left is the value zero;
/// a list in braces is `too many braces around scalar initializer` at its `{`, and its first
/// item is checked; a designated item is `designator in initializer for scalar type 'T'`;
/// otherwise its assignment conversion, its diagnostics at the expression.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The scalar type.
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
static void checkScalar(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType type,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  if (*index >= il->count) {
    ++*index;
    ++*si;
    return;
  }
  InitItem *item = itemAt(il, *index);
  if (!item->desigCount && item->list) {
    SourceMgr_reportWarning(
        c->s->sm,
        item->list->lbrace,
        WARN_MANY_BRACES_AROUND_SCALAR,
        "too many braces around scalar initializer");
    checkScalar(c, ent, item->list, type, index, sl, si);
    return;
  }
  if (item->desigCount) {
    Sema_error(c->s, InitItem_start(item), "designator in initializer for scalar type %T", type);
    c->hadError = true;
    ++*index;
    ++*si;
    return;
  }
  Init *leaf = rangeLeaf(c, item->expr);
  if (!leaf) {
    AssignSite site = {ASSIGN_INITIALIZING, item->expr->range.start, NULL, NULL};
    Expr *converted = Sema_checkAssignment(c->s, type, item->expr, &site);
    if (converted)
      leaf = keepLeaf(c, item->expr, Sema_exprInit(c->s, converted, type));
    else
      c->hadError = true;
  }
  // Clang's warning about the value of a bit-field comes for each element of a range.
  if (leaf && ent->kind == INIT_ENTITY_MEMBER && ent->member->bitWidth >= 0)
    Sema_checkBitFieldInit(c->s, ent->member, leaf->u.expr, item->expr->range.start);
  updateElement(c, sl, si, leaf);
  ++*index;
}

/// Check an item against a complex type, braced (Clang's CheckComplexType()): two items or more
/// are the real and the imaginary part, Clang's extension `complex initialization specifying real
/// and imaginary components is an extension` at the `{`; fewer, a scalar.
///
/// \param c The checker.
/// \param ent What it initializes.
/// \param il The list.
/// \param type The complex type.
/// \param index The item; advanced.
/// \param sl The structured list.
/// \param si The slot; advanced.
static void checkComplex(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType type,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  if (il->count < 2) {
    checkScalar(c, ent, il, type, index, sl, si);
    return;
  }
  SourceMgr_reportWarning(
      c->s->sm,
      il->lbrace,
      WARN_COMPLEX_COMPONENT_INIT,
      "complex initialization specifying real and imaginary components is an extension");
  InitEntity part = {INIT_ENTITY_COMPLEX_ELEMENT, ent, NULL};
  QualType elem = ComplexType_element(type);
  for (int i = 0; i < 2; ++i)
    InitChecker_checkSubElement(c, &part, il, elem, index, sl, si);
}

void InitChecker_checkSubElement(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType elemType,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  ++c->s->initItemsChecked;
  InitItem *item = itemAt(il, *index);
  Expr *expr = item->expr;
  InitList *sub = item->list;
  if (sub && sub->count == 1 && !sub->items[0].desigCount && !sub->items[0].list &&
      Sema_isStringInit(c->s, sub->items[0].expr, elemType) == STRING_INIT_OK) {
    // `{"abc"}` for an array of characters: the string literal alone.
    expr = sub->items[0].expr;
    sub = NULL;
  }
  if (sub) {
    Init *result = c->range && sub == c->range->item->list ? checkRangeList(c, ent, sub, elemType)
                                                           : checkNested(c, ent, sub, elemType);
    if (!result)
      c->hadError = true;
    c->errorMarks |= sub->errorMarks;
    updateElement(c, sl, si, result);
    ++*index;
    return;
  }
  // An atomic subobject is initialized as one of the type it holds, the conversion of its
  // expression ending in the atomic type.
  QualType valueType = Sema_initializedType(elemType);
  TypeKind k = QualType_kind(valueType);
  if (isScalar(valueType)) {
    checkScalar(c, ent, il, elemType, index, sl, si);
    return;
  }
  if (k == TY_ARRAY) {
    if (Sema_isStringInit(c->s, expr, elemType) == STRING_INIT_OK) {
      Init *leaf = rangeLeaf(c, expr);
      if (!leaf) {
        QualType t = elemType;
        leaf = keepLeaf(c, expr, Sema_stringInit(c->s, expr, &t));
      }
      updateElement(c, sl, si, leaf);
      ++*index;
      return;
    }
  } else if (k == TY_STRUCT || k == TY_UNION) {
    // C11 6.7.9p13: an expression of a compatible structure or union type.
    QualType exprType = QualType_valueType(expr->type);
    TypeKind ek = QualType_kind(exprType);
    CastKind ck;
    if ((ek == TY_STRUCT || ek == TY_UNION) &&
        Sema_assignmentConstraints(c->s, valueType, exprType, &ck) != ASSIGN_INCOMPATIBLE) {
      Init *leaf = rangeLeaf(c, expr);
      if (!leaf) {
        AssignSite site = {ASSIGN_INITIALIZING, expr->range.start, NULL, NULL};
        Expr *converted = Sema_checkAssignment(c->s, elemType, expr, &site);
        if (converted)
          leaf = keepLeaf(c, expr, Sema_exprInit(c->s, converted, elemType));
        else
          c->hadError = true;
      }
      updateElement(c, sl, si, leaf);
      ++*index;
      return;
    }
  }
  if (Sema_isAggregateType(elemType)) {
    // C11 6.7.9p20: the braces of the aggregate are elided.
    checkImplicitList(c, ent, il, elemType, index, sl, si);
    ++*si;
    return;
  }
  AssignSite site = {ASSIGN_INITIALIZING, expr->range.start, NULL, NULL};
  Sema_checkAssignment(c->s, elemType, expr, &site);
  c->hadError = true;
  ++*index;
  ++*si;
}

COMPILER_NEVER_INLINE bool InitChecker_checkFlexibleArrayInit(
    InitChecker *c,
    const InitEntity *ent,
    const InitList *list,
    SMLoc loc,
    const RecordMember *m,
    bool topLevel) {
  bool error = !(list && list->count == 0) && (!topLevel || ent->kind != INIT_ENTITY_VARIABLE);
  if (error) {
    InitChecker_reportFlexible(
        c,
        DIAG_KIND_ERROR,
        WARN_NONE,
        loc,
        "initialization of flexible array member is not allowed",
        m);
  } else {
    InitChecker_reportFlexible(
        c,
        DIAG_KIND_WARNING,
        WARN_GNU_FLEXIBLE_ARRAY_INIT,
        loc,
        "flexible array initialization is a GNU extension",
        m);
  }
  return error;
}

void InitChecker_checkArray(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType *type,
    uint64_t elementIndex,
    bool designatorContext,
    size_t *index,
    Init *sl,
    uint64_t *si) {
  QualType elemType = ArrayType_elementAsWritten(*type);
  if (*index < il->count) {
    InitItem *item = itemAt(il, *index);
    if (!item->desigCount && item->expr &&
        Sema_isStringInit(c->s, item->expr, *type) == STRING_INIT_OK) {
      Init *str = rangeLeaf(c, item->expr);
      if (!str)
        str = keepLeaf(c, item->expr, Sema_stringInit(c->s, item->expr, type));
      else
        *type = str->type;
      // The structured list becomes the string's node, held where the list was.
      unsigned refs = sl->refs;
      *sl = *str;
      sl->refs = refs;
      ++*index;
      return;
    }
  }
  if (QualType_isVariableArray(*type)) {
    bool error = il->count != 0;
    if (error) {
      const Expr *size = ArrayType_sizeExpr(*type);
      SourceMgr_reportError(
          c->s->sm,
          size ? size->range.start : il->lbrace,
          "variable-sized object may not be initialized");
    }
    c->hadError = error;
    ++*index;
    ++*si;
    return;
  }
  ArrayBound bound = ArrayType_bound(*type);
  bool maxKnown = bound == ARRAY_BOUND_CONSTANT;
  uint64_t max = maxKnown ? ArrayType_size(*type) : 0;
  InitEntity elemEnt = {INIT_ENTITY_ELEMENT, ent, NULL};
  while (*index < il->count) {
    InitItem *item = itemAt(il, *index);
    if (item->desigCount) {
      if (!designatorContext)
        return;
      uint64_t next = elementIndex;
      if (InitChecker_checkDesignated(
              c, ent, il, item, 0, type, NULL, &next, index, sl, si, true, false)) {
        c->hadError = true;
        continue;
      }
      elementIndex = next;
      if (!maxKnown && elementIndex > max)
        max = elementIndex;
      continue;
    }
    if ((maxKnown && elementIndex == max) || c->countOverflow)
      break;
    InitChecker_checkSubElement(c, &elemEnt, il, elemType, index, sl, si);
    if (elementIndex == UINT64_MAX) {
      // The last element an index can designate: its array would have 2^64 elements.
      c->countOverflow = true;
      break;
    }
    ++elementIndex;
    if (!maxKnown && elementIndex > max)
      max = elementIndex;
  }
  if (!c->hadError && c->countOverflow && bound == ARRAY_BOUND_UNKNOWN) {
    SourceMgr_reportError(
        c->s->sm, il->lbrace, "array is too large (18446744073709551616 elements)");
    c->hadError = true;
  }
  if (!c->hadError && bound == ARRAY_BOUND_UNKNOWN) {
    if (max == 0) {
      SourceMgr_reportWarning(
          c->s->sm, il->lbrace, WARN_ZERO_LENGTH_ARRAY, "zero size arrays are an extension");
    }
    *type = TypeTable_array(
        c->s->types, ArrayType_elementAsWritten(*type), ARRAY_BOUND_CONSTANT, max, NULL);
  }
}

/// \param init A node, or NULL.
/// \return the first subobject of the list it is (of a union the member it initializes); NULL for
///   a hole, or if it is not a list.
static Init *firstPart(const Init *init) {
  init = Init_diagNode(init);
  if (!init || init->kind != INIT_LIST)
    return NULL;
  size_t member = QualType_kind(init->type) == TY_UNION ? init->u.list.unionMember : 0;
  return member == SIZE_MAX ? NULL : Init_slot(init, member);
}

/// Diagnose the first member of a union, initialized with the braces of the union elided, that
/// overrides another member. Clang takes the list of the other member for the new member's: it
/// names the first subobject in it, if it is set, and the list keeps its place; but it leaves the
/// other subobjects of the list in the union, where here they are gone.
///
/// \param c The checker.
/// \param other What initialized the other member.
/// \param now What initializes the first one now; NULL after an error.
/// \param loc Where its value starts.
static void diagnoseOtherMember(InitChecker *c, const Init *other, Init *now, SMLoc loc) {
  if (!now)
    return;
  SMLoc start = Init_start(other);
  for (Init *n = now; other && Init_diagNode(other)->kind == INIT_LIST; n = firstPart(n)) {
    Init *value = Init_valueNode(n);
    if (!value || value->kind != INIT_LIST)
      break;
    if (n == now)
      n->range.start = value->range.start = start;
    other = firstPart(other);
  }
  if (other)
    InitChecker_diagnoseOverride(c, other, loc, true);
}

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
    bool topLevel) {
  if (RecordType_isInvalid(type)) {
    ++*index;
    c->hadError = true;
    return;
  }
  size_t n = RecordType_memberCount(type);
  bool isUnion = QualType_kind(type) == TY_UNION;
  if (isUnion && il->count == 0) {
    for (; field < n; ++field) {
      if (!RecordMember_isUnnamedBitField(RecordType_member(type, field))) {
        sl->u.list.unionMember = field;
        break;
      }
    }
    return;
  }
  bool initializedSomething = false;
  while (*index < il->count) {
    InitItem *item = itemAt(il, *index);
    if (item->desigCount) {
      if (!designatorContext)
        return;
      size_t next = field;
      if (InitChecker_checkDesignated(
              c, ent, il, item, 0, &type, &next, NULL, index, sl, si, true, topLevel))
        c->hadError = true;
      field = next;
      initializedSomething = true;
      continue;
    }
    if (field == n || (initializedSomething && isUnion))
      break;
    const RecordMember *m = RecordType_member(type, field);
    if (RecordMember_isFlexibleArray(m))
      break;
    if (RecordMember_isUnnamedBitField(m)) {
      ++field;
      continue;
    }
    InitEntity memberEnt = {INIT_ENTITY_MEMBER, ent, m};
    SMLoc valueStart = InitItem_valueStart(item);
    InitChecker_useMember(c, m, valueStart);
    *si = field;
    Init *other = isUnion ? InitChecker_selectMember(c, sl, field) : NULL;
    InitChecker_checkSubElement(c, &memberEnt, il, m->type, index, sl, si);
    if (other)
      diagnoseOtherMember(c, other, Init_slot(sl, field), valueStart);
    Init_release(other);
    initializedSomething = true;
    ++field;
  }
  if (field == n || *index >= il->count ||
      !RecordMember_isFlexibleArray(RecordType_member(type, field)))
    return;
  const RecordMember *m = RecordType_member(type, field);
  InitItem *item = itemAt(il, *index);
  if (InitChecker_checkFlexibleArrayInit(c, ent, item->list, InitItem_start(item), m, topLevel)) {
    c->hadError = true;
    ++*index;
    return;
  }
  InitEntity memberEnt = {INIT_ENTITY_MEMBER, ent, m};
  *si = field;
  if (item->list)
    InitChecker_checkSubElement(c, &memberEnt, il, m->type, index, sl, si);
  else
    checkImplicitList(c, &memberEnt, il, m->type, index, sl, si);
}

static void checkListElementTypes(
    InitChecker *c,
    const InitEntity *ent,
    InitList *il,
    QualType *type,
    bool designatorContext,
    size_t *index,
    Init *sl,
    uint64_t *si,
    bool topLevel) {
  TypeKind k = QualType_kind(*type);
  if (k == TY_COMPLEX && designatorContext) {
    checkComplex(c, ent, il, *type, index, sl, si);
  } else if (isScalar(*type)) {
    checkScalar(c, ent, il, *type, index, sl, si);
  } else if (k == TY_STRUCT || k == TY_UNION) {
    InitChecker_checkStructUnion(c, ent, il, *type, 0, designatorContext, index, sl, si, topLevel);
  } else if (k == TY_ARRAY) {
    InitChecker_checkArray(c, ent, il, type, 0, designatorContext, index, sl, si);
  } else {
    ++*index;
    Sema_error(c->s, il->lbrace, "illegal initializer type %T", *type);
    c->hadError = true;
  }
}

// ---------------------------------------------------------------------------------------------
// The entry point

Init *Sema_checkInitList(
    Sema *s,
    const InitEntity *entity,
    InitList *list,
    QualType *type,
    unsigned depth,
    InitRange *range) {
  InitChecker c;
  memset(&c, 0, sizeof(c));
  c.s = s;
  c.depth = depth;
  c.range = range;
  SMRange braces = {list->lbrace, list->rbrace};
  bool isAtomic = QualType_kind(*type) == TY_ATOMIC;
  QualType valueType = Sema_initializedType(*type);
  c.full = InitChecker_newList(&c, valueType, braces, false);
  checkExplicitList(&c, entity, list, &valueType, c.full, true);
  if (!isAtomic)
    *type = valueType;
  // As in Clang, whose list is lost if it is one in another or that of a compound literal, but not
  // if it is that of an object.
  if (c.usesUnavailable && (entity->parent || entity->kind == INIT_ENTITY_COMPOUND_LITERAL))
    c.hadError = true;
  if (c.hadError)
    return NULL;
  list->errorMarks = c.errorMarks;
  return InitChecker_wrap(&c, *type, c.full);
}
