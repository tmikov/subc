/// \file SemaFlow.c
/// The walk over a function body that finds what control comes to, with the results of Clang's
/// graph of the function (its CFG, and the reachability of its blocks from the entry).
///
/// The walk goes over the body in the order of execution. What it knows is where control has come
/// from (Walk::at), a FlowPoint (FlowPoints.h): the start of the function; a label, a loop or the
/// end of an `if`, where the ways from several points meet; or nowhere, after a jump, a `return` or
/// a call that does not return. Each node is marked with the point it is at when it is left (an
/// expression, once its operands are evaluated) or come to (a statement). At the end of the walk
/// the ways from the start are followed, those back too, and the marks say whether their points are
/// reached.
///
/// An `&&` or `||` that is the condition of an `if`, a `while`, a `for` or a `?:`, or an operand of
/// another one, leads on in two ways, as true and as false (Walk::onTrue, Walk::onFalse), and is
/// itself in no block of Clang's graph: `if (x && die()) S` never comes to S. Anywhere else the two
/// ways meet again after it. Any other condition is a value, from which control goes on by both
/// ways but the one that its truth excludes (SemaFlowCond.c).
///
/// A condition may be a constant for Clang whose value subc does not know (FLOW_NOT_COMPUTED). One
/// of the two ways is excluded then, and the walk cannot tell which: both are choices. What is
/// behind one of them is not said to be reached; what is behind both is (FlowFork).
///
/// What Clang's graph does not contain is not walked and stays FLOW_NOT_MET: the operand of
/// `sizeof`, but the bounds of a type name that is an array; the parts of `_Generic` and
/// `__builtin_choose_expr` that are not chosen; the arguments of `__builtin_object_size`; the
/// bounds in a type that is no array, such as `int (*)[n]`, and those in a cast; the constants of
/// `case`s.
///
/// Nothing is recursive: the nodes being walked are on a stack (Walk::frames).

#include "SemaFlow.h"

#include "Decl.h"
#include "FlowPoints.h"
#include "Init.h"
#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"

#include <assert.h>
#include <string.h>

/// How a node is walked.
typedef enum FrameKind {
  /// An expression whose operands are evaluated one after another, or a call.
  FRAME_EXPR,
  /// `&&` or `||`.
  FRAME_LOGICAL,
  /// `?:`.
  FRAME_CONDITIONAL,
  /// A node of an initializer.
  FRAME_INIT,
  /// A statement.
  FRAME_STMT,
} FrameKind;

/// No frame.
#define NO_FRAME SIZE_MAX

/// A node being walked.
typedef struct FlowFrame {
  /// The node: an Expr, an Init or a Stmt, by \c kind.
  const void *node;
  /// How it is walked.
  FrameKind kind;
  /// FRAME_LOGICAL: whether it leads on in two ways.
  bool isRouted;
  /// FRAME_LOGICAL, FRAME_CONDITIONAL and `if`: whether the last one of Walk::forks is that of the
  /// left operand or the condition.
  bool hasFork;
  /// A loop: the start of each round.
  FlowPoint head;
  /// What waits for the rest of the node. FRAME_LOGICAL: where it is left after its left operand.
  /// FRAME_CONDITIONAL and `if`: where the condition is false, then the end of the first arm.
  /// A loop and a `switch`: where control goes on after it from, by `break` or otherwise.
  FlowPoint after;
  /// A loop: where it goes on from by `continue`.
  FlowPoint continued;
  /// The number of steps done.
  size_t step;
  /// A loop and a `switch`: Walk::breakable and Walk::loop around it.
  size_t outerBreakable, outerLoop;
} FlowFrame;

/// A `switch` whose body is walked.
typedef struct FlowSwitch {
  /// Where it selects; POINT_NOWHERE also if it may select by a constant that is not known.
  FlowPoint from;
  /// Whether it selects by a constant: control goes to \c match alone, if there is one.
  bool isConstant;
  /// The `case` of that constant; NULL for none.
  const Stmt *match;
  /// Where control comes to its `default` from, or to what is after it without one.
  FlowPoint toDefault;
} FlowSwitch;

/// A condition that is always true or always false, and nobody knows which, while the parts of its
/// node after it are walked: the ways out of it are choices. The part after the one is an arm, then
/// that after the other.
typedef struct FlowFork {
  /// From where control comes to one of the two ways for certain; POINT_NOWHERE if from nowhere.
  FlowPoint base;
  /// The arm that is walked.
  FlowArm arm;
} FlowFork;

/// The state of a walk.
typedef struct Walk {
  /// The state of sema.
  Sema *s;
  /// Whether each `case` and `default` is reached.
  bool casesLive;
  /// The marks, and whether there are any to set. During the walk they are FLOW_NOT_MET or the
  /// point of the node plus 1, so that a mark for POINT_NOWHERE is FLOW_DEAD and one for
  /// POINT_START is FLOW_REACHED.
  UintptrVoidTable *marks;
  bool hasMarks;
  /// What the conditions are.
  FlowTruths truths;
  /// The nodes being walked, FlowFrame, the innermost last.
  GrowableBuffer frames;
  /// The `switch`es being walked, FlowSwitch, the innermost last.
  GrowableBuffer switches;
  /// The conditions that are not known around the nodes being walked, FlowFork, the innermost last.
  GrowableBuffer forks;
  /// The points and the ways between them.
  FlowPoints points;
  /// Where the walk is.
  FlowPoint at;
  /// After an `&&` or `||` that leads on in two ways, or split(): where control leaves it as true,
  /// and as false.
  FlowPoint onTrue, onFalse;
  /// Then too: whether choices lead there, and from where control comes to one of the two for
  /// certain (POINT_NOWHERE if from nowhere, or if it comes to one that is known).
  bool isFork;
  FlowPoint base;
  /// Where control leaves the function by a `return` or a call that does not return.
  FlowPoint elsewhere;
  /// The index of the frame that a `break` leaves, and of the loop that a `continue` goes on with;
  /// NO_FRAME outside of one.
  size_t breakable, loop;
  /// The points of the labels, by their Decl.
  UintptrVoidTable labels;
  /// The nodes of initializers that several places hold and that were walked.
  UintptrVoidTable shared;
} Walk;

// ---------------------------------------------------------------------------------------------
// Points

/// \param w The walk.
/// \param a A point.
/// \param b Another one.
/// \return the point where the ways from the two meet.
static FlowPoint join(Walk *w, FlowPoint a, FlowPoint b) {
  return FlowPoints_join(&w->points, a, b);
}

/// Come to a point that there may be other ways to.
///
/// \param w The walk; it is at the point after it.
/// \param point The point.
static void comeTo(Walk *w, FlowPoint point) {
  FlowPoints_addWay(&w->points, w->at, point);
  if (w->at != POINT_START)
    w->at = point;
}

/// \param w The walk.
/// \param label The declaration of a label.
/// \return its point.
static FlowPoint labelPoint(Walk *w, const Decl *label) {
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&w->labels, (uintptr_t)label, NULL);
  if (!entry->value)
    entry->value = (void *)(uintptr_t)FlowPoints_new(&w->points);
  return (FlowPoint)(uintptr_t)entry->value;
}

/// Leave the function, by a `return` or a call that does not return.
///
/// \param w The walk.
static void leaveFunction(Walk *w) {
  w->elsewhere = join(w, w->elsewhere, w->at);
  w->at = POINT_NOWHERE;
}

/// Set the mark of a node, if it is one of interest. The walk is not known to come to one twice, as
/// it walks a shared node of an initializer once (isWalkedHere()): should it, a node is reached if
/// it is at any of its places.
///
/// \param w The walk, at the node.
/// \param node The node.
static void mark(Walk *w, const void *node) {
  if (!w->hasMarks)
    return;
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(w->marks, (uintptr_t)node);
  if (!entry)
    return;
  uintptr_t before = (uintptr_t)entry->value;
  FlowPoint point = before == FLOW_NOT_MET ? w->at : join(w, (FlowPoint)before - 1, w->at);
  entry->value = (void *)(uintptr_t)(point + 1);
}

/// \param w The walk, whose ways were followed.
/// \param point A point.
/// \return whether control comes to it for certain.
static bool isReached(const Walk *w, FlowPoint point) {
  return FlowPoints_reach(&w->points, point) == REACHED_SURELY;
}

/// Say of each node of interest whether it is reached.
///
/// \param w The walk, whose ways were followed; its marks become FlowMarks.
static void finishMarks(Walk *w) {
  UintptrVoidTableIterator it;
  UintptrVoidTable_createIterator(w->marks, &it);
  for (UintptrVoidTableEntry *entry; (entry = UintptrVoidTable_iteratorNext(&it));) {
    uintptr_t value = (uintptr_t)entry->value;
    if (value != FLOW_NOT_MET)
      entry->value =
          (void *)(uintptr_t)(isReached(w, (FlowPoint)value - 1) ? FLOW_REACHED : FLOW_DEAD);
  }
}

/// Leave a condition that is a value by the ways its truth allows.
///
/// \param w The walk, after the condition; Walk::onTrue, Walk::onFalse, Walk::isFork and Walk::base
///   are set.
/// \param truth What it is.
static void split(Walk *w, FlowTruth truth) {
  w->isFork = truth == FLOW_NOT_COMPUTED;
  w->base = w->at;
  w->onTrue = truth == FLOW_FALSE ? POINT_NOWHERE : w->at;
  w->onFalse = truth == FLOW_TRUE ? POINT_NOWHERE : w->at;
  if (w->isFork) {
    w->onTrue = FlowPoints_choose(&w->points, w->at);
    w->onFalse = FlowPoints_choose(&w->points, w->at);
  }
}

/// Leave a condition that is a value by the ways that what it is allows.
///
/// \param w The walk, after the condition; what split() sets is set.
/// \param e The condition.
static void splitBy(Walk *w, const Expr *e) {
  // What it is does not matter where control does not come.
  split(w, w->at != POINT_NOWHERE ? FlowTruths_ask(&w->truths, e) : FLOW_UNKNOWN);
}

// ---------------------------------------------------------------------------------------------
// What is behind a condition that is not known

/// Go on with the first of the two parts that a condition leads to.
///
/// \param w The walk, at the start of the part, Walk::isFork and Walk::base those of the condition.
/// \param f The frame of the node, of which FlowFrame::hasFork is set.
static void enterFirstArm(Walk *w, FlowFrame *f) {
  f->hasFork = w->isFork;
  if (!w->isFork)
    return;
  FlowFork fork = {w->base, FlowPoints_openArm(&w->points, w->at)};
  GrowableBuffer_append(&w->forks, &fork, sizeof(fork));
  w->at = fork.arm.start;
}

/// \param w The walk.
/// \return the innermost fork.
static FlowFork *innermostFork(Walk *w) {
  assert(w->forks.used && "a node with a fork");
  return (FlowFork *)(void *)(w->forks.data + w->forks.used) - 1;
}

/// Go on with the other part, once the first one was walked.
///
/// \param w The walk, at the end of the first part.
/// \param f The frame of the node; FlowFrame::after is where the other part starts, then where the
///   first one ends.
static void enterSecondArm(Walk *w, FlowFrame *f) {
  FlowPoint otherwise = f->after;
  f->after = w->at;
  w->at = otherwise;
  if (!f->hasFork)
    return;
  FlowFork *fork = innermostFork(w);
  if (!FlowPoints_alwaysComesTo(&w->points, fork->arm, f->after))
    fork->base = POINT_NOWHERE;
  FlowPoints_closeArm(&w->points, fork->arm);
  fork->arm = FlowPoints_openArm(&w->points, w->at);
  w->at = fork->arm.start;
}

/// Leave the node, once both parts were walked.
///
/// \param w The walk, at the end of the second part.
/// \param f The frame of the node.
static void leaveArms(Walk *w, const FlowFrame *f) {
  FlowPoint end = w->at;
  w->at = join(w, end, f->after);
  if (!f->hasFork)
    return;
  const FlowFork *fork = innermostFork(w);
  // Where control comes out of both, it does not matter which one it takes.
  if (FlowPoints_alwaysComesTo(&w->points, fork->arm, end))
    FlowPoints_addWay(&w->points, fork->base, w->at);
  FlowPoints_closeArm(&w->points, fork->arm);
  w->forks.used -= sizeof(FlowFork);
}

// ---------------------------------------------------------------------------------------------
// The stack

/// \param w The walk.
/// \param i The index of a frame.
/// \return the frame, valid until the next one is pushed.
static FlowFrame *frameAt(Walk *w, size_t i) {
  return (FlowFrame *)(void *)w->frames.data + i;
}

/// \param w The walk.
/// \return the number of frames.
static size_t frameCount(const Walk *w) {
  return w->frames.used / sizeof(FlowFrame);
}

/// Put a node on the stack: it is walked before what is there already.
///
/// \param w The walk.
/// \param kind How it is walked.
/// \param node The node.
/// \param isRouted FlowFrame::isRouted.
static void push(Walk *w, FrameKind kind, const void *node, bool isRouted) {
  FlowFrame f = {
      node,
      kind,
      isRouted,
      false,
      POINT_NOWHERE,
      POINT_NOWHERE,
      POINT_NOWHERE,
      0,
      NO_FRAME,
      NO_FRAME};
  GrowableBuffer_append(&w->frames, &f, sizeof(f));
}

/// \param e An expression.
/// \return whether it is `&&` or `||`, not in parentheses.
static bool isLogical(const Expr *e) {
  return e->kind == EXPR_BINARY &&
      (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR);
}

/// Walk an expression as a value. Of parentheses, `__extension__`, `_Generic` and
/// `__builtin_choose_expr` Clang's graph has what is in them alone.
///
/// \param w The walk.
/// \param e The expression, or NULL (nothing is walked).
static void pushValue(Walk *w, const Expr *e) {
  if (!e)
    return;
  e = Expr_ignoreParensAndSelections(e);
  push(
      w,
      isLogical(e)                      ? FRAME_LOGICAL
          : e->kind == EXPR_CONDITIONAL ? FRAME_CONDITIONAL
                                        : FRAME_EXPR,
      e,
      false);
}

/// Walk a condition: finishCondition() is to be called after it.
///
/// \param w The walk.
/// \param e The condition.
static void pushCondition(Walk *w, const Expr *e) {
  const Expr *inner = Expr_ignoreParensAndSelections(e);
  if (isLogical(inner))
    push(w, FRAME_LOGICAL, inner, true);
  else
    pushValue(w, inner);
}

/// Leave a condition: what split() sets is set.
///
/// \param w The walk, after pushCondition() of \p e.
/// \param e The condition.
static void finishCondition(Walk *w, const Expr *e) {
  // In parentheses it is asked as it is written: other rules hold for it then.
  if (!isLogical(Expr_ignoreParensAndSelections(e)))
    splitBy(w, e);
}

/// Walk the bounds of an array of variable length, the innermost first, as Clang's graph has them:
/// through arrays alone, as they are written.
///
/// \param w The walk.
/// \param type A type; nothing is walked if it is no such array.
static void pushBounds(Walk *w, QualType type) {
  while (QualType_typeKind(type) == TY_ARRAY && QualType_isVariablyModified(type)) {
    // The last one pushed is walked first.
    if (ArrayType_bound(type) != ARRAY_BOUND_ERROR)
      pushValue(w, ArrayType_sizeExpr(type));
    type = ArrayType_elementAsWritten(type);
  }
}

// ---------------------------------------------------------------------------------------------
// Expressions

/// \param s The state.
/// \param callee What a call calls (see Expr_calleeDecl()), or NULL.
/// \param name The name of a builtin that is no library function.
/// \return whether it is that builtin.
static bool isBuiltin(Sema *s, const Decl *callee, const char *name) {
  return callee && callee->kind == DECL_FUNCTION && !strcmp(Decl_name(callee), name) &&
      Sema_isBuiltinAlone(s, callee);
}

/// \param s The state.
/// \param call A call.
/// \return FLOW_TRUE if it does not return: by the type of what is called, by its declaration, or
///   as `__builtin_assume()` of what is always false; FLOW_NOT_COMPUTED if that is a constant that
///   is not known; otherwise FLOW_FALSE.
static FlowTruth neverReturns(Sema *s, const Expr *call) {
  QualType type = QualType_canonical(call->u.call.callee->type);
  if (QualType_kind(type) == TY_POINTER)
    type = PointerType_pointee(type);
  if (Type_isNoReturn(type.type))
    return FLOW_TRUE;
  const Decl *callee = Expr_calleeDecl(call);
  if (!callee || callee->kind != DECL_FUNCTION)
    return FLOW_FALSE;
  if (Decl_isNoReturn(callee))
    return FLOW_TRUE;
  if (!call->u.call.argCount || !isBuiltin(s, callee, "__builtin_assume"))
    return FLOW_FALSE;
  FlowTruth assumed = Sema_constantTruth(s, call->u.call.args[0]);
  return assumed == FLOW_FALSE ? FLOW_TRUE : assumed == FLOW_NOT_COMPUTED ? assumed : FLOW_FALSE;
}

/// Walk the operands of a call: what is called, then the arguments. An atomic operation, a node of
/// its own in Clang (AtomicExpr), has its operands in an order of its own, and no callee.
///
/// \param w The walk.
/// \param call The call.
static void pushCall(Walk *w, const Expr *call) {
  // By the number of arguments, which tells the forms apart: the pointer, the memory order, the
  // first value, the order after a failure, the second value, whether it may fail.
  static const unsigned char kAtomic[][6] = {
      [3] = {0, 2, 1},
      [4] = {0, 3, 1, 2},
      [5] = {0, 3, 1, 4, 2},
      [6] = {0, 4, 1, 5, 2, 3},
  };
  unsigned count = call->u.call.argCount;
  const Decl *builtin = Expr_builtinCallee(call);
  bool isAtomic = builtin && Sema_isAtomicOperation(builtin);
  bool omitted = builtin &&
      (isBuiltin(w->s, builtin, "__builtin_object_size") ||
       isBuiltin(w->s, builtin, "__builtin_dynamic_object_size"));
  for (unsigned i = omitted ? 0 : count; i-- > 0;)
    pushValue(w, call->u.call.args[isAtomic && count >= 3 && count <= 6 ? kAtomic[count][i] : i]);
  if (!isAtomic)
    pushValue(w, call->u.call.callee);
}

/// Walk the operands of an expression, in the order of their evaluation in Clang's graph: the last
/// one is pushed first.
///
/// \param w The walk.
/// \param e An expression of FRAME_EXPR.
static void pushOperands(Walk *w, const Expr *e) {
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_CHAR_LITERAL:
  case EXPR_STRING_LITERAL:
  case EXPR_ENUM_CONST:
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
  case EXPR_TYPES_COMPATIBLE:
  case EXPR_PREDEFINED:
  // The value of what was walked before it.
  case EXPR_OPAQUE_VALUE:
  // Never evaluated.
  case EXPR_ALIGNOF:
    break;
  case EXPR_SIZEOF:
    // An expression is not walked even where it is evaluated, as in Clang.
    if (e->u.trait.isType)
      pushBounds(w, e->u.trait.argType);
    break;
  case EXPR_UNARY:
    pushValue(w, e->u.unary.operand);
    break;
  case EXPR_BINARY:
    pushValue(w, e->u.binary.rhs);
    pushValue(w, e->u.binary.lhs);
    break;
  case EXPR_ASSIGN: {
    // The right one of `=` first, the left one of a compound assignment.
    bool simple = e->u.assign.op == EXPR_OP_ASSIGN;
    pushValue(w, simple ? e->u.assign.lhs : e->u.assign.rhs);
    pushValue(w, simple ? e->u.assign.rhs : e->u.assign.lhs);
    break;
  }
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    pushValue(w, e->u.cast.operand);
    break;
  case EXPR_SUBSCRIPT:
    pushValue(w, e->u.subscript.rhs);
    pushValue(w, e->u.subscript.lhs);
    break;
  case EXPR_CALL:
    pushCall(w, e);
    break;
  case EXPR_MEMBER:
    pushValue(w, e->u.member.base);
    break;
  case EXPR_OFFSETOF:
    for (unsigned i = e->u.offsetOf.count; i-- > 0;) {
      if (e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY)
        pushValue(w, e->u.offsetOf.comps[i].index);
    }
    break;
  case EXPR_VA_ARG:
    pushValue(w, e->u.vaArg.list);
    break;
  case EXPR_TRANSPARENT_UNION:
    pushValue(w, e->u.unionArg.operand);
    break;
  case EXPR_COMPOUND_LITERAL:
    if (e->u.compound.init)
      push(w, FRAME_INIT, e->u.compound.init, false);
    break;
  case EXPR_RECOVERY:
    for (size_t i = e->u.recovery.count; i-- > 0;)
      pushValue(w, e->u.recovery.subs[i]);
    break;
  case EXPR_PAREN:
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
  case EXPR_CONDITIONAL:
    assert(false && "pushValue() looks through it, or walks it in another way");
    break;
  }
}

/// Go on with an expression whose operands are evaluated one after another.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepExpr(Walk *w, const FlowFrame *f) {
  const Expr *e = f->node;
  if (f->step == 0) {
    pushOperands(w, e);
    return false;
  }
  mark(w, e);
  if (e->kind == EXPR_CALL) {
    FlowTruth never = neverReturns(w->s, e);
    if (never == FLOW_TRUE) {
      leaveFunction(w);
    } else if (never == FLOW_NOT_COMPUTED) {
      split(w, never);
      w->at = w->onTrue;
      leaveFunction(w);
      w->at = w->onFalse;
    }
  }
  return true;
}

/// Go on with an `&&` or `||`.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done; then what split() sets is set if it leads on in two ways, and
///   otherwise Walk::at.
static bool stepLogical(Walk *w, FlowFrame *f) {
  const Expr *e = f->node;
  bool isOr = e->u.binary.op == EXPR_OP_LOR;
  const Expr *lhs = Expr_ignoreParensAndSelections(e->u.binary.lhs);
  const Expr *rhs = Expr_ignoreParensAndSelections(e->u.binary.rhs);
  if (f->step == 0) {
    pushCondition(w, lhs);
    return false;
  }
  if (f->step == 1) {
    finishCondition(w, lhs);
    f->after = isOr ? w->onTrue : w->onFalse;
    w->at = isOr ? w->onFalse : w->onTrue;
    enterFirstArm(w, f);
    pushCondition(w, rhs);
    return false;
  }
  if (!isLogical(rhs)) {
    FlowTruth truth = FLOW_UNKNOWN;
    if (f->isRouted && w->at != POINT_NOWHERE) {
      truth = FlowTruths_ask(&w->truths, rhs);
      // Where the right operand is evaluated, the left one decides nothing.
      if (truth == FLOW_UNKNOWN && FlowTruths_ask(&w->truths, e) != FLOW_NOT_COMPUTED)
        truth = FlowTruths_ask(&w->truths, e);
    }
    split(w, truth);
  }
  // Where the left operand alone leads too.
  FlowPoint *both = isOr ? &w->onTrue : &w->onFalse;
  FlowPoint ofRight = *both;
  *both = join(w, ofRight, f->after);
  if (f->hasFork) {
    // Control comes to one of the ways out if it comes to the end of the right operand whenever it
    // comes to the start, and to the one that both operands lead to if it always may from there.
    const FlowFork *fork = innermostFork(w);
    if (FlowPoints_alwaysComesTo(&w->points, fork->arm, ofRight))
      FlowPoints_addWay(&w->points, fork->base, *both);
    w->base = FlowPoints_alwaysComesTo(&w->points, fork->arm, w->base) ? fork->base : POINT_NOWHERE;
    w->isFork = true;
    FlowPoints_closeArm(&w->points, fork->arm);
    w->forks.used -= sizeof(FlowFork);
  }
  if (!f->isRouted) {
    w->at = join(w, w->onTrue, w->onFalse);
    if (w->isFork)
      FlowPoints_addWay(&w->points, w->base, w->at);
    mark(w, e);
  }
  return true;
}

/// Go on with a `?:`.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepConditional(Walk *w, FlowFrame *f) {
  const Expr *e = f->node;
  const Expr *cond = e->u.conditional.cond;
  switch (f->step) {
  case 0:
    // That of GNU `a ?: b` is a value, of which the constant evaluator alone knows.
    if (e->u.conditional.omitted)
      pushValue(w, cond);
    else
      pushCondition(w, cond);
    return false;
  case 1:
    if (!e->u.conditional.omitted)
      finishCondition(w, cond);
    else
      split(w, w->at != POINT_NOWHERE ? Sema_constantTruth(w->s, cond) : FLOW_UNKNOWN);
    f->after = w->onFalse;
    w->at = w->onTrue;
    enterFirstArm(w, f);
    pushValue(w, e->u.conditional.lhs);
    return false;
  case 2:
    enterSecondArm(w, f);
    pushValue(w, e->u.conditional.rhs);
    return false;
  default:
    leaveArms(w, f);
    mark(w, e);
    return true;
  }
}

/// \param w The walk.
/// \param init A node of an initializer.
/// \return whether it is walked now: not if several places hold it and one of them was walked.
///   Nothing in an initializer brings control back between them, so that there is
///   nothing to find in the others; and each may hold shared ones, so that the places double with
///   each level.
static bool isWalkedHere(Walk *w, const Init *init) {
  if (!Init_isShared(init))
    return true;
  bool isNew;
  UintptrVoidTable_insertKey(&w->shared, (uintptr_t)init, &isNew);
  return isNew;
}

/// Go on with a node of an initializer.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepInit(Walk *w, const FlowFrame *f) {
  const Init *init = f->node;
  const Init *part = NULL;
  switch (init->kind) {
  case INIT_EXPR:
    if (f->step)
      return true;
    pushValue(w, init->u.expr);
    return false;
  case INIT_STRING:
    return true;
  case INIT_LIST:
    if (f->step >= Init_entryCount(init))
      return true;
    part = Init_entry(init, f->step, NULL, NULL);
    break;
  case INIT_UPDATE:
    if (f->step >= 2)
      return true;
    part = f->step ? init->u.update.updater : init->u.update.base;
    break;
  case INIT_ATOMIC:
    if (f->step)
      return true;
    part = init->u.atomic.value;
    break;
  }
  if (part && isWalkedHere(w, part))
    push(w, FRAME_INIT, part, false);
  return false;
}

// ---------------------------------------------------------------------------------------------
// Statements

/// Walk what a declaration in a block evaluates: the bounds of its type, then the initializer.
///
/// \param w The walk.
/// \param d The declaration.
static void pushDecl(Walk *w, const Decl *d) {
  switch (d->kind) {
  case DECL_VAR:
    if (d->u.var.init)
      push(w, FRAME_INIT, d->u.var.init, false);
    pushBounds(w, d->type);
    break;
  case DECL_TYPEDEF:
    // The type of an invalid one may be another.
    if (QualType_typeKind(d->type) == TY_TYPEDEF)
      pushBounds(w, TypedefType_underlying(d->type));
    break;
  case DECL_FUNCTION:
  case DECL_PARAM:
  case DECL_ENUM_CONST:
  case DECL_FIELD:
  case DECL_TAG:
  case DECL_STATIC_ASSERT:
  case DECL_LABEL:
    break;
  }
}

/// Walk a statement.
///
/// \param w The walk.
/// \param st The statement, or NULL (nothing is walked).
static void pushStmt(Walk *w, const Stmt *st) {
  if (st)
    push(w, FRAME_STMT, st, false);
}

/// Come to the start of a round of a loop, whose `break`s and `continue`s are its own from here on.
///
/// \param w The walk.
/// \param f The frame of the loop, the innermost.
static void enterLoop(Walk *w, FlowFrame *f) {
  if (w->at != POINT_START)
    comeTo(w, FlowPoints_new(&w->points));
  f->head = w->at;
  f->outerBreakable = w->breakable;
  f->outerLoop = w->loop;
  w->breakable = w->loop = frameCount(w) - 1;
}

/// Leave a loop at the end of a round.
///
/// \param w The walk, where control goes on to the next round.
/// \param f The frame of the loop.
static void leaveLoop(Walk *w, const FlowFrame *f) {
  FlowPoints_addWay(&w->points, w->at, f->head);
  w->at = f->after;
  w->breakable = f->outerBreakable;
  w->loop = f->outerLoop;
}

/// Go on with a `while` or a `for`.
///
/// \param w The walk.
/// \param f Its frame.
/// \param cond Its condition; NULL for none.
/// \param step The third clause of a `for`; NULL for none.
/// \param body Its body.
/// \param at The step: 0 before the condition.
/// \return whether it is done.
static bool
stepLoop(Walk *w, FlowFrame *f, const Expr *cond, const Expr *step, const Stmt *body, size_t at) {
  switch (at) {
  case 0:
    enterLoop(w, f);
    if (cond)
      pushCondition(w, cond);
    return false;
  case 1:
    if (cond)
      finishCondition(w, cond);
    else
      split(w, FLOW_TRUE);
    f->after = join(w, f->after, w->onFalse);
    w->at = w->onTrue;
    pushStmt(w, body);
    return false;
  case 2:
    w->at = join(w, w->at, f->continued);
    pushValue(w, step);
    return false;
  default:
    leaveLoop(w, f);
    return true;
  }
}

/// Go on with a `do`, whose condition is a value.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepDo(Walk *w, FlowFrame *f) {
  const Stmt *st = f->node;
  switch (f->step) {
  case 0:
    enterLoop(w, f);
    pushStmt(w, st->u.loop.body);
    return false;
  case 1:
    w->at = join(w, w->at, f->continued);
    pushValue(w, st->u.loop.cond);
    return false;
  default:
    splitBy(w, st->u.loop.cond);
    f->after = join(w, f->after, w->onFalse);
    w->at = w->onTrue;
    leaveLoop(w, f);
    return true;
  }
}

/// Go on with an `if`.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepIf(Walk *w, FlowFrame *f) {
  const Stmt *st = f->node;
  switch (f->step) {
  case 0:
    pushCondition(w, st->u.ifElse.cond);
    return false;
  case 1:
    finishCondition(w, st->u.ifElse.cond);
    f->after = w->onFalse;
    w->at = w->onTrue;
    enterFirstArm(w, f);
    pushStmt(w, st->u.ifElse.then);
    return false;
  case 2:
    enterSecondArm(w, f);
    pushStmt(w, st->u.ifElse.otherwise);
    return false;
  default:
    leaveArms(w, f);
    return true;
  }
}

/// Go from what a `switch` selects by to its labels.
///
/// \param w The walk; it is nowhere after it, as nothing comes to the start of the body.
/// \param st The `switch`.
static void enterSwitch(Walk *w, const Stmt *st) {
  FlowSwitch sw = {w->at, false, NULL, POINT_NOWHERE};
  const Expr *cond = st->u.switchOn.cond;
  ConstValue v;
  if (w->at != POINT_NOWHERE && Sema_foldIgnoringEffects(w->s, cond, &v)) {
    sw.isConstant = true;
    const Stmt *l = st->u.switchOn.firstLabel;
    for (; l && !sw.match; l = l->u.caseLabel.next) {
      if (l->u.caseLabel.constant &&
          !Int128_ucmp(ConstValue_int(l->u.caseLabel.constant), ConstValue_int(&v)))
        sw.match = l;
    }
  }
  if (w->at != POINT_NOWHERE && !sw.isConstant &&
      Sema_hasUnknownValue(w->s, cond, FOLD_SIDE_EFFECTS)) {
    // Control comes to one label, or to what is after the `switch`; as nobody knows to which,
    // none of them is said to be reached.
    sw.from = POINT_NOWHERE;
  } else if (!sw.match && !st->u.switchOn.coversEnum) {
    sw.toDefault = w->at;
  }
  GrowableBuffer_append(&w->switches, &sw, sizeof(sw));
  w->at = POINT_NOWHERE;
}

/// \param w The walk, in the body of a `switch`.
/// \return the innermost one.
static FlowSwitch *innermostSwitch(Walk *w) {
  assert(w->switches.used && "a label of a switch");
  return (FlowSwitch *)(void *)(w->switches.data + w->switches.used - sizeof(FlowSwitch));
}

/// Go on with a `switch`.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepSwitch(Walk *w, FlowFrame *f) {
  const Stmt *st = f->node;
  switch (f->step) {
  case 0:
    pushValue(w, st->u.switchOn.cond);
    return false;
  case 1:
    enterSwitch(w, st);
    f->outerBreakable = w->breakable;
    w->breakable = frameCount(w) - 1;
    pushStmt(w, st->u.switchOn.body);
    return false;
  default:
    w->at = join(w, w->at, f->after);
    if (!st->u.switchOn.defaultLabel)
      w->at = join(w, w->at, innermostSwitch(w)->toDefault);
    w->switches.used -= sizeof(FlowSwitch);
    w->breakable = f->outerBreakable;
    return true;
  }
}

/// Come to a `case` or a `default`.
///
/// \param w The walk.
/// \param label The label.
static void comeToCase(Walk *w, const Stmt *label) {
  const FlowSwitch *sw = innermostSwitch(w);
  if (w->casesLive)
    w->at = POINT_START;
  else if (label->kind == STMT_DEFAULT)
    w->at = join(w, w->at, sw->toDefault);
  else if (!sw->isConstant || sw->match == label)
    w->at = join(w, w->at, sw->from);
}

/// Go on with a statement that holds at most one other, or a list of them.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepStmt(Walk *w, FlowFrame *f) {
  const Stmt *st = f->node;
  bool entering = f->step == 0;
  // Where control comes from elsewhere it comes to the statement.
  if (entering && st->kind == STMT_LABEL)
    comeTo(w, labelPoint(w, st->u.label.decl));
  else if (entering && (st->kind == STMT_CASE || st->kind == STMT_DEFAULT))
    comeToCase(w, st);
  if (entering)
    mark(w, st);
  switch (st->kind) {
  case STMT_NULL:
    return true;
  case STMT_COMPOUND:
    if (f->step >= st->u.compound.count)
      return true;
    pushStmt(w, st->u.compound.items[f->step]);
    return false;
  case STMT_DECL:
    if (f->step >= st->u.decl.count)
      return true;
    pushDecl(w, st->u.decl.decls[f->step]);
    return false;
  case STMT_EXPR:
    if (entering)
      pushValue(w, st->u.expr.expr);
    return !entering;
  case STMT_IF:
    return stepIf(w, f);
  case STMT_SWITCH:
    return stepSwitch(w, f);
  case STMT_CASE:
  case STMT_DEFAULT:
    if (entering)
      pushStmt(w, st->u.caseLabel.body);
    return !entering;
  case STMT_WHILE:
    return stepLoop(w, f, st->u.loop.cond, NULL, st->u.loop.body, f->step);
  case STMT_DO:
    return stepDo(w, f);
  case STMT_FOR:
    if (entering) {
      pushStmt(w, st->u.forLoop.init);
      return false;
    }
    return stepLoop(w, f, st->u.forLoop.cond, st->u.forLoop.step, st->u.forLoop.body, f->step - 1);
  case STMT_LABEL:
    if (entering)
      pushStmt(w, st->u.label.body);
    return !entering;
  case STMT_GOTO:
    FlowPoints_addWay(&w->points, w->at, labelPoint(w, st->u.label.decl));
    w->at = POINT_NOWHERE;
    return true;
  case STMT_BREAK: {
    assert(w->breakable != NO_FRAME && "sema has checked it");
    FlowFrame *left = frameAt(w, w->breakable);
    left->after = join(w, left->after, w->at);
    w->at = POINT_NOWHERE;
    return true;
  }
  case STMT_CONTINUE: {
    assert(w->loop != NO_FRAME && "sema has checked it");
    FlowFrame *loop = frameAt(w, w->loop);
    loop->continued = join(w, loop->continued, w->at);
    w->at = POINT_NOWHERE;
    return true;
  }
  case STMT_RETURN:
    if (entering) {
      pushValue(w, st->u.ret.value);
      return false;
    }
    leaveFunction(w);
    return true;
  case STMT_ATTRIBUTED:
    if (entering)
      pushStmt(w, st->u.attributed.body);
    return !entering;
  }
  assert(false && "unknown statement kind");
  return true;
}

// ---------------------------------------------------------------------------------------------
// The walk

/// Go on with the innermost node.
///
/// \param w The walk.
/// \param f Its frame.
/// \return whether it is done.
static bool stepFrame(Walk *w, FlowFrame *f) {
  switch (f->kind) {
  case FRAME_EXPR:
    return stepExpr(w, f);
  case FRAME_LOGICAL:
    return stepLogical(w, f);
  case FRAME_CONDITIONAL:
    return stepConditional(w, f);
  case FRAME_INIT:
    return stepInit(w, f);
  case FRAME_STMT:
    return stepStmt(w, f);
  }
  assert(false && "unknown kind of frame");
  return true;
}

void Sema_analyzeFlow(
    Sema *s,
    const Stmt *body,
    bool casesLive,
    UintptrVoidTable *marks,
    FlowResult *result) {
  Walk w = {
      .s = s,
      .casesLive = casesLive,
      .marks = marks,
      .hasMarks = !UintptrVoidTable_isEmpty(marks),
      .breakable = NO_FRAME,
      .loop = NO_FRAME};
  FlowTruths_init(&w.truths, s);
  GrowableBuffer_init(&w.frames, 32 * sizeof(FlowFrame));
  UintptrVoidTable_init(&w.labels);
  UintptrVoidTable_init(&w.shared);
  FlowPoints_init(&w.points);
  w.at = POINT_START;
  pushStmt(&w, body);
  while (w.frames.used) {
    size_t top = frameCount(&w) - 1;
    FlowFrame f = *frameAt(&w, top);
    bool done = stepFrame(&w, &f);
    // What a step pushes may move the frames, but changes none.
    if (done) {
      assert(frameCount(&w) == top + 1 && "nothing in it is left");
      w.frames.used -= sizeof(FlowFrame);
    } else {
      ++f.step;
      *frameAt(&w, top) = f;
    }
  }
  assert(!w.forks.used && "each was left");
  FlowPoints_follow(&w.points);
  finishMarks(&w);
  result->reachesEnd = isReached(&w, w.at);
  result->leavesElsewhere = FlowPoints_reach(&w.points, w.elsewhere) != REACHED_NEVER;
  FlowTruths_done(&w.truths);
  GrowableBuffer_done(&w.frames);
  GrowableBuffer_done(&w.switches);
  GrowableBuffer_done(&w.forks);
  FlowPoints_done(&w.points);
  UintptrVoidTable_done(&w.labels);
  UintptrVoidTable_done(&w.shared);
}
