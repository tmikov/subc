/// \file PragmaPack.c
/// The `#pragma pack` state of a translation unit, as Clang 18's Sema keeps it (GCC's pop to an
/// unknown label on the Linux targets).

#include "PragmaPack.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// The value `show` reports when there is none: Clang shows 8 on every target.
#define SHOW_DEFAULT 8

void PragmaPack_init(PragmaPack *pp, const Target *target) {
  memset(pp, 0, sizeof(*pp));
  pp->popUnknownLabel_ = target->os == TARGET_SYS_LINUX;
}

void PragmaPack_done(PragmaPack *pp) {
  free(pp->stack_);
  free(pp->includes_);
  memset(pp, 0, sizeof(*pp));
}

/// Push the current value with \p label.
///
/// \param pp The state.
/// \param loc Where the pragma is.
/// \param label The label, or NULL.
static void push(PragmaPack *pp, SMLoc loc, const UniqString *label) {
  if (pp->count_ == pp->capacity_) {
    pp->capacity_ = pp->capacity_ ? 2 * pp->capacity_ : 8;
    pp->stack_ = xrealloc(pp->stack_, pp->capacity_ * sizeof(PragmaPackSlot));
  }
  PragmaPackSlot *slot = &pp->stack_[pp->count_++];
  slot->label = label;
  slot->pushLoc = loc;
  slot->state = pp->current_;
}

/// Pop one entry, or down to the newest entry with \p label (removing it too). A label that is
/// not on the stack changes nothing (Clang), or pops one entry with a warning (GCC, on the Linux
/// targets).
///
/// \param pp The state, with a stack that is not empty.
/// \param sm Receives the warning.
/// \param loc Where the warning goes.
/// \param label The label, or NULL.
static void pop(PragmaPack *pp, SourceMgr *sm, SMLoc loc, const UniqString *label) {
  size_t i = pp->count_;
  if (label) {
    while (i > 0 && pp->stack_[i - 1].label != label)
      --i;
    if (i == 0) {
      if (!pp->popUnknownLabel_)
        return;
      SourceMgr_reportWarning(
          sm,
          loc,
          WARN_NONE,
          "'#pragma pack(pop, %s)' encountered without matching '#pragma pack(push, %s)'",
          label->data,
          label->data);
      i = pp->count_;
    }
  }
  pp->current_ = pp->stack_[i - 1].state;
  pp->count_ = i - 1;
}

/// Set the current value, as `pack(N)` does, or as `pack()` resets it.
///
/// \param pp The state.
/// \param loc Where the pragma is.
/// \param set Whether a value is set; if not, the value is none.
/// \param value The value; 0 if \p set is false.
static void give(PragmaPack *pp, SMLoc loc, bool set, unsigned value) {
  pp->current_.loc = loc;
  pp->current_.value = value;
  pp->current_.set = set;
}

void PragmaPack_apply(
    PragmaPack *pp,
    SourceMgr *sm,
    SMLoc loc,
    PragmaPackAction action,
    bool hasValue,
    unsigned value,
    const UniqString *label) {
  if (hasValue && value != 0 && (value > 16 || (value & (value - 1)) != 0)) {
    SourceMgr_reportWarning(
        sm, loc, WARN_NONE, "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'");
    return;
  }
  switch (action) {
  case PRAGMA_PACK_SET:
    assert(hasValue && "pack(N) has a value");
    give(pp, loc, true, value);
    return;
  case PRAGMA_PACK_RESET:
    give(pp, loc, false, 0);
    return;
  case PRAGMA_PACK_SHOW:
    SourceMgr_reportWarning(
        sm,
        loc,
        WARN_NONE,
        "value of #pragma pack(show) == %u",
        pp->current_.value ? pp->current_.value : SHOW_DEFAULT);
    return;
  case PRAGMA_PACK_PUSH:
    push(pp, loc, label);
    break;
  case PRAGMA_PACK_POP:
    if (hasValue && label) {
      SourceMgr_reportWarning(
          sm, loc, WARN_NONE, "specifying both a name and alignment to 'pop' is undefined");
    }
    if (pp->count_ == 0)
      SourceMgr_reportWarning(sm, loc, WARN_NONE, "#pragma pack(pop, ...) failed: stack empty");
    else
      pop(pp, sm, loc, label);
    break;
  }
  if (hasValue)
    give(pp, loc, true, value);
}

void PragmaPack_includeEntered(PragmaPack *pp) {
  if (pp->includeCount_ == pp->includeCapacity_) {
    pp->includeCapacity_ = pp->includeCapacity_ ? 2 * pp->includeCapacity_ : 8;
    pp->includes_ = xrealloc(pp->includes_, pp->includeCapacity_ * sizeof(PragmaPackState));
  }
  pp->includes_[pp->includeCount_++] = pp->current_;
}

void PragmaPack_includeLeft(PragmaPack *pp, SourceMgr *sm, SMLoc includeLoc) {
  // A file entered before the parser set its observer was never noted: nothing to compare.
  if (pp->includeCount_ == 0)
    return;
  const PragmaPackState *before = &pp->includes_[--pp->includeCount_];
  if (before->set == pp->current_.set && before->value == pp->current_.value)
    return;
  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING,
      .warningId = WARN_PRAGMA_PACK,
      .message = "the current #pragma pack alignment value is modified in the included file",
      .primaryLoc = includeLoc};
  DiagnosticInfo_addSecondaryLoc(
      &info, pp->current_.loc, "previous '#pragma pack' directive that modifies alignment is here");
  SourceMgr_reportDiagnostic(sm, &info);
}

void PragmaPack_reportUnterminated(const PragmaPack *pp, SourceMgr *sm) {
  for (size_t i = pp->count_; i > 0; --i) {
    DiagnosticInfo info = {
        .kind = DIAG_KIND_WARNING,
        .warningId = WARN_PRAGMA_PACK,
        .message = "unterminated '#pragma pack (push, ...)' at end of file",
        .primaryLoc = pp->stack_[i - 1].pushLoc};
    if (i == pp->count_ && !pp->current_.set) {
      DiagnosticInfo_addSecondaryLoc(
          &info,
          pp->current_.loc,
          "did you intend to use '#pragma pack (pop)' instead of '#pragma pack()'?");
    }
    SourceMgr_reportDiagnostic(sm, &info);
  }
}

unsigned PragmaPack_current(const PragmaPack *pp) {
  return pp->current_.value;
}
