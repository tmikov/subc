/// \file SemaConst.c
/// The evaluation of a typed tree as a constant expression: one walk computes, for every node,
/// whether it is an integer constant expression as Clang's CheckICE() decides it, which looks
/// into the operands that are not evaluated too, and its value, with ConstValue's operations
/// (ConstValue.h); lvalues and addresses are SemaConstAddress.c's, the contexts that use the
/// result SemaConstCheck.c's. The problems of the operations that are evaluated go to a
/// ConstEvalState, which keeps Clang's note, and the overflows to a list, reported once the whole
/// is known to be an integer constant expression. The walk does not recurse: it keeps the nodes
/// on the path from the root and the results of their children on stacks of the Sema, so a chain
/// of operators of any length costs no machine stack.

#include "SemaConstInternal.h"

#include <assert.h>
#include <string.h>

/// The operations of the binary operators that are not evaluated apart, by ExprOp.
static const ConstOp kBinaryOps[] = {
    [EXPR_OP_MUL] = CONST_OP_MUL,
    [EXPR_OP_DIV] = CONST_OP_DIV,
    [EXPR_OP_REM] = CONST_OP_REM,
    [EXPR_OP_ADD] = CONST_OP_ADD,
    [EXPR_OP_SUB] = CONST_OP_SUB,
    [EXPR_OP_SHL] = CONST_OP_SHL,
    [EXPR_OP_SHR] = CONST_OP_SHR,
    [EXPR_OP_LT] = CONST_OP_LT,
    [EXPR_OP_GT] = CONST_OP_GT,
    [EXPR_OP_LE] = CONST_OP_LE,
    [EXPR_OP_GE] = CONST_OP_GE,
    [EXPR_OP_EQ] = CONST_OP_EQ,
    [EXPR_OP_NE] = CONST_OP_NE,
    [EXPR_OP_AND] = CONST_OP_AND,
    [EXPR_OP_XOR] = CONST_OP_XOR,
    [EXPR_OP_OR] = CONST_OP_OR,
};

// ---------------------------------------------------------------------------------------------
// The shape of the walk
//
// All the children of a node, in the order of the source, are those of Tree_childAt() (Tree.h). The
// evaluation has a list of its own: it leaves out what is not evaluated and does not matter to
// CheckICE(), takes the arguments of a builtin as the builtin does, and the right operand first
// where Clang does.

/// \param e A unary operator.
/// \return whether it modifies its operand, which the evaluation does not visit: `++` and `--`
///   are not constants.
static bool isIncDec(const Expr *e) {
  switch (e->u.unary.op) {
  case EXPR_OP_PRE_INC:
  case EXPR_OP_PRE_DEC:
  case EXPR_OP_POST_INC:
  case EXPR_OP_POST_DEC:
    return true;
  default:
    return false;
  }
}

BuiltinId SemaConst_calledBuiltin(const Expr *e) {
  const Decl *d = Expr_builtinCallee(e);
  return d ? Sema_builtinId(d) : BUILTIN_NONE;
}

/// \param ev The evaluation.
/// \param e A node.
/// \return the number of its children that the walk visits: none for `sizeof` and `_Alignof`,
///   whose operand is not evaluated and does not matter to Clang's CheckICE() but for its type;
///   only the selected association of `_Generic` and the chosen operand of `__builtin_choose_expr`;
///   the indexes of `__builtin_offsetof`; the arguments of the builtins that fold among calls
///   (see SemaConst_builtinChildCount()), and for a warning those of the calls that only Clang
///   folds (see SemaConst_argumentsToFold()); the operand of `&`, `*` and of a member access and
///   the operands of a subscript, which give addresses; none for an assignment, unless
///   Evaluation::goesOn; the source of an EXPR_OPAQUE_VALUE, unless its result is there
///   (see conditionResult()).
static unsigned childCount(const Evaluation *ev, const Expr *e) {
  switch (e->kind) {
  case EXPR_UNARY:
    return isIncDec(e) ? 0 : 1;
  case EXPR_MEMBER:
    return 1;
  case EXPR_SUBSCRIPT:
    return 2;
  case EXPR_PAREN:
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
  case EXPR_OPAQUE_VALUE:
    return 1;
  case EXPR_BINARY:
    return 2;
  case EXPR_CONDITIONAL:
    return 3;
  case EXPR_OFFSETOF: {
    unsigned n = 0;
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i)
      n += e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY;
    return n;
  }
  case EXPR_CALL: {
    unsigned n = SemaConst_builtinChildCount(e, SemaConst_calledBuiltin(e));
    return n || !ev->forWarning ? n : SemaConst_argumentsToFold(e);
  }
  case EXPR_ASSIGN:
    return ev->goesOn && QualType_isIntegerType(e->u.assign.lhs->type) &&
            QualType_isIntegerType(e->u.assign.rhs->type)
        ? 2
        : 0;
  default:
    return 0;
  }
}

/// \param e A `__builtin_offsetof`.
/// \param i The index of one of its subscripts.
/// \return the index expression of that subscript.
static const Expr *offsetOfIndex(const Expr *e, unsigned i) {
  for (unsigned j = 0;; ++j) {
    if (e->u.offsetOf.comps[j].kind == OFFSETOF_ARRAY && i-- == 0)
      return e->u.offsetOf.comps[j].index;
  }
}

/// \param e A binary operator.
/// \return whether its right operand is evaluated first, as in Clang: that of a comparison of real
///   floating values, and the pointer of `i + p`.
static bool evaluatesRightFirst(const Expr *e) {
  QualType left = e->u.binary.lhs->type, right = e->u.binary.rhs->type;
  if (e->u.binary.op == EXPR_OP_ADD)
    return QualType_kind(right) == TY_POINTER && QualType_kind(left) != TY_POINTER;
  return ExprOp_isComparison(e->u.binary.op) && QualType_isRealFloatingType(left) &&
      QualType_isRealFloatingType(right);
}

/// \param e A node.
/// \param i The index of one of its children (see childCount()): of a binary operator, the operand
///   evaluated first, then the other (see evaluatesRightFirst()).
/// \return the child.
static const Expr *childAt(const Expr *e, unsigned i) {
  switch (e->kind) {
  case EXPR_PAREN:
    return e->u.paren.sub;
  case EXPR_UNARY:
    return e->u.unary.operand;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return e->u.cast.operand;
  case EXPR_BINARY:
    return (i == 0) != evaluatesRightFirst(e) ? e->u.binary.lhs : e->u.binary.rhs;
  case EXPR_ASSIGN:
    return i == 0 ? e->u.assign.lhs : e->u.assign.rhs;
  case EXPR_SUBSCRIPT:
    return i == 0 ? e->u.subscript.lhs : e->u.subscript.rhs;
  case EXPR_MEMBER:
    return e->u.member.base;
  case EXPR_GENERIC:
    return e->u.generic.assocs[e->u.generic.selected].expr;
  case EXPR_CHOOSE:
    return e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
  case EXPR_OPAQUE_VALUE:
    return e->u.opaque.source;
  case EXPR_OFFSETOF:
    return offsetOfIndex(e, i);
  case EXPR_CALL:
    return SemaConst_builtinChild(e, SemaConst_calledBuiltin(e), i);
  default:
    assert(e->kind == EXPR_CONDITIONAL && "a node with children");
    return i == 0 ? e->u.conditional.cond : i == 1 ? e->u.conditional.lhs : e->u.conditional.rhs;
  }
}

/// \param f The frame of a node.
/// \return whether it is a `*` or a subscript of type `void` whose value is wanted (in C an
///   rvalue, which Clang's evaluator refuses at once, without its operands).
static bool isVoidValue(const EvalFrame *f) {
  const Expr *e = f->e;
  return !f->addressed && Sema_isVoidObject(e->type) &&
      (e->kind == EXPR_SUBSCRIPT || (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_DEREF));
}

/// \param r A result.
/// \return whether it has a value that this host cannot compute.
static bool isUnknown(const NodeResult *r) {
  return r->hasValue && !ConstValue_isKnown(&r->value);
}

/// \param r The result of an operand evaluated for its truth.
/// \return whether it has none, for Clang either: not where only this host cannot compute it.
static bool hasNoTruth(const NodeResult *r) {
  bool truth;
  return !SemaConst_truth(r, &truth) && !isUnknown(r);
}

/// \param ev The evaluation.
/// \param f The frame of a node.
/// \param left The result of its first child.
/// \return whether it is a comma, `&&` or `||` whose left operand has no value, which is ignored
///   (see Evaluation::ignoreSideEffects), if it is where that is done (see needsLeft()).
static bool ignoresLeft(const Evaluation *ev, const EvalFrame *f, const NodeResult *left) {
  const Expr *e = f->e;
  if (!ev->ignoreSideEffects || !f->evaluated || e->kind != EXPR_BINARY)
    return false;
  if (e->u.binary.op == EXPR_OP_COMMA)
    return !left->hasValue;
  return (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR) && hasNoTruth(left);
}

/// \param e An expression.
/// \return whether Clang evaluates it as what is in it: parentheses, `__extension__` and
/// selections.
static bool isSelection(const Expr *e) {
  return e->kind == EXPR_PAREN || e->kind == EXPR_GENERIC || e->kind == EXPR_CHOOSE ||
      (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION);
}

/// \param root The frame of the root.
/// \param f The frame of an assignment of integers, or of a comma.
/// \return whether Clang's evaluator for the operators of integers takes it as an operand of the
///   one around it (its DataRecursiveIntBinOpEvaluator), which does not see that it is an
///   assignment before both operands are evaluated.
static bool isIntegerOperand(const EvalFrame *root, const EvalFrame *f) {
  do {
    if (f == root)
      return false;
    --f;
  } while (isSelection(f->e));
  const Expr *e = f->e;
  if (e->kind == EXPR_ASSIGN)
    return true;
  if (e->kind != EXPR_BINARY || !QualType_isIntegerType(e->type))
    return false;
  ExprOp op = e->u.binary.op;
  return op == EXPR_OP_COMMA || op == EXPR_OP_LAND || op == EXPR_OP_LOR ||
      (QualType_isIntegerType(e->u.binary.lhs->type) &&
       QualType_isIntegerType(e->u.binary.rhs->type));
}

/// \param root The frame of the root.
/// \param f The frame of a comma, `&&` or `||`.
/// \return whether it has no value if its left operand has none, though the evaluation ignores side
///   effects (see EvalFrame::foldsOnly).
static bool needsLeft(const EvalFrame *root, const EvalFrame *f) {
  if (!f->foldsOnly)
    return false;
  // Clang evaluates a comma of another type that is an operand of an operator of integers, or of
  // another such comma, together with that.
  while (!QualType_isIntegerType(f->e->type)) {
    if (isIntegerOperand(root, f))
      return true;
    do {
      if (f == root)
        return false;
      --f;
    } while (isSelection(f->e));
    if (f->e->kind != EXPR_BINARY || f->e->u.binary.op != EXPR_OP_COMMA)
      return false;
  }
  return true;
}

/// \param ev The evaluation.
/// \param root The frame of the root.
/// \param f The frame of a node.
/// \param done The results of its children before the next one.
/// \return whether the next child is evaluated though something before it failed, and may have
///   skipped side effects: after a left operand that is ignored (Clang's noteSideEffect()) and,
///   with Evaluation::goesOn, where Clang calls noteFailure(): after the first operand of a binary
///   operator, an assignment or a subscript and the condition of `a ? b : c`, if it has no value,
///   and in an assignment, which has none itself, but as an operand (see isIntegerOperand()).
static bool goesOnAfterFailure(
    const Evaluation *ev,
    const EvalFrame *root,
    const EvalFrame *f,
    const NodeResult *done) {
  const Expr *e = f->e;
  if (!f->evaluated)
    return false;
  if (f->next == 1 && ignoresLeft(ev, f, done))
    return true;
  if (!ev->goesOn)
    return false;
  switch (e->kind) {
  case EXPR_BINARY:
  case EXPR_SUBSCRIPT:
    return f->next == 1 && !done[0].hasValue;
  case EXPR_CONDITIONAL:
    return f->next == 1 && !e->u.conditional.omitted && hasNoTruth(&done[0]);
  case EXPR_ASSIGN:
    return f->next == 0 ? !isIntegerOperand(root, f) : !done[0].hasValue;
  default:
    return false;
  }
}

/// \param ev The evaluation.
/// \param f The frame of a node.
/// \param i The index of its next child.
/// \param done The results of its children before \p i.
/// \return whether child \p i is evaluated: those of an evaluated node are, but for the operand
///   of `&&`, `||` and `?:` that the value of the first does not select (one without a value
///   selects both of `a ? b : c` with Evaluation::goesOn, as in Clang), the indexes of a
///   `__builtin_offsetof` after one without a value, and the arguments of a builtin that are not
///   (see SemaConst_isBuiltinChildEvaluated()).
static bool
isChildEvaluated(const Evaluation *ev, const EvalFrame *f, unsigned i, const NodeResult *done) {
  const Expr *e = f->e;
  bool truth = false;
  if (!f->evaluated)
    return false;
  if (e->kind == EXPR_CALL)
    return SemaConst_isBuiltinChildEvaluated(SemaConst_calledBuiltin(e), i, done);
  if (e->kind == EXPR_OFFSETOF)
    return SemaConst_haveValues(done, i);
  if (e->kind == EXPR_BINARY && i == 1 &&
      (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)) {
    if (ignoresLeft(ev, f, &done[0]))
      return true;
    return SemaConst_truth(&done[0], &truth) && truth == (e->u.binary.op == EXPR_OP_LAND);
  }
  if (e->kind == EXPR_CONDITIONAL && i > 0) {
    if (!SemaConst_truth(&done[0], &truth))
      return ev->goesOn && !e->u.conditional.omitted && hasNoTruth(&done[0]);
    return i == 1 ? truth : !truth;
  }
  return true;
}

// ---------------------------------------------------------------------------------------------
// Recording the problems

void SemaConst_record(
    Evaluation *ev,
    bool evaluated,
    ConstProblem p,
    const ConstDetail *d,
    SMLoc loc,
    const ConstValue *result) {
  if (!evaluated)
    return;
  ConstProblem before = ev->state.problem;
  bool failedBefore = ev->state.failed;
  ConstEvalState_record(&ev->state, p, d);
  if (ev->state.problem != before || ev->state.failed != failedBefore)
    ev->noteLoc = loc;
  if (p == CONST_PROBLEM_OVERFLOW) {
    OverflowWarning w = {loc, *result, d->type};
    GrowableBuffer_append(&ev->s->evalOverflows_, &w, sizeof(w));
  }
}

void SemaConst_recordState(Evaluation *ev, const ConstEvalState *state, SMLoc loc) {
  // That of any operation, not only of the problem kept.
  ev->state.undefined = ev->state.undefined || state->undefined;
  if (state->failed && state->problem == CONST_PROBLEM_NONE) {
    SemaConst_recordFailure(ev, true, loc);
    return;
  }
  ConstProblem before = ev->state.problem;
  bool failedBefore = ev->state.failed;
  ConstEvalState_record(&ev->state, state->problem, &state->detail);
  if (ev->state.problem != before || ev->state.failed != failedBefore)
    ev->noteLoc = loc;
  // A failure after a problem that keeps a value, which is all there is to say.
  ev->state.failed = ev->state.failed || state->failed;
}

void SemaConst_recordFailure(Evaluation *ev, bool evaluated, SMLoc loc) {
  if (!evaluated)
    return;
  if (!loc && ev->state.problem != CONST_PROBLEM_NONE) {
    // The problem found before is all there is to say.
    ev->state.failed = true;
    return;
  }
  bool failedBefore = ev->state.failed;
  ConstEvalState_recordFailure(&ev->state);
  if (!failedBefore)
    ev->noteLoc = loc;
}

// ---------------------------------------------------------------------------------------------
// The nodes

/// \param a A kind.
/// \param b Another kind.
/// \return the worse of the two.
static IceKind worst(IceKind a, IceKind b) {
  return a > b ? a : b;
}

/// \param tt The table.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits.
static unsigned intWidth(TypeTable *tt, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(tt, QualType_kind(t));
}

/// \param r A result of an integer constant expression.
/// \param v A value.
/// \return whether its value is \p v.
static bool valueIs(const NodeResult *r, int64_t v) {
  return r->hasValue && ConstValue_isKnown(&r->value) && r->value.kind == CONST_VALUE_INT &&
      Int128_scmp(ConstValue_int(&r->value), Int128_fromS64(v)) == 0;
}

/// \param s The state.
/// \param r A result of an integer constant expression.
/// \return whether its value is the smallest of its type, which is signed.
static bool isSignedMin(Sema *s, const NodeResult *r) {
  if (!r->hasValue || !ConstValue_isKnown(&r->value) || r->value.kind != CONST_VALUE_INT ||
      !TypeTable_isSignedInteger(s->types, r->value.type))
    return false;
  unsigned width = intWidth(s->types, r->value.type);
  Int128 min = Int128_neg(Int128_shl(Int128_fromU64(1), width - 1));
  return Int128_scmp(ConstValue_int(&r->value), min) == 0;
}

/// \param s The state.
/// \param op A binary operator.
/// \param a The result of the left operand.
/// \param b The result of the right operand.
/// \return whether the operator is an integer constant expression (Clang's CheckICE()).
static IceKind binaryIce(Sema *s, ExprOp op, const NodeResult *a, const NodeResult *b) {
  bool both = a->ice == ICE_YES && b->ice == ICE_YES;
  bool truth = false;
  switch (op) {
  case EXPR_OP_DIV:
  case EXPR_OP_REM:
    if (both && valueIs(b, 0))
      return ICE_IF_UNEVALUATED;
    if (both && valueIs(b, -1) && TypeTable_isSignedInteger(s->types, b->value.type) &&
        isSignedMin(s, a))
      return ICE_IF_UNEVALUATED;
    break;
  case EXPR_OP_COMMA:
    if (both)
      return ICE_IF_UNEVALUATED;
    break;
  case EXPR_OP_LAND:
  case EXPR_OP_LOR:
    // The right operand is one only where it is not evaluated: it depends on the left one.
    if (a->ice == ICE_YES && b->ice == ICE_IF_UNEVALUATED) {
      // Or on a value this host cannot compute (see conditionalNode()).
      if (!SemaConst_truth(a, &truth))
        return ICE_IF_UNEVALUATED;
      return truth == (op == EXPR_OP_LAND) ? ICE_IF_UNEVALUATED : ICE_YES;
    }
    break;
  default:
    break;
  }
  return worst(a->ice, b->ice);
}

/// `&&` or `||`: the left operand's truth, and the right one's if the left one does not decide.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param a The result of the left operand.
/// \param b The result of the right operand.
/// \param r Receives the result's value.
static void logicalValue(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *a,
    const NodeResult *b,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  bool isAnd = e->u.binary.op == EXPR_OP_LAND;
  bool truth = false;
  ConstDetail d;
  const NodeResult *decider = a;
  if (ev->ignoreSideEffects && evaluated && !SemaConst_truth(a, &truth)) {
    // `i && 0` is 0 and `i || 1` is 1. Clang may have a value where this host does not know one of
    // the two.
    const NodeResult *unknown = isUnknown(a) ? a : b;
    r->hasValue = false;
    if (SemaConst_truth(b, &truth) && truth != isAnd) {
      r->hasValue = true;
      ConstValue_initInt(&r->value, tt, e->type, Int128_fromS64(truth));
    } else if (isUnknown(unknown)) {
      r->hasValue = true;
      ConstValue_initUnknown(&r->value, tt, e->type, unknown->value.unknownCause);
    }
    return;
  }
  r->hasValue = a->hasValue;
  if (!a->hasValue)
    return;
  ConstProblem p = ConstValue_isTrue(&a->value, &truth, &d);
  if (p == CONST_PROBLEM_NONE && d.hasValue && truth == isAnd) {
    // The right operand decides.
    decider = b;
    r->hasValue = b->hasValue;
    if (!b->hasValue)
      return;
    p = ConstValue_isTrue(&b->value, &truth, &d);
  }
  if (!d.hasValue) {
    // The address of a weak declaration, which may be null.
    r->hasValue = false;
    return;
  }
  if (p != CONST_PROBLEM_NONE) {
    SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
    ConstValue_initUnknown(&r->value, tt, e->type, decider->value.unknownCause);
    return;
  }
  ConstValue_initInt(&r->value, tt, e->type, Int128_fromS64(truth));
}

bool SemaConst_isIntegerDivision(const Expr *e) {
  if (e->u.binary.op != EXPR_OP_DIV && e->u.binary.op != EXPR_OP_REM)
    return false;
  QualType t = e->type;
  return QualType_isIntegerType(QualType_kind(t) == TY_COMPLEX ? ComplexType_element(t) : t);
}

/// A binary operator.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands.
/// \param r Receives its result.
static void
binaryNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *kids, NodeResult *r) {
  ExprOp op = e->u.binary.op;
  bool swapped = evaluatesRightFirst(e);
  const NodeResult *a = &kids[swapped], *b = &kids[!swapped];
  r->ice = binaryIce(ev->s, op, a, b);
  if (op == EXPR_OP_LAND || op == EXPR_OP_LOR) {
    logicalValue(ev, e, evaluated, a, b, r);
    return;
  }
  bool ignoresLeft = op == EXPR_OP_COMMA && ev->ignoreSideEffects && evaluated;
  r->hasValue = (a->hasValue || ignoresLeft) && b->hasValue;
  if (!r->hasValue)
    return;
  if (op == EXPR_OP_COMMA) {
    r->value = b->value;
    return;
  }
  const NodeResult inOrder[2] = {*a, *b};
  if (SemaConst_addressBinary(ev, e, evaluated, inOrder, r))
    return;
  const ConstValue *left = &a->value;
  ConstValue one;
  ConstDetail d;
  bool truth;
  if (!ConstValue_isKnown(left) && SemaConst_isIntegerDivision(e) && SemaConst_truth(b, &truth) &&
      !truth) {
    // A division by zero, whatever the dividend is that this host cannot compute.
    TypeTable *tt = ev->s->types;
    ConstValue_initInt(&one, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(1));
    ConstValue_convert(tt, &one, left->type, &one, &d);
    left = &one;
  }
  ConstProblem p = ConstValue_binary(ev->s->types, kBinaryOps[op], left, &b->value, &r->value, &d);
  r->hasValue = d.hasValue;
  SemaConst_record(ev, evaluated, p, &d, e->loc, &r->value);
}

/// A conditional operator.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its operands (see childAt()).
/// \param r Receives its result.
static void conditionalNode(
    Evaluation *ev,
    const Expr *e,
    bool evaluated,
    const NodeResult *kids,
    NodeResult *r) {
  TypeTable *tt = ev->s->types;
  const NodeResult *c = &kids[0], *t = &kids[1], *f = &kids[2];
  bool truth = false;
  // Clang's CheckICE(): the operands not evaluated count, but an operand that is one only where
  // it is not evaluated depends on the condition.
  IceKind most = worst(c->ice, worst(t->ice, f->ice));
  if (most >= ICE_NOT_COMPUTED)
    r->ice = most;
  else if (c->ice == ICE_IF_UNEVALUATED)
    r->ice = ICE_IF_UNEVALUATED;
  else if (t->ice == ICE_YES && f->ice == ICE_YES)
    r->ice = ICE_YES;
  else if (!SemaConst_truth(c, &truth))
    // A condition whose value this host cannot compute, such as `__builtin_isnan(1.0L)`: where it
    // is evaluated that is an error, and elsewhere either operand will do.
    r->ice = ICE_IF_UNEVALUATED;
  else
    r->ice = truth ? t->ice : f->ice;

  r->hasValue = c->hasValue;
  if (!c->hasValue)
    return;
  ConstDetail d;
  ConstProblem p = ConstValue_isTrue(&c->value, &truth, &d);
  if (!d.hasValue) {
    // The address of a weak declaration, which may be null.
    r->hasValue = false;
    return;
  }
  if (p != CONST_PROBLEM_NONE) {
    if (!t->hasValue && !f->hasValue) {
      // Whatever the condition is.
      SemaConst_noValue(r);
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
      return;
    }
    SemaConst_record(ev, evaluated, p, &d, e->loc, NULL);
    if (QualType_isArithmeticType(e->type)) {
      ConstValue_initUnknown(&r->value, tt, e->type, c->value.unknownCause);
    } else if (QualType_kind(e->type) == TY_VOID) {
      r->value = c->value;
    } else {
      // Only a number can be unknown.
      SemaConst_noValue(r);
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    }
    return;
  }
  const NodeResult *arm = truth ? t : f;
  r->hasValue = arm->hasValue;
  r->value = arm->value;
}

/// A cast or an implicit conversion.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param a The result of its operand.
/// \param r Receives its result.
static void
castNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *a, NodeResult *r) {
  TypeTable *tt = ev->s->types;
  CastKind k = e->u.cast.castKind;
  if (k == CAST_ATOMIC_TO_NON_ATOMIC || k == CAST_NON_ATOMIC_TO_ATOMIC) {
    // The value here is of the type the atomic type holds, but for the qualifiers of what a
    // pointer points to.
    *r = *a;
    if (r->hasValue && k == CAST_NON_ATOMIC_TO_ATOMIC)
      r->value.type = QualType_valueType(e->type);
    return;
  }
  if (QualType_kind(e->type) == TY_ATOMIC && k != CAST_LVALUE_TO_RVALUE && k != CAST_NOOP &&
      k != CAST_NULL_TO_POINTER) {
    // A conversion made straight to an atomic type (that of an assignment with a diagnostic, such
    // as an integer stored in an atomic pointer) is not one Clang's evaluator does.
    SemaConst_noValue(r);
    SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(e));
    return;
  }
  if (k == CAST_TO_VOID && !a->hasValue && evaluated && ev->ignoreSideEffects) {
    // Clang evaluates the operand to ignore it, wherever that is: the cast has what value `void`
    // has.
    SemaConst_passOver(ev, a);
    r->ice = ICE_NO;
    r->hasValue = true;
    ConstValue_initInt(&r->value, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
    return;
  }
  if (SemaConst_addressCast(ev, e, evaluated, a, r))
    return;
  switch (k) {
  case CAST_NOOP:
  case CAST_INTEGRAL:
  case CAST_INTEGRAL_TO_BOOLEAN:
    r->ice = a->ice;
    break;
  default:
    r->ice = ICE_NO;
    break;
  }
  if (e->kind == EXPR_CAST && QualType_isIntegerType(e->type)) {
    // A floating literal cast to an integer type that can represent it is one (C11 6.6p6),
    // through parentheses, conversions, `__extension__` and what `_Generic` or
    // `__builtin_choose_expr` selects, as Clang looks through them.
    const Expr *lit = e->u.cast.operand;
    for (;;) {
      if (lit->kind == EXPR_PAREN)
        lit = lit->u.paren.sub;
      else if (lit->kind == EXPR_IMPLICIT_CAST)
        lit = lit->u.cast.operand;
      else if (lit->kind == EXPR_UNARY && lit->u.unary.op == EXPR_OP_EXTENSION)
        lit = lit->u.unary.operand;
      else if (lit->kind == EXPR_GENERIC)
        lit = lit->u.generic.assocs[lit->u.generic.selected].expr;
      else if (lit->kind == EXPR_CHOOSE)
        lit = lit->u.choose.chooseLhs ? lit->u.choose.lhs : lit->u.choose.rhs;
      else
        break;
    }
    if (lit->kind == EXPR_FLOAT_LITERAL) {
      // A literal whose value this host cannot compute is taken for one that fits: where it is
      // evaluated that is an error, and elsewhere only the warning of -pedantic about
      // `0 && (int)1e300L` is missing.
      const ConstValue *v = lit->u.floatLiteral.value;
      r->ice = !ConstValue_isKnown(v) || ConstValue_floatLiteralFitsInteger(tt, v, e->type)
          ? ICE_YES
          : ICE_NO;
    }
  }
  r->hasValue = a->hasValue;
  if (!a->hasValue)
    return;
  ConstDetail d;
  ConstProblem p = ConstValue_convert(tt, &a->value, e->type, &r->value, &d);
  SemaConst_record(ev, evaluated, p, &d, e->loc, &r->value);
}

/// A unary operator.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param a The result of its operand.
/// \param r Receives its result.
static void
unaryNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *a, NodeResult *r) {
  ConstOp op;
  r->ice = a->ice;
  r->hasValue = a->hasValue;
  if (!a->hasValue)
    return;
  if (a->value.kind == CONST_VALUE_ADDRESS && e->u.unary.op != EXPR_OP_PLUS &&
      e->u.unary.op != EXPR_OP_EXTENSION) {
    SemaConst_addressUnary(ev, e, evaluated, a, r);
    return;
  }
  switch (e->u.unary.op) {
  case EXPR_OP_MINUS:
    op = CONST_OP_NEG;
    break;
  case EXPR_OP_NOT:
    // `~` of a complex value is its conjugate (GNU).
    op = QualType_kind(e->type) == TY_COMPLEX ? CONST_OP_CONJ : CONST_OP_NOT;
    break;
  case EXPR_OP_LNOT:
    op = CONST_OP_LNOT;
    break;
  default:
    // `+` (its operand promoted already) and `__extension__`.
    r->value = a->value;
    return;
  }
  ConstDetail d;
  ConstProblem p = ConstValue_unary(ev->s->types, op, &a->value, &r->value, &d);
  SemaConst_record(ev, evaluated, p, &d, e->loc, &r->value);
}

/// `sizeof` or `_Alignof`: an integer constant expression, but `sizeof` of a variable length
/// array, which is not a constant.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param r Receives its result.
static void traitNode(Evaluation *ev, const Expr *e, bool evaluated, NodeResult *r) {
  QualType t = e->u.trait.argType;
  TypeKind k = QualType_kind(QualType_valueType(t));
  uint64_t value = 1;
  r->ice = ICE_YES;
  r->hasValue = true;
  if (k != TY_VOID && k != TY_FUNCTION) {
    if (e->kind == EXPR_ALIGNOF) {
      value = e->u.trait.declAlign ? e->u.trait.declAlign : QualType_alignOf(t);
    } else if (!QualType_hasConstantSize(t) || QualType_isTooLarge(t)) {
      r->ice = ICE_NO;
      r->hasValue = false;
      SemaConst_recordFailure(ev, evaluated, e->loc);
      return;
    } else {
      value = QualType_sizeOf(t);
    }
  }
  ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(value));
}

/// A call: of a builtin function the evaluator folds (see SemaConst_addressBuiltin() and
/// SemaConst_foldBuiltin()) or sema folds (see Sema_foldBuiltinCall()), an integer constant
/// expression when it has a value, as Clang's CheckEvalInICE() decides it; of any other
/// function, not a constant.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its children (see childCount()).
/// \param r Receives its result.
static void
callNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *kids, NodeResult *r) {
  BuiltinId id = SemaConst_calledBuiltin(e);
  // Those that the value is made of.
  unsigned count = SemaConst_builtinChildCount(e, id);
  if (SemaConst_addressBuiltin(ev, e, evaluated, id, kids, r) ||
      SemaConst_foldBuiltin(ev, e, evaluated, id, kids, r))
    return;
  bool kidsOk = true;
  for (unsigned i = 0; i < count && id != BUILTIN_CONSTANT_P; ++i)
    kidsOk = kidsOk && kids[i].hasValue;
  // A value this host cannot compute is one, too.
  bool operandFolds = id == BUILTIN_CONSTANT_P && count && kids[0].hasValue &&
      QualType_isArithmeticType(e->u.call.args[0]->type);
  // The two arguments of the alignment builtins.
  ConstValue args[2];
  for (unsigned i = 0; i < count && i < 2 && id != BUILTIN_CONSTANT_P; ++i)
    args[i] = kids[i].value;
  r->hasValue = id != BUILTIN_NONE && kidsOk &&
      Sema_foldBuiltinCall(ev->s, e, id, operandFolds, count == 2 ? args : NULL, &r->value);
  r->ice = r->hasValue ? ICE_YES : ICE_NO;
  if (!r->hasValue && kidsOk) {
    r->notComputed =
        childCount(ev, e) > count ? SemaConst_mayFoldCall(e, kids) : SemaConst_isCallNotComputed(e);
    SemaConst_recordFailure(ev, evaluated, e->loc);
  }
}

/// `__builtin_constant_p` that is evaluated, or in the operand of another one. For a warning, not
/// where a constant is required, it is as in Clang 0 only if the operand may have side effects, and
/// has no value otherwise; and it is never 1 after side effects that were ignored, nor known after
/// what Clang may not have ignored. Of an operand that subc does not compute it is not known, and
/// where a constant is required it is taken for 0, which is counted
/// (Sema::guessedConstantPs_). That it was there is noted (Evaluation::usesConstantP).
///
/// \param ev The evaluation.
/// \param e The call.
/// \param operand The result of its operand; NULL if it has none.
/// \param r Its result, where a constant is required and no side effects were passed over;
///   receives that of this evaluation.
static void
evaluatedConstantP(Evaluation *ev, const Expr *e, const NodeResult *operand, NodeResult *r) {
  bool isOne = false;
  ev->usesConstantP = true;
  if (operand && !operand->hasValue && operand->notComputed) {
    if (ev->forWarning) {
      SemaConst_noValue(r);
      r->notComputed = true;
    } else {
      ++ev->s->guessedConstantPs_;
    }
    return;
  }
  if (!SemaConst_truth(r, &isOne))
    return;
  if (isOne ? !ev->sideEffects : !ev->forWarning)
    return;
  if (isOne && ev->passedNotComputed) {
    // It is 1 if Clang passed over nothing.
    SemaConst_noValue(r);
    r->notComputed = true;
    return;
  }
  TreeRef arg = {.sort = TREE_EXPR, .node = e->u.call.argCount ? e->u.call.args[0] : NULL};
  if (!ev->forWarning || (arg.node && Sema_hasSideEffects(ev->s, arg, SIDE_EFFECTS_POSSIBLE)))
    ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(0));
  else
    SemaConst_noValue(r);
}

/// `__builtin_offsetof`: the offset of the member its designator names, each index of its
/// subscripts counted in elements; an integer constant expression when it has a value, as
/// Clang's CheckEvalInICE() decides it: an index need not be one (`const int i`).
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its indexes, in order.
/// \param r Receives its result.
static void
offsetOfNode(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *kids, NodeResult *r) {
  TypeTable *tt = ev->s->types;
  QualType cur = e->u.offsetOf.type;
  Int128 offset = Int128_fromU64(0);
  // The first index this host cannot compute, which makes the offset unknown.
  const ConstValue *unknown = NULL;
  unsigned k = 0;
  r->ice = ICE_YES;
  r->hasValue = true;
  for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
    const OffsetOfComponent *c = &e->u.offsetOf.comps[i];
    if (c->kind == OFFSETOF_FIELD) {
      // As in Clang, a record with an error in it has no offsets.
      if (RecordType_isInvalid(c->record)) {
        SemaConst_noValue(r);
        SemaConst_recordFailure(ev, evaluated, NULL);
        return;
      }
      uint64_t bits = RecordType_memberBitOffset(c->record, c->memberIndex);
      offset = Int128_add(offset, Int128_fromU64(bits / 8));
      cur = RecordType_member(c->record, c->memberIndex)->type;
      continue;
    }
    const NodeResult *idx = &kids[k++];
    QualType elem = ArrayType_element(cur);
    if (idx->hasValue && idx->value.kind != CONST_VALUE_INT) {
      // An address given as an integer, `(long)&g`.
      SemaConst_noValue(r);
      SemaConst_recordFailure(ev, evaluated, SemaConst_exprLoc(c->index));
      return;
    }
    if (!idx->hasValue || !QualType_isComplete(elem) || !QualType_hasConstantSize(elem) ||
        QualType_isTooLarge(elem)) {
      r->ice = ICE_NO;
      r->hasValue = false;
      return;
    }
    if (!ConstValue_isKnown(&idx->value)) {
      if (!unknown)
        unknown = &idx->value;
      cur = elem;
      continue;
    }
    Int128 size = Int128_fromU64(QualType_sizeOf(elem));
    offset = Int128_add(offset, Int128_mul(ConstValue_int(&idx->value), size));
    cur = elem;
  }
  if (unknown)
    ConstValue_initUnknown(&r->value, tt, e->type, unknown->unknownCause);
  else
    ConstValue_initInt(&r->value, tt, e->type, offset);
}

/// Of a conditional whose condition is evaluated, an EXPR_OPAQUE_VALUE in the second operand has
/// the result of the condition, which is not evaluated again: only conversions are between the two.
///
/// \param frames The path (EvalFrame) from the root to the EXPR_OPAQUE_VALUE.
/// \param top The end of the results of the children done, on the whole path.
/// \return the result of its source, or NULL if it is evaluated without its conditional.
static const NodeResult *conditionResult(const GrowableBuffer *frames, const NodeResult *top) {
  const EvalFrame *first = (const EvalFrame *)frames->data;
  const EvalFrame *last = (const EvalFrame *)(frames->data + frames->used) - 1, *f = last;
  while (f != first && (--f)->e->kind == EXPR_IMPLICIT_CAST) {
  }
  if (f->e->kind != EXPR_CONDITIONAL)
    return NULL;
  assert(
      f->next == 2 && f->e->u.conditional.cond == last->e->u.opaque.source &&
      "in the second operand of its conditional");
  // The conversions have no result yet, so that the last one is that of the condition.
  return top - 1;
}

/// Compute the result of a node from those of its children.
///
/// \param ev The evaluation.
/// \param e The node.
/// \param evaluated Whether it is evaluated.
/// \param kids The results of its children (see childAt()).
/// \param r Receives its result.
static void
nodeResult(Evaluation *ev, const Expr *e, bool evaluated, const NodeResult *kids, NodeResult *r) {
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_CHAR_LITERAL:
  case EXPR_ENUM_CONST:
    r->ice = ICE_YES;
    r->hasValue = true;
    Expr_constValue(e, ev->s->types, &r->value);
    break;
  case EXPR_PAREN:
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
  case EXPR_OPAQUE_VALUE:
    *r = kids[0];
    break;
  case EXPR_UNARY:
    if (isIncDec(e)) {
      r->ice = ICE_NO;
      r->hasValue = false;
      SemaConst_recordFailure(ev, evaluated, e->loc);
      break;
    }
    if (e->u.unary.op == EXPR_OP_ADDR || e->u.unary.op == EXPR_OP_DEREF) {
      SemaConst_lvalueNode(ev, e, evaluated, kids, r);
      break;
    }
    unaryNode(ev, e, evaluated, &kids[0], r);
    break;
  case EXPR_BINARY:
    binaryNode(ev, e, evaluated, kids, r);
    break;
  case EXPR_CONDITIONAL:
    conditionalNode(ev, e, evaluated, kids, r);
    break;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    castNode(ev, e, evaluated, &kids[0], r);
    break;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    traitNode(ev, e, evaluated, r);
    break;
  case EXPR_CALL:
    callNode(ev, e, evaluated, kids, r);
    // The operand of another one is not evaluated, but asks for the same value.
    if ((evaluated || ev->forWarning || ev->sideEffects) &&
        SemaConst_calledBuiltin(e) == BUILTIN_CONSTANT_P)
      evaluatedConstantP(ev, e, childCount(ev, e) ? &kids[0] : NULL, r);
    break;
  case EXPR_OFFSETOF:
    offsetOfNode(ev, e, evaluated, kids, r);
    break;
  case EXPR_TYPES_COMPATIBLE:
    r->ice = ICE_YES;
    r->hasValue = true;
    ConstValue_initInt(
        &r->value, ev->s->types, e->type, Int128_fromU64(e->u.typesCompatible.value));
    break;
  case EXPR_DECL_REF:
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
  case EXPR_SUBSCRIPT:
  case EXPR_MEMBER:
  case EXPR_COMPOUND_LITERAL:
    SemaConst_lvalueNode(ev, e, evaluated, kids, r);
    break;
  case EXPR_OVERLOAD_REF:
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
  case EXPR_TRANSPARENT_UNION:
  case EXPR_RECOVERY:
    // An assignment, a union, an unresolved reference, or an error: not a constant.
    r->ice = ICE_NO;
    r->hasValue = false;
    SemaConst_recordFailure(ev, evaluated, e->loc);
    break;
  }
  // No node of another type than an integer type is one (Clang's CheckICE()).
  if (!QualType_isIntegerType(e->type))
    r->ice = ICE_NO;
}

/// \param ev The evaluation.
/// \return whether a problem or a failure was recorded.
static bool hasProblem(const Evaluation *ev) {
  return ev->state.failed || ev->state.problem != CONST_PROBLEM_NONE;
}

/// `__builtin_constant_p(x) ? a : b` (see Sema_isConstantPChoice()): Clang's CheckICE() takes it
/// for an integer constant expression if it folds to an integer, and its evaluator then forgets the
/// notes about it, unless there was one before.
///
/// \param ev The evaluation.
/// \param f The frame of the conditional operator.
/// \param r Its result, as that of any conditional operator; receives its status.
static void constantPChoice(Evaluation *ev, const EvalFrame *f, NodeResult *r) {
  r->ice = r->hasValue && QualType_isIntegerType(f->e->type) && r->value.kind != CONST_VALUE_ADDRESS
      ? ICE_YES
      : ICE_NO;
  // A value this host cannot compute is still to be reported.
  if (r->hasValue && !f->problemBefore && !ev->state.failed &&
      ev->state.problem != CONST_PROBLEM_NOT_EVALUABLE) {
    ev->state.problem = CONST_PROBLEM_NONE;
    ev->noteLoc = NULL;
  }
}

/// \param e A node of an integer type.
/// \return whether it is an integer constant expression for Clang if its evaluator has a value of
///   it: a call (of no builtin function it has none), `__builtin_offsetof`, a `sizeof` and a choice
///   by `__builtin_constant_p`.
static bool isIceByValue(const Expr *e) {
  return e->kind == EXPR_CALL || e->kind == EXPR_OFFSETOF || e->kind == EXPR_SIZEOF ||
      (e->kind == EXPR_CONDITIONAL && Sema_isConstantPChoice(e));
}

/// Start the frame of a node: what is recorded from here on is the node's.
///
/// \param ev The evaluation.
/// \param f The frame.
static void startFrame(Evaluation *ev, EvalFrame *f) {
  f->undefinedBefore = ev->state.undefined;
  ev->state.undefined = false;
  f->effectsBefore = ev->sideEffects;
  f->nodesBefore = ev->s->evaluatedNodes;
}

/// End the frame of a node, whose result is there: keep that, and count what was recorded before
/// the node again.
///
/// \param ev The evaluation.
/// \param f The frame.
/// \param r The result.
static void endFrame(Evaluation *ev, const EvalFrame *f, const NodeResult *r) {
  if (ev->keeps)
    SemaConst_keep(ev, f, r);
  ev->state.undefined = ev->state.undefined || f->undefinedBefore;
}

/// Evaluate \p root, which is evaluated, without recursion: of an lvalue, its address.
///
/// \param ev The evaluation, started.
/// \param root The expression.
/// \param out Receives its result.
static void evaluateTree(Evaluation *ev, const Expr *root, NodeResult *out) {
  GrowableBuffer *frames = &ev->s->evalFrames_, *results = &ev->s->evalResults_;
  assert(!frames->used && !results->used && "evaluations do not nest");
  EvalFrame first = {
      .e = root, .evaluated = true, .problemBefore = hasProblem(ev), .foldsOnly = ev->foldsOnly};
  if (ev->keeps && SemaConst_takeKept(ev, &first, out))
    return;
  startFrame(ev, &first);
  SemaConst_enter(ev, root);
  GrowableBuffer_append(frames, &first, sizeof(first));
  while (frames->used) {
    EvalFrame *f = (EvalFrame *)(frames->data + frames->used) - 1;
    bool voidValue = isVoidValue(f);
    const NodeResult *top = (const NodeResult *)(results->data + results->used);
    const NodeResult *shared =
        f->e->kind == EXPR_OPAQUE_VALUE ? conditionResult(frames, top) : NULL;
    unsigned count = voidValue || shared ? 0 : childCount(ev, f->e);
    if (f->next < count) {
      const Expr *e = f->e;
      bool addressed = (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_ADDR) ||
          (f->addressed && isSelection(e));
      const NodeResult *done = top - f->next;
      const Expr *sub = childAt(e, f->next);
      // The address `__builtin_object_size` asks about is evaluated wherever the call is: what it
      // records is forgotten.
      bool sized = f->next == 1 && SemaConst_calledBuiltin(e) == BUILTIN_OBJECT_SIZE;
      if (goesOnAfterFailure(ev, (const EvalFrame *)frames->data, f, done))
        SemaConst_passOver(ev, f->next ? &done[0] : NULL);
      EvalFrame child = {
          .e = sub,
          .evaluated = sized || isChildEvaluated(ev, f, f->next, done),
          .addressed = addressed,
          .problemBefore = hasProblem(ev),
          .unknownBase = sized || (f->unknownBase && SemaConst_keepsUnknownBase(e, sub)),
          .foldsOnly = !sized &&
              (f->foldsOnly ||
               (!ev->goesOn && e->kind == EXPR_CONDITIONAL && Sema_isConstantPChoice(e)))};
      ++f->next;
      if (sized)
        SemaConst_enterObjectSizeOperand(ev);
      if (ev->quiet && !ev->ignoreSideEffects && child.evaluated && !child.addressed &&
          Expr_hasFlag(child.e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_FOLD_FAILED)) {
        // Known to have no value: not walked again.
        NodeResult none;
        none.ice = ICE_NO;
        none.hasValue = false;
        none.undecidedCause = (QualType){NULL, 0};
        none.notComputed = false;
        GrowableBuffer_append(results, &none, sizeof(none));
        continue;
      }
      NodeResult kept;
      if (ev->keeps && SemaConst_takeKept(ev, &child, &kept)) {
        GrowableBuffer_append(results, &kept, sizeof(kept));
        continue;
      }
      startFrame(ev, &child);
      if (child.evaluated)
        SemaConst_enter(ev, child.e);
      GrowableBuffer_append(frames, &child, sizeof(child));
      continue;
    }
    NodeResult r;
    QualType undecided = {NULL, 0};
    ++ev->s->evaluatedNodes;
    ev->foldsOnly = f->foldsOnly;
    r.notComputed = false;
    if (voidValue) {
      r.ice = ICE_NO;
      r.hasValue = false;
      SemaConst_recordFailure(ev, f->evaluated, SemaConst_exprLoc(f->e));
    } else {
      const NodeResult *kids = shared ? shared : top - count;
      if (count == 2 && SemaConst_calledBuiltin(f->e) == BUILTIN_OBJECT_SIZE) {
        SemaConst_leaveObjectSizeOperand(ev, f->evaluated);
        SemaConst_objectSizeNode(ev, f->e, f->evaluated, kids, &r);
      } else if (
          count == 2 && ignoresLeft(ev, f, kids) && needsLeft((const EvalFrame *)frames->data, f)) {
        SemaConst_noValue(&r);
      } else if (!f->unknownBase || !SemaConst_unknownBase(f->e, kids, &r)) {
        nodeResult(ev, f->e, f->evaluated, kids, &r);
      }
      if (f->e->kind == EXPR_CONDITIONAL && Sema_isConstantPChoice(f->e))
        constantPChoice(ev, f, &r);
      if (f->unknownBase && !r.hasValue && f->e->kind == EXPR_CALL && SemaConst_isAllocation(f->e))
        r.notComputed = true;
      // Only a child makes a node undecided.
      if (r.hasValue && (shared || count))
        undecided = SemaConst_undecidedCause(f->e, kids, shared ? 1 : count);
      if (!r.hasValue && !r.notComputed && (shared || count))
        r.notComputed = SemaConst_isNotComputed(f->e, kids, shared ? 1 : count);
      // Where a constant is required, a value that does not go by the size is one.
      if ((ev->forWarning || !r.hasValue) && SemaConst_goesByUnknownSize(f->e, kids, count)) {
        SemaConst_noValue(&r);
        r.notComputed = true;
        ev->state.failed = ev->state.failed || (ev->forWarning && f->evaluated);
      }
      if (!r.hasValue && r.notComputed && r.ice == ICE_NO && QualType_isIntegerType(f->e->type) &&
          isIceByValue(f->e))
        r.ice = ICE_NOT_COMPUTED;
      // Clang's CheckEvalInICE(), which stops at undefined behaviour, unlike the evaluation of the
      // whole expression.
      if ((f->e->kind == EXPR_CALL || f->e->kind == EXPR_OFFSETOF) && ev->state.undefined)
        r.ice = ICE_NO;
    }
    r.undecidedCause = undecided;
    endFrame(ev, f, &r);
    results->used -= count * sizeof(NodeResult);
    frames->used -= sizeof(EvalFrame);
    GrowableBuffer_append(results, &r, sizeof(r));
  }
  assert(results->used == sizeof(NodeResult) && "one result");
  *out = *(const NodeResult *)results->data;
  results->used = 0;
  ev->foldsOnly = first.foldsOnly;
}

void SemaConst_evaluateAddress(Evaluation *ev, const Expr *lvalue, NodeResult *out) {
  assert(
      (lvalue->category == VALUE_LVALUE ||
       SemaConst_isAggregate(QualType_valueType(lvalue->type))) &&
      "an lvalue, or a value of a structure, union or array type");
  evaluateTree(ev, lvalue, out);
}

void SemaConst_evaluate(Evaluation *ev, const Expr *root, NodeResult *out) {
  evaluateTree(ev, root, out);
  // Of a member of a value too, the address is what the evaluation gives (see
  // SemaConst_lvalueNode()).
  if (root->category == VALUE_LVALUE ||
      (out->hasValue && out->value.kind == CONST_VALUE_ADDRESS &&
       SemaConst_isAggregate(QualType_valueType(root->type)))) {
    // The value of the object, as the context converts it.
    IceKind ice = out->ice;
    SemaConst_readLvalue(ev, root, true, out);
    out->ice = ice;
  }
}

void SemaConst_start(Evaluation *ev, Sema *s) {
  ev->s = s;
  ev->quiet = false;
  ev->ignoreSideEffects = false;
  ev->forWarning = false;
  ev->keeps = false;
  ev->sideEffects = false;
  ev->passedNotComputed = false;
  ev->foldsOnly = false;
  ev->goesOn = false;
  ev->usesConstantP = false;
  ConstEvalState_init(&ev->state);
  ev->noteLoc = NULL;
  s->evalOverflows_.used = 0;
}

ConstMode SemaConst_mode(const Evaluation *ev, bool evaluated) {
  unsigned mode = ev->forWarning ? CONST_MODE_WARNING : CONST_MODE_REQUIRED;
  if (evaluated && ev->ignoreSideEffects) {
    mode |= ev->foldsOnly ? CONST_MODE_FOLDS : CONST_MODE_IGNORES;
    if (ev->sideEffects)
      mode |= CONST_MODE_LATER;
  }
  return (ConstMode)mode;
}

void SemaConst_startMode(Evaluation *ev, Sema *s, ConstMode mode) {
  SemaConst_start(ev, s);
  ev->forWarning = mode & CONST_MODE_WARNING;
  ev->foldsOnly = mode & CONST_MODE_FOLDS;
  ev->ignoreSideEffects = mode & (CONST_MODE_FOLDS | CONST_MODE_IGNORES);
  ev->sideEffects = mode & CONST_MODE_LATER;
}

SMLoc SemaConst_exprLoc(const Expr *e) {
  for (;;) {
    switch (e->kind) {
    case EXPR_UNARY:
    case EXPR_BINARY:
    case EXPR_ASSIGN:
    case EXPR_MEMBER:
      return e->loc;
    case EXPR_SUBSCRIPT:
      // Clang's getBase(): the pointer operand.
      e = e->u.subscript.swapped ? e->u.subscript.rhs : e->u.subscript.lhs;
      continue;
    case EXPR_OPAQUE_VALUE:
      e = e->u.opaque.source;
      continue;
    default:
      return e->range.start;
    }
  }
}
