/// \file SemaWaiting.c
/// The context of evaluation (SemaContext.h), and the warnings that are given later than they
/// arise.
///
/// In a function body Clang keeps the warnings about what an expression does when it runs until it
/// has seen the whole body (its FunctionScopeInfo::PossiblyUnreachableDiags): a queue
/// (Sema::waiting_), reported at the closing brace of the body in the order the warnings arose, but
/// for those about what control never comes to (SemaFlow.h).
///
/// What an operand would give if it were built again (see SemaContext.h) is on a stack
/// (Sema::again_). It is given at the end of a `sizeof` whose operand runs, and stays while there
/// is a `sizeof` around, which builds it again too. Clang builds the bounds of a type name from the
/// innermost array out, and so they are put in that order at the end of each type name
/// (Sema_finishTypeName()).

#include "SemaExprInternal.h"

#include "SemaAvailability.h"
#include "SemaFlow.h"
#include "StringBuffer.h"

#include <assert.h>
#include <stdarg.h>
#include <string.h>

/// The note of a warning that waits.
typedef struct WaitingNote {
  /// Where it is.
  SMLoc loc;
  /// Its text.
  const char *text;
} WaitingNote;

/// A warning that waits. It and the texts are in the arena set when it arose
/// (Sema::cur).
typedef struct WaitingWarning {
  /// What must be reached for the warning to be given; NULL if it is given whether it is or not,
  /// and so does not wait for the end of a body.
  const Expr *e;
  /// What must be reached too; NULL if nothing.
  const Expr *other;
  /// The warning.
  WarningID id;
  /// Where it is.
  SMLoc loc;
  /// Its text.
  const char *text;
  /// Its note; one with no text if it has none.
  WaitingNote note;
  /// Whether it was reported when it arose, before its note was known.
  bool isReported;
} WaitingWarning;

/// A diagnostic that is given again, and nothing else is done.
typedef struct RepeatedReport {
  /// The warning.
  WarningID id;
  /// Where it is then.
  SMLoc loc;
  /// Its text.
  const char *text;
  /// Its notes.
  const DiagnosticInfo *notes;
  /// Their number.
  unsigned noteCount;
} RepeatedReport;

/// What happens again, in whatever context, when the operand it is in is built again: the use of an
/// object or a function, or a warning that is given at once.
typedef struct RepeatedItem {
  /// What is used; NULL for a warning.
  Decl *decl;
  /// Where it is used.
  SMLoc loc;
  /// The warning; NULL for a use.
  const RepeatedReport *report;
} RepeatedItem;

/// What an entry of Sema::waiting_ or Sema::again_ is.
typedef enum WaitingKind {
  /// A warning.
  WAITING_WARNING,
  /// The warnings of a record of diagnostics a number of times over, which are one entry whatever
  /// that number is; in Sema::again_ the repeated items in it too.
  WAITING_RECORD,
  /// In Sema::again_ alone: the start of the bound of an array, or of the parameters of a function,
  /// whose entries follow, until the end of the type name.
  WAITING_BOUND,
  /// In Sema::again_ alone: the checks of a bound as a completed expression, in the context of the
  /// type name.
  WAITING_CHECK,
  /// In Sema::again_ alone: a use, or a warning given at once.
  WAITING_REPEATED,
} WaitingKind;

/// An entry of Sema::waiting_ or Sema::again_.
typedef struct WaitingEntry {
  /// What it is.
  WaitingKind kind;
  /// In Sema::again_, how it is evaluated when it is built again.
  EvalAgain again;
  /// WAITING_BOUND: whether its array has a variable length, and so runs.
  bool runs;
  /// In Sema::waiting_: whether the operand it is in is built again after it, or never runs. What
  /// it keeps is then not in the tree Clang has at the end of the body, but for a literal, of which
  /// there is one: control counts as coming to it.
  bool isReplaced;
  /// WAITING_RECORD: how many times over its warnings are given.
  /// WAITING_BOUND: the number of the entries of the bound after this one.
  uint64_t count;
  union {
    /// WAITING_WARNING.
    const WaitingWarning *warning;
    /// WAITING_RECORD: the record; its items of the kind DIAG_ITEM_WARNING are WaitingWarning, of
    /// the kind DIAG_ITEM_AGAIN RepeatedItem.
    const DiagRecord *record;
    /// WAITING_BOUND and WAITING_CHECK: the bound; NULL for parameters.
    const Expr *bound;
    /// WAITING_REPEATED.
    RepeatedItem repeated;
  } u;
} WaitingEntry;

// ---------------------------------------------------------------------------------------------
// The context

EvalContext Sema_enterContext(Sema *s, EvalPlace place) {
  EvalContext around = s->context;
  switch (place) {
  case EVAL_PLACE_BODY:
    s->context = (EvalContext){EVAL_EVALUATED, EVAL_AGAIN_NEVER, true};
    break;
  case EVAL_PLACE_INITIALIZER:
    s->context = (EvalContext){EVAL_EVALUATED, EVAL_AGAIN_NEVER, around.waits};
    break;
  case EVAL_PLACE_CONSTANT:
    s->context.kind = EVAL_CONSTANT;
    break;
  case EVAL_PLACE_RECORD:
    s->context = (EvalContext){EVAL_CONSTANT, EVAL_AGAIN_NEVER, false};
    break;
  case EVAL_PLACE_ONCE:
    s->context = (EvalContext){EVAL_CONSTANT, EVAL_AGAIN_NEVER, around.waits};
    break;
  case EVAL_PLACE_OPERAND:
    s->context = (EvalContext){EVAL_UNEVALUATED, EVAL_AGAIN_OPEN, around.waits};
    break;
  case EVAL_PLACE_CONTROL:
    s->context.kind = EVAL_UNEVALUATED;
    break;
  case EVAL_PLACE_BOUND:
    s->context.kind = EVAL_CONSTANT;
    if (around.again != EVAL_AGAIN_NEVER)
      s->context.again = EVAL_AGAIN_OPEN;
    break;
  }
  return around;
}

void Sema_leaveContext(Sema *s, EvalContext around) {
  s->context = around;
}

bool Sema_isInitialContext(const Sema *s) {
  return s->context.kind == EVAL_CONSTANT && s->context.again == EVAL_AGAIN_NEVER &&
      !s->context.waits && !s->again_.used;
}

bool Sema_mayRun(const Sema *s) {
  return s->context.kind == EVAL_EVALUATED || s->context.again >= EVAL_AGAIN_OPEN;
}

bool Sema_isUse(const Sema *s) {
  return s->context.kind != EVAL_UNEVALUATED;
}

// ---------------------------------------------------------------------------------------------
// The warnings

/// \param s The state.
/// \param text A text.
/// \return a copy in the arena set now.
static const char *copyText(Sema *s, const char *text) {
  size_t size = strlen(text) + 1;
  char *copy = BumpAlloc_alloc(s->cur, size);
  memcpy(copy, text, size);
  return copy;
}

/// \param s The state.
/// \param format A format, as for Sema_error().
/// \param ap Its arguments.
/// \return the text, in the arena set now.
static const char *keepText(Sema *s, const char *format, va_list ap) {
  StringBuffer text;
  StringBuffer_init(&text);
  Sema_formatText(&text, format, ap);
  const char *copy = copyText(s, text.data);
  StringBuffer_done(&text);
  return copy;
}

/// \param w A warning.
/// \return whether Clang gives it in a constant expression too: that of an unused value.
static bool isForConstants(const WaitingWarning *w) {
  return w->id == WARN_UNUSED_VALUE || w->id == WARN_UNUSED_RESULT ||
      w->id == WARN_UNUSED_COMPARISON || w->id == WARN_UNUSED_VOLATILE_LVALUE;
}

/// Report a warning, and its note.
///
/// \param item The warning (WaitingWarning).
/// \param context The state of sema.
static void report(const void *item, void *context) {
  const WaitingWarning *w = item;
  Sema *s = context;
  SourceMgr_reportWarning(s->sm, w->loc, w->id, "%s", w->text);
  if (w->note.text)
    SourceMgr_reportNote(s->sm, w->note.loc, "%s", w->note.text);
}

/// Report the warnings of an entry.
///
/// \param s The state.
/// \param entry A warning or a record.
static void reportEntry(Sema *s, const WaitingEntry *entry) {
  if (entry->kind == WAITING_WARNING)
    report(entry->u.warning, s);
  else
    DiagRecorder_replayItems(
        &s->recorder, entry->u.record, DIAG_ITEM_WARNING, entry->count, report, s);
}

/// Give the warnings of an entry to what gives them now: the queue of a function body, or
/// SourceMgr.
///
/// \param s The state.
/// \param entry A warning or a record; WaitingEntry::isReplaced is set.
static void give(Sema *s, WaitingEntry entry) {
  entry.isReplaced = s->context.again != EVAL_AGAIN_NEVER;
  if (s->context.waits && !(entry.kind == WAITING_WARNING && !entry.u.warning->e))
    GrowableBuffer_append(&s->waiting_, &entry, sizeof(entry));
  else
    reportEntry(s, &entry);
}

/// Put an entry on the stack of what is built again.
///
/// \param s The state.
/// \param entry The entry but for WaitingEntry::again, which is set.
static void pushAgain(Sema *s, WaitingEntry entry) {
  entry.again = s->context.again;
  GrowableBuffer_append(&s->again_, &entry, sizeof(entry));
}

/// Give a warning that waits (see Sema_warnWhenBothRun()).
///
/// \param s The state.
/// \param e What must be reached, or NULL.
/// \param other What must be reached too, or NULL.
/// \param loc Where the warning is.
/// \param id The warning.
/// \param format The format, as for Sema_error().
/// \param ap Its arguments.
static void warnWhen(
    Sema *s,
    const Expr *e,
    const Expr *other,
    SMLoc loc,
    WarningID id,
    const char *format,
    va_list ap) {
  s->lastWaiting_ = NULL;
  if (SourceMgr_isSilenced(s->sm))
    return;
  WaitingWarning *w = BumpAlloc_alloc(s->cur, sizeof(WaitingWarning));
  *w = (WaitingWarning){e, other, id, loc, keepText(s, format, ap), {NULL, NULL}, false};
  WaitingEntry entry = {WAITING_WARNING, EVAL_AGAIN_NEVER, false, false, 0, {.warning = w}};
  bool again = s->context.again >= EVAL_AGAIN_OPEN;
  bool now = s->context.kind == EVAL_EVALUATED ||
      (s->context.kind == EVAL_CONSTANT && (isForConstants(w) || !again));
  bool waits = now && s->context.waits && e;
  if (now)
    give(s, entry);
  if (again)
    pushAgain(s, entry);
  if (waits || again) {
    w->isReported = now && !waits;
    DiagRecorder_addItem(&s->recorder, DIAG_ITEM_WARNING, w);
    s->lastWaiting_ = w;
  }
}

void Sema_warnWhenRun(Sema *s, const Expr *e, SMLoc loc, WarningID id, const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  warnWhen(s, e, NULL, loc, id, format, ap);
  va_end(ap);
}

void Sema_warnWhenBothRun(
    Sema *s,
    const Expr *e,
    const Expr *other,
    SMLoc loc,
    WarningID id,
    const char *format,
    ...) {
  assert(e && other && "two expressions");
  va_list ap;
  va_start(ap, format);
  warnWhen(s, e, other, loc, id, format, ap);
  va_end(ap);
}

/// Keep what happens again if the operand the parser is in is built again.
///
/// \param s The state, in such an operand.
/// \param repeated What it is.
static void pushRepeated(Sema *s, RepeatedItem repeated) {
  pushAgain(
      s,
      (WaitingEntry){WAITING_REPEATED, EVAL_AGAIN_NEVER, false, false, 0, {.repeated = repeated}});
  if (DiagRecorder_isOpen(&s->recorder)) {
    RepeatedItem *item = BumpAlloc_alloc(s->cur, sizeof(*item));
    *item = repeated;
    DiagRecorder_addItem(&s->recorder, DIAG_ITEM_AGAIN, item);
  }
}

void Sema_pushUse(Sema *s, Decl *d, SMLoc loc) {
  pushRepeated(s, (RepeatedItem){d, loc, NULL});
}

void Sema_reportRepeated(
    Sema *s,
    WarningID id,
    SMLoc loc,
    SMLoc againLoc,
    const char *message,
    const DiagnosticInfo *notes,
    unsigned count) {
  Sema_reportWithNotes(s, id, loc, message, notes, count);
  if (s->context.again == EVAL_AGAIN_NEVER || SourceMgr_isSilenced(s->sm))
    return;
  RepeatedReport *report = BumpAlloc_alloc(s->cur, sizeof(*report));
  DiagnosticInfo *kept = count ? BumpAlloc_alloc(s->cur, count * sizeof(*kept)) : NULL;
  for (unsigned i = 0; i < count; ++i) {
    kept[i] = notes[i];
    kept[i].message = copyText(s, notes[i].message);
  }
  *report = (RepeatedReport){id, againLoc, copyText(s, message), kept, count};
  pushRepeated(s, (RepeatedItem){NULL, NULL, report});
}

void Sema_noteWaiting(Sema *s, SMLoc loc, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  va_list ap;
  va_start(ap, format);
  if (!s->lastWaiting_) {
    StringBuffer text;
    StringBuffer_init(&text);
    Sema_formatText(&text, format, ap);
    SourceMgr_reportNote(s->sm, loc, "%s", text.data);
    StringBuffer_done(&text);
  } else {
    assert(!s->lastWaiting_->note.text && "one note");
    s->lastWaiting_->note = (WaitingNote){loc, keepText(s, format, ap)};
    if (s->lastWaiting_->isReported)
      SourceMgr_reportNote(s->sm, loc, "%s", s->lastWaiting_->note.text);
  }
  va_end(ap);
}

/// \param e What must be reached for a warning to be given (WaitingWarning::e or
///   WaitingWarning::other), or NULL.
/// \param isReplaced WaitingEntry::isReplaced of its entry.
/// \return the node whose mark decides whether it is, as the walk has it: Clang looks through the
///   parentheses too. NULL if none does: it counts as reached.
static const Expr *decidingNode(const Expr *e, bool isReplaced) {
  if (!e)
    return NULL;
  e = Expr_ignoreParensAndSelections(e);
  bool isLiteral = e->kind == EXPR_INT_LITERAL || e->kind == EXPR_CHAR_LITERAL ||
      e->kind == EXPR_FLOAT_LITERAL || e->kind == EXPR_STRING_LITERAL;
  return isReplaced && !isLiteral ? NULL : e;
}

/// What the warnings of an entry are judged by.
typedef struct WaitingJudge {
  /// The state of sema.
  Sema *s;
  /// The marks.
  UintptrVoidTable *marks;
  /// WaitingEntry::isReplaced of the entry.
  bool isReplaced;
  /// Whether one of the warnings is given.
  bool any;
} WaitingJudge;

/// Enter what decides on a warning into the marks.
///
/// \param item The warning (WaitingWarning).
/// \param context The WaitingJudge.
static void enterMark(const void *item, void *context) {
  const WaitingJudge *judge = context;
  const WaitingWarning *w = item;
  const Expr *const both[] = {w->e, w->other};
  for (int i = 0; i < 2; ++i) {
    const Expr *e = decidingNode(both[i], judge->isReplaced);
    if (e)
      UintptrVoidTable_insertKey(judge->marks, (uintptr_t)e, NULL);
  }
}

bool Sema_collectWaiting(Sema *s, UintptrVoidTable *marks) {
  const WaitingEntry *entries = (const WaitingEntry *)(const void *)s->waiting_.data;
  size_t count = s->waiting_.used / sizeof(WaitingEntry);
  for (size_t i = 0; i < count; ++i) {
    WaitingJudge judge = {s, marks, entries[i].isReplaced, false};
    if (entries[i].kind == WAITING_WARNING)
      enterMark(entries[i].u.warning, &judge);
    else
      DiagRecorder_visitItems(
          &s->recorder, entries[i].u.record, DIAG_ITEM_WARNING, enterMark, &judge);
  }
  return !UintptrVoidTable_isEmpty(marks);
}

/// \param judge The marks.
/// \param e What must be reached, or NULL.
/// \return whether control never comes to it.
static bool isDead(const WaitingJudge *judge, const Expr *e) {
  e = decidingNode(e, judge->isReplaced);
  const UintptrVoidTableEntry *entry = e ? UintptrVoidTable_find(judge->marks, (uintptr_t)e) : NULL;
  return entry && (uintptr_t)entry->value == FLOW_DEAD;
}

/// \param judge The marks.
/// \param w A warning.
/// \return whether it is given: not if control never comes to one of the expressions it keeps.
static bool isGiven(const WaitingJudge *judge, const WaitingWarning *w) {
  return !isDead(judge, w->e) && !isDead(judge, w->other);
}

/// Note in WaitingJudge::any whether a warning is given.
///
/// \param item The warning (WaitingWarning).
/// \param context The WaitingJudge.
static void judgeItem(const void *item, void *context) {
  WaitingJudge *judge = context;
  if (isGiven(judge, item))
    judge->any = true;
}

/// Report a warning if it is given.
///
/// \param item The warning (WaitingWarning).
/// \param context The WaitingJudge.
static void reportIfGiven(const void *item, void *context) {
  const WaitingJudge *judge = context;
  if (isGiven(judge, item))
    report(item, judge->s);
}

void Sema_flushWaiting(Sema *s, WaitingVerdict verdict, UintptrVoidTable *marks) {
  assert((verdict == WAITING_BY_MARKS) == (marks != NULL) && "marks to go by");
  const WaitingEntry *entries = (const WaitingEntry *)(const void *)s->waiting_.data;
  size_t count = verdict == WAITING_DROP ? 0 : s->waiting_.used / sizeof(WaitingEntry);
  for (size_t i = 0; i < count && !SourceMgr_isSilenced(s->sm); ++i) {
    const WaitingEntry *entry = &entries[i];
    WaitingJudge judge = {s, marks, entry->isReplaced, false};
    if (verdict == WAITING_GIVE) {
      reportEntry(s, entry);
    } else if (entry->kind == WAITING_WARNING) {
      reportIfGiven(entry->u.warning, &judge);
    } else {
      // The elements of a range may be any number, all of them dead.
      DiagRecorder_visitItems(&s->recorder, entry->u.record, DIAG_ITEM_WARNING, judgeItem, &judge);
      if (judge.any)
        DiagRecorder_replayItems(
            &s->recorder, entry->u.record, DIAG_ITEM_WARNING, entry->count, reportIfGiven, &judge);
    }
  }
  s->waiting_.used = 0;
  s->lastWaiting_ = NULL;
}

void Sema_replayDiags(Sema *s, const DiagRecord *diags, uint64_t times) {
  if (!diags || !times)
    return;
  DiagRecorder_replay(&s->recorder, diags, times);
  if (DiagRecord_hasItems(diags, DIAG_ITEM_USE))
    Sema_replayDeclUses(s, diags, times);
  bool hasWarnings = DiagRecord_hasItems(diags, DIAG_ITEM_WARNING);
  if (!hasWarnings && !DiagRecord_hasItems(diags, DIAG_ITEM_AGAIN))
    return;
  WaitingEntry entry = {WAITING_RECORD, EVAL_AGAIN_NEVER, false, false, times, {.record = diags}};
  if (s->context.again >= EVAL_AGAIN_OPEN)
    pushAgain(s, entry);
  else if (hasWarnings)
    give(s, entry);
}

// ---------------------------------------------------------------------------------------------
// What is built again

size_t Sema_markAgain(const Sema *s) {
  return s->again_.used;
}

/// \param s The state.
/// \return the entries of Sema::again_.
static WaitingEntry *againEntries(Sema *s) {
  return (WaitingEntry *)(void *)s->again_.data;
}

size_t Sema_startBound(Sema *s) {
  if (s->context.again == EVAL_AGAIN_NEVER)
    return 0;
  pushAgain(s, (WaitingEntry){WAITING_BOUND, EVAL_AGAIN_NEVER, false, false, 0, {.bound = NULL}});
  return s->again_.used / sizeof(WaitingEntry);
}

void Sema_finishBound(Sema *s, size_t bound, const Expr *e) {
  if (!bound)
    return;
  WaitingEntry *entry = &againEntries(s)[bound - 1];
  entry->u.bound = e;
  entry->count = s->again_.used / sizeof(WaitingEntry) - bound;
}

void Sema_setBoundRuns(Sema *s, size_t bound) {
  if (bound)
    againEntries(s)[bound - 1].runs = true;
}

/// Settle how an entry is evaluated when it is built again, once what it is in is known.
///
/// \param entry An entry of Sema::again_ but a bound.
/// \param as What EVAL_AGAIN_OPEN is.
/// \return whether it still gives something. (The conversions of a bound are checked, but for its
///   integer overflows, only where it is evaluated. A repeated item gives a warning wherever it
///   is.)
static bool settle(WaitingEntry *entry, EvalAgain as) {
  if (entry->again == EVAL_AGAIN_OPEN)
    entry->again = as;
  return entry->again != EVAL_AGAIN_UNEVALUATED || entry->kind == WAITING_CHECK ||
      entry->kind == WAITING_REPEATED ||
      (entry->kind == WAITING_RECORD && DiagRecord_hasItems(entry->u.record, DIAG_ITEM_AGAIN));
}

void Sema_finishTypeName(Sema *s, size_t mark) {
  if (s->again_.used == mark)
    return;
  s->lastWaiting_ = NULL;
  GrowableBuffer all;
  GrowableBuffer_init(&all, s->again_.used - mark);
  GrowableBuffer_append(&all, s->again_.data + mark, s->again_.used - mark);
  s->again_.used = mark;
  WaitingEntry *entries = (WaitingEntry *)(void *)all.data;
  size_t count = all.used / sizeof(WaitingEntry);
  // What is not in a bound of the declarator is of its specifiers: the element of the innermost
  // array.
  GrowableBuffer bounds;
  GrowableBuffer_init(&bounds, 8 * sizeof(size_t));
  for (size_t i = 0; i < count; ++i) {
    if (entries[i].kind != WAITING_BOUND) {
      GrowableBuffer_append(&s->again_, &entries[i], sizeof(WaitingEntry));
    } else {
      GrowableBuffer_append(&bounds, &i, sizeof(i));
      i += entries[i].count;
    }
  }
  // The bounds follow, the last first. How the parameters of a function are evaluated was settled
  // at the end of each.
  while (bounds.used) {
    bounds.used -= sizeof(size_t);
    size_t at;
    memcpy(&at, bounds.data + bounds.used, sizeof(at));
    const WaitingEntry *bound = &entries[at];
    EvalAgain as = !bound->u.bound ? EVAL_AGAIN_OPEN
        : bound->runs              ? EVAL_AGAIN_EVALUATED
                                   : EVAL_AGAIN_CONSTANT;
    for (size_t i = at + 1; i <= at + bound->count; ++i) {
      if (settle(&entries[i], as))
        GrowableBuffer_append(&s->again_, &entries[i], sizeof(WaitingEntry));
    }
    if (bound->runs)
      pushAgain(s, (WaitingEntry){WAITING_CHECK, EVAL_AGAIN_NEVER, false, false, 0, bound->u});
  }
  GrowableBuffer_done(&bounds);
  GrowableBuffer_done(&all);
}

/// Where the repeated items of a record happen again.
typedef struct AgainContext {
  /// The state of sema.
  Sema *s;
  /// Whether what is built again there is evaluated.
  bool evaluated;
} AgainContext;

/// Give what a repeated item gives again.
///
/// \param item The item (RepeatedItem).
/// \param context The AgainContext.
static void repeat(const void *item, void *context) {
  const RepeatedItem *repeated = item;
  const AgainContext *at = context;
  const RepeatedReport *r = repeated->report;
  if (r)
    Sema_reportWithNotes(at->s, r->id, r->loc, r->text, r->notes, r->noteCount);
  else
    Sema_useAgain(at->s, repeated->decl, repeated->loc, at->evaluated);
}

/// Give what an operand gives when it is built again.
///
/// \param s The state, in the context around the operand.
/// \param mark Where the entries of the operand start.
static void giveAgain(Sema *s, size_t mark) {
  EvalContext around = s->context;
  size_t given = s->waiting_.used / sizeof(WaitingEntry);
  size_t count = s->again_.used / sizeof(WaitingEntry);
  for (size_t i = mark / sizeof(WaitingEntry); i < count; ++i) {
    WaitingEntry entry = againEntries(s)[i];
    EvalKind kind = entry.again == EVAL_AGAIN_OPEN ? around.kind
        : entry.again == EVAL_AGAIN_EVALUATED      ? EVAL_EVALUATED
        : entry.again == EVAL_AGAIN_CONSTANT       ? EVAL_CONSTANT
                                                   : EVAL_UNEVALUATED;
    if (entry.kind == WAITING_CHECK) {
      assert(
          !Expr_hasFlag(entry.u.bound, EXPR_FLAG_VALUE_UNKNOWN) && "the type would have an error");
      s->context = (EvalContext){kind, EVAL_AGAIN_NEVER, around.waits};
      Sema_checkCompletedExpr(s, entry.u.bound, entry.u.bound->range.start);
      Sema_checkIntOverflow(s, entry.u.bound);
      s->context = around;
    } else if (entry.kind == WAITING_REPEATED) {
      AgainContext at = {s, kind != EVAL_UNEVALUATED};
      repeat(&entry.u.repeated, &at);
    } else if (entry.kind == WAITING_WARNING) {
      if (kind == EVAL_EVALUATED || isForConstants(entry.u.warning))
        give(s, entry);
    } else {
      AgainContext at = {s, kind != EVAL_UNEVALUATED};
      DiagRecorder_replayItems(
          &s->recorder, entry.u.record, DIAG_ITEM_AGAIN, entry.count, repeat, &at);
      if (kind == EVAL_EVALUATED && DiagRecord_hasItems(entry.u.record, DIAG_ITEM_WARNING))
        give(s, entry);
    }
  }
  // Also what the checks of the bounds gave, in a context of their own.
  WaitingEntry *entries = (WaitingEntry *)(void *)s->waiting_.data;
  for (size_t i = given; i < s->waiting_.used / sizeof(WaitingEntry); ++i)
    entries[i].isReplaced = around.again != EVAL_AGAIN_NEVER;
}

void Sema_finishOperand(Sema *s, size_t mark, OperandRun run) {
  if (s->again_.used == mark)
    return;
  s->lastWaiting_ = NULL;
  EvalContext around = s->context;
  if (run == OPERAND_RUN && around.kind != EVAL_UNEVALUATED)
    giveAgain(s, mark);
  if (around.again == EVAL_AGAIN_NEVER) {
    s->again_.used = mark;
    return;
  }
  // For the sizeof around.
  EvalAgain as = run == OPERAND_RUN_NONE ? EVAL_AGAIN_UNEVALUATED : around.again;
  WaitingEntry *entries = againEntries(s);
  size_t count = s->again_.used / sizeof(WaitingEntry), kept = mark / sizeof(WaitingEntry);
  for (size_t i = kept; i < count; ++i) {
    if (settle(&entries[i], as))
      entries[kept++] = entries[i];
  }
  s->again_.used = kept * sizeof(WaitingEntry);
}
