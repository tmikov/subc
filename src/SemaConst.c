/// \file SemaConst.c
/// Constant expressions where declarations need them (Sema_checkConstant()): the evaluation of
/// a typed tree, its integer-constant-expression status and what each context makes of them,
/// with Clang 18's diagnostics; the folding that Clang's warnings need (SemaConst_fold()); the
/// folding of the variably modified types of declarations that cannot have one; the alignment
/// of `_Alignas`.
///
/// One walk of the tree computes, for every node, whether it is an integer constant expression
/// as Clang's CheckICE() decides it, which looks into the operands that are not evaluated too,
/// and its value, with part 4's operations (ConstValue.h). The problems of the operations that
/// are evaluated go to a ConstEvalState, which keeps Clang's note, and the overflows to a list,
/// reported once the whole is known to be an integer constant expression. The walk does not
/// recurse: it keeps the nodes on the path from the root and the results of their children on
/// stacks of the Sema, so a chain of operators of any length costs no machine stack.

#include "Sema.h"
#include "SemaExprInternal.h"
#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

/// Whether a subexpression is an integer constant expression, as Clang's CheckICE() classifies
/// it, from the best to the worst.
typedef enum IceKind {
  /// An integer constant expression.
  ICE_YES,
  /// One only where it is not evaluated: a `/` or `%` whose right operand is 0, the signed
  /// `MIN / -1` and `MIN % -1`, a comma.
  ICE_IF_UNEVALUATED,
  /// Not one.
  ICE_NO,
} IceKind;

/// What the evaluation knows of a node once its children are done.
typedef struct NodeResult {
  /// Whether the node is an integer constant expression.
  IceKind ice;
  /// Whether it has a value: no operation in it that its value depends on failed. Computed also
  /// for a node that is not evaluated, without its problems being recorded, since whether its
  /// parent is an integer constant expression may depend on it.
  bool hasValue;
  /// The value, of the node's type, when \c hasValue; perhaps unknown (see ConstValue::known).
  ConstValue value;
} NodeResult;

/// A node on the path of the walk.
typedef struct EvalFrame {
  /// The node.
  const Expr *e;
  /// Whether it is evaluated: the operations it does are those of the expression's value.
  bool evaluated;
  /// The number of its children visited.
  unsigned next;
} EvalFrame;

/// An overflow of an evaluated operation, reported if the expression is an integer constant
/// expression.
typedef struct OverflowWarning {
  /// The operator.
  SMLoc loc;
  /// The value, wrapped.
  ConstValue value;
  /// The type the warning names.
  QualType type;
} OverflowWarning;

/// The state of one evaluation.
typedef struct Evaluation {
  /// The state.
  Sema *s;
  /// The problems of the evaluated operations.
  ConstEvalState state;
  /// Where the problem \c state keeps comes from: its operator, or the operand that is not a
  /// constant of a failure without a problem.
  SMLoc noteLoc;
} Evaluation;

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

/// \param e A node.
/// \return the number of its children that the walk visits: none for `sizeof` and `_Alignof`,
///   whose operand is not evaluated and does not matter to Clang's CheckICE() but for its type.
static unsigned childCount(const Expr *e) {
  switch (e->kind) {
  case EXPR_PAREN:
  case EXPR_UNARY:
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return 1;
  case EXPR_BINARY:
    return 2;
  case EXPR_CONDITIONAL:
    return e->u.conditional.lhs ? 3 : 2;
  default:
    return 0;
  }
}

/// \param e A node.
/// \param i The index of one of its children (see childCount()): of a conditional, the
///   condition, the second operand unless it is GNU `a ?: b`, then the third.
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
    return i == 0 ? e->u.binary.lhs : e->u.binary.rhs;
  default:
    assert(e->kind == EXPR_CONDITIONAL && "a node with children");
    if (i == 0)
      return e->u.conditional.cond;
    if (i == 1 && e->u.conditional.lhs)
      return e->u.conditional.lhs;
    return e->u.conditional.rhs;
  }
}

/// \param r A result.
/// \param truth Receives whether its value is true.
/// \return whether its truth is known: it has a value, which this host computed.
static bool truthOf(const NodeResult *r, bool *truth) {
  ConstDetail detail;
  return r->hasValue && ConstValue_isKnown(&r->value) &&
      ConstValue_isTrue(&r->value, truth, &detail) == CONST_PROBLEM_NONE;
}

/// \param f The frame of a node.
/// \param i The index of its next child.
/// \param done The results of its children before \p i.
/// \return whether child \p i is evaluated: those of an evaluated node are, but for the operand
///   of `&&`, `||` and `?:` that the value of the first does not select.
static bool isChildEvaluated(const EvalFrame *f, unsigned i, const NodeResult *done) {
  const Expr *e = f->e;
  bool truth = false;
  if (!f->evaluated)
    return false;
  if (e->kind == EXPR_BINARY && i == 1 &&
      (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR))
    return truthOf(&done[0], &truth) && truth == (e->u.binary.op == EXPR_OP_LAND);
  if (e->kind == EXPR_CONDITIONAL && i > 0) {
    if (!truthOf(&done[0], &truth))
      return false;
    if (!e->u.conditional.lhs)
      return !truth;
    return i == 1 ? truth : !truth;
  }
  return true;
}

// ---------------------------------------------------------------------------------------------
// Recording the problems

/// Record what an operation reported, if it is evaluated: its problem in the evaluation's state
/// (with its location if the state keeps it), and an overflow in the list of overflow warnings.
///
/// \param ev The evaluation.
/// \param evaluated Whether the operation is evaluated.
/// \param p The problem.
/// \param d The detail.
/// \param loc The operator.
/// \param result The result of the operation.
static void record(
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

/// Record an evaluated operand that is not a constant: a failure without a note, whose location
/// becomes that of the error if nothing was kept before.
///
/// \param ev The evaluation.
/// \param evaluated Whether the operand is evaluated.
/// \param loc The operand.
static void recordFailure(Evaluation *ev, bool evaluated, SMLoc loc) {
  if (!evaluated)
    return;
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
      if (!truthOf(a, &truth))
        return ICE_NO;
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
  r->hasValue = a->hasValue;
  if (!a->hasValue)
    return;
  ConstProblem p = ConstValue_isTrue(&a->value, &truth, &d);
  if (p == CONST_PROBLEM_NONE && truth == isAnd) {
    // The right operand decides.
    decider = b;
    r->hasValue = b->hasValue;
    if (!b->hasValue)
      return;
    p = ConstValue_isTrue(&b->value, &truth, &d);
  }
  if (p != CONST_PROBLEM_NONE) {
    record(ev, evaluated, p, &d, e->loc, NULL);
    ConstValue_initUnknown(&r->value, tt, e->type, decider->value.unknownCause);
    return;
  }
  ConstValue_initInt(&r->value, tt, e->type, Int128_fromS64(truth));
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
  const NodeResult *a = &kids[0], *b = &kids[1];
  r->ice = binaryIce(ev->s, op, a, b);
  if (op == EXPR_OP_LAND || op == EXPR_OP_LOR) {
    logicalValue(ev, e, evaluated, a, b, r);
    return;
  }
  r->hasValue = a->hasValue && b->hasValue;
  if (!r->hasValue)
    return;
  if (op == EXPR_OP_COMMA) {
    r->value = b->value;
    return;
  }
  ConstDetail d;
  ConstProblem p =
      ConstValue_binary(ev->s->types, kBinaryOps[op], &a->value, &b->value, &r->value, &d);
  r->hasValue = d.hasValue;
  record(ev, evaluated, p, &d, e->loc, &r->value);
}

/// A conditional operator, GNU `a ?: b` included.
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
  bool gnu = !e->u.conditional.lhs;
  const NodeResult *c = &kids[0], *t = gnu ? NULL : &kids[1], *f = &kids[gnu ? 1 : 2];
  bool truth = false;
  // Clang's CheckICE(): the operands not evaluated count, but an operand that is one only where
  // it is not evaluated depends on the condition.
  if (c->ice == ICE_NO || f->ice == ICE_NO || (t && t->ice == ICE_NO))
    r->ice = ICE_NO;
  else if (c->ice == ICE_IF_UNEVALUATED)
    r->ice = ICE_IF_UNEVALUATED;
  else if (gnu)
    r->ice = f->ice == ICE_IF_UNEVALUATED && truthOf(c, &truth) && truth ? ICE_YES : f->ice;
  else if (t->ice == ICE_YES && f->ice == ICE_YES)
    r->ice = ICE_YES;
  else if (!truthOf(c, &truth))
    r->ice = ICE_NO;
  else
    r->ice = truth ? t->ice : f->ice;

  r->hasValue = c->hasValue;
  if (!c->hasValue)
    return;
  ConstDetail d;
  ConstProblem p = ConstValue_isTrue(&c->value, &truth, &d);
  if (p != CONST_PROBLEM_NONE) {
    record(ev, evaluated, p, &d, e->loc, NULL);
    ConstValue_initUnknown(&r->value, tt, e->type, c->value.unknownCause);
    return;
  }
  if (!truth || !gnu) {
    const NodeResult *arm = truth ? t : f;
    r->hasValue = arm->hasValue;
    r->value = arm->value;
    return;
  }
  // GNU `a ?: b` gives the condition's value, converted to the result type.
  p = ConstValue_convert(tt, &c->value, e->type, &r->value, &d);
  record(ev, evaluated, p, &d, e->loc, &r->value);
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
  switch (e->u.cast.castKind) {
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
    // A floating literal cast to an integer type that can represent it is one (C11 6.6p6).
    const Expr *lit = e->u.cast.operand;
    while (lit->kind == EXPR_PAREN || lit->kind == EXPR_IMPLICIT_CAST)
      lit = lit->kind == EXPR_PAREN ? lit->u.paren.sub : lit->u.cast.operand;
    if (lit->kind == EXPR_FLOAT_LITERAL) {
      const ConstValue *v = &lit->u.literal.value;
      r->ice = ConstValue_isKnown(v) && ConstValue_floatLiteralFitsInteger(tt, v, e->type) ? ICE_YES
                                                                                           : ICE_NO;
    }
  }
  r->hasValue = a->hasValue;
  if (!a->hasValue)
    return;
  ConstDetail d;
  ConstProblem p = ConstValue_convert(tt, &a->value, e->type, &r->value, &d);
  record(ev, evaluated, p, &d, e->loc, &r->value);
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
  switch (e->u.unary.op) {
  case EXPR_OP_MINUS:
    op = CONST_OP_NEG;
    break;
  case EXPR_OP_NOT:
    op = CONST_OP_NOT;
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
  record(ev, evaluated, p, &d, e->loc, &r->value);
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
  TypeKind k = QualType_kind(t);
  uint64_t value = 1;
  r->ice = ICE_YES;
  r->hasValue = true;
  if (k != TY_VOID && k != TY_FUNCTION) {
    if (e->kind == EXPR_ALIGNOF) {
      value = QualType_alignOf(t);
    } else if (!QualType_hasConstantSize(t) || QualType_isTooLarge(t)) {
      r->ice = ICE_NO;
      r->hasValue = false;
      recordFailure(ev, evaluated, e->loc);
      return;
    } else {
      value = QualType_sizeOf(t);
    }
  }
  ConstValue_initInt(&r->value, ev->s->types, e->type, Int128_fromU64(value));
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
    r->ice = ICE_YES;
    r->hasValue = true;
    r->value = e->u.literal.value;
    break;
  case EXPR_ENUM_CONST:
    r->ice = ICE_YES;
    r->hasValue = true;
    r->value = e->u.enumConst.value;
    break;
  case EXPR_PAREN:
    *r = kids[0];
    break;
  case EXPR_UNARY:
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
  }
  // No node of another type than an integer type is one (Clang's CheckICE()).
  if (!QualType_isIntegerType(e->type))
    r->ice = ICE_NO;
}

/// Evaluate \p root, which is evaluated, without recursion.
///
/// \param ev The evaluation, its state initialized.
/// \param root The expression.
/// \param out Receives its result.
static void evaluate(Evaluation *ev, const Expr *root, NodeResult *out) {
  GrowableBuffer *frames = &ev->s->evalFrames_, *results = &ev->s->evalResults_;
  assert(!frames->used && !results->used && "evaluations do not nest");
  EvalFrame first = {root, true, 0};
  GrowableBuffer_append(frames, &first, sizeof(first));
  while (frames->used) {
    EvalFrame *f = (EvalFrame *)(frames->data + frames->used) - 1;
    unsigned count = childCount(f->e);
    const NodeResult *top = (const NodeResult *)(results->data + results->used);
    if (f->next < count) {
      EvalFrame child = {childAt(f->e, f->next), isChildEvaluated(f, f->next, top - f->next), 0};
      ++f->next;
      GrowableBuffer_append(frames, &child, sizeof(child));
      continue;
    }
    NodeResult r;
    nodeResult(ev, f->e, f->evaluated, top - count, &r);
    results->used -= count * sizeof(NodeResult);
    frames->used -= sizeof(EvalFrame);
    GrowableBuffer_append(results, &r, sizeof(r));
  }
  assert(results->used == sizeof(NodeResult) && "one result");
  *out = *(const NodeResult *)results->data;
  results->used = 0;
}

/// Start an evaluation: nothing recorded.
///
/// \param ev The evaluation to initialize.
/// \param s The state.
static void startEvaluation(Evaluation *ev, Sema *s) {
  ev->s = s;
  ConstEvalState_init(&ev->state);
  ev->noteLoc = NULL;
  s->evalOverflows_.used = 0;
}

// ---------------------------------------------------------------------------------------------
// Reporting

/// Report a diagnostic, with a note when \p note is not NULL, dropped with it.
///
/// \param s The state.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param id The warning, or WARN_NONE for an error.
/// \param loc Where.
/// \param message The text.
/// \param note The note's text, or NULL.
/// \param noteLoc Where the note is.
static void reportWithNote(
    Sema *s,
    DiagnosticKind kind,
    WarningID id,
    SMLoc loc,
    const char *message,
    const char *note,
    SMLoc noteLoc) {
  DiagnosticInfo n = {.kind = DIAG_KIND_NOTE, .message = note, .primaryLoc = noteLoc};
  DiagnosticInfo info = {.kind = kind, .warningId = id, .message = message, .primaryLoc = loc};
  if (note)
    DiagnosticInfo_addNote(&info, &n);
  SourceMgr_reportDiagnostic(s->sm, &info);
}

/// Report that an expression is not an integer constant expression, as Clang's
/// VerifyIntegerConstantExpression() does: at its start with the evaluator's note, or, when the
/// evaluation failed on an operand that is not a constant (a failure without a note), at that
/// operand without a note.
///
/// \param ev The evaluation of \p e.
/// \param e The expression.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param id The warning, or WARN_NONE for an error.
/// \param message The text.
static void reportNotIce(
    Evaluation *ev,
    const Expr *e,
    DiagnosticKind kind,
    WarningID id,
    const char *message) {
  ConstEvalState *st = &ev->state;
  if (st->failed && st->problem == CONST_PROBLEM_NONE) {
    reportWithNote(ev->s, kind, id, ev->noteLoc, message, NULL, NULL);
    return;
  }
  // The value is known: a value this host cannot compute is not why it is not a constant.
  if (st->problem == CONST_PROBLEM_NONE || st->problem == CONST_PROBLEM_NOT_EVALUABLE) {
    reportWithNote(ev->s, kind, id, e->range.start, message, NULL, NULL);
    return;
  }
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(st->problem, &st->detail, &note);
  reportWithNote(ev->s, kind, id, e->range.start, message, note.data, ev->noteLoc);
  StringBuffer_done(&note);
}

/// Report the overflow warnings of an integer constant expression, in the order of its
/// operations.
///
/// \param s The state.
static void reportOverflows(Sema *s) {
  const OverflowWarning *w = (const OverflowWarning *)s->evalOverflows_.data;
  size_t count = s->evalOverflows_.used / sizeof(OverflowWarning);
  StringBuffer value, type;
  StringBuffer_init(&value);
  StringBuffer_init(&type);
  for (size_t i = 0; i < count; ++i) {
    StringBuffer_clear(&value);
    StringBuffer_clear(&type);
    ConstValue_format(s->types, &w[i].value, &value);
    QualType_printQuoted(w[i].type, &type);
    SourceMgr_reportWarning(
        s->sm,
        w[i].loc,
        WARN_INTEGER_OVERFLOW,
        "overflow in expression; result is %s with type %s",
        value.data,
        type.data);
  }
  StringBuffer_done(&value);
  StringBuffer_done(&type);
}

/// Report an expression of another type than an integer type where \p ctx needs one.
///
/// \param s The state.
/// \param e The expression.
/// \param ctx The context.
static void reportNotInteger(Sema *s, const Expr *e, ConstContext ctx) {
  StringBuffer type;
  StringBuffer_init(&type);
  QualType_printQuoted(e->type, &type);
  switch (ctx) {
  case CONST_ARRAY_SIZE_FILE:
  case CONST_ARRAY_SIZE_FIELD:
    SourceMgr_reportError(
        s->sm, e->range.start, "size of array has non-integer type %s", type.data);
    break;
  case CONST_ENUMERATOR:
  case CONST_BIT_WIDTH:
  case CONST_STATIC_ASSERT:
    SourceMgr_reportError(
        s->sm,
        e->range.start,
        "integer constant expression must have integer type, not %s",
        type.data);
    break;
  case CONST_ALIGNMENT:
    SourceMgr_reportError(s->sm, e->range.start, "'aligned' attribute requires integer constant");
    break;
  case CONST_ATTRIBUTE_ARG:
    break;
  }
  StringBuffer_done(&type);
}

/// Report an expression whose value depends on one this host cannot compute, where its value
/// is required: subc's own error, with the note that names the floating type.
///
/// \param ev The evaluation of \p e.
/// \param e The expression.
static void reportNotEvaluable(Evaluation *ev, const Expr *e) {
  const char *message = "constant expression cannot be evaluated on this host";
  if (ev->state.problem != CONST_PROBLEM_NOT_EVALUABLE) {
    reportWithNote(ev->s, DIAG_KIND_ERROR, WARN_NONE, e->range.start, message, NULL, NULL);
    return;
  }
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(ev->state.problem, &ev->state.detail, &note);
  reportWithNote(
      ev->s, DIAG_KIND_ERROR, WARN_NONE, e->range.start, message, note.data, ev->noteLoc);
  StringBuffer_done(&note);
}

// ---------------------------------------------------------------------------------------------
// The contexts

ConstStatus Sema_checkConstant(Sema *s, Expr *e, ConstContext ctx, ConstValue *out) {
  if (!QualType_isIntegerType(e->type)) {
    reportNotInteger(s, e, ctx);
    return CONST_STATUS_INVALID;
  }
  Evaluation ev;
  NodeResult r;
  startEvaluation(&ev, s);
  evaluate(&ev, e, &r);
  ConstStatus status;
  bool folded = r.hasValue && !ev.state.failed;
  if (r.hasValue && !ConstValue_isKnown(&r.value)) {
    reportNotEvaluable(&ev, e);
    status = CONST_STATUS_INVALID;
  } else if (r.ice == ICE_YES) {
    if (ctx != CONST_ATTRIBUTE_ARG)
      reportOverflows(s);
    status = CONST_STATUS_ICE;
  } else {
    switch (ctx) {
    case CONST_ARRAY_SIZE_FILE:
    case CONST_ARRAY_SIZE_FIELD:
      // A declaration folds it as Clang's EvaluateAsInt() does, which fails on undefined
      // behaviour.
      status = folded && !ev.state.undefined ? CONST_STATUS_FOLDED : CONST_STATUS_NOT_CONSTANT;
      break;
    case CONST_ATTRIBUTE_ARG:
      status = CONST_STATUS_NOT_CONSTANT;
      break;
    case CONST_ALIGNMENT:
      reportNotIce(
          &ev, e, DIAG_KIND_ERROR, WARN_NONE, "'aligned' attribute requires integer constant");
      status = CONST_STATUS_NOT_CONSTANT;
      break;
    case CONST_ENUMERATOR:
    case CONST_BIT_WIDTH:
    case CONST_STATIC_ASSERT:
      if (folded) {
        reportNotIce(
            &ev,
            e,
            DIAG_KIND_WARNING,
            WARN_GNU_FOLDING_CONSTANT,
            "expression is not an integer constant expression; folding it to a constant is a GNU "
            "extension");
        status = CONST_STATUS_FOLDED;
      } else {
        reportNotIce(
            &ev,
            e,
            DIAG_KIND_ERROR,
            WARN_NONE,
            ctx == CONST_STATIC_ASSERT
                ? "static assertion expression is not an integral constant expression"
                : "expression is not an integer constant expression");
        status = CONST_STATUS_NOT_CONSTANT;
      }
      break;
    default:
      assert(false && "unknown context");
      status = CONST_STATUS_NOT_CONSTANT;
      break;
    }
  }
  if (status == CONST_STATUS_ICE || status == CONST_STATUS_FOLDED)
    *out = r.value;
  s->evalOverflows_.used = 0;
  return status;
}

bool SemaConst_fold(Sema *s, const Expr *e, ConstValue *out) {
  Evaluation ev;
  NodeResult r;
  startEvaluation(&ev, s);
  evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue || ev.state.failed || ev.state.undefined || !ConstValue_isKnown(&r.value) ||
      r.value.kind != CONST_VALUE_INT)
    return false;
  *out = r.value;
  return true;
}

bool SemaConst_evaluate(Sema *s, const Expr *e, ConstValue *out) {
  Evaluation ev;
  NodeResult r;
  startEvaluation(&ev, s);
  evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue || ev.state.failed || !ConstValue_isKnown(&r.value))
    return false;
  *out = r.value;
  return true;
}

bool Sema_checkAlignment(Sema *s, Expr *e, SMLoc loc, bool isAlignas, unsigned *align) {
  *align = 0;
  ConstValue v;
  if (Sema_checkConstant(s, e, CONST_ALIGNMENT, &v) != CONST_STATUS_ICE)
    return false;
  // Clang reads the bits of the value as an unsigned number.
  Int128 bits = Int128_truncate(ConstValue_int(&v), intWidth(s->types, v.type), false);
  uint64_t value = bits.lo;
  // C11 6.7.5p6: `_Alignas(0)` has no effect.
  if (isAlignas && !value && !bits.hi)
    return true;
  uint64_t word = bits.hi ? bits.hi : value;
  if (!word || (word & (word - 1)) || (bits.hi && value)) {
    SourceMgr_reportError(s->sm, loc, "requested alignment is not a power of 2");
    return false;
  }
  if (bits.hi || value > (UINT64_C(1) << 32)) {
    SourceMgr_reportError(s->sm, loc, "requested alignment must be 4294967296 bytes or smaller");
    return false;
  }
  *align = value > TYPE_MAX_ALIGN ? TYPE_MAX_ALIGN : (unsigned)value;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Variably modified types

bool Sema_isVariablyModified(QualType t) {
  for (;;) {
    switch (QualType_kind(t)) {
    case TY_POINTER:
      t = PointerType_pointee(t);
      break;
    case TY_ARRAY:
      if (ArrayType_bound(t) == ARRAY_BOUND_VARIABLE)
        return true;
      t = ArrayType_element(t);
      break;
    default:
      return false;
    }
  }
}

bool Sema_isVariableLengthArray(QualType t) {
  for (; QualType_kind(t) == TY_ARRAY; t = ArrayType_element(t)) {
    if (ArrayType_bound(t) == ARRAY_BOUND_VARIABLE)
      return true;
  }
  return false;
}

/// One pointer or array of a type that Sema_foldVariablyModified() takes apart.
typedef struct TypeLayer {
  /// The pointer type or the array type.
  QualType type;
} TypeLayer;

/// \param t A pointer type or an array type.
/// \return the type it points to, or its element type.
static QualType innerType(QualType t) {
  return QualType_kind(t) == TY_POINTER ? PointerType_pointee(t) : ArrayType_element(t);
}

VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound) {
  TypeTable *tt = s->types;
  // How many pointers and arrays lead to the innermost variable length array.
  size_t depth = 0, layerCount = 0;
  for (QualType cur = t; QualType_kind(cur) == TY_POINTER || QualType_kind(cur) == TY_ARRAY;
       cur = innerType(cur)) {
    ++depth;
    if (QualType_kind(cur) == TY_ARRAY && ArrayType_bound(cur) == ARRAY_BOUND_VARIABLE)
      layerCount = depth;
  }
  if (!layerCount)
    return VM_FOLD_NONE;
  // Those layers, outermost first, and the type under them, which stays as it is.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, layerCount * sizeof(TypeLayer));
  QualType base = t;
  for (size_t i = 0; i < layerCount; ++i) {
    TypeLayer layer = {base};
    GrowableBuffer_append(&layers, &layer, sizeof(layer));
    base = innerType(base);
  }
  // Rebuild them from the innermost out, each variable bound folded.
  VMFold result = VM_FOLD_FOLDED;
  const TypeLayer *l = (const TypeLayer *)layers.data;
  for (size_t i = layers.used / sizeof(TypeLayer); i-- > 0 && result == VM_FOLD_FOLDED;) {
    QualType type = l[i].type;
    if (QualType_kind(type) == TY_POINTER) {
      base = QualType_withQuals(TypeTable_pointer(tt, base), QualType_quals(type));
      continue;
    }
    ArrayBound kind = ArrayType_bound(type);
    if (kind != ARRAY_BOUND_VARIABLE) {
      base = TypeTable_array(tt, base, kind, ArrayType_size(type), NULL);
      continue;
    }
    ConstValue v;
    if (!SemaConst_fold(s, (const Expr *)ArrayType_sizeExpr(type), &v)) {
      result = VM_FOLD_NOT_CONSTANT;
      break;
    }
    Int128 n = ConstValue_int(&v);
    bool isSigned = TypeTable_isSignedInteger(tt, v.type);
    if (isSigned && Int128_isNegative(n)) {
      result = VM_FOLD_NEGATIVE;
      break;
    }
    QualType array =
        TypeTable_array(tt, base, ARRAY_BOUND_CONSTANT, n.hi ? UINT64_MAX : n.lo, NULL);
    if (n.hi || QualType_isTooLarge(array)) {
      *bound = v;
      result = VM_FOLD_TOO_LARGE;
      break;
    }
    base = array;
  }
  GrowableBuffer_done(&layers);
  if (result == VM_FOLD_FOLDED)
    *fixed = base;
  return result;
}
