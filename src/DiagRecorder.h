#ifndef DIAG_RECORDER_H
#define DIAG_RECORDER_H

/// \file DiagRecorder.h
/// Records the diagnostics reported to a SourceMgr while it is told to, and reports them again
/// any number of times: what the check of one element of a GNU range reports, Clang reports for
/// each of the elements that come out the same, and sema checks one of them and replays the rest.
///
/// Records nest: what an inner record holds is part of the record around it, and a replay while
/// a record is open is recorded as a reference to the replayed record and its count, not as a
/// copy, so that a record is as large as what was reported in it directly. The records and the
/// copies of the diagnostics live in the arena given to DiagRecorder_begin().
///
/// What was not reported but waits to be (see Sema_warnWhenRun()) is recorded as an item, which
/// only its owner can read (DiagRecorder_addItem()): a replay leaves the items out, and gives them
/// to whoever asks for them later (DiagRecorder_replayItems()), those of one owner at a time.

#include "BumpAlloc.h"
#include "GrowableBuffer.h"
#include "SourceMgr.h"

#include <stdint.h>

/// A sequence of recorded diagnostics (see DiagRecorder_end()).
typedef struct DiagRecord DiagRecord;

/// Whose an item of a record is.
typedef enum DiagItemKind {
  /// A warning about what a function does when it runs (SemaWaiting.c).
  DIAG_ITEM_WARNING,
  /// The use of a deprecated or unavailable declaration that waits for the declaration it is in
  /// (SemaAvailability.c).
  DIAG_ITEM_USE,
  /// The use of a declaration, or a warning, that is there again if the operand it is in is built
  /// again (SemaWaiting.c).
  DIAG_ITEM_AGAIN,
} DiagItemKind;

/// What an item of a record is given to (see DiagRecorder_replayItems()).
///
/// \param item The item.
/// \param context The context given with the function.
typedef void (*DiagItemHandler)(const void *item, void *context);

/// The recorder of a SourceMgr. All fields are private.
typedef struct DiagRecorder {
  /// Where the diagnostics are reported.
  SourceMgr *sm_;
  /// Where the open records live, once closed too; NULL if none is open.
  BumpAlloc *alloc_;
  /// The entries of the open records, the innermost last (DiagRecordEntry).
  GrowableBuffer entries_;
  /// Where the entries of each open record start in \c entries_ (size_t), the innermost last.
  GrowableBuffer starts_;
  /// Whether a replay is reporting: what it reports is not recorded again.
  bool replaying_;
  /// The observer of \c sm_ before the outermost open record, called after this one's.
  DiagnosticObserver prevObserver_;
  /// Its context.
  void *prevContext_;
} DiagRecorder;

/// Initialize a recorder with no open record.
///
/// \param r The recorder.
/// \param sm The SourceMgr whose diagnostics it records.
void DiagRecorder_init(DiagRecorder *r, SourceMgr *sm);

/// Free a recorder, which must have no open record. The records stay valid while their arena
/// does.
///
/// \param r The recorder.
void DiagRecorder_done(DiagRecorder *r);

/// Open a record, inside the open ones: from now until the matching DiagRecorder_end(), each
/// diagnostic reported to the SourceMgr (as its DiagnosticObserver sees it: not the notes
/// attached to another, which come with it) is recorded, deep copied.
///
/// \param r The recorder.
/// \param alloc The arena of the record; that of the open record around it, if there is one, which
///   refers to it.
void DiagRecorder_begin(DiagRecorder *r, BumpAlloc *alloc);

/// \param r The recorder.
/// \return whether a record is open.
static inline bool DiagRecorder_isOpen(const DiagRecorder *r) {
  return r->starts_.used != 0;
}

/// Record \p item in the innermost open record, after what was recorded in it before; nothing if
/// no record is open.
///
/// \param r The recorder.
/// \param kind Whose it is.
/// \param item What it means is its owner's affair (must not be NULL). It must stay valid as long
///   as the record is used.
void DiagRecorder_addItem(DiagRecorder *r, DiagItemKind kind, const void *item);

/// Close the innermost open record; the one around it, if any, records it as part of itself.
///
/// \param r The recorder.
/// \return the record, or NULL if nothing was reported in it and no item added.
const DiagRecord *DiagRecorder_end(DiagRecorder *r);

/// \param record A record.
/// \param kind A kind of items.
/// \return whether there is an item of the kind in it, or in a record replayed in it.
bool DiagRecord_hasItems(const DiagRecord *record, DiagItemKind kind);

/// Report the diagnostics of a record again, but not its items, in order, \p times times over
/// (stopping early when the SourceMgr is silenced after a fatal error). The innermost open record,
/// if any, records the replay, items included, and must be in the arena of \p record.
///
/// \param r The recorder.
/// \param record The record, or NULL (nothing to report).
/// \param times How many times.
void DiagRecorder_replay(DiagRecorder *r, const DiagRecord *record, uint64_t times);

/// Give the items of a kind in a record to \p handler, in order, \p times times over (stopping
/// early when the SourceMgr is silenced after a fatal error).
///
/// \param r The recorder.
/// \param record The record (must not be NULL).
/// \param kind The kind of the items.
/// \param times How many times.
/// \param handler Called with each item; what it records goes to the innermost open
///   record, never to this one.
/// \param context Its context.
void DiagRecorder_replayItems(
    DiagRecorder *r,
    const DiagRecord *record,
    DiagItemKind kind,
    uint64_t times,
    DiagItemHandler handler,
    void *context);

/// Give each item of a kind in a record to \p handler once, in order, however many times over and
/// at how many places the record holds it (stopping early when the SourceMgr is silenced after a
/// fatal error).
///
/// \param r The recorder.
/// \param record The record (must not be NULL).
/// \param kind The kind of the items.
/// \param handler Called with each item; what it records goes to the innermost open
///   record, never to this one.
/// \param context Its context.
void DiagRecorder_visitItems(
    DiagRecorder *r,
    const DiagRecord *record,
    DiagItemKind kind,
    DiagItemHandler handler,
    void *context);

#endif // DIAG_RECORDER_H
