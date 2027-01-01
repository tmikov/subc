#ifndef SEMAFLOW_H
#define SEMAFLOW_H

/// \file SemaFlow.h
/// Where control comes in a function body, as Clang's graph of it (its CFG) has it: what a
/// condition is known to be before it runs (SemaFlowCond.c), and the walk over the body that finds
/// what is reached (SemaFlow.c).

#include "Sema.h"
#include "Stmt.h"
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
  /// Perhaps a constant for Clang, so that it is always false or always true; subc does not know
  /// (see Sema_hasUnknownValue()).
  FLOW_NOT_COMPUTED,
} FlowTruth;

/// What \p cond is as the condition of a statement or of `?:`, or as an operand of `&&` or `||`,
/// by the rules of Clang's graph (CFGBuilder::tryEvaluateBool()): those of single operators, then
/// the value the constant evaluator finds with side effects ignored.
///
/// \param s The state.
/// \param cond The condition, before its conversion.
/// \return what it is.
FlowTruth Sema_conditionTruth(Sema *s, const Expr *cond);

/// What the constant evaluator finds of \p cond, with side effects ignored: nothing of the rules of
/// Sema_conditionTruth().
///
/// \param s The state.
/// \param cond An expression of scalar type.
/// \return what it is.
FlowTruth Sema_constantTruth(Sema *s, const Expr *cond);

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

/// What a walk knows of an expression or a statement, as the value of its entry in a table of marks
/// (`(void *)(uintptr_t)mark`). That of a node the walk comes to at several places is the greatest.
typedef enum FlowMark {
  /// The walk never came to it, as Clang's graph does not contain it: it counts as reached.
  FLOW_NOT_MET,
  /// Only where control does not come, or where it comes only if a constant that is not known is
  /// true, or only if it is false (FLOW_NOT_COMPUTED).
  FLOW_DEAD,
  /// Control comes to it.
  FLOW_REACHED,
} FlowMark;

/// What a walk over a function body found.
typedef struct FlowResult {
  /// Control reaches the closing brace of the function, whatever the constants are that are not
  /// known.
  bool reachesEnd;
  /// A `return` or a call that does not return is reached, perhaps only for some value of a
  /// constant that is not known (but for one that a `switch` selects by).
  bool leavesElsewhere;
} FlowResult;

/// Walk over a function body as control goes (see SemaFlow.c).
///
/// \param s The state.
/// \param body The body, without an error in it.
/// \param casesLive Control comes to every `case` and `default`, wherever its `switch` stands (for
///   the annotations `fallthrough`).
/// \param marks The nodes of interest by their addresses, expressions (as
///   Expr_ignoreParensAndSelections() finds them) or statements, each FLOW_NOT_MET; the walk sets
///   their marks. An expression is reached if control leaves it, a statement if control comes to
///   it (to a loop, from before it). The caller owns the table; it may be empty.
/// \param result Receives what was found.
void Sema_analyzeFlow(
    Sema *s,
    const Stmt *body,
    bool casesLive,
    UintptrVoidTable *marks,
    FlowResult *result);

#endif // SEMAFLOW_H
