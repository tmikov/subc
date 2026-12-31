/// \file SemaConstUnknown.c
/// Whether a node has a value at all, where a value this host cannot compute decides it (see
/// NodeResult::undecidedCause and SemaConst.c), and whether one has none only for such a reason
/// (NodeResult::notComputed).

#include "SemaConstInternal.h"

/// \param r A result.
/// \return the floating type whose format this host lacks, if \p r has a value that is unknown for
///   that; otherwise its type is NULL.
static QualType unknownCause(const NodeResult *r) {
  return r->hasValue && !ConstValue_isKnown(&r->value) ? r->value.unknownCause
                                                       : (QualType){NULL, 0};
}

/// \param r The result of an operand that is not evaluated if another one has some value.
/// \param decider The cause of that value's being unknown, not NULL.
/// \return NodeResult::undecidedCause of the two.
static QualType undecidedOperand(const NodeResult *r, QualType decider) {
  return r->hasValue ? r->undecidedCause : decider;
}

/// \param id The builtin of a call that has a value.
/// \param kids The results of its children (see SemaConst_builtinChildCount()), none of them with a
///   NodeResult::undecidedCause.
/// \param count Their number.
/// \return the NodeResult::undecidedCause of the call: of a builtin that has no result for some
///   value of an argument this host cannot compute.
static QualType undecidedCall(BuiltinId id, const NodeResult *kids, unsigned count) {
  const QualType none = {NULL, 0};
  const NodeResult *decider;
  switch (id) {
  case BUILTIN_CLZ:
  case BUILTIN_CTZ:
    // Of 0.
    decider = &kids[0];
    break;
  case BUILTIN_ALIGN_UP:
  case BUILTIN_ALIGN_DOWN:
  case BUILTIN_IS_ALIGNED:
    // For an alignment that is not a power of 2.
    decider = &kids[1];
    break;
  case BUILTIN_STRNCMP:
  case BUILTIN_MEMCMP:
    // Past the end of an object.
    decider = &kids[2];
    break;
  case BUILTIN_FPCLASSIFY: {
    // Where the argument selected has no value.
    bool all = true;
    for (unsigned i = 1; i < count; ++i)
      all = all && kids[i].hasValue;
    if (all)
      return none;
    decider = &kids[0];
    break;
  }
  default:
    return none;
  }
  return count && !ConstValue_isKnown(&decider->value) ? decider->value.unknownCause : none;
}

QualType SemaConst_undecidedCause(const Expr *e, const NodeResult *kids, unsigned count) {
  const QualType none = {NULL, 0};
  // The operand of `&&`, `||` and `?:` that is not selected does not matter.
  bool isLogical =
      e->kind == EXPR_BINARY && (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR);
  if (isLogical || e->kind == EXPR_CONDITIONAL) {
    if (kids[0].undecidedCause.type)
      return kids[0].undecidedCause;
    QualType cause = unknownCause(&kids[0]);
    if (cause.type) {
      QualType second = undecidedOperand(&kids[1], cause);
      return second.type || isLogical ? second : undecidedOperand(&kids[2], cause);
    }
    bool truth = false;
    SemaConst_truth(&kids[0], &truth);
    if (isLogical)
      return truth == (e->u.binary.op == EXPR_OP_LAND) ? kids[1].undecidedCause : none;
    return kids[truth ? 1 : 2].undecidedCause;
  }
  for (unsigned i = 0; i < count; ++i) {
    if (kids[i].hasValue && kids[i].undecidedCause.type)
      return kids[i].undecidedCause;
  }
  if (e->kind == EXPR_BINARY && SemaConst_isIntegerDivision(e))
    return unknownCause(&kids[1]);
  if (e->kind == EXPR_CALL)
    return undecidedCall(SemaConst_calledBuiltin(e), kids, count);
  return none;
}

/// \param r The result of an operand that a node without a value needs.
/// \return whether it is one that subc does not compute, or that this host cannot.
static bool isOperandNotComputed(const NodeResult *r) {
  return r->hasValue ? !ConstValue_isKnown(&r->value) : r->notComputed;
}

bool SemaConst_isNotComputed(const Expr *e, const NodeResult *kids, unsigned count) {
  bool truth;
  if (e->kind == EXPR_CONDITIONAL)
    return isOperandNotComputed(&kids[SemaConst_truth(&kids[0], &truth) ? (truth ? 1 : 2) : 0]);
  if (e->kind == EXPR_BINARY) {
    ExprOp op = e->u.binary.op;
    // The left operand of a comma is passed over.
    if (op == EXPR_OP_COMMA)
      return isOperandNotComputed(&kids[kids[1].hasValue ? 0 : 1]);
    // That of `&&` and `||` may decide it.
    if (op == EXPR_OP_LAND || op == EXPR_OP_LOR)
      return isOperandNotComputed(&kids[0]) || isOperandNotComputed(&kids[1]);
    if (SemaConst_isIntegerDivision(e) && SemaConst_truth(&kids[1], &truth) && !truth)
      return false;
  }
  bool any = false;
  for (unsigned i = 0; i < count; ++i) {
    // One that has none for Clang either decides it.
    if (!kids[i].hasValue && !kids[i].notComputed)
      return false;
    any = any || isOperandNotComputed(&kids[i]);
  }
  return any;
}
