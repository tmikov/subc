/// \file SemaWaiting.c
/// The warnings about what an expression does when it runs. In a function body Clang keeps them
/// until it has seen the whole body (its FunctionScopeInfo::PossiblyUnreachableDiags): a queue,
/// reported at the closing brace of the body in the order the warnings arose. Elsewhere they are
/// reported at once, but for those in the operand of a `sizeof`, which wait there until it is known
/// whether it runs.

#include "SemaExprInternal.h"

#include "StringBuffer.h"
#include "UintptrVoidTable.h"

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
  /// What must be reached for the warning to be given.
  const Expr *e;
  /// The warning.
  WarningID id;
  /// Where it is.
  SMLoc loc;
  /// Its text.
  const char *text;
  /// Its note; one with no text if it has none.
  WaitingNote note;
} WaitingWarning;

/// An entry of the queue: a warning, or those of a record of diagnostics a number of times over,
/// which the queue holds as one entry whatever that number is.
typedef struct WaitingEntry {
  /// The warning; NULL for a record.
  const WaitingWarning *warning;
  /// The record, whose items are WaitingWarning.
  const DiagRecord *record;
  /// How many times over the warnings of the record are given.
  uint64_t times;
  /// Whether it is one of the two entries that Sema_finishSizeofType() made of one.
  bool doubled;
  /// The start of the bound it arose in, for Sema_finishSizeofType(); NULL before
  /// Sema_finishSizeofBound() and for what arose elsewhere.
  SMLoc bound;
  /// Whether it arose in the operand of a `sizeof`, for Sema_finishSizeofOperand(); not what arose
  /// in the bound of an array there.
  bool inOperand;
  /// Whether it was reported when it arose, which Sema_flushWaiting() then does not do: outside of
  /// a function body, a warning that Clang gives in the bound of a `sizeof` whether it runs or not.
  bool given;
} WaitingEntry;

/// \param s The state.
/// \param format A format, as for Sema_error().
/// \param ap Its arguments.
/// \return the text, in the arena set now.
static const char *keepText(Sema *s, const char *format, va_list ap) {
  StringBuffer text;
  StringBuffer_init(&text);
  Sema_formatText(&text, format, ap);
  char *copy = BumpAlloc_alloc(s->cur, text.length + 1);
  memcpy(copy, text.data, text.length + 1);
  StringBuffer_done(&text);
  return copy;
}

/// \param s The state.
/// \param entry An entry, put at the end of the queue.
static void enqueue(Sema *s, WaitingEntry entry) {
  GrowableBuffer_append(&s->waiting_, &entry, sizeof(entry));
}

void Sema_warnWhenRun(Sema *s, const Expr *e, SMLoc loc, WarningID id, const char *format, ...) {
  s->lastWaiting_ = NULL;
  if (SourceMgr_isSilenced(s->sm))
    return;
  va_list ap;
  va_start(ap, format);
  if (!e || (!s->function && !s->runningSizeofs_)) {
    StringBuffer text;
    StringBuffer_init(&text);
    Sema_formatText(&text, format, ap);
    SourceMgr_reportWarning(s->sm, loc, id, "%s", text.data);
    StringBuffer_done(&text);
  } else {
    WaitingWarning *w = BumpAlloc_alloc(s->cur, sizeof(WaitingWarning));
    *w = (WaitingWarning){e, id, loc, keepText(s, format, ap), {NULL, NULL}};
    bool given = !s->function && id == WARN_UNUSED_VALUE && !s->unevaluated;
    if (given)
      SourceMgr_reportWarning(s->sm, loc, id, "%s", w->text);
    enqueue(s, (WaitingEntry){w, NULL, 0, false, NULL, s->unevaluated != 0, given});
    DiagRecorder_addItem(&s->recorder, w);
    s->lastWaiting_ = w;
  }
  va_end(ap);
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
  }
  va_end(ap);
}

/// Report a warning that waited, and its note.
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

void Sema_flushWaiting(Sema *s) {
  const WaitingEntry *entries = (const WaitingEntry *)(const void *)s->waiting_.data;
  size_t count = s->waiting_.used / sizeof(WaitingEntry);
  for (size_t i = 0; i < count && !SourceMgr_isSilenced(s->sm); ++i) {
    if (entries[i].given)
      continue;
    if (entries[i].warning)
      report(entries[i].warning, s);
    else
      DiagRecorder_replayItems(&s->recorder, entries[i].record, entries[i].times, report, s);
  }
  s->waiting_.used = 0;
  s->lastWaiting_ = NULL;
}

void Sema_replayDiags(Sema *s, const DiagRecord *diags, uint64_t times) {
  if (!diags || !times)
    return;
  DiagRecorder_replay(&s->recorder, diags, times);
  if (DiagRecord_hasItems(diags))
    enqueue(s, (WaitingEntry){NULL, diags, times, false, NULL, s->unevaluated != 0, false});
}

// ---------------------------------------------------------------------------------------------
// The operand of a sizeof

/// After the operand of a `sizeof` that might run, or a part of what is left of it: outside of a
/// function body, where nothing waits longer, report what waits, unless it is in another such
/// operand.
///
/// \param s The state.
static void settle(Sema *s) {
  if (!s->function && !s->runningSizeofs_)
    Sema_flushWaiting(s);
}

bool Sema_startSizeofType(Sema *s, size_t *mark) {
  *mark = s->waiting_.used;
  if (!Sema_isEvaluatedContext(s))
    return false;
  ++s->runningSizeofs_;
  return true;
}

size_t Sema_startSizeofBound(const Sema *s) {
  return s->waiting_.used;
}

void Sema_finishSizeofBound(Sema *s, size_t mark, const Expr *bound) {
  WaitingEntry *entries = (WaitingEntry *)(void *)s->waiting_.data;
  for (size_t i = mark / sizeof(WaitingEntry); i < s->waiting_.used / sizeof(WaitingEntry); ++i)
    entries[i].bound = bound->range.start;
}

/// \param type A variably modified type.
/// \param bounds Receives its variable bounds (const Expr *), those of the innermost array last;
///   not those a typedef name stands for, which were checked where it was declared.
static void collectBounds(QualType type, GrowableBuffer *bounds) {
  for (QualType t = type; QualType_isVariablyModified(t);) {
    TypeKind k = QualType_typeKind(t);
    if (k == TY_POINTER) {
      t = PointerType_pointee(t);
    } else if (k == TY_ARRAY) {
      if (ArrayType_bound(t) == ARRAY_BOUND_VARIABLE) {
        const Expr *bound = ArrayType_sizeExpr(t);
        GrowableBuffer_append(bounds, &bound, sizeof(bound));
      }
      t = ArrayType_element(t);
    } else {
      break;
    }
  }
}

/// Have the variable bounds of a type run, those of the innermost array first: what arose in each
/// waits, and it is checked as a completed expression.
///
/// \param s The state.
/// \param type A variably modified type.
/// \param entries What arose in the type name, that of each bound together.
/// \param count The number of \p entries.
static void runBounds(Sema *s, QualType type, const WaitingEntry *entries, size_t count) {
  // By the start of a bound, its first entry.
  UintptrVoidTable first;
  UintptrVoidTable_initWithCapacity(&first, 8);
  for (size_t i = 0; i < count; ++i) {
    if (entries[i].bound && (i == 0 || entries[i].bound != entries[i - 1].bound))
      UintptrVoidTable_set(&first, (uintptr_t)entries[i].bound, (void *)&entries[i]);
  }
  GrowableBuffer bounds;
  GrowableBuffer_init(&bounds, 8 * sizeof(const Expr *));
  collectBounds(type, &bounds);
  while (bounds.used) {
    bounds.used -= sizeof(const Expr *);
    const Expr *bound;
    memcpy(&bound, bounds.data + bounds.used, sizeof(bound));
    const UintptrVoidTableEntry *found =
        UintptrVoidTable_find(&first, (uintptr_t)bound->range.start);
    if (found) {
      for (const WaitingEntry *e = found->value;
           e != entries + count && e->bound == bound->range.start;
           ++e)
        enqueue(s, *e);
      settle(s);
    }
    if (Expr_hasFlag(bound, EXPR_FLAG_VALUE_UNKNOWN))
      continue;
    Sema_checkCompletedExpr(s, bound, bound->range.start);
    Sema_checkIntOverflow(s, bound);
  }
  GrowableBuffer_done(&bounds);
  UintptrVoidTable_done(&first);
}

void Sema_finishSizeofType(Sema *s, size_t mark, QualType type) {
  assert(s->runningSizeofs_ && "a sizeof was started");
  --s->runningSizeofs_;
  bool run = type.type && QualType_isVariablyModified(type);
  size_t count = (s->waiting_.used - mark) / sizeof(WaitingEntry);
  if (!count && !run)
    return;
  GrowableBuffer all;
  GrowableBuffer_init(&all, (count + 1) * sizeof(WaitingEntry));
  GrowableBuffer_append(&all, s->waiting_.data + mark, s->waiting_.used - mark);
  WaitingEntry *entries = (WaitingEntry *)(void *)all.data;
  s->waiting_.used = mark;
  for (size_t i = 0; i < count; ++i) {
    WaitingEntry *entry = &entries[i];
    if (entry->warning && entry->warning->id == WARN_UNUSED_VALUE && !(run && entry->doubled)) {
      entry->doubled = run;
      enqueue(s, *entry);
      // The other of the two is still to be reported.
      entry->given = false;
    }
  }
  if (run)
    runBounds(s, type, entries, count);
  settle(s);
  GrowableBuffer_done(&all);
}

bool Sema_isVariableArray(QualType type) {
  while (QualType_kind(type) == TY_ARRAY) {
    if (ArrayType_bound(type) == ARRAY_BOUND_VARIABLE)
      return true;
    type = ArrayType_element(type);
  }
  return false;
}

void Sema_startSizeofOperand(Sema *s, size_t *mark) {
  *mark = s->waiting_.used;
  if (Sema_isEvaluatedContext(s)) {
    s->sizeofOperandMayRun = true;
    ++s->runningSizeofs_;
  }
}

void Sema_finishSizeofOperand(Sema *s, size_t mark, const Expr *operand) {
  if (!Sema_isEvaluatedContext(s))
    return;
  s->sizeofOperandMayRun = false;
  assert(s->runningSizeofs_ && "a sizeof was started");
  --s->runningSizeofs_;
  if (operand && Sema_isVariableArray(operand->type)) {
    settle(s);
    return;
  }
  const WaitingEntry *entries = (const WaitingEntry *)(const void *)s->waiting_.data;
  size_t count = s->waiting_.used / sizeof(WaitingEntry);
  s->waiting_.used = mark;
  for (size_t i = mark / sizeof(WaitingEntry); i < count; ++i) {
    if (!entries[i].inOperand)
      enqueue(s, entries[i]);
  }
  s->lastWaiting_ = NULL;
  settle(s);
}
