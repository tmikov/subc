#ifndef SEMA_CONTEXT_H
#define SEMA_CONTEXT_H

/// \file SemaContext.h
/// Whether the expression being parsed is evaluated, as Clang has it (its
/// ExpressionEvaluationContext): one value, which the parser saves and sets where a place starts
/// that is evaluated otherwise than what is around it (Sema_enterContext()), and sets back at its
/// end (Sema_leaveContext()).
///
/// A `sizeof` whose operand is a variably modified type runs it, and so does a `typeof`. Clang
/// learns that at the end of the operand, and then builds it a second time (its TreeTransform),
/// with what is in it, and gives then the warnings of what runs. subc does not build it again: what
/// the second time would give is put on a stack while the operand is parsed (Sema::again_,
/// SemaWaiting.c), and is given at the end or not (Sema_finishOperand()). What an operand has there
/// stays for the `sizeof` around it.

#include <stdbool.h>

/// How an expression is evaluated.
typedef enum EvalKind {
  /// Not at all: the operand of `sizeof`, `_Alignof` or `typeof`, the controlling expression of
  /// `_Generic`. Clang's warnings about unused values are not given there.
  EVAL_UNEVALUATED,
  /// During the translation: the constant expressions of declarations (bounds, enumerators,
  /// bit-field widths, `_Static_assert`). Clang's warnings about what an operator does when it runs
  /// (a division by zero, a shift count out of range, an index out of bounds) are not given.
  EVAL_CONSTANT,
  /// When the program runs, as far as it is reached: an initializer, an expression in a function
  /// body.
  EVAL_EVALUATED,
} EvalKind;

/// How an expression is evaluated when Clang builds it again, with the operand it is in.
typedef enum EvalAgain {
  /// It is in no operand of `sizeof`, or in a part that is not built again.
  EVAL_AGAIN_NEVER,
  /// Not at all.
  EVAL_AGAIN_UNEVALUATED,
  /// As a constant expression: it is in the bound of an array of constant length.
  EVAL_AGAIN_CONSTANT,
  /// It depends on what it is in, which is not known before its end: the bound of an array, or the
  /// operand of a `sizeof`, which is evaluated as what is around it if it runs, else not at all.
  EVAL_AGAIN_OPEN,
  /// It is evaluated: it is in the bound of an array of variable length.
  EVAL_AGAIN_EVALUATED,
} EvalAgain;

/// How the expression being parsed is evaluated. The one between declarations is {EVAL_CONSTANT,
/// EVAL_AGAIN_NEVER, false}.
typedef struct EvalContext {
  /// Where it is written.
  EvalKind kind;
  /// When it is built again.
  EvalAgain again;
  /// Whether the warnings about what the program does wait for the end of the function body: in
  /// one, but not in a structure or union defined in it.
  bool waits;
} EvalContext;

/// A place that is evaluated in a way of its own.
typedef enum EvalPlace {
  /// The body of a function.
  EVAL_PLACE_BODY,
  /// An initializer.
  EVAL_PLACE_INITIALIZER,
  /// A constant expression.
  EVAL_PLACE_CONSTANT,
  /// The body of a structure or union, which is not built again.
  EVAL_PLACE_RECORD,
  /// The body of an enumeration, or an argument of an attribute: constant expressions that are not
  /// built again.
  EVAL_PLACE_ONCE,
  /// The operand of `sizeof` or `_Alignof`, a type name or an expression, or of `typeof`, an
  /// expression. Whether it runs is known at its end.
  EVAL_PLACE_OPERAND,
  /// The controlling expression of `_Generic`, which Clang takes for evaluated the second time.
  EVAL_PLACE_CONTROL,
  /// The bound of an array.
  EVAL_PLACE_BOUND,
} EvalPlace;

#endif // SEMA_CONTEXT_H
