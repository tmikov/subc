/// \file SemaConstMemo.c
/// What the evaluations for warnings (Sema_foldForWarning(), Sema_evaluateForWarning()) remember of
/// the nodes they walked, so that warnings that ask for the value of each operand of a chain of
/// operators take linear time: a node without a value has a flag, a node that has one an entry of a
/// table, if it took more than a few nodes to compute. An operand that is not evaluated is walked
/// too: what is found of it has another entry.
///
/// Sema_isIntegerConstantExpr() remembers its results in the table as well, apart from the others:
/// `__builtin_constant_p` may have another value there. It passes over no side effect.
///
/// What such an evaluation makes of a node depends on the node, and on whether a side effect was
/// passed over before it: `__builtin_constant_p` is never 1 after one, however deep in the node it
/// is. So the flag, like the entry for it, is that of a node with none before it, and another entry
/// is for one with some. It does not depend on what the warning allows (FoldAllow), which is asked
/// of the whole once it is evaluated, as Clang does it.

#include "SemaConstInternal.h"

/// The least number of nodes whose evaluation is worth an entry: below it, evaluating them again is
/// cheaper than the table. It is more than the conversions that can be over an EXPR_OPAQUE_VALUE:
/// their value is that of a condition evaluated before, without what was recorded there, and is not
/// to be kept.
#define KEPT_NODES 8

/// What the evaluation of a node gave. That something in it failed though it has a value need not
/// be told: a side effect was passed over then.
typedef struct KeptValue {
  /// Its result.
  NodeResult result;
  /// Whether something in it was undefined behaviour (ConstEvalState::undefined).
  bool undefined;
  /// Whether a side effect was passed over in it or before it (Evaluation::sideEffects).
  bool sideEffects;
  /// Evaluation::passedNotComputed, likewise.
  bool passedNotComputed;
} KeptValue;

/// \param ev The evaluation.
/// \param f The frame of a node.
/// \param sideEffects Whether a side effect was passed over before it.
/// \return the key of its entry: a node is aligned, so the lowest three bits of its address are
///   free.
static uintptr_t keyOf(const Evaluation *ev, const EvalFrame *f, bool sideEffects) {
  unsigned kind = (sideEffects ? 1 : 0) | (ev->forWarning ? 0 : 2) | (f->evaluated ? 0 : 4);
  return (uintptr_t)f->e | kind;
}

/// \param f The frame of a node.
/// \return whether its result is that of the node wherever it is evaluated for its value (or, of an
///   lvalue, for its address), or wherever it is not evaluated: not as the operand of `&`, nor for
///   its base.
static bool isKept(const EvalFrame *f) {
  return !f->addressed && !f->unknownBase;
}

bool SemaConst_takeKept(Evaluation *ev, const EvalFrame *f, NodeResult *r) {
  const Expr *e = f->e;
  if (!Expr_hasFlag(e, EXPR_FLAG_NO_WARNED_VALUE | EXPR_FLAG_HAS_KEPT_VALUE) || !isKept(f))
    return false;
  if (ev->forWarning && f->evaluated && !ev->sideEffects &&
      Expr_hasFlag(e, EXPR_FLAG_NO_WARNED_VALUE)) {
    SemaConst_noValue(r);
    r->undecidedCause = (QualType){NULL, 0};
    r->notComputed = Expr_hasFlag(e, EXPR_FLAG_NOT_COMPUTED);
    ev->state.failed = true;
    return true;
  }
  UintptrVoidTableEntry *entry =
      UintptrVoidTable_find(&ev->s->warnedValues_, keyOf(ev, f, ev->sideEffects));
  if (!entry)
    return false;
  const KeptValue *kept = entry->value;
  // One that passed over side effects, which are not to be passed over here.
  if (f->foldsOnly && kept->sideEffects)
    return false;
  *r = kept->result;
  ev->state.failed = ev->state.failed || (f->evaluated && !r->hasValue);
  ev->state.undefined = ev->state.undefined || kept->undefined;
  ev->sideEffects = kept->sideEffects;
  ev->passedNotComputed = ev->passedNotComputed || kept->passedNotComputed;
  return true;
}

void SemaConst_keep(const Evaluation *ev, const EvalFrame *f, const NodeResult *r) {
  // What has no value where side effects are not passed over may have one elsewhere.
  if (!isKept(f) || (f->foldsOnly && !r->hasValue))
    return;
  // A memo: the nodes are the arena's, never in read-only storage.
  Expr *e = (Expr *)f->e;
  if (ev->forWarning && f->evaluated && !r->hasValue && !f->effectsBefore) {
    e->flags |= EXPR_FLAG_NO_WARNED_VALUE | (r->notComputed ? EXPR_FLAG_NOT_COMPUTED : 0);
    return;
  }
  if (ev->s->evaluatedNodes - f->nodesBefore < KEPT_NODES)
    return;
  KeptValue *kept = BumpAlloc_alloc(ev->s->cur, sizeof(*kept));
  *kept = (KeptValue){*r, ev->state.undefined, ev->sideEffects, ev->passedNotComputed};
  UintptrVoidTable_set(&ev->s->warnedValues_, keyOf(ev, f, f->effectsBefore), kept);
  e->flags |= EXPR_FLAG_HAS_KEPT_VALUE;
}

void Sema_forgetWarnedValues(Sema *s) {
  if (UintptrVoidTable_isEmpty(&s->warnedValues_))
    return;
  // Each declaration pays for what it kept alone: a large table is not cleared after each later
  // one.
  UintptrVoidTable_done(&s->warnedValues_);
  UintptrVoidTable_initWithCapacity(&s->warnedValues_, 8);
}
