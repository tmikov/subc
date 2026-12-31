/// \file Init.c
/// The initializers as written (their locations) and the nodes of the typed initializer tree.
/// InitList_print() is ExprPrint.c's, which prints the expressions in them.

#include "Init.h"

#include "Expr.h"
#include "GrowableBuffer.h"

#include <stdlib.h>
#include <string.h>

SMLoc InitItem_valueStart(const InitItem *item) {
  return item->list ? item->list->lbrace : item->expr->range.start;
}

SMLoc InitItem_start(const InitItem *item) {
  return item->desigCount ? InitDesig_start(&item->desigs[0]) : InitItem_valueStart(item);
}

SMRange InitItem_valueRange(const InitItem *item) {
  if (item->list) {
    SMRange r = {item->list->lbrace, item->list->rbrace};
    return r;
  }
  return item->expr->range;
}

Init *Init_create(BumpAlloc *alloc, InitKind kind, QualType type, SMRange range) {
  Init *init = BumpAlloc_alloc(alloc, sizeof(Init));
  memset(init, 0, sizeof(Init));
  init->kind = kind;
  init->type = type;
  init->range = range;
  if (kind == INIT_LIST)
    init->u.list.unionMember = SIZE_MAX;
  return init;
}

/// \param first The first element of a run.
/// \param last Its last element.
/// \return the number of holders it counts as (see Init::refs): two for more than one element.
static unsigned weight(uint64_t first, uint64_t last) {
  return first == last ? 1u : 2u;
}

/// \param init A node, or NULL.
/// \param w The number of holders it gains.
static void retainBy(Init *init, unsigned w) {
  if (init)
    init->refs += w;
}

/// \param init A node, or NULL.
/// \param w The number of holders it loses.
static void releaseBy(Init *init, unsigned w) {
  for (; w; --w)
    Init_release(init);
}

/// \param count A number of elements.
/// \param size The size of an element.
/// \return the room \p count elements take, or SIZE_MAX if it does not fit a size_t.
static size_t bytesFor(uint64_t count, size_t size) {
  return count > SIZE_MAX / size ? SIZE_MAX : (size_t)count * size;
}

void Init_reserve(Init *init, BumpAlloc *alloc, uint64_t count) {
  if (count <= init->u.list.count)
    return;
  if (count > init->u.list.capacity) {
    uint64_t capacity = init->u.list.capacity ? init->u.list.capacity * 2 : 4;
    if (capacity < count)
      capacity = count;
    Init **slots = BumpAlloc_alloc(alloc, bytesFor(capacity, sizeof(Init *)));
    if (init->u.list.count)
      memcpy(slots, init->u.list.slots, (size_t)init->u.list.count * sizeof(Init *));
    init->u.list.slots = slots;
    init->u.list.capacity = capacity;
  }
  memset(
      init->u.list.slots + init->u.list.count,
      0,
      (size_t)(count - init->u.list.count) * sizeof(Init *));
  init->u.list.count = count;
}

// ---------------------------------------------------------------------------------------------
// The runs of a sparse list: a skip list, iterative, in the arena of the list.

/// \param alloc The arena of the list.
/// \param height The number of levels.
/// \param first The first element.
/// \param last The last element.
/// \param init The node.
/// \return a new run, linked nowhere.
static InitRun *
newRun(BumpAlloc *alloc, unsigned height, uint64_t first, uint64_t last, Init *init) {
  InitRun *r = BumpAlloc_alloc(alloc, sizeof(InitRun) + height * sizeof(InitRun *));
  r->first = first;
  r->last = last;
  r->init = init;
  r->height = height;
  memset(r->next, 0, height * sizeof(InitRun *));
  return r;
}

/// \param init A sparse list.
/// \return the height of a new run: 1, then each level more with probability 1/2.
static unsigned randomHeight(Init *init) {
  uint64_t x = init->u.list.seed;
  x ^= x >> 12;
  x ^= x << 25;
  x ^= x >> 27;
  init->u.list.seed = x;
  uint64_t bits = x * UINT64_C(0x2545F4914F6CDD1D);
  unsigned h = 1;
  while (h < INIT_RUN_LEVELS && (bits & 1)) {
    ++h;
    bits >>= 1;
  }
  return h;
}

/// Make a list sparse and empty, its dense fields cleared.
///
/// \param init A list.
/// \param alloc The arena of the list.
static void startSparse(Init *init, BumpAlloc *alloc) {
  init->sparse = true;
  init->u.list.slots = NULL;
  init->u.list.count = init->u.list.capacity = init->u.list.filled = 0;
  init->u.list.head = newRun(alloc, INIT_RUN_LEVELS, 0, 0, NULL);
  init->u.list.alloc = alloc;
  init->u.list.runCount = 0;
  init->u.list.lastIndex = 0;
  init->u.list.seed = UINT64_C(0x9E3779B97F4A7C15);
  init->u.list.entries = NULL;
  init->u.list.entryCapacity = 0;
  init->u.list.entriesValid = false;
}

/// \param init A sparse list.
/// \param i An element.
/// \param before Receives, at each level, the last run whose first element is below \p i (the
///   head if none).
static void findBefore(const Init *init, uint64_t i, InitRun **before) {
  InitRun *x = init->u.list.head;
  for (unsigned l = INIT_RUN_LEVELS; l-- > 0;) {
    while (x->next[l] && x->next[l]->first < i)
      x = x->next[l];
    before[l] = x;
  }
}

/// \param init A sparse list.
/// \param i An element.
/// \param after Receives the first run past \p i (may be NULL).
/// \return the run that holds \p i, NULL if none does.
static InitRun *runAt(const Init *init, uint64_t i, InitRun **after) {
  InitRun *head = init->u.list.head, *x = head;
  for (unsigned l = INIT_RUN_LEVELS; l-- > 0;) {
    while (x->next[l] && x->next[l]->first <= i)
      x = x->next[l];
  }
  bool holds = x != head && i <= x->last;
  if (after)
    *after = holds ? x->next[0] : (x == head ? head->next[0] : x->next[0]);
  return holds ? x : NULL;
}

/// Link a new run after the runs \p before gives at each level (its node's holders not counted).
///
/// \param init A sparse list.
/// \param alloc The arena of the list.
/// \param before At each level, the run to link it after; updated to it where it is linked.
/// \param first The first element.
/// \param last The last element.
/// \param value The node.
static void linkRun(
    Init *init,
    BumpAlloc *alloc,
    InitRun **before,
    uint64_t first,
    uint64_t last,
    Init *value) {
  unsigned h = randomHeight(init);
  InitRun *r = newRun(alloc, h, first, last, value);
  for (unsigned l = 0; l < h; ++l) {
    r->next[l] = before[l]->next[l];
    before[l]->next[l] = r;
    before[l] = r;
  }
  ++init->u.list.runCount;
  if (last > init->u.list.lastIndex)
    init->u.list.lastIndex = last;
}

/// Split the run that holds \p k and starts before it, if any, so that a run starts at \p k.
///
/// \param init A sparse list.
/// \param alloc The arena of the list.
/// \param k An element above 0.
static void splitAt(Init *init, BumpAlloc *alloc, uint64_t k) {
  InitRun *before[INIT_RUN_LEVELS];
  findBefore(init, k, before);
  InitRun *x = before[0];
  if (x == init->u.list.head || x->last < k)
    return;
  uint64_t last = x->last;
  unsigned w = weight(x->first, last);
  x->last = k - 1;
  retainBy(x->init, weight(x->first, k - 1) + weight(k, last) - w);
  linkRun(init, alloc, before, k, last, x->init);
}

/// Set elements \p first to \p last of a sparse list to \p value: the runs they overlap are
/// split, those inside them removed.
static void setSparseRun(Init *init, BumpAlloc *alloc, uint64_t first, uint64_t last, Init *value) {
  if (first)
    splitAt(init, alloc, first);
  if (last != UINT64_MAX)
    splitAt(init, alloc, last + 1);
  InitRun *before[INIT_RUN_LEVELS];
  findBefore(init, first, before);
  // The new value gains its holders before the old ones lose theirs (it may be one of them).
  retainBy(value, weight(first, last));
  for (InitRun *x = before[0]->next[0]; x && x->first <= last; x = before[0]->next[0]) {
    for (unsigned l = 0; l < x->height; ++l) {
      if (before[l]->next[l] == x)
        before[l]->next[l] = x->next[l];
    }
    --init->u.list.runCount;
    releaseBy(x->init, weight(x->first, x->last));
  }
  if (value)
    linkRun(init, alloc, before, first, last, value);
  init->u.list.entriesValid = false;
}

void Init_makeEntries(Init *init) {
  uint64_t n = init->u.list.runCount;
  if (n > init->u.list.entryCapacity) {
    init->u.list.entries = BumpAlloc_alloc(init->u.list.alloc, bytesFor(n, sizeof(InitEntry)));
    init->u.list.entryCapacity = n;
  }
  uint64_t k = 0;
  for (InitRun *x = init->u.list.head->next[0]; x; x = x->next[0]) {
    InitEntry e = {x->first, x->last, x->init};
    init->u.list.entries[k++] = e;
  }
  init->u.list.entriesValid = true;
}

Init *Init_slot(const Init *init, uint64_t i) {
  if (!init->sparse)
    return i < init->u.list.count ? init->u.list.slots[i] : NULL;
  InitRun *x = runAt(init, i, NULL);
  return x ? x->init : NULL;
}

Init *Init_stretch(const Init *init, uint64_t i, uint64_t *last) {
  if (!init->sparse) {
    *last = i;
    return Init_slot(init, i);
  }
  InitRun *after;
  InitRun *x = runAt(init, i, &after);
  if (x) {
    *last = x->last;
    return x->init;
  }
  *last = after ? after->first - 1 : UINT64_MAX;
  return NULL;
}

/// Turn a dense list into a sparse one, each slot set a run of one element.
///
/// \param init A dense list.
/// \param alloc The arena of the list.
static void makeSparse(Init *init, BumpAlloc *alloc) {
  Init **slots = init->u.list.slots;
  uint64_t count = init->u.list.count;
  startSparse(init, alloc);
  InitRun *tail[INIT_RUN_LEVELS];
  for (unsigned l = 0; l < INIT_RUN_LEVELS; ++l)
    tail[l] = init->u.list.head;
  for (uint64_t i = 0; i < count; ++i) {
    if (slots[i])
      linkRun(init, alloc, tail, i, i, slots[i]);
  }
}

/// Turn a sparse list back into a dense one, each run its slots.
///
/// \param init A sparse list without a long run.
/// \param alloc The arena of the list.
static void makeDense(Init *init, BumpAlloc *alloc) {
  InitRun *x = init->u.list.head->next[0];
  init->sparse = false;
  init->u.list.head = NULL;
  init->u.list.runCount = 0;
  init->u.list.entries = NULL;
  init->u.list.entryCapacity = 0;
  init->u.list.entriesValid = false;
  init->u.list.slots = NULL;
  init->u.list.count = init->u.list.capacity = init->u.list.filled = 0;
  for (; x; x = x->next[0]) {
    Init_reserve(init, alloc, x->last + 1);
    for (uint64_t i = x->first;; ++i) {
      init->u.list.slots[i] = x->init;
      ++init->u.list.filled;
      if (i == x->last)
        break;
    }
    retainBy(x->init, (unsigned)(x->last - x->first + 1) - weight(x->first, x->last));
  }
}

/// \param init A dense list.
/// \param i A slot past those allocated.
/// \return whether making room for \p i would hold far more slots than elements set.
static bool tooSparse(const Init *init, uint64_t i) {
  TypeKind k = QualType_kind(init->type);
  if (k == TY_STRUCT || k == TY_UNION)
    return false;
  uint64_t filled = init->u.list.filled;
  uint64_t limit =
      filled > (UINT64_MAX - INIT_SPARSE_SLACK) / 4 ? UINT64_MAX : 4 * filled + INIT_SPARSE_SLACK;
  return i >= limit;
}

void Init_prepareRange(Init *init, BumpAlloc *alloc, uint64_t first, uint64_t last) {
  if (!init->sparse && last - first >= INIT_RUN_EXPAND) {
    makeSparse(init, alloc);
    init->u.list.longRun = true;
  }
}

void Init_setRun(Init *init, BumpAlloc *alloc, uint64_t first, uint64_t last, Init *value) {
  Init_prepareRange(init, alloc, first, last);
  if (!init->sparse && last >= init->u.list.count && tooSparse(init, last))
    makeSparse(init, alloc);
  if (!init->sparse) {
    Init_reserve(init, alloc, last + 1);
    for (uint64_t i = first;; ++i) {
      Init *old = init->u.list.slots[i];
      if (old != value) {
        Init_retain(value);
        init->u.list.slots[i] = value;
        if (value && !old)
          ++init->u.list.filled;
        else if (old && !value)
          --init->u.list.filled;
        Init_release(old);
      }
      if (i == last)
        break;
    }
    return;
  }
  uint64_t runs = init->u.list.runCount;
  setSparseRun(init, alloc, first, last, value);
  // Once its runs fill their span well, the list is dense again (half the slack the other way,
  // so that it does not go back and forth; and only as runs are added, so that going dense
  // costs as much as the runs added since it went sparse).
  if (!init->u.list.longRun && init->u.list.runCount > runs) {
    uint64_t span = init->u.list.lastIndex;
    uint64_t n = init->u.list.runCount;
    if (n <= (UINT64_MAX - INIT_SPARSE_SLACK) / 2 && span < 2 * n + INIT_SPARSE_SLACK / 2)
      makeDense(init, alloc);
  }
}

void Init_setSlot(Init *init, BumpAlloc *alloc, uint64_t i, Init *value) {
  Init_setRun(init, alloc, i, i, value);
}

void Init_release(Init *init) {
  // Off the machine stack: a tree let go of may be deep. The nodes held are not taken from
  // Tree_childAt() (Tree.h): the base that is there for the diagnostics is one of them, a run holds
  // its node twice, and the entries of a list that changes are not made for it.
  GrowableBuffer work;
  GrowableBuffer_init(&work, 8 * sizeof(Init *));
  if (init)
    GrowableBuffer_append(&work, &init, sizeof(init));
  while (work.used) {
    work.used -= sizeof(Init *);
    Init *n;
    memcpy(&n, work.data + work.used, sizeof(n));
    if (!n->refs || --n->refs)
      continue;
    if (n->kind == INIT_UPDATE) {
      GrowableBuffer_append(&work, &n->u.update.base, sizeof(Init *));
      GrowableBuffer_append(&work, &n->u.update.updater, sizeof(Init *));
    } else if (n->kind == INIT_ATOMIC) {
      GrowableBuffer_append(&work, &n->u.atomic.value, sizeof(Init *));
      continue;
    }
    if (n->kind != INIT_LIST)
      continue;
    if (n->u.list.overridden)
      GrowableBuffer_append(&work, &n->u.list.overridden, sizeof(Init *));
    if (n->sparse) {
      for (InitRun *x = n->u.list.head->next[0]; x; x = x->next[0]) {
        for (unsigned w = weight(x->first, x->last); w; --w)
          GrowableBuffer_append(&work, &x->init, sizeof(Init *));
      }
    } else {
      for (uint64_t k = 0; k < n->u.list.count; ++k) {
        if (n->u.list.slots[k])
          GrowableBuffer_append(&work, &n->u.list.slots[k], sizeof(Init *));
      }
    }
  }
  GrowableBuffer_done(&work);
}

Init *Init_copy(const Init *init, BumpAlloc *alloc) {
  Init *copy = BumpAlloc_alloc(alloc, sizeof(Init));
  *copy = *init;
  copy->refs = 0;
  if (init->kind == INIT_UPDATE) {
    Init_retain(init->u.update.base);
    Init_retain(init->u.update.updater);
    return copy;
  }
  if (init->kind == INIT_ATOMIC) {
    Init_retain(init->u.atomic.value);
    return copy;
  }
  Init_retain(init->u.list.overridden);
  if (init->sparse) {
    startSparse(copy, alloc);
    copy->u.list.longRun = init->u.list.longRun;
    InitRun *tail[INIT_RUN_LEVELS];
    for (unsigned l = 0; l < INIT_RUN_LEVELS; ++l)
      tail[l] = copy->u.list.head;
    for (InitRun *x = init->u.list.head->next[0]; x; x = x->next[0]) {
      retainBy(x->init, weight(x->first, x->last));
      linkRun(copy, alloc, tail, x->first, x->last, x->init);
    }
    return copy;
  }
  copy->u.list.slots = NULL;
  copy->u.list.count = copy->u.list.capacity = 0;
  Init_reserve(copy, alloc, init->u.list.count);
  for (uint64_t i = 0; i < init->u.list.count; ++i)
    copy->u.list.slots[i] = Init_retain(init->u.list.slots[i]);
  return copy;
}
