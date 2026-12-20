#ifndef SEMAEXPRINTERNAL_H
#define SEMAEXPRINTERNAL_H

/// \file SemaExprInternal.h
/// What the files of sema's expressions share (SemaExpr.c, SemaExprWarn.c, SemaConst.c): the
/// warnings about operators, called as the nodes are made, and the folding they need. Not part
/// of sema's interface; named `Sema_*` as it is (see Sema.h).

#include "SemaExpr.h"

/// Clang's DiagnoseBinOpPrecedence() for the warnings on by default: a comparison as an operand
/// of `&`, `^` or `|` (`& has lower precedence than ==; == will be evaluated first`, with two
/// notes), and `+` or `-` as an operand of a shift (`operator '<<' has lower precedence than
/// '+'; '+' will be evaluated first`, with a note). The operands are as written: parentheses
/// silence them.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand, before its conversions.
/// \param rhs The right operand, before its conversions.
void Sema_warnPrecedence(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's diagnoseLogicalNotOnLHSofCheck(): `!x` as the left operand of a comparison or of
/// `&`, where neither x nor the right operand is known to be 0 or 1: `logical not is only
/// applied to the left hand side of this comparison` (`bitwise operator`), with two notes.
///
/// \param s The state.
/// \param op The operator: a comparison or EXPR_OP_AND.
/// \param lhs The left operand.
/// \param rhs The right operand.
void Sema_warnLogicalNot(Sema *s, ExprOp op, const Expr *lhs, const Expr *rhs);

/// Clang's warning for `&&` or `||` whose left operand is an integer (not `_Bool`) and whose
/// right operand folds to a value other than 0 and 1: `use of logical '&&' with constant
/// operand` and the notes `use '&' for a bitwise operation`, `remove constant to silence this
/// warning` (the last for `&&` only). Not for an operator in a macro expansion, nor when either
/// operand is an enumeration constant whose value is not 0 or 1.
///
/// \param s The state.
/// \param op EXPR_OP_LAND or EXPR_OP_LOR.
/// \param opLoc The operator.
/// \param lhs The left operand, before its conversions.
/// \param rhs The right operand, before its conversions.
void Sema_warnConstantLogicalOperand(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs);

/// Clang's diagnoseXorMisusedAsPow(): `2 ^ N` or `10 ^ N` with integer literals written in
/// decimal, which may have meant a power: `result of '2 ^ 3' is 1; did you mean '1 << 3' (8)?`
/// (`'1LL << N'` when `1 << N` overflows, `exponentiation` for N = 64, nothing beyond), `result
/// of '10 ^ 3' is 9; did you mean '1e3'?`, with the note `replace expression with '0x2 ^ 3' to
/// silence this warning`. The operands are the converted ones: a conversion or parentheses
/// silence it, and so does an operator in a macro expansion or two operands that both are.
///
/// \param s The state.
/// \param opLoc The `^`.
/// \param lhs The converted left operand.
/// \param rhs The converted right operand.
void Sema_warnXorAsPow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Clang's checks of the conversion of the condition of `?:` to a boolean (its
/// CheckImplicitConversion() to `_Bool`): a floating literal (or its negation) other than 0 and
/// 1, `implicit conversion from 'double' to '_Bool' changes value from 2 to true`; and, from its
/// DiagnoseIntInBoolContext(), a shift of integer literals
/// whose value is known, `converting the result of '<<' to a boolean always evaluates to true`
/// (`false`), and a conditional whose second and third operands are integer literals not both 0
/// or 1, none of them 0: `converting the result of '?:' with integer constants to a boolean
/// always evaluates to 'true'`. Parentheses and implicit conversions are looked through, a cast
/// is not.
///
/// \param s The state.
/// \param cond The condition, before its conversion.
void Sema_warnCondition(Sema *s, const Expr *cond);

/// Clang's DiagnoseUnusedExprResult() for the left operand of a comma, whose value is unused: a
/// comparison is `relational comparison result unused` (`equality`, `inequality`) at its
/// operator; anything else that has no effect is `left operand of comma operator has no
/// effect`, at the operator (or the `(` of a cast, the keyword of `sizeof`, the literal) of the
/// part whose value is unused, looked for through parentheses, implicit conversions,
/// `__extension__`, the right operand of a comma and the third operand of a conditional. Not
/// in the operand of `sizeof` or `_Alignof`, which is not evaluated, nor for an expression
/// written in the replacement list of a macro.
///
/// \param s The state.
/// \param lhs The left operand.
void Sema_warnUnusedLeft(Sema *s, const Expr *lhs);

/// Clang's DiagnoseBadShiftValues() for its warning on by default in every context: a `<<`
/// whose operands both fold (see Sema_foldConstant()), the right one to a count below the width of
/// the left one's type, the left one to a value that is signed and not negative, whose result
/// loses bits beyond the sign bit: `signed shift result (0x200000000) requires 35 bits to
/// represent, but 'int' only has 32 bits`. Its other warnings are given only where Clang's
/// runtime warnings are (not in the constant expressions of declarations), or are off by
/// default.
///
/// \param s The state.
/// \param opLoc The `<<`.
/// \param lhs The promoted left operand.
/// \param rhs The promoted right operand.
void Sema_warnShiftOverflow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs);

/// Fold \p e to an integer as Clang's EvaluateAsInt() folds an operand for a warning: without a
/// diagnostic, evaluated as Sema_checkConstant() evaluates it, failing if the evaluation fails
/// (an operand that is not a constant, a division by zero), meets undefined behaviour (an
/// overflow, a conversion out of range), or depends on a value this host cannot compute. A
/// shift count out of range folds, as in Clang.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
bool Sema_foldConstant(Sema *s, const Expr *e, ConstValue *out);

/// Evaluate \p e as Clang's EvaluateAsRValue() does for a note: without a diagnostic, as
/// Sema_checkConstant() evaluates it, failing if the evaluation fails (an operand that is not a
/// constant, a division by zero) or depends on a value this host cannot compute; a result of
/// undefined behaviour (an overflow) is given, as Clang gives it.
///
/// \param s The state.
/// \param e An expression.
/// \param out Receives the value, an integer or a floating value.
/// \return whether \p e has a value.
bool Sema_evaluateConstant(Sema *s, const Expr *e, ConstValue *out);

#endif // SEMAEXPRINTERNAL_H
