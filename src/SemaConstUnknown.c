/// \file SemaConstUnknown.c
/// Whether a node has a value at all, where a value this host cannot compute decides it (see
/// NodeResult::undecidedCause and SemaConst.c), and whether one has none only for such a reason, or
/// as it goes by the size of an array whose bound is not computed (NodeResult::notComputed).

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

/// \param r The result of an operand.
/// \return whether it is an address in an object of a type whose size subc does not know.
static bool isInUnsizedObject(const NodeResult *r) {
  return r->hasValue && r->value.kind == CONST_VALUE_ADDRESS && r->value.u.a.baseType.type &&
      QualType_isSizeNotComputed(r->value.u.a.baseType);
}

/// \param r The result of an operand.
/// \return whether it is an address in an object or a function, and not a null pointer or a number.
static bool isInObject(const NodeResult *r) {
  return r->value.kind == CONST_VALUE_ADDRESS && r->value.u.a.baseKind != CONST_BASE_NONE;
}

/// \param r The result of an operand.
/// \return whether it is the number 0.
static bool isZero(const NodeResult *r) {
  return r->hasValue && r->value.kind == CONST_VALUE_INT && ConstValue_isKnown(&r->value) &&
      Int128_isZero(ConstValue_int(&r->value));
}

/// \param e An operand.
/// \return whether it is a pointer to a type whose size subc does not know.
static bool pointsToUnsized(const Expr *e) {
  return QualType_kind(e->type) == TY_POINTER &&
      QualType_isSizeNotComputed(PointerType_pointee(e->type));
}

bool SemaConst_goesByUnknownSize(const Expr *e, const NodeResult *kids, unsigned count) {
  if (e->kind == EXPR_SIZEOF)
    return QualType_isSizeNotComputed(e->u.trait.argType);
  if (e->kind != EXPR_BINARY && e->kind != EXPR_SUBSCRIPT && e->kind != EXPR_CALL)
    return false;
  bool inUnsized = false, hasZero = false;
  for (unsigned i = 0; i < count; ++i) {
    if (!kids[i].hasValue)
      return false;
    inUnsized = inUnsized || isInUnsizedObject(&kids[i]);
    hasZero = hasZero || isZero(&kids[i]);
  }
  // Whether the place reached is in the object.
  if (e->kind == EXPR_SUBSCRIPT)
    return QualType_isSizeNotComputed(e->type) || (inUnsized && !hasZero);
  if (e->kind == EXPR_CALL) {
    // The number of bytes left in it, and its alignment, which is that of a large array or not.
    BuiltinId id = inUnsized ? SemaConst_calledBuiltin(e) : BUILTIN_NONE;
    return id == BUILTIN_OBJECT_SIZE || id == BUILTIN_ALIGN_UP || id == BUILTIN_ALIGN_DOWN ||
        id == BUILTIN_IS_ALIGNED;
  }
  ExprOp op = e->u.binary.op;
  if (op == EXPR_OP_ADD || op == EXPR_OP_SUB)
    return pointsToUnsized(e->u.binary.lhs) || pointsToUnsized(e->u.binary.rhs) ||
        (inUnsized && !hasZero);
  // The end of one object may be where another one starts, and one without a size anywhere. Which
  // of two objects is first in memory is not known with a size either, and no object is at a null
  // pointer or a number, whatever its size.
  if (!inUnsized || (op != EXPR_OP_EQ && op != EXPR_OP_NE))
    return false;
  return isInObject(&kids[0]) && isInObject(&kids[1]) &&
      !ConstAddress_sameBase(&kids[0].value.u.a, &kids[1].value.u.a);
}
