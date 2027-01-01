/// \file SemaConstInit.c
/// The values the nodes of an initializer give, for the constant evaluator (see SemaConst.c): the
/// zero of a hole, the expression in the braces of a scalar, the complex number of a braced list;
/// and what later changes leave of the values that elided braces updated.
/// The reads of the objects initialized are SemaConstRead.c's, the check of an initializer,
/// which keeps the values of its leaves, SemaConstStatic.c's.

#include "SemaConstInternal.h"

#include "BumpAlloc.h"
#include "Init.h"
#include "StringRefVoidTable.h"

#include <assert.h>
#include <string.h>

void SemaConst_zeroValue(TypeTable *tt, QualType type, ConstValue *out) {
  TypeKind k = QualType_kind(type);
  if (k == TY_POINTER || k == TY_BLOCK_POINTER) {
    ConstAddress a;
    ConstAddress_initNull(&a, k == TY_POINTER ? PointerType_pointee(type) : type);
    ConstValue_initAddress(out, type, &a);
    return;
  }
  if (SemaConst_isAggregate(type)) {
    ConstValue_initAggregate(out, tt, type);
    return;
  }
  ConstValue zero;
  ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
  ConstDetail d;
  ConstValue_convert(tt, &zero, type, out, &d);
}

Init *SemaConst_unbracedPart(Init *part) {
  while (part && part->kind == INIT_LIST && QualType_kind(part->type) != TY_COMPLEX)
    part = Init_slot(part, 0);
  return part;
}

InitReading SemaConst_reading(const Init *leaf, ConstMode mode) {
  if (mode == CONST_MODE_REQUIRED)
    return (InitReading){
        .value = leaf->value, .source = leaf->source, .sourceMode = leaf->sourceMode};
  for (const InitReading *r = leaf->readings; r; r = r->next) {
    if (r->mode == mode)
      return *r;
  }
  return (InitReading){.mode = (unsigned char)mode};
}

void SemaConst_keepReading(BumpAlloc *alloc, Init *leaf, const InitReading *r) {
  if (r->mode == CONST_MODE_REQUIRED) {
    leaf->value = r->value;
    leaf->source = r->source;
    leaf->sourceMode = r->sourceMode;
    return;
  }
  InitReading *copy = BumpAlloc_alloc(alloc, sizeof(*copy));
  *copy = *r;
  // Before an older one of the mode, if there is one.
  copy->next = leaf->readings;
  leaf->readings = copy;
}

bool SemaConst_complexOfList(
    TypeTable *tt,
    const Init *list,
    ConstMode mode,
    QualType type,
    ConstValue *out) {
  QualType partType = ComplexType_element(type);
  ConstValue parts[2];
  for (unsigned i = 0; i < 2; ++i) {
    const Init *part =
        SemaConst_unbracedPart(i < Init_entryCount(list) ? Init_slot(list, i) : NULL);
    ConstValue zero;
    ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
    const ConstValue *v = &zero;
    if (part) {
      v = part->kind == INIT_EXPR ? SemaConst_reading(part, mode).value : NULL;
      if (!v)
        return false;
      if (QualType_kind(part->type) == TY_COMPLEX) {
        // The whole value, already converted to the list's type by the check of the list: only
        // the sugar of the type changes.
        assert(
            QualType_isSame(QualType_unqualified(part->type), QualType_unqualified(type)) &&
            "a complex part has the list's type");
        *out = *v;
        out->type = type;
        return true;
      }
    }
    ConstDetail d;
    if (v->kind == CONST_VALUE_ADDRESS ||
        ConstValue_convert(tt, v, partType, &parts[i], &d) != CONST_PROBLEM_NONE)
      return false;
  }
  if (QualType_isRealFloatingType(partType))
    ConstValue_initComplexFloat(out, tt, type, &parts[0].u.f, &parts[1].u.f);
  else
    ConstValue_initComplexInt(out, tt, type, parts[0].u.i, parts[1].u.i);
  return true;
}

// ---------------------------------------------------------------------------------------------
// The bases of updates

/// \param node A node.
/// \return whether it is a leaf (see SemaConstLeaf) or a string literal, not a list of the
///   subobjects of an aggregate.
static bool isLeaf(const Init *node) {
  return node->kind == INIT_EXPR || node->kind == INIT_STRING ||
      (node->kind == INIT_LIST && !SemaConst_isAggregate(node->type));
}

/// \param seen The shared nodes looked at (Init *).
/// \param node A node.
/// \return whether it was looked at before, in another place.
static bool wasSeen(UintptrVoidTable *seen, const Init *node) {
  if (!Init_isShared(node))
    return false;
  bool inserted;
  UintptrVoidTable_insertKey(seen, (uintptr_t)node, &inserted);
  return !inserted;
}

void SemaConst_pushParts(const SemaConstLeaf *node, bool withBase, GrowableBuffer *work) {
  const Init *n = node->init;
  TreeRef ref = {.sort = TREE_INIT, .node = n};
  TypeKind k = QualType_kind(n->type);
  bool isRecord = n->kind == INIT_LIST && (k == TY_STRUCT || k == TY_UNION);
  for (size_t i = Tree_childCount(ref); i-- > 0;) {
    TreeRef part = Tree_childAt(ref, i);
    bool isBase = n->kind == INIT_UPDATE && i == 0;
    if (!part.node || (isBase && !withBase))
      continue;
    SemaConstLeaf kid = {(Init *)part.node, isBase ? node->member : NULL};
    if (isRecord)
      kid.member = RecordType_member(n->type, part.first);
    GrowableBuffer_append(work, &kid, sizeof(kid));
  }
}

void SemaConst_replacedLeaves(const GrowableBuffer *updates, GrowableBuffer *leaves) {
  GrowableBuffer work;
  GrowableBuffer_init(&work, 16 * sizeof(SemaConstLeaf));
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  for (size_t u = 0; u < updates->used; u += sizeof(const Init *)) {
    const Init *update;
    memcpy(&update, updates->data + u, sizeof(update));
    SemaConstLeaf cur = {update->u.update.base, NULL};
    GrowableBuffer_append(&work, &cur, sizeof(cur));
    while (work.used) {
      work.used -= sizeof(cur);
      memcpy(&cur, work.data + work.used, sizeof(cur));
      const Init *n = Init_valueNode(cur.init);
      if (wasSeen(&seen, n))
        continue;
      SemaConstLeaf node = {(Init *)n, cur.member};
      if (!isLeaf(n))
        SemaConst_pushParts(&node, true, &work);
      else if (n->kind != INIT_STRING)
        GrowableBuffer_append(leaves, &node, sizeof(node));
    }
  }
  GrowableBuffer_done(&work);
  UintptrVoidTable_done(&seen);
}

/// Consecutive subobjects of which the same is left.
typedef struct LeftRun {
  /// The index of the first one.
  uint64_t first;
  /// The index of the last one, not below \c first.
  uint64_t last;
  /// What is left in each, not NULL.
  const struct Left *left;
} LeftRun;

/// What is left of the leaves looked for in the value of a subobject; NULL for nothing. Many
/// subobjects may hold one, as they may hold one node.
typedef struct Left {
  /// The first leaf of which something is left, in the order of the subobject.
  const Init *leaf;
  /// The number of \c runs. 0: the whole of the subobject is a value of \c leaf, or a part of one.
  size_t count;
  /// The subobjects of the subobject in which something is left, in order.
  LeftRun runs[];
} Left;

/// A list or an update being looked at: what is left when its value goes over that of what it
/// updates.
typedef struct LeftStep {
  /// The INIT_LIST of the subobjects of an aggregate, or the INIT_UPDATE.
  const Init *node;
  /// What is left in what the list updates, or NULL.
  const Left *under;
  /// Whether \c node is of the initializer as Clang has it, in which nothing is looked for: an
  /// update in it is one of the updates looked at, on its own.
  bool isClangs;
  /// Of a list, the subobjects being looked at: the first one, and the last one with the same node
  /// over the same. Of an update, \c first alone: 0, 1 once its base was begun, 2 once its changes
  /// were.
  uint64_t first, last;
  /// Of a list, the number of its subobjects, or the end of those that count.
  uint64_t end;
  /// The first run of \c under that does not end before \c first.
  size_t underRun;
  /// Where the runs found begin in LeftWalk::runs.
  size_t firstRun;
} LeftStep;

/// What identifies a step: it always finds the same.
typedef struct LeftKey {
  /// See LeftStep.
  const Init *node;
  /// See LeftStep.
  const Left *under;
  /// See LeftStep (a whole word: the key has no padding).
  uintptr_t isClangs;
} LeftKey;

/// The walk that finds what is left.
typedef struct LeftWalk {
  /// The leaves looked for, the keys.
  const UintptrVoidTable *wanted;
  /// Holds what is found, and the keys of \c done.
  BumpAlloc alloc;
  /// The steps begun (LeftStep), each inside the one before.
  GrowableBuffer steps;
  /// The runs found of the lists begun (LeftRun), those of the innermost last.
  GrowableBuffer runs;
  /// The leaves met, to the Left of a subobject that is a value of one: one for each leaf.
  UintptrVoidTable wholes;
  /// The steps done, the characters of a LeftKey to what was found. So a node in many places is
  /// looked at once for each thing that is left under it, not for each place.
  StringRefVoidTable done;
} LeftWalk;

/// \param w The walk.
/// \param leaf A leaf or a string literal.
/// \return what is left in a subobject whose value it gives.
static const Left *leftOfLeaf(LeftWalk *w, const Init *leaf) {
  if (!UintptrVoidTable_find((UintptrVoidTable *)w->wanted, (uintptr_t)leaf) ||
      !QualType_holdsValue(leaf->type))
    return NULL;
  bool inserted;
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&w->wholes, (uintptr_t)leaf, &inserted);
  if (inserted) {
    Left *whole = BumpAlloc_alloc(&w->alloc, sizeof(Left));
    whole->leaf = leaf;
    whole->count = 0;
    entry->value = whole;
  }
  return entry->value;
}

/// \param under What is left in an object, or NULL.
/// \param i The index of a subobject.
/// \param type Its type.
/// \param run The first run of \p under that may have it; advanced.
/// \param last Lowered to the last subobject from \p i on of which the same is left, if they have
///   the same type.
/// \return what is left in the subobject.
static const Left *
leftOfPart(const Left *under, uint64_t i, QualType type, size_t *run, uint64_t *last) {
  if (!under)
    return NULL;
  if (!under->count)
    return QualType_holdsValue(type) ? under : NULL;
  while (*run < under->count && under->runs[*run].last < i)
    ++*run;
  if (*run == under->count)
    return NULL;
  const LeftRun *r = &under->runs[*run];
  bool in = r->first <= i;
  uint64_t end = in ? r->last : r->first - 1;
  if (end < *last)
    *last = end;
  return in ? r->left : NULL;
}

/// Look at a node that goes over a value.
///
/// \param w The walk.
/// \param node The node.
/// \param under What is left in that value, or NULL.
/// \param isClangs As LeftStep::isClangs.
/// \param out Receives what is left.
/// \return false if that is not known yet: a step was begun.
static bool
beginNode(LeftWalk *w, const Init *node, const Left *under, bool isClangs, const Left **out) {
  node = Init_valueNode(node);
  bool isList = node->kind == INIT_LIST && !isLeaf(node);
  *out = NULL;
  if (isClangs && (!under || !isList || !node->keepHoles))
    // Nothing was left, or the node replaces it.
    return true;
  if (!isList && node->kind != INIT_UPDATE) {
    *out = leftOfLeaf(w, node);
    return true;
  }
  if (!isList || !node->keepHoles)
    under = NULL;
  LeftKey key = {node, under, isClangs};
  StringRefVoidTableEntry *entry =
      StringRefVoidTable_find(&w->done, (StringRef){(const char *)&key, sizeof(key)});
  if (entry) {
    *out = entry->value;
    return true;
  }
  LeftStep step = {node, under, isClangs, 0, 0, 0, 0, w->runs.used};
  if (isList) {
    switch (QualType_kind(node->type)) {
    case TY_ARRAY:
      assert(ArrayType_bound(node->type) == ARRAY_BOUND_CONSTANT && "a list completes its type");
      step.end = ArrayType_size(node->type);
      break;
    case TY_UNION:
      // The member it initializes; no other has a value.
      if (node->u.list.unionMember != SIZE_MAX) {
        step.first = node->u.list.unionMember;
        step.end = step.first + 1;
      }
      break;
    default:
      step.end = RecordType_memberCount(node->type);
      break;
    }
  }
  GrowableBuffer_append(&w->steps, &step, sizeof(step));
  return false;
}

/// \param w The walk.
/// \return the innermost step begun; valid until the next one begins.
static LeftStep *innermost(LeftWalk *w) {
  return (LeftStep *)(w->steps.data + w->steps.used) - 1;
}

/// End the look at some subobjects of the innermost step, a list: go on after them.
///
/// \param w The walk.
/// \param left What is left in each of LeftStep::first to LeftStep::last.
static void endPart(LeftWalk *w, const Left *left) {
  LeftStep *step = innermost(w);
  LeftRun run = {step->first, step->last, left};
  step->first = step->last + 1;
  if (!left)
    return;
  if (w->runs.used > step->firstRun) {
    LeftRun *prev = (LeftRun *)(w->runs.data + w->runs.used) - 1;
    if (prev->left == left && prev->last + 1 == run.first) {
      prev->last = run.last;
      return;
    }
  }
  GrowableBuffer_append(&w->runs, &run, sizeof(run));
}

/// Go on with the innermost step, a list, to the next node in it that has to be looked at.
///
/// \param w The walk.
/// \return whether a step was begun for one; false at the end of the list.
static bool nextPart(LeftWalk *w) {
  for (;;) {
    LeftStep *step = innermost(w);
    uint64_t i = step->first;
    if (i >= step->end)
      return false;
    const Init *list = step->node, *node;
    QualType type;
    if (QualType_kind(list->type) == TY_ARRAY) {
      type = ArrayType_element(list->type);
      step->last = step->end - 1;
      node = NULL;
      if (list->sparse || i < list->u.list.count) {
        uint64_t last;
        node = Init_stretch(list, i, &last);
        if (last < step->last)
          step->last = last;
      }
    } else {
      const RecordMember *m = RecordType_member(list->type, i);
      type = m->type;
      step->last = i;
      if (RecordMember_isUnnamedBitField(m)) {
        endPart(w, NULL);
        continue;
      }
      node = Init_slot(list, i);
    }
    const Left *left = leftOfPart(step->under, i, type, &step->underRun, &step->last);
    if (node && !beginNode(w, node, left, step->isClangs, &left))
      return true;
    endPart(w, left);
  }
}

/// End the innermost step.
///
/// \param w The walk.
/// \param left What it found.
static void endStep(LeftWalk *w, const Left *left) {
  LeftStep *step = innermost(w);
  LeftKey *key = BumpAlloc_alloc(&w->alloc, sizeof(LeftKey));
  *key = (LeftKey){step->node, step->under, step->isClangs};
  StringRefVoidTable_set(&w->done, (StringRef){(const char *)key, sizeof(*key)}, (void *)left);
  w->steps.used -= sizeof(*step);
}

/// \param w The walk.
/// \return what the runs found of the innermost step, a list, are: what is left in it.
static const Left *takeRuns(LeftWalk *w) {
  size_t start = innermost(w)->firstRun, size = w->runs.used - start;
  if (!size)
    return NULL;
  Left *left = BumpAlloc_alloc(&w->alloc, sizeof(Left) + size);
  left->count = size / sizeof(LeftRun);
  memcpy(left->runs, w->runs.data + start, size);
  left->leaf = left->runs[0].left->leaf;
  w->runs.used = start;
  return left;
}

/// Find what is left when the value of a node goes over another, off the machine stack.
///
/// \param w The walk.
/// \param node The node.
/// \param under What is left in the other value, or NULL.
/// \param isClangs As LeftStep::isClangs.
/// \return what is left.
static const Left *leftOver(LeftWalk *w, const Init *node, const Left *under, bool isClangs) {
  const Left *left;
  // Whether left is what the step just ended found, or a node that needed none.
  bool known = beginNode(w, node, under, isClangs, &left);
  while (w->steps.used) {
    LeftStep *step = innermost(w);
    const Init *cur = step->node;
    if (cur->kind == INIT_LIST) {
      if (known)
        endPart(w, left);
      known = false;
      if (nextPart(w))
        continue;
      left = takeRuns(w);
    } else if (step->first < 2) {
      // The base, then the changes over what is left in it.
      known = step->first++ == 0 ? beginNode(w, cur->u.update.base, NULL, false, &left)
                                 : beginNode(w, cur->u.update.updater, left, false, &left);
      continue;
    }
    endStep(w, left);
    known = true;
  }
  return left;
}

const Init *SemaConst_replacedLeafLeft(
    const GrowableBuffer *updates,
    const UintptrVoidTable *wanted) {
  // From the innermost base outwards, one list of changes at a time over what is left under it:
  // so two things alone, the list and that, decide what a step finds.
  LeftWalk w;
  w.wanted = wanted;
  BumpAlloc_init(&w.alloc, 4096, 1 << 20, 1 << 18);
  GrowableBuffer_init(&w.steps, 16 * sizeof(LeftStep));
  GrowableBuffer_init(&w.runs, 16 * sizeof(LeftRun));
  UintptrVoidTable_initWithCapacity(&w.wholes, 8);
  StringRefVoidTable_initWithCapacity(&w.done, 8);
  const Left *left = NULL;
  for (size_t u = 0; u < updates->used && !left; u += sizeof(const Init *)) {
    const Init *update;
    memcpy(&update, updates->data + u, sizeof(update));
    left = leftOver(&w, update->u.update.base, NULL, false);
    left = leftOver(&w, update->u.update.updater, left, true);
  }
  const Init *leaf = left ? left->leaf : NULL;
  StringRefVoidTable_done(&w.done);
  UintptrVoidTable_done(&w.wholes);
  GrowableBuffer_done(&w.runs);
  GrowableBuffer_done(&w.steps);
  BumpAlloc_done(&w.alloc);
  return leaf;
}
