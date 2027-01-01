/// \file DiagRecorder.c
/// The recorder of diagnostics (see DiagRecorder.h): a SourceMgr observer while a record is
/// open, the entries of the open records on one stack, a closed record copied into the arena.

#include "DiagRecorder.h"

#include "UintptrVoidTable.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// One entry of a record: a diagnostic, an item, or a replay of another record.
typedef struct DiagRecordEntry {
  /// The diagnostic, a deep copy in the arena; NULL for the others.
  const DiagnosticInfo *info;
  /// The item (see DiagRecorder_addItem()); NULL for the others.
  const void *item;
  /// Its kind.
  DiagItemKind kind;
  /// For a replay, the record replayed.
  const DiagRecord *sub;
  /// For a replay, how many times.
  uint64_t times;
} DiagRecordEntry;

struct DiagRecord {
  /// The number of entries.
  size_t count;
  /// Whether there is a diagnostic in it, or in a record replayed in it.
  bool hasInfos;
  /// The kinds of the items in it, or in a record replayed in it: a bit for each DiagItemKind.
  unsigned itemKinds;
  /// The entries, in order.
  DiagRecordEntry entries[];
};

/// \param r The recorder.
/// \param text A string.
/// \return a copy of \p text in the arena.
static const char *copyText(DiagRecorder *r, const char *text) {
  size_t n = strlen(text) + 1;
  char *copy = BumpAlloc_alloc(r->alloc_, n);
  memcpy(copy, text, n);
  return copy;
}

/// \param r The recorder.
/// \param info A diagnostic.
/// \return a deep copy of \p info in the arena: its messages and its notes (which have few or
///   none of their own: the recursion is as deep as the reporter nests notes).
static const DiagnosticInfo *copyInfo(DiagRecorder *r, const DiagnosticInfo *info) {
  DiagnosticInfo *copy = BumpAlloc_alloc(r->alloc_, sizeof(DiagnosticInfo));
  *copy = *info;
  copy->message = copyText(r, info->message);
  for (unsigned i = 0; i < info->secondaryCount; ++i)
    copy->secondaryLocs[i].message = copyText(r, info->secondaryLocs[i].message);
  for (unsigned i = 0; i < info->noteCount; ++i)
    copy->notes[i] = copyInfo(r, info->notes[i]);
  return copy;
}

/// Append an entry to the innermost open record.
///
/// \param r The recorder.
/// \param entry The entry.
static void append(DiagRecorder *r, DiagRecordEntry entry) {
  GrowableBuffer_append(&r->entries_, &entry, sizeof(entry));
}

/// The observer of the SourceMgr while a record is open.
///
/// \param info The diagnostic.
/// \param context The recorder.
static void observe(const DiagnosticInfo *info, void *context) {
  DiagRecorder *r = context;
  if (!r->replaying_)
    append(r, (DiagRecordEntry){copyInfo(r, info), NULL, DIAG_ITEM_WARNING, NULL, 0});
  if (r->prevObserver_)
    r->prevObserver_(info, r->prevContext_);
}

void DiagRecorder_init(DiagRecorder *r, SourceMgr *sm) {
  r->sm_ = sm;
  r->alloc_ = NULL;
  GrowableBuffer_init(&r->entries_, 16 * sizeof(DiagRecordEntry));
  GrowableBuffer_init(&r->starts_, 16 * sizeof(size_t));
  r->replaying_ = false;
  r->prevObserver_ = NULL;
  r->prevContext_ = NULL;
}

void DiagRecorder_done(DiagRecorder *r) {
  assert(!r->starts_.used && "a record is still open");
  GrowableBuffer_done(&r->entries_);
  GrowableBuffer_done(&r->starts_);
}

void DiagRecorder_begin(DiagRecorder *r, BumpAlloc *alloc) {
  assert((!r->starts_.used || alloc == r->alloc_) && "nested records are in one arena");
  if (!r->starts_.used) {
    r->alloc_ = alloc;
    r->prevObserver_ = SourceMgr_getDiagnosticObserver(r->sm_, &r->prevContext_);
    SourceMgr_setDiagnosticObserver(r->sm_, observe, r);
  }
  size_t start = r->entries_.used;
  GrowableBuffer_append(&r->starts_, &start, sizeof(start));
}

void DiagRecorder_addItem(DiagRecorder *r, DiagItemKind kind, const void *item) {
  assert(item && "an item");
  if (r->starts_.used)
    append(r, (DiagRecordEntry){NULL, item, kind, NULL, 0});
}

const DiagRecord *DiagRecorder_end(DiagRecorder *r) {
  assert(r->starts_.used && "no record is open");
  r->starts_.used -= sizeof(size_t);
  size_t start;
  memcpy(&start, r->starts_.data + r->starts_.used, sizeof(start));
  size_t count = (r->entries_.used - start) / sizeof(DiagRecordEntry);
  DiagRecord *record = NULL;
  if (count) {
    record = BumpAlloc_alloc(r->alloc_, sizeof(DiagRecord) + count * sizeof(DiagRecordEntry));
    record->count = count;
    memcpy(record->entries, r->entries_.data + start, count * sizeof(DiagRecordEntry));
    record->hasInfos = false;
    record->itemKinds = 0;
    for (size_t i = 0; i < count; ++i) {
      const DiagRecordEntry *e = &record->entries[i];
      record->hasInfos = record->hasInfos || e->info || (e->sub && e->sub->hasInfos);
      record->itemKinds |= e->item ? 1u << e->kind : e->sub ? e->sub->itemKinds : 0;
    }
  }
  r->entries_.used = start;
  if (!r->starts_.used) {
    SourceMgr_setDiagnosticObserver(r->sm_, r->prevObserver_, r->prevContext_);
    r->alloc_ = NULL;
  } else if (record) {
    append(r, (DiagRecordEntry){NULL, NULL, DIAG_ITEM_WARNING, record, 1});
  }
  return record;
}

bool DiagRecord_hasItems(const DiagRecord *record, DiagItemKind kind) {
  return record->itemKinds >> kind & 1;
}

/// Go through a record \p times times over, in order, for its diagnostics, which are reported, or
/// for its items of a kind; the records replayed in it that have none are passed over. It stops
/// early when the SourceMgr is silenced.
///
/// \param r The recorder.
/// \param record The record.
/// \param kind The kind of the items.
/// \param times How many times.
/// \param once Whether each record in it is gone through once, however often and wherever it was
///   replayed.
/// \param handler Called with each item; NULL to report the diagnostics.
/// \param context Its context.
static void walk(
    DiagRecorder *r,
    const DiagRecord *record,
    DiagItemKind kind,
    uint64_t times,
    bool once,
    DiagItemHandler handler,
    void *context) {
  if (!times || !(handler ? DiagRecord_hasItems(record, kind) : record->hasInfos))
    return;
  // Off the machine stack: each frame a record, the next of its entries, the passes left.
  typedef struct Frame {
    const DiagRecord *record;
    size_t next;
    uint64_t left;
  } Frame;
  GrowableBuffer frames;
  GrowableBuffer_init(&frames, 8 * sizeof(Frame));
  Frame top = {record, 0, times};
  GrowableBuffer_append(&frames, &top, sizeof(top));
  // The records gone through, if once: each may hold the same ones, so that the ways to one double
  // with each level.
  UintptrVoidTable seen;
  UintptrVoidTable_init(&seen);
  while (frames.used && !SourceMgr_isSilenced(r->sm_)) {
    Frame *f = (Frame *)(void *)(frames.data + frames.used - sizeof(Frame));
    if (f->next == f->record->count) {
      f->next = 0;
      if (--f->left == 0)
        frames.used -= sizeof(Frame);
      continue;
    }
    const DiagRecordEntry *e = &f->record->entries[f->next++];
    if (e->info) {
      if (!handler)
        SourceMgr_reportDiagnostic(r->sm_, e->info);
    } else if (e->item) {
      if (handler && e->kind == kind)
        handler(e->item, context);
    } else if (handler ? DiagRecord_hasItems(e->sub, kind) : e->sub->hasInfos) {
      bool isNew = true;
      if (once)
        UintptrVoidTable_insertKey(&seen, (uintptr_t)e->sub, &isNew);
      if (!isNew)
        continue;
      Frame sub = {e->sub, 0, once ? 1 : e->times};
      GrowableBuffer_append(&frames, &sub, sizeof(sub));
    }
  }
  UintptrVoidTable_done(&seen);
  GrowableBuffer_done(&frames);
}

void DiagRecorder_replay(DiagRecorder *r, const DiagRecord *record, uint64_t times) {
  if (!record || !times)
    return;
  if (r->starts_.used)
    append(r, (DiagRecordEntry){NULL, NULL, DIAG_ITEM_WARNING, record, times});
  bool replaying = r->replaying_;
  r->replaying_ = true;
  // What was reported in a header of the system is reported again.
  bool wasReported = SourceMgr_setSystemHeaderWarnings(r->sm_, true);
  walk(r, record, DIAG_ITEM_WARNING, times, false, NULL, NULL);
  SourceMgr_setSystemHeaderWarnings(r->sm_, wasReported);
  r->replaying_ = replaying;
}

void DiagRecorder_replayItems(
    DiagRecorder *r,
    const DiagRecord *record,
    DiagItemKind kind,
    uint64_t times,
    DiagItemHandler handler,
    void *context) {
  walk(r, record, kind, times, false, handler, context);
}

void DiagRecorder_visitItems(
    DiagRecorder *r,
    const DiagRecord *record,
    DiagItemKind kind,
    DiagItemHandler handler,
    void *context) {
  walk(r, record, kind, 1, true, handler, context);
}
