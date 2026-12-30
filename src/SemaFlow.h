#ifndef SEMAFLOW_H
#define SEMAFLOW_H

/// \file SemaFlow.h
/// Where control comes in a function body, as Clang's graph of it (its CFG) has it: what a
/// condition is known to be before it runs (SemaFlowCond.c).

#include "Sema.h"
#include "UintptrVoidTable.h"

#include <stdbool.h>

/// What a condition is known to be before it runs.
typedef enum FlowTruth {
  /// Nothing: it is true or false when it runs.
  FLOW_UNKNOWN,
  /// Always false.
  FLOW_FALSE,
  /// Always true.
  FLOW_TRUE,
} FlowTruth;

/// What \p cond is as the condition of a statement or of `?:`, or as an operand of `&&` or `||`,
/// by the rules of Clang's graph (CFGBuilder::tryEvaluateBool()): those of single operators, then
/// the value the constant evaluator finds with side effects ignored.
///
/// \param s The state.
/// \param cond The condition, before its conversion.
/// \return what it is.
FlowTruth Sema_conditionTruth(Sema *s, const Expr *cond);

/// The conditions asked so far and what they are, so that each operator of `a && b && ...` is
/// answered once, from the answers for its operands. All fields are private.
typedef struct FlowTruths {
  /// The state.
  Sema *s_;
  /// The FlowTruth of each expression asked (`(void *)(uintptr_t)truth`), by its address.
  UintptrVoidTable known_;
} FlowTruths;

/// \param t The answers to initialize: none.
/// \param s The state; it must outlive \p t.
void FlowTruths_init(FlowTruths *t, Sema *s);

/// Free the memory of \p t.
///
/// \param t The answers.
void FlowTruths_done(FlowTruths *t);

/// Sema_conditionTruth(), asked once for each expression.
///
/// \param t The answers.
/// \param cond The condition.
/// \return what it is.
FlowTruth FlowTruths_ask(FlowTruths *t, const Expr *cond);

#endif // SEMAFLOW_H
