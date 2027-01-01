/// \file test_diag_recorder.c
/// Unit tests for DiagRecorder: what a record holds (deep copies, notes with their diagnostic,
/// not what the filter drops, a promoted warning as an error), the replay (in order, the given
/// number of times, stopping once the SourceMgr is silenced), nested records and replays
/// recorded by reference, the arena of each record, the items (in order, through nested records and
/// replays, never reported), and the observer of the SourceMgr kept and restored.

#include "DiagRecorder.h"
#include "SourceMgr.h"
#include "StringBuffer.h"

#include "TestSourceMgr.h"
#include "test_common.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/// A recorder over a TestSourceMgr with a test buffer.
typedef struct Fixture {
  TestSourceMgr tsm;
  BumpAlloc alloc;
  DiagRecorder r;
  /// A location in the buffer.
  SMLoc loc;
} Fixture;

static void initFixture(Fixture *f) {
  TestSourceMgr_init(&f->tsm);
  TestSourceMgr_setSource(&f->tsm, "x\n", NULL);
  f->loc = BufferZ_getStart(&f->tsm.testBuffer->buffer);
  BumpAlloc_init(&f->alloc, 4096, 65536, 4096);
  DiagRecorder_init(&f->r, &f->tsm.sm);
}

static void doneFixture(Fixture *f) {
  DiagRecorder_done(&f->r);
  BumpAlloc_done(&f->alloc);
  TestSourceMgr_done(&f->tsm);
}

/// Check the captured diagnostics: their messages, separated by " / ", each preceded by "E "
/// for an error, "W " for a warning, "N " for a note, "F " for a fatal error.
static void expectDiags(Fixture *f, const char *expected, const char *what) {
  static const char kKinds[] = {'E', 'W', 'N', 'F'};
  StringBuffer out;
  StringBuffer_init(&out);
  for (unsigned i = 0; i < TestSourceMgr_getDiagnosticCount(&f->tsm); ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, i);
    StringBuffer_appendSprintf(&out, "%s%c %s", i ? " / " : "", kKinds[d->kind], d->message);
  }
  if (strcmp(out.data, expected) != 0) {
    printf("  %s\n  expected: '%s'\n  actual:   '%s'\n", what, expected, out.data);
    TEST_FAIL("unexpected diagnostics");
  }
  StringBuffer_done(&out);
}

/// A record holds deep copies: a warning with a note attached, then an error; replayed three
/// times, in order, each note after its warning, its text kept after the reporter's buffer
/// changed.
static void test_record_and_replay(void) {
  Fixture f;
  initFixture(&f);
  DiagRecorder_begin(&f.r, &f.alloc);
  char text[8];
  strcpy(text, "w1");
  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "n1", .primaryLoc = f.loc};
  DiagnosticInfo warn = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_EXCESS_INITIALIZERS,
      .message = text,
      .primaryLoc = f.loc};
  DiagnosticInfo_addNote(&warn, &note);
  SourceMgr_reportDiagnostic(&f.tsm.sm, &warn);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "e%d", 1);
  const DiagRecord *rec = DiagRecorder_end(&f.r);
  strcpy(text, "XX");
  TEST_ASSERT(rec != NULL, "something was recorded");
  expectDiags(&f, "W w1 / N n1 / E e1", "reported once while recorded");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  DiagRecorder_replay(&f.r, rec, 3);
  expectDiags(
      &f,
      "W w1 / N n1 / E e1 / W w1 / N n1 / E e1 / W w1 / N n1 / E e1",
      "three times, the note with its warning");
  TEST_ASSERT_INT_EQ(4u, SourceMgr_getErrorCount(&f.tsm.sm), "replays count");
  doneFixture(&f);
}

/// Nothing reported, or only what the filter drops, is no record; replaying none is nothing. A
/// warning promoted to an error is recorded as an error.
static void test_filtered(void) {
  Fixture f;
  initFixture(&f);
  DiagRecorder_begin(&f.r, &f.alloc);
  TEST_ASSERT(DiagRecorder_end(&f.r) == NULL, "an empty record");
  SourceMgr_setWarningState(&f.tsm.sm, WARN_EXCESS_INITIALIZERS, WARN_STATE_DISABLED);
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportWarning(&f.tsm.sm, f.loc, WARN_EXCESS_INITIALIZERS, "dropped");
  TEST_ASSERT(DiagRecorder_end(&f.r) == NULL, "a dropped warning is not recorded");
  DiagRecorder_replay(&f.r, NULL, 5);
  expectDiags(&f, "", "nothing");
  SourceMgr_setWarningState(&f.tsm.sm, WARN_EXCESS_INITIALIZERS, WARN_STATE_ERROR);
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportWarning(&f.tsm.sm, f.loc, WARN_EXCESS_INITIALIZERS, "promoted");
  const DiagRecord *rec = DiagRecorder_end(&f.r);
  // The state changes back: the replay is still an error, as recorded.
  SourceMgr_setWarningState(&f.tsm.sm, WARN_EXCESS_INITIALIZERS, WARN_STATE_DEFAULT);
  DiagRecorder_replay(&f.r, rec, 1);
  expectDiags(&f, "E promoted / E promoted", "an error both times");
  doneFixture(&f);
}

/// A record inside another is part of it, and a replay inside a record is recorded by
/// reference: the outer record replays everything in order.
static void test_nested(void) {
  Fixture f;
  initFixture(&f);
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "a");
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "b");
  const DiagRecord *inner = DiagRecorder_end(&f.r);
  DiagRecorder_replay(&f.r, inner, 2);
  DiagRecorder_begin(&f.r, &f.alloc);
  TEST_ASSERT(DiagRecorder_end(&f.r) == NULL, "an empty inner record");
  SourceMgr_reportError(&f.tsm.sm, f.loc, "c");
  const DiagRecord *outer = DiagRecorder_end(&f.r);
  expectDiags(&f, "E a / E b / E b / E b / E c", "as reported");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  DiagRecorder_replay(&f.r, outer, 2);
  expectDiags(
      &f,
      "E a / E b / E b / E b / E c / E a / E b / E b / E b / E c",
      "the outer record replayed whole");
  doneFixture(&f);
}

/// A replay stops once the SourceMgr is silenced: an error limit of 3 over a record of one error
/// replayed 2^64 - 1 times gives 3 errors and the fatal error, at once.
static void test_stops_when_silenced(void) {
  Fixture f;
  initFixture(&f);
  SourceMgr_setErrorLimit(&f.tsm.sm, 3);
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "e");
  const DiagRecord *rec = DiagRecorder_end(&f.r);
  DiagRecorder_replay(&f.r, rec, UINT64_MAX);
  expectDiags(&f, "E e / E e / E e / F too many errors emitted, stopping now", "limited");
  TEST_ASSERT(SourceMgr_isSilenced(&f.tsm.sm), "silenced");
  doneFixture(&f);
}

/// Counts the diagnostics it sees.
static void countObserved(const DiagnosticInfo *info, void *context) {
  (void)info;
  ++*(unsigned *)context;
}

/// An observer set before the outermost record still sees every diagnostic, replays included,
/// and is set again after it.
static void test_observer_kept(void) {
  Fixture f;
  initFixture(&f);
  unsigned seen = 0;
  SourceMgr_setDiagnosticObserver(&f.tsm.sm, countObserved, &seen);
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "e");
  const DiagRecord *rec = DiagRecorder_end(&f.r);
  DiagRecorder_replay(&f.r, rec, 2);
  TEST_ASSERT_INT_EQ(3u, seen, "seen while recording and replaying");
  void *context;
  TEST_ASSERT(
      SourceMgr_getDiagnosticObserver(&f.tsm.sm, &context) == countObserved && context == &seen,
      "restored");
  SourceMgr_setDiagnosticObserver(&f.tsm.sm, NULL, NULL);
  doneFixture(&f);
}

/// Each outermost record is in the arena given for it, and the replay of one goes on being possible
/// after the arena of another was reset.
static void test_arena_of_each(void) {
  Fixture f;
  initFixture(&f);
  BumpAlloc other;
  BumpAlloc_init(&other, 4096, 65536, 4096);
  const char *start = other.current_;
  DiagRecorder_begin(&f.r, &f.alloc);
  TEST_ASSERT(DiagRecorder_isOpen(&f.r), "a record is open");
  SourceMgr_reportError(&f.tsm.sm, f.loc, "kept");
  const DiagRecord *kept = DiagRecorder_end(&f.r);
  TEST_ASSERT(!DiagRecorder_isOpen(&f.r), "none is open");
  TEST_ASSERT(other.current_ == start, "nothing in the other arena");
  const char *end = f.alloc.current_;
  DiagRecorder_begin(&f.r, &other);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "gone");
  TEST_ASSERT(DiagRecorder_end(&f.r) != NULL, "something was recorded");
  TEST_ASSERT(other.current_ != start, "in the other arena");
  TEST_ASSERT(f.alloc.current_ == end, "nothing more in the first one");
  BumpAlloc_reset(&other);
  DiagRecorder_replay(&f.r, kept, 1);
  expectDiags(&f, "E kept / E gone / E kept", "the record of the arena that was not reset");
  BumpAlloc_done(&other);
  doneFixture(&f);
}

/// What appendItem() needs.
typedef struct ItemReader {
  /// The fixture.
  Fixture *f;
  /// The items given, one character each.
  StringBuffer text;
  /// The number of items after which the SourceMgr is silenced, 0 for never.
  size_t silenceAfter;
} ItemReader;

/// A DiagItemHandler: append the item, a string, to the text of the ItemReader.
static void appendItem(const void *item, void *context) {
  ItemReader *reader = context;
  StringBuffer_append(&reader->text, item);
  if (reader->text.length == reader->silenceAfter) {
    // What follows a fatal error is what silences the SourceMgr.
    SourceMgr_reportFatal(&reader->f->tsm.sm, reader->f->loc, "stop");
    SourceMgr_reportError(&reader->f->tsm.sm, reader->f->loc, "dropped");
  }
}

/// Check the items of a record.
///
/// \param f The fixture.
/// \param record The record.
/// \param times How many times over they are asked for.
/// \param silenceAfter See ItemReader::silenceAfter.
/// \param expected The items, in order.
static void expectItems(
    Fixture *f,
    const DiagRecord *record,
    uint64_t times,
    size_t silenceAfter,
    const char *expected) {
  ItemReader reader = {.f = f, .silenceAfter = silenceAfter};
  StringBuffer_init(&reader.text);
  DiagRecorder_replayItems(&f->r, record, DIAG_ITEM_WARNING, times, appendItem, &reader);
  if (strcmp(reader.text.data, expected) != 0) {
    printf("  expected: '%s'\n  actual:   '%s'\n", expected, reader.text.data);
    TEST_FAIL("unexpected items");
  }
  StringBuffer_done(&reader.text);
}

/// The items of a record come in the order they were added in, those of the records in it and of
/// the ones replayed in it at their places, as many times as replayed; a replay of the record
/// reports the diagnostics alone.
static void test_items(void) {
  Fixture f;
  initFixture(&f);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "x");
  TEST_ASSERT(!f.r.entries_.used, "nothing is recorded outside of a record");
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "a");
  SourceMgr_reportError(&f.tsm.sm, f.loc, "e");
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "b");
  const DiagRecord *inner = DiagRecorder_end(&f.r);
  TEST_ASSERT(inner != NULL, "an item alone is a record");
  DiagRecorder_begin(&f.r, &f.alloc);
  SourceMgr_reportError(&f.tsm.sm, f.loc, "plain");
  const DiagRecord *plain = DiagRecorder_end(&f.r);
  DiagRecorder_replay(&f.r, inner, 3);
  DiagRecorder_replay(&f.r, plain, 1);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "c");
  const DiagRecord *outer = DiagRecorder_end(&f.r);
  expectDiags(&f, "E e / E plain / E plain", "the items are not reported");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  TEST_ASSERT(!DiagRecord_hasItems(plain, DIAG_ITEM_WARNING), "a record of diagnostics alone");
  TEST_ASSERT(DiagRecord_hasItems(inner, DIAG_ITEM_WARNING), "a record of an item alone");
  TEST_ASSERT(DiagRecord_hasItems(outer, DIAG_ITEM_WARNING), "a record of both");
  // A record whose only items are those of a record replayed in it, twice over.
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_replay(&f.r, outer, 2);
  const DiagRecord *by = DiagRecorder_end(&f.r);
  expectDiags(&f, "E e / E plain / E plain / E e / E plain / E plain", "the diagnostics alone");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  TEST_ASSERT(DiagRecord_hasItems(by, DIAG_ITEM_WARNING), "items by reference");
  expectItems(&f, plain, 4, 0, "");
  expectItems(&f, inner, 2, 0, "bb");
  expectItems(&f, outer, 1, 0, "abbbbc");
  expectItems(&f, by, 2, 0, "abbbbcabbbbcabbbbcabbbbc");
  expectDiags(&f, "", "asking for the items reports nothing");
  DiagRecorder_replay(&f.r, by, 1);
  expectDiags(&f, "E e / E plain / E plain / E e / E plain / E plain", "replayed by reference");
  TestSourceMgr_clearDiagnostics(&f.tsm);
  // Asked for 2^64 - 1 times over, they stop where the SourceMgr is silenced.
  expectItems(&f, by, UINT64_MAX, 8, "abbbbcab");
  expectDiags(&f, "F stop", "silenced");
  doneFixture(&f);
}

/// Items of several kinds in one record, and in one replayed in it: each kind is asked for alone.
static void test_item_kinds(void) {
  Fixture f;
  initFixture(&f);
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_USE, "u");
  const DiagRecord *inner = DiagRecorder_end(&f.r);
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "a");
  DiagRecorder_replay(&f.r, inner, 2);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_USE, "v");
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "b");
  const DiagRecord *outer = DiagRecorder_end(&f.r);
  static const struct {
    /// The kind.
    DiagItemKind kind;
    /// Whether the inner record has items of it, and the outer one.
    bool inner, outer;
    /// Those of the outer one twice over, and visited.
    const char *twice, *visited;
  } kRows[] = {
      {DIAG_ITEM_WARNING, false, true, "abab", "ab"},
      {DIAG_ITEM_USE, true, true, "uuvuuv", "uv"},
      {DIAG_ITEM_AGAIN, false, false, "", ""},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    DiagItemKind kind = kRows[i].kind;
    TEST_ASSERT(DiagRecord_hasItems(inner, kind) == kRows[i].inner, "the kind in the record");
    TEST_ASSERT(DiagRecord_hasItems(outer, kind) == kRows[i].outer, "the kind in either");
    ItemReader reader = {.f = &f};
    StringBuffer_init(&reader.text);
    DiagRecorder_replayItems(&f.r, outer, kind, 2, appendItem, &reader);
    TEST_ASSERT(strcmp(reader.text.data, kRows[i].twice) == 0, "the items of the kind, twice");
    StringBuffer_clear(&reader.text);
    DiagRecorder_visitItems(&f.r, outer, kind, appendItem, &reader);
    TEST_ASSERT(strcmp(reader.text.data, kRows[i].visited) == 0, "each of the kind once");
    StringBuffer_done(&reader.text);
  }
  doneFixture(&f);
}

/// Each item is visited once, whatever holds it, also where the ways to it double with each record.
static void test_visit_items(void) {
  Fixture f;
  initFixture(&f);
  // Ended outside of another record: it is in the next one only as replayed.
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "b");
  const DiagRecord *record = DiagRecorder_end(&f.r);
  DiagRecorder_begin(&f.r, &f.alloc);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "a");
  DiagRecorder_replay(&f.r, record, UINT64_MAX);
  DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, "c");
  record = DiagRecorder_end(&f.r);
  for (int i = 0; i < 100; ++i) {
    DiagRecorder_begin(&f.r, &f.alloc);
    DiagRecorder_replay(&f.r, record, 1);
    DiagRecorder_addItem(&f.r, DIAG_ITEM_WARNING, i % 10 ? "" : "d");
    DiagRecorder_replay(&f.r, record, 2);
    record = DiagRecorder_end(&f.r);
  }
  // A visit that repeats an item is stopped after 100 of them.
  ItemReader reader = {.f = &f, .silenceAfter = 100};
  StringBuffer_init(&reader.text);
  DiagRecorder_visitItems(&f.r, record, DIAG_ITEM_WARNING, appendItem, &reader);
  TEST_ASSERT(strcmp(reader.text.data, "abcdddddddddd") == 0, "each item once, in order");
  expectDiags(&f, "", "visiting the items reports nothing");
  StringBuffer_done(&reader.text);
  doneFixture(&f);
}

int test_diag_recorder_main(void) {
  printf("Running DiagRecorder tests...\n");
  test_record_and_replay();
  test_filtered();
  test_nested();
  test_stops_when_silenced();
  test_observer_kept();
  test_arena_of_each();
  test_items();
  test_item_kinds();
  test_visit_items();
  TEST_PASS();
  return 0;
}
