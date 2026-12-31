/// \file SemaConstObjectSize.c
/// `__builtin_object_size` and `__builtin_dynamic_object_size` in the constant evaluator (see
/// SemaConst.c), as Clang 18's evaluator folds them (its tryEvaluateBuiltinObjectSize()): the bytes
/// from an address to the end of the object it is in, or of the part of it. The address may be
/// behind side effects (`(n++, arr)`), which are not evaluated, and it may be that of a member of
/// something nothing is known of (`p->a`), whose own size is known.

#include "SemaConstInternal.h"

#include "Init.h"
#include "SemaTag.h"

#include <string.h>

const Expr *SemaConst_objectSizeOperand(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if (e->kind != EXPR_CAST && e->kind != EXPR_IMPLICIT_CAST)
      return e;
    if (e->u.cast.castKind != CAST_NOOP && e->u.cast.castKind != CAST_BITCAST)
      return e;
    const Expr *operand = e->u.cast.operand;
    if (operand->category != VALUE_RVALUE || QualType_kind(operand->type) != TY_POINTER)
      return e;
    e = operand;
  }
}

/// What the evaluation around the operand of a `__builtin_object_size` was before it.
typedef struct SavedEvaluation {
  /// The evaluation.
  Evaluation ev;
  /// The size of Sema::evalOverflows_.
  size_t overflows;
} SavedEvaluation;

void SemaConst_enterObjectSizeOperand(Evaluation *ev) {
  SavedEvaluation saved = {*ev, ev->s->evalOverflows_.used};
  GrowableBuffer_append(&ev->s->evalSaved_, &saved, sizeof(saved));
  ev->ignoreSideEffects = true;
  ev->allocates = false;
}

bool SemaConst_leaveObjectSizeOperand(Evaluation *ev, bool evaluated) {
  GrowableBuffer *stack = &ev->s->evalSaved_;
  bool usesConstantP = ev->usesConstantP, allocates = ev->allocates;
  stack->used -= sizeof(SavedEvaluation);
  const SavedEvaluation *saved = (const SavedEvaluation *)(stack->data + stack->used);
  *ev = saved->ev;
  ev->usesConstantP = usesConstantP;
  // Clang warns of an overflow in the operand, too.
  if (!evaluated)
    ev->s->evalOverflows_.used = saved->overflows;
  return allocates;
}

bool SemaConst_keepsUnknownBase(const Expr *e, const Expr *child) {
  switch (e->kind) {
  case EXPR_PAREN:
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
  case EXPR_MEMBER:
    return true;
  case EXPR_UNARY:
    return e->u.unary.op == EXPR_OP_ADDR || e->u.unary.op == EXPR_OP_DEREF ||
        e->u.unary.op == EXPR_OP_EXTENSION;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    if (e->u.cast.castKind == CAST_ARRAY_TO_POINTER_DECAY)
      return child->category == VALUE_LVALUE;
    return e->u.cast.castKind == CAST_NOOP || e->u.cast.castKind == CAST_BITCAST;
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA)
      return child == e->u.binary.rhs;
    return QualType_kind(e->type) == TY_POINTER && QualType_kind(child->type) == TY_POINTER;
  case EXPR_CONDITIONAL:
    return child != e->u.conditional.cond;
  case EXPR_SUBSCRIPT:
    return child == (e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs);
  default:
    return false;
  }
}

/// \param call A call.
/// \return the function it calls, NULL if it calls none by its name.
static const Decl *calledFunction(const Expr *call) {
  const Expr *callee = call->u.call.callee;
  while (callee->kind == EXPR_IMPLICIT_CAST)
    callee = callee->u.cast.operand;
  callee = Expr_ignoreParensAndSelections(callee);
  return callee->kind == EXPR_DECL_REF ? callee->u.declRef.decl : NULL;
}

/// \param e An expression.
/// \return whether it is a call of a function that says how many bytes its result points to: with
///   the attribute `alloc_size`, or one of the library's that Clang gives it.
static bool isAllocation(const Expr *e) {
  static const char *const kNames[] = {"malloc", "calloc", "realloc", "aligned_alloc", "memalign"};
  if (e->kind != EXPR_CALL)
    return false;
  const Decl *d = calledFunction(e);
  if (!d || d->kind != DECL_FUNCTION)
    return false;
  if (d->allocSize)
    return true;
  for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); ++i) {
    if (!strcmp(Decl_name(d), kNames[i]))
      return true;
  }
  return false;
}

bool SemaConst_unknownBase(Evaluation *ev, const Expr *e, const NodeResult *kids, NodeResult *r) {
  if (isAllocation(e))
    ev->allocates = true;
  if (e->kind != EXPR_MEMBER || kids[0].hasValue)
    return false;
  ConstAddress a;
  ConstAddress_initMember(&a, e);
  SemaConst_addressValue(r, e->type, &a);
  return true;
}

/// \param t A type (may be NULL).
/// \param size Receives its size.
/// \return whether it has one (Clang's CheckedHandleSizeof()).
static bool sizeOfObject(QualType t, uint64_t *size) {
  return t.type && !Sema_isVoidObject(t) && QualType_kind(t) != TY_FUNCTION &&
      SemaConst_elementSize(t, size);
}

/// \param a An address.
/// \param size Receives the size of the whole object it is in: of a variable by its first
///   declaration, as in Clang (none for that of `extern int a[]; extern int a[4];`), with what the
///   initializer of a flexible array member adds to it; of a compound literal.
/// \return whether it is known: not that of a string literal or a function.
static bool wholeSize(const ConstAddress *a, uint64_t *size) {
  if (a->baseKind == CONST_BASE_COMPOUND_LITERAL)
    return sizeOfObject(a->base.literal->type, size);
  if (a->baseKind != CONST_BASE_DECL ||
      (a->base.decl->kind != DECL_VAR && a->base.decl->kind != DECL_PARAM))
    return false;
  const Decl *d = a->base.decl;
  if (!sizeOfObject(d->type, size))
    return false;
  if (d->kind != DECL_VAR || QualType_kind(d->type) != TY_STRUCT || !Sema_hasFlexibleArray(d->type))
    return true;
  // Clang's getFlexibleArrayInitChars().
  const Init *init = d->u.var.init;
  size_t last = RecordType_memberCount(d->type) - 1;
  const Init *slot = init && init->kind == INIT_LIST ? Init_slot(init, last) : NULL;
  uint64_t arraySize;
  if (!slot || QualType_kind(slot->type) != TY_ARRAY || !sizeOfObject(slot->type, &arraySize))
    return true;
  uint64_t end = RecordType_memberBitOffset(d->type, last) / 8 + arraySize;
  if (end > *size)
    *size = end;
  return true;
}

/// \param a An address.
/// \return whether the path of \p a is known and leads to the base itself, or to an element of the
///   array of unknown bound that the base is (Clang's refersToCompleteObject()).
static bool isWholeObject(const ConstAddress *a) {
  if (a->invalid)
    return false;
  if (a->path)
    return a->firstEntryIsUnsizedArray && !a->path->parent;
  return a->baseKind != CONST_BASE_MEMBER;
}

/// \param a An address.
/// \return whether it is in an array at the very end of a structure nothing is known of, which code
///   from before C99 makes longer than its bound (Clang's isUserWritingOffTheEnd()).
static bool isInTrailingArray(const ConstAddress *a) {
  if (a->baseKind != CONST_BASE_MEMBER || !a->mostDerivedIsArrayElement)
    return false;
  const Expr *m = a->base.member;
  return RecordType_isLastMember(m->u.member.record, m->u.member.memberIndex) &&
      ConstAddress_isAtEnd(a);
}

/// Clang's determineEndOffset().
///
/// \param a An address.
/// \param type The second argument of the builtin: 0 and 2 ask for the whole object, 1 and 3 for
///   the closest part of it, 2 and 3 for the least it can be.
/// \param end Receives the offset of the end of that from the base of \p a.
/// \return whether it is known.
static bool endOffset(const ConstAddress *a, unsigned type, uint64_t *end) {
  bool whole = isWholeObject(a);
  if (!(type & 1) || a->invalid || whole)
    return (type != 3 || whole) && wholeSize(a, end);
  if (type == 1 && isInTrailingArray(a))
    return false;
  uint64_t size, left;
  if (!sizeOfObject(ConstAddress_subobjectType(a), &size))
    return false;
  if (a->mostDerivedIsArrayElement)
    left = a->mostDerivedArraySize <= a->path->index ? 0 : a->mostDerivedArraySize - a->path->index;
  else
    left = !ConstAddress_isOnePastTheEnd(a);
  *end = a->offset + size * left;
  return true;
}

void SemaConst_objectSizeNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    bool allocates,
    NodeResult *r) {
  const NodeResult *type = &kids[0], *address = &kids[1];
  uint64_t size;
  SemaConst_noValue(r);
  if (type->hasValue && type->value.kind == CONST_VALUE_INT && ConstValue_isKnown(&type->value) &&
      ConstValue_int(&type->value).lo <= 3) {
    unsigned t = (unsigned)ConstValue_int(&type->value).lo;
    TreeRef operand = {.sort = TREE_EXPR, .node = e->u.call.args[0]};
    if (address->hasValue && address->value.kind == CONST_VALUE_ADDRESS) {
      const ConstAddress *a = &address->value.u.a;
      r->hasValue = true;
      if ((int64_t)a->offset < 0)
        size = 0;
      else if (endOffset(a, t, &size))
        size = (int64_t)size <= (int64_t)a->offset ? 0 : size - a->offset;
      else
        r->hasValue = false;
    }
    if (!r->hasValue && !allocates && Sema_hasSideEffects(ev->s, operand, SIDE_EFFECTS_POSSIBLE)) {
      r->hasValue = true;
      size = t & 2 ? 0 : UINT64_MAX;
    }
  }
  if (!r->hasValue) {
    SemaConst_recordFailure(ev, evaluated, e->loc);
    return;
  }
  r->ice = ICE_YES;
  ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(size));
}
