/// \file SemaConstAddress.c
/// The lvalues and addresses of the constant evaluator (see SemaConst.c): what a reference to
/// an object or function, a string literal, a subscript, a member access, `&` and `*` designate,
/// the conversions of pointers and of addresses converted to integers, pointer arithmetic and
/// comparisons, as Clang 18's evaluator does them in C, with the notes it gives (ConstAddress.c
/// holds the operations themselves, SemaConstRead.c the reads of the objects).

#include "SemaConstInternal.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

void SemaConst_startDetail(ConstDetail *d) {
  memset(d, 0, sizeof(*d));
  d->hasValue = true;
}

void SemaConst_noValue(NodeResult *r) {
  r->ice = ICE_NO;
  r->hasValue = false;
}

void SemaConst_addressValue(NodeResult *r, QualType type, const ConstAddress *a) {
  r->ice = ICE_NO;
  r->hasValue = true;
  ConstValue_initAddress(&r->value, type, a);
}

bool SemaConst_elementSize(QualType t, uint64_t *size) {
  if (Sema_isVoidObject(t) || QualType_kind(t) == TY_FUNCTION) {
    *size = 1;
    return true;
  }
  if (!QualType_hasConstantSize(t) || QualType_isTooLarge(t))
    return false;
  *size = QualType_sizeOf(t);
  return true;
}

/// \param tt The table.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits.
static unsigned integerWidth(TypeTable *tt, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(tt, QualType_kind(t));
}

bool SemaConst_truth(const NodeResult *r, bool *truth) {
  ConstDetail detail;
  return r->hasValue && ConstValue_isKnown(&r->value) &&
      ConstValue_isTrue(&r->value, truth, &detail) == CONST_PROBLEM_NONE && detail.hasValue;
}

void SemaConst_enter(Evaluation *ev, const Expr *e) {
  if (e->kind != EXPR_CAST && e->kind != EXPR_IMPLICIT_CAST)
    return;
  CastKind k = e->u.cast.castKind;
  if (k != CAST_POINTER_TO_INTEGRAL && k != CAST_INTEGRAL_TO_POINTER)
    return;
  ConstDetail d;
  SemaConst_startDetail(&d);
  d.problem = CONST_PROBLEM_INVALID_CAST;
  SemaConst_record(ev, true, CONST_PROBLEM_INVALID_CAST, &d, SemaConst_exprLoc(e), NULL);
}

// ---------------------------------------------------------------------------------------------
// Lvalues

/// A subscript: the pointer operand moved by the index (Clang's HandleLValueArrayAdjustment()).
///
/// \param ev The evaluation.
/// \param e The subscript.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands, in the order written.
/// \param r Receives its result.
static void subscriptNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  bool swapped = e->u.subscript.swapped;
  const NodeResult *ptr = &kids[swapped ? 1 : 0], *idx = &kids[swapped ? 0 : 1];
  const Expr *idxExpr = swapped ? e->u.subscript.lhs : e->u.subscript.rhs;
  SemaConst_noValue(r);
  if (!ptr->hasValue || !idx->hasValue || ptr->value.kind != CONST_VALUE_ADDRESS)
    return;
  if (idx->value.kind != CONST_VALUE_INT || !ConstValue_isKnown(&idx->value)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(idxExpr));
    return;
  }
  uint64_t size;
  if (!SemaConst_elementSize(e->type, &size)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    return;
  }
  ConstAddress a = ptr->value.u.a;
  ConstDetail d;
  ConstProblem p = ConstAddress_adjust(ev->s->cur, &a, ConstValue_int(&idx->value), size, &d);
  SemaConst_record(ev, evaluated, p, &d, SemaConst_exprLoc(e), NULL);
  SemaConst_addressValue(r, e->type, &a);
}

/// A member access: the member of the structure or union designated, or pointed to.
///
/// \param ev The evaluation.
/// \param e The member access.
/// \param evaluated Whether it is evaluated.
/// \param base The result of its operand.
/// \param r Receives its result.
static void
memberNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *base, NodeResult *r) {
  SemaConst_noValue(r);
  if (!base->hasValue)
    return;
  if (RecordType_isInvalid(e->u.member.record)) {
    // As in Clang, the members of a record with an error in it have no addresses, and nothing
    // says so.
    SemaConst_recordFailure(ev, evaluated, NULL);
    return;
  }
  if (base->value.kind != CONST_VALUE_ADDRESS) {
    // A structure or union that is not an object: no value of the evaluator's.
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  ConstAddress a = base->value.u.a;
  ConstDetail d;
  ConstProblem p =
      ConstAddress_member(ev->s->cur, &a, e->u.member.record, e->u.member.memberIndex, &d);
  if (!d.hasValue)
    return;
  SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
  if (e->category == VALUE_RVALUE && QualType_kind(e->type) == TY_ATOMIC)
    // Clang does not convert it to the value it holds.
    SemaConst_recordFailure(ev, evaluated, e->loc);
  else if (e->category == VALUE_RVALUE && !SemaConst_isAggregate(e->type))
    SemaConst_readAddress(ev, evaluated, &a, e->type, e->loc, r, NULL);
  else
    SemaConst_addressValue(r, e->type, &a);
}

void SemaConst_lvalueNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  ConstAddress a;
  switch (e->kind) {
  case EXPR_DECL_REF:
    ConstAddress_initDecl(&a, e->u.declRef.decl, e->type);
    SemaConst_addressValue(r, e->type, &a);
    return;
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
    ConstAddress_initString(&a, e);
    SemaConst_addressValue(r, e->type, &a);
    return;
  case EXPR_COMPOUND_LITERAL:
    ConstAddress_initCompoundLiteral(&a, e->u.compound.object);
    SemaConst_addressValue(r, e->type, &a);
    return;
  case EXPR_SUBSCRIPT:
    subscriptNode(ev, e, evaluated, kids, r);
    return;
  case EXPR_MEMBER:
    memberNode(ev, e, evaluated, &kids[0], r);
    return;
  default:
    // `&` of an lvalue, `*` of a pointer: the same address, of the node's type.
    assert(e->kind == EXPR_UNARY && "& or *");
    *r = kids[0];
    r->ice = ICE_NO;
    if (r->hasValue && r->value.kind == CONST_VALUE_ADDRESS)
      r->value.type = e->type;
    else
      r->hasValue = false;
    return;
  }
}

// ---------------------------------------------------------------------------------------------
// Conversions

/// Record a conversion between object pointers, Clang's note for one to another type than
/// `void *`, and make the path unknown.
///
/// \param ev The evaluation.
/// \param e The conversion.
/// \param evaluated Whether it is evaluated.
/// \param a The address converted.
static void bitCast(Evaluation *ev, const Expr *e, bool evaluated, ConstAddress *a) {
  QualType from = e->u.cast.operand->type, to = QualType_valueType(e->type);
  if (QualType_kind(to) == TY_POINTER && QualType_kind(PointerType_pointee(to)) == TY_VOID)
    return;
  ConstDetail d;
  SemaConst_startDetail(&d);
  d.problem = CONST_PROBLEM_INVALID_CAST;
  if (QualType_kind(from) == TY_POINTER && QualType_kind(PointerType_pointee(from)) == TY_VOID) {
    d.castFrom = from;
    d.castFromValid = !a->invalid && !a->isNull;
  }
  SemaConst_record(ev, evaluated, CONST_PROBLEM_INVALID_CAST, &d, SemaConst_exprLoc(e), NULL);
  ConstAddress_invalidate(a);
}

/// A pointer converted to an integer (Clang's CK_PointerToIntegral; its note was recorded on the
/// way down): an address with a base stays an address, if the integer has the pointer's width;
/// one without a base becomes its value.
///
/// \param ev The evaluation.
/// \param e The conversion.
/// \param evaluated Whether it is evaluated.
/// \param a The address converted.
/// \param r Receives the result.
static void
pointerToInteger(Evaluation *ev, const Expr *e, bool evaluated, ConstAddress a, NodeResult *r) {
  TypeTable *tt = ev->s->types;
  unsigned pointerBits = TypeTable_target(tt)->pointerSize * 8u;
  QualType type = QualType_valueType(e->type);
  if (a.baseKind != CONST_BASE_NONE) {
    if (integerWidth(tt, type) != pointerBits) {
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
      return;
    }
    ConstAddress_invalidate(&a);
    SemaConst_addressValue(r, type, &a);
    return;
  }
  uint64_t value = pointerBits >= 64 ? a.offset : a.offset & ((UINT64_C(1) << pointerBits) - 1);
  r->hasValue = true;
  ConstValue_initInt(&r->value, tt, type, Int128_fromU64(value));
}

/// \param r A result.
/// \param tt The table.
/// \param type An integer type.
/// \param a An address.
/// \return whether its truth is known; if so, \p r receives it as an integer of \p type.
static bool truthValue(NodeResult *r, TypeTable *tt, QualType type, const ConstAddress *a) {
  bool truth;
  if (!ConstAddress_isTrue(a, &truth))
    return false;
  r->hasValue = true;
  ConstValue_initInt(&r->value, tt, type, Int128_fromU64(truth));
  return true;
}

/// Give \p r the pointer an integer value converts to.
///
/// \param r The result.
/// \param tt The table.
/// \param v The value.
/// \param type The pointer type.
/// \return whether \p v is a known integer; otherwise nothing is done.
static bool
integerToPointer(NodeResult *r, const TypeTable *tt, const ConstValue *v, QualType type) {
  if (v->kind != CONST_VALUE_INT || !ConstValue_isKnown(v))
    return false;
  unsigned bits = TypeTable_target(tt)->pointerSize * 8u;
  uint64_t offset = ConstValue_int(v).lo;
  ConstAddress a;
  ConstAddress_initInteger(&a, bits >= 64 ? offset : offset & ((UINT64_C(1) << bits) - 1));
  SemaConst_addressValue(r, type, &a);
  return true;
}

bool SemaConst_addressCast(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  CastKind k = e->u.cast.castKind;
  const Expr *operand = e->u.cast.operand;
  // The evaluation has the values of atomic types with the types those hold.
  QualType type = QualType_valueType(e->type);
  bool operandAddress = a->hasValue && a->value.kind == CONST_VALUE_ADDRESS;
  if (k != CAST_LVALUE_TO_RVALUE && QualType_isArithmeticType(type) &&
      QualType_isArithmeticType(operand->type) && !operandAddress)
    return false;
  SemaConst_noValue(r);
  if (!a->hasValue) {
    if (k != CAST_NULL_TO_POINTER || !ev->ignoreSideEffects || !evaluated)
      return true;
    // A null pointer whatever the evaluation makes of the constant it is written as.
    ev->sideEffects = true;
  }
  ConstAddress addr;
  if (operandAddress)
    addr = a->value.u.a;
  ConstDetail d;
  switch (k) {
  case CAST_LVALUE_TO_RVALUE: {
    ConstMode mode = SemaConst_mode(ev, evaluated);
    if (operandAddress)
      SemaConst_readAddress(ev, evaluated, &addr, operand->type, operand->range.start, r, NULL);
    if (r->hasValue && SemaConst_isAggregate(type)) {
      // Read whole: its members are read from the object.
      if (!addr.readMode)
        addr.readMode = (unsigned char)(1 + mode);
      SemaConst_addressValue(r, type, &addr);
    }
    return true;
  }
  case CAST_TO_VOID:
    r->hasValue = true;
    r->value = a->value;
    return true;
  case CAST_NULL_TO_POINTER:
    ConstAddress_initNull(
        &addr, QualType_kind(type) == TY_POINTER ? PointerType_pointee(type) : type);
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_INTEGRAL_TO_POINTER:
    if (operandAddress)
      SemaConst_addressValue(r, type, &addr);
    else if (!integerToPointer(r, tt, &a->value, type))
      break;
    return true;
  default:
    break;
  }
  if (!operandAddress) {
    // A union, or a value of another kind than the conversion needs.
    if (k != CAST_TO_UNION)
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    return true;
  }
  switch (k) {
  case CAST_ARRAY_TO_POINTER_DECAY: {
    ConstProblem p = ConstAddress_decay(ev->s->cur, &addr, operand->type, &d);
    addr.isOfValue |= operand->category == VALUE_RVALUE;
    SemaConst_record(ev, evaluated, p, &d, SemaConst_exprLoc(e), NULL);
    SemaConst_addressValue(r, type, &addr);
    return true;
  }
  case CAST_FUNCTION_TO_POINTER_DECAY:
  case CAST_BUILTIN_FN_TO_FN_PTR:
  case CAST_NOOP:
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_BITCAST:
    bitCast(ev, e, evaluated, &addr);
    SemaConst_addressValue(r, type, &addr);
    return true;
  case CAST_POINTER_TO_BOOLEAN:
  case CAST_INTEGRAL_TO_BOOLEAN:
    truthValue(r, tt, type, &addr);
    return true;
  case CAST_POINTER_TO_INTEGRAL:
    pointerToInteger(ev, e, evaluated, addr, r);
    return true;
  case CAST_INTEGRAL:
    // Kept only by a conversion to an integer of the same width.
    if (integerWidth(tt, type) == integerWidth(tt, operand->type))
      SemaConst_addressValue(r, type, &addr);
    return true;
  default:
    // An integer is needed (Clang's EvaluateInteger()).
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(operand));
    return true;
  }
}

// ---------------------------------------------------------------------------------------------
// Operators

void SemaConst_addressUnary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    NodeResult *r) {
  SemaConst_noValue(r);
  if (e->u.unary.op == EXPR_OP_LNOT) {
    bool truth;
    if (!ConstAddress_isTrue(&a->value.u.a, &truth))
      return;
    r->hasValue = true;
    ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(!truth));
    return;
  }
  SemaConst_recordFailure(ev, evaluated, e->loc);
}

/// \param e An expression.
/// \return whether its type is a pointer type.
static bool isPointer(const Expr *e) {
  return QualType_kind(e->type) == TY_POINTER;
}

/// Pointer arithmetic: a pointer plus or minus an integer.
///
/// \param ev The evaluation.
/// \param e The operator.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands.
/// \param r Receives the result.
static void pointerArithmetic(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  bool ptrLeft = isPointer(e->u.binary.lhs);
  const ConstValue *ptr = &kids[ptrLeft ? 0 : 1].value, *idx = &kids[ptrLeft ? 1 : 0].value;
  const Expr *idxExpr = ptrLeft ? e->u.binary.rhs : e->u.binary.lhs;
  if (ptr->kind != CONST_VALUE_ADDRESS || idx->kind != CONST_VALUE_INT ||
      !ConstValue_isKnown(idx)) {
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(idxExpr));
    return;
  }
  uint64_t size;
  if (!SemaConst_elementSize(
          PointerType_pointee((ptrLeft ? e->u.binary.lhs : e->u.binary.rhs)->type), &size)) {
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  Int128 count = ConstValue_int(idx);
  if (e->u.binary.op == EXPR_OP_SUB)
    count = Int128_neg(count);
  ConstAddress a = ptr->u.a;
  ConstDetail d;
  ConstProblem p = ConstAddress_adjust(ev->s->cur, &a, count, size, &d);
  SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
  SemaConst_addressValue(r, e->type, &a);
}

/// The difference of two pointers.
///
/// \param ev The evaluation.
/// \param e The operator.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands.
/// \param r Receives the result.
static void pointerDifference(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  const ConstValue *a = &kids[0].value, *b = &kids[1].value;
  QualType pointee = PointerType_pointee(e->u.binary.lhs->type);
  uint64_t size;
  if (a->kind != CONST_VALUE_ADDRESS || b->kind != CONST_VALUE_ADDRESS ||
      !ConstAddress_sameBase(&a->u.a, &b->u.a) || !SemaConst_elementSize(pointee, &size)) {
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  ConstDetail d;
  ConstProblem p = ConstAddress_difference(
      ev->s->types, &a->u.a, &b->u.a, pointee, size, e->type, &r->value, &d);
  r->hasValue = d.hasValue;
  SemaConst_record(ev, evaluated, p, &d, e->loc, &r->value);
}

bool SemaConst_addressBinary(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  ExprOp op = e->u.binary.op;
  const ConstValue *a = &kids[0].value, *b = &kids[1].value;
  bool lhsPtr = isPointer(e->u.binary.lhs), rhsPtr = isPointer(e->u.binary.rhs);
  if (!lhsPtr && !rhsPtr && a->kind != CONST_VALUE_ADDRESS && b->kind != CONST_VALUE_ADDRESS)
    return false;
  SemaConst_noValue(r);
  if (isPointer(e)) {
    pointerArithmetic(ev, e, evaluated, kids, r);
    return true;
  }
  if (lhsPtr && rhsPtr && op == EXPR_OP_SUB) {
    pointerDifference(ev, e, evaluated, kids, r);
    return true;
  }
  if (lhsPtr && rhsPtr && ExprOp_isComparison(op)) {
    ConstDetail d;
    ConstProblem p = a->kind == CONST_VALUE_ADDRESS && b->kind == CONST_VALUE_ADDRESS
        ? ConstAddress_compare(
              ev->s->types,
              (ConstOp)(CONST_OP_LT + (op - EXPR_OP_LT)),
              a,
              b,
              e->type,
              &r->value,
              &d)
        : CONST_PROBLEM_NONE;
    if (a->kind != CONST_VALUE_ADDRESS || b->kind != CONST_VALUE_ADDRESS ||
        (!d.hasValue && p == CONST_PROBLEM_NONE)) {
      SemaConst_recordFailure(ev, evaluated, e->loc);
      return true;
    }
    r->hasValue = d.hasValue;
    SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
    return true;
  }
  // An address converted to an integer: only an integer added to it or subtracted from it keeps
  // it (Clang's `(unsigned long)&a + 4`); the difference of two is not a constant.
  bool addrLeft = a->kind == CONST_VALUE_ADDRESS, addrRight = b->kind == CONST_VALUE_ADDRESS;
  if ((op == EXPR_OP_ADD && addrLeft != addrRight) ||
      (op == EXPR_OP_SUB && addrLeft && !addrRight)) {
    const ConstValue *addr = addrLeft ? a : b, *n = addrLeft ? b : a;
    if (n->kind != CONST_VALUE_INT || !ConstValue_isKnown(n)) {
      SemaConst_recordFailure(ev, evaluated, e->loc);
      return true;
    }
    ConstAddress result = addr->u.a;
    uint64_t v = ConstValue_int(n).lo;
    result.offset = op == EXPR_OP_SUB ? result.offset - v : result.offset + v;
    SemaConst_addressValue(r, e->type, &result);
    return true;
  }
  if (!(op == EXPR_OP_SUB && addrLeft && addrRight))
    SemaConst_recordFailure(ev, evaluated, e->loc);
  return true;
}
