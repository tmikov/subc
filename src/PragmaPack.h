#ifndef PRAGMAPACK_H
#define PRAGMAPACK_H

/// \file PragmaPack.h
/// The `#pragma pack` state of one translation unit: the current value and the stack that
/// `push` and `pop` work on, as Clang 18 keeps them, but for one case on the Linux targets.
///
/// The value caps the alignment of the members of the records laid out while it is in force
/// (see RecordAttrs). `pack(N)` sets it, `pack()` and `pack(0)` reset it to none, `pack(push[,
/// label][, N])` pushes it (with the label) and then sets N if given, `pack(pop[, label][, N])`
/// pops one entry (or down to the newest entry with the label, removing it too) and then sets N
/// if given. A pop to a label that is not on the stack is the case where the compilers differ:
/// on the macOS targets it is ignored silently, as Clang does (the stack and the value stay as
/// they were); on the Linux targets it pops one entry with a warning, as GCC 13 does (after
/// `pack(push, a, 1)`, `pack(pop, b)` gives `struct { char c; long l; }` `l` at 8 with GCC, at 1
/// with Clang). Either way N, if given, is still set.

#include "SourceMgr.h"
#include "StringTable.h"
#include "Target.h"
#include "TokenStream.h"

#include <stdbool.h>
#include <stddef.h>

/// The value in force and what gave it.
typedef struct PragmaPackState {
  /// Where the pragma that gave the value names `pack`; NULL before any.
  SMLoc loc;
  /// The value: 0 for none, else 1, 2, 4, 8 or 16.
  unsigned value;
  /// Whether a value was set: `pack(0)` sets one, which is not the state `pack()` gives, though
  /// neither packs anything.
  bool set;
} PragmaPackState;

/// An entry of the `#pragma pack` stack.
typedef struct PragmaPackSlot {
  /// The label of the push, or NULL.
  const UniqString *label;
  /// Where the pragma that pushed it names `pack`, or the `_Pragma` of an operator.
  SMLoc pushLoc;
  /// The state when it was pushed.
  PragmaPackState state;
} PragmaPackSlot;

/// The `#pragma pack` state of one translation unit. All fields are private.
typedef struct PragmaPack {
  /// Whether a pop to a label that is not on the stack pops one entry, as GCC does.
  bool popUnknownLabel_;
  /// The current state.
  PragmaPackState current_;
  /// The stack, oldest first; NULL while it has never held an entry.
  PragmaPackSlot *stack_;
  /// The number of entries of the stack.
  size_t count_;
  /// The number of entries \c stack_ has room for.
  size_t capacity_;
  /// The state at the entry of each included file being read, the innermost last; NULL while
  /// none has been entered.
  PragmaPackState *includes_;
  /// The number of entries of \c includes_.
  size_t includeCount_;
  /// The number of entries \c includes_ has room for.
  size_t includeCapacity_;
} PragmaPack;

/// Initialize the state of a translation unit: no value, an empty stack.
///
/// \param pp The state to initialize (must not be NULL).
/// \param target The target, which decides the one case where GCC and Clang differ (must not
///   be NULL).
void PragmaPack_init(PragmaPack *pp, const Target *target);

/// Free the state's memory.
///
/// \param pp The state (must not be NULL).
void PragmaPack_done(PragmaPack *pp);

/// Apply one `#pragma pack`, as Clang 18 does, with its warnings (WARN_NONE):
/// - a value other than 0, 1, 2, 4, 8 and 16: `expected #pragma pack parameter to be '1', '2',
///   '4', '8', or '16'`, and nothing else is done;
/// - `show`: `value of #pragma pack(show) == N`, N being 8 when there is no value (Clang
///   shows 8 on all four targets);
/// - `pop` with both a label and a value: `specifying both a name and alignment to 'pop' is
///   undefined`;
/// - `pop` on an empty stack: `#pragma pack(pop, ...) failed: stack empty`, and the value stays
///   (a value given with the pop is still set);
/// - on the Linux targets, `pop` with a label that is not on a stack that is not empty, GCC's
///   warning: `'#pragma pack(pop, b)' encountered without matching '#pragma pack(push, b)'`.
///
/// \param pp The state (must not be NULL).
/// \param sm Receives the warnings (must not be NULL).
/// \param loc Where the warnings go: the word `pack`, or the `_Pragma` of an operator.
/// \param action What the pragma does.
/// \param hasValue Whether a value was written (always for PRAGMA_PACK_SET; never for
///   PRAGMA_PACK_RESET and PRAGMA_PACK_SHOW).
/// \param value The value written, if \p hasValue.
/// \param label The label of a push or a pop, or NULL.
void PragmaPack_apply(
    PragmaPack *pp,
    SourceMgr *sm,
    SMLoc loc,
    PragmaPackAction action,
    bool hasValue,
    unsigned value,
    const UniqString *label);

/// Note the state at the entry of an included file.
///
/// \param pp The state (must not be NULL).
void PragmaPack_includeEntered(PragmaPack *pp);

/// At the end of the included file entered last, warn, as Clang does (WARN_PRAGMA_PACK), if it
/// left the state other than it found it: `the current #pragma pack alignment value is modified
/// in the included file` at the #include, with the note `previous '#pragma pack' directive that
/// modifies alignment is here` at the pragma that gave the value. A file left that was not
/// noted by PragmaPack_includeEntered() (one entered before the observer was set) is left
/// without a warning.
///
/// \param pp The state (must not be NULL).
/// \param sm Receives the warning (must not be NULL).
/// \param includeLoc Where the #include names the file.
void PragmaPack_includeLeft(PragmaPack *pp, SourceMgr *sm, SMLoc includeLoc);

/// At the end of the translation unit, warn, as Clang does (WARN_PRAGMA_PACK), at each push
/// still on the stack, the newest first: `unterminated '#pragma pack (push, ...)' at end of
/// file`; the newest with the note `did you intend to use '#pragma pack (pop)' instead of
/// '#pragma pack()'?` at the pragma that gave the value in force when that value is the default
/// one (`pack()` gives it, `pack(0)` does not), the note without a location when no pragma gave
/// it.
///
/// \param pp The state (must not be NULL).
/// \param sm Receives the warnings (must not be NULL).
void PragmaPack_reportUnterminated(const PragmaPack *pp, SourceMgr *sm);

/// \param pp The state (must not be NULL).
/// \return the current value: 0 for no packing, else 1, 2, 4, 8 or 16.
unsigned PragmaPack_current(const PragmaPack *pp);

#endif // PRAGMAPACK_H
