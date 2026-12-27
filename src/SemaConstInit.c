/// \file SemaConstInit.c
/// The values the nodes of an initializer give, for the constant evaluator (see SemaConst.c): the
/// zero of a hole, the expression in the braces of a scalar, the complex number of a braced list;
/// and what later changes leave of the values that elided braces updated.
/// The reads of the objects initialized are SemaConstRead.c's, the check of an initializer,
/// which keeps the values of its leaves, SemaConstCheck.c's.

#include "SemaConstInternal.h"

#include "Init.h"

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

bool SemaConst_complexOfList(TypeTable *tt, const Init *list, QualType type, ConstValue *out) {
  QualType partType = ComplexType_element(type);
  ConstValue parts[2];
  for (unsigned i = 0; i < 2; ++i) {
    const Init *part =
        SemaConst_unbracedPart(i < Init_entryCount(list) ? Init_slot(list, i) : NULL);
    ConstValue zero;
    ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
    const ConstValue *v = &zero;
    if (part) {
      if (part->kind != INIT_EXPR || !part->value)
        return false;
      v = part->value;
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
      if (n->kind == INIT_UPDATE) {
        SemaConstLeaf kids[2] = {{n->u.update.updater, NULL}, {n->u.update.base, cur.member}};
        GrowableBuffer_append(&work, kids, sizeof(kids));
      } else if (!isLeaf(n)) {
        bool record = QualType_kind(n->type) != TY_ARRAY;
        for (uint64_t e = Init_entryCount(n); e-- > 0;) {
          uint64_t i;
          SemaConstLeaf kid = {Init_entry(n, e, &i, NULL), NULL};
          if (!kid.init)
            continue;
          if (record)
            kid.member = RecordType_member(n->type, i);
          GrowableBuffer_append(&work, &kid, sizeof(kid));
        }
      } else if (n->kind != INIT_STRING) {
        SemaConstLeaf leaf = {(Init *)n, cur.member};
        GrowableBuffer_append(leaves, &leaf, sizeof(leaf));
      }
    }
  }
  GrowableBuffer_done(&work);
  UintptrVoidTable_done(&seen);
}

/// A subobject of an object with updates: the nodes that give it its value, one over the other.
typedef struct Place {
  /// Its first layer in Places::layers. A layer is a list with Init::keepHoles: what is not in it
  /// comes from the next one.
  size_t firstLayer;
  /// The number of layers.
  size_t layerCount;
  /// Whether the first layer is of the initializer as Clang has it, in which nothing is looked
  /// for.
  bool firstIsClangs;
  /// What is under the layers: a leaf looked for, of the subobject or of an object it is part of,
  /// or a list of the subobjects of an aggregate, whose holes are zero; NULL if it is neither.
  const Init *rest;
} Place;

/// The places still to be looked at.
typedef struct Places {
  /// A stack of Place.
  GrowableBuffer work;
  /// The layers of the places (const Init *).
  GrowableBuffer layers;
  /// The leaves looked for, the keys.
  const UintptrVoidTable *wanted;
} Places;

/// Put a layer under those of a place being made.
///
/// \param ps The places.
/// \param p The place, the last one with layers.
/// \param list A list with Init::keepHoles.
static void addLayer(Places *ps, Place *p, const Init *list) {
  GrowableBuffer_append(&ps->layers, &list, sizeof(list));
  ++p->layerCount;
}

/// Put a node under the layers of a place being made.
///
/// \param ps The places.
/// \param p The place, the last one with layers.
/// \param node The node.
/// \param isClangs Whether it is of the initializer as Clang has it: an update in it is one of the
///   updates looked at, on its own.
/// \return whether nothing under it is left.
static bool addNode(Places *ps, Place *p, const Init *node, bool isClangs) {
  for (;;) {
    node = Init_valueNode(node);
    if (node->kind == INIT_LIST && node->keepHoles) {
      addLayer(ps, p, node);
      if (isClangs)
        p->firstIsClangs = true;
      return false;
    }
    if (isClangs)
      return true;
    if (node->kind != INIT_UPDATE)
      break;
    addLayer(ps, p, node->u.update.updater);
    node = node->u.update.base;
  }
  p->rest = node;
  return true;
}

/// Push a place, unless no leaf looked for can be left in it.
///
/// \param ps The places.
/// \param p The place, the last one with layers.
static void pushPlace(Places *ps, Place *p) {
  if (p->rest && isLeaf(p->rest) &&
      (!QualType_holdsValue(p->rest->type) ||
       !UintptrVoidTable_find((UintptrVoidTable *)ps->wanted, (uintptr_t)p->rest)))
    p->rest = NULL;
  if (p->rest || p->layerCount > p->firstIsClangs)
    GrowableBuffer_append(&ps->work, p, sizeof(*p));
  else
    ps->layers.used = p->firstLayer;
}

/// \param list A list.
/// \param i The index of a subobject.
/// \param last For an array, lowered to the last element from \p i on that holds the same node.
/// \return the node there, NULL for a hole.
static const Init *slotAt(const Init *list, uint64_t i, uint64_t *last) {
  if (QualType_kind(list->type) != TY_ARRAY)
    return Init_slot(list, i);
  if (!list->sparse && i >= list->u.list.count)
    return NULL;
  uint64_t end;
  const Init *node = Init_stretch(list, i, &end);
  if (end < *last)
    *last = end;
  return node;
}

/// Push the place of a subobject.
///
/// \param ps The places.
/// \param p The place of the object it is part of, with layers.
/// \param i Its index.
/// \param type Its type.
/// \return the last element from \p i on whose place is the same (of an array).
static uint64_t pushPart(Places *ps, const Place *p, uint64_t i, QualType type) {
  Place part = {ps->layers.used, 0, false, NULL};
  uint64_t last = UINT64_MAX;
  bool whole = false;
  for (size_t l = 0; l < p->layerCount && !whole; ++l) {
    const Init *layer;
    memcpy(&layer, ps->layers.data + p->firstLayer + l * sizeof(layer), sizeof(layer));
    const Init *node = slotAt(layer, i, &last);
    if (node)
      whole = addNode(ps, &part, node, p->firstIsClangs && l == 0);
  }
  if (!whole && p->rest) {
    if (!isLeaf(p->rest)) {
      const Init *node = slotAt(p->rest, i, &last);
      if (node)
        addNode(ps, &part, node, false);
    } else if (QualType_holdsValue(type)) {
      part.rest = p->rest;
    }
  }
  pushPlace(ps, &part);
  return last;
}

/// Push the places of the subobjects of an object with layers, or with a list under them.
///
/// \param ps The places.
/// \param p The object's place.
static void pushParts(Places *ps, const Place *p) {
  size_t start = ps->work.used;
  const Init *list = p->rest;
  if (p->layerCount)
    memcpy(&list, ps->layers.data + p->firstLayer, sizeof(list));
  QualType type = list->type;
  if (QualType_kind(type) == TY_ARRAY) {
    assert(ArrayType_bound(type) == ARRAY_BOUND_CONSTANT && "a list completes its type");
    uint64_t size = ArrayType_size(type), i = 0, last;
    for (; i < size; i = last + 1) {
      last = pushPart(ps, p, i, ArrayType_element(type));
      if (last >= size)
        break;
    }
  } else if (QualType_kind(type) == TY_UNION) {
    size_t member = list->u.list.unionMember;
    if (member != SIZE_MAX)
      pushPart(ps, p, member, RecordType_member(type, member)->type);
  } else {
    assert(QualType_kind(type) == TY_STRUCT && "a list of the subobjects of an aggregate");
    for (size_t i = 0; i < RecordType_memberCount(type); ++i) {
      const RecordMember *m = RecordType_member(type, i);
      if (!RecordMember_isUnnamedBitField(m))
        pushPart(ps, p, i, m->type);
    }
  }
  // The first subobject is looked at first.
  Place *places = (Place *)(ps->work.data + start);
  for (size_t i = 0, j = (ps->work.used - start) / sizeof(Place); i + 1 < j; ++i) {
    Place swapped = places[i];
    places[i] = places[--j];
    places[j] = swapped;
  }
}

const Init *SemaConst_replacedLeafLeft(
    const GrowableBuffer *updates,
    const UintptrVoidTable *wanted) {
  Places ps;
  GrowableBuffer_init(&ps.work, 16 * sizeof(Place));
  GrowableBuffer_init(&ps.layers, 16 * sizeof(const Init *));
  ps.wanted = wanted;
  // The lists looked at of which all is left.
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  const Init *found = NULL;
  for (size_t u = 0; u < updates->used && !found; u += sizeof(const Init *)) {
    const Init *update;
    memcpy(&update, updates->data + u, sizeof(update));
    ps.layers.used = 0;
    Place p = {0, 0, false, NULL};
    addNode(&ps, &p, update->u.update.updater, true);
    addNode(&ps, &p, update->u.update.base, false);
    pushPlace(&ps, &p);
    while (ps.work.used && !found) {
      ps.work.used -= sizeof(p);
      memcpy(&p, ps.work.data + ps.work.used, sizeof(p));
      if (p.layerCount || !isLeaf(p.rest)) {
        if (p.layerCount || !wasSeen(&seen, p.rest))
          pushParts(&ps, &p);
      } else {
        found = p.rest;
      }
    }
  }
  GrowableBuffer_done(&ps.work);
  GrowableBuffer_done(&ps.layers);
  UintptrVoidTable_done(&seen);
  return found;
}
