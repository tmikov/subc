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
/// copies of the diagnostics live in the arena given to DiagRecorder_init().

#include "BumpAlloc.h"
#include "GrowableBuffer.h"
#include "SourceMgr.h"

#include <stdint.h>

/// A sequence of recorded diagnostics (see DiagRecorder_end()).
typedef struct DiagRecord DiagRecord;

/// The recorder of a SourceMgr. All fields are private.
typedef struct DiagRecorder {
  /// Where the diagnostics are reported.
  SourceMgr *sm_;
  /// Where the records live.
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
/// \param alloc The arena of the records; it must outlive them.
void DiagRecorder_init(DiagRecorder *r, SourceMgr *sm, BumpAlloc *alloc);

/// Free a recorder, which must have no open record. The records stay valid while the arena
/// does.
///
/// \param r The recorder.
void DiagRecorder_done(DiagRecorder *r);

/// Open a record, inside the open ones: from now until the matching DiagRecorder_end(), each
/// diagnostic reported to the SourceMgr (as its DiagnosticObserver sees it: not the notes
/// attached to another, which come with it) is recorded, deep copied.
///
/// \param r The recorder.
void DiagRecorder_begin(DiagRecorder *r);

/// Close the innermost open record; the one around it, if any, records it as part of itself.
///
/// \param r The recorder.
/// \return the record, or NULL if nothing was reported in it.
const DiagRecord *DiagRecorder_end(DiagRecorder *r);

/// Report the diagnostics of a record again, in order, \p times times over (stopping early when
/// the SourceMgr is silenced after a fatal error). The innermost open record, if any, records
/// the replay.
///
/// \param r The recorder.
/// \param record The record, or NULL (nothing to report).
/// \param times How many times.
void DiagRecorder_replay(DiagRecorder *r, const DiagRecord *record, uint64_t times);

#endif // DIAG_RECORDER_H
