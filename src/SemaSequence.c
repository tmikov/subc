/// \file SemaSequence.c
/// Clang's SequenceChecker (SemaChecking.cpp): the warnings about an object that a full expression
/// modifies and uses, or modifies twice, with no sequence point between (C11 6.5p2): `i = i++`,
/// `i++ + i`, `f(i++, i)`. Only an object named directly is followed, no member, element or `*p`.
///
/// The parts of an expression are visited in the order of the source, each in a *region*: the
/// operands of `,`, `&&`, `||` and `?:` are each in one of their own, any other operand is in that
/// of its operator. What was noted in the region of an operand is sequenced before what is in the
/// regions of the operands after it; when the operator is left, it counts as noted in the region
/// around it, unsequenced with the rest of that. So of two things the later one is sequenced after
/// the earlier one if, and only if, that was noted in an earlier operand of an operator that is
/// still being visited. With a clock that goes on at each region, each such operator has one
/// interval of times that are over, from its start to that of its operand being visited; the
/// intervals of nested operators do not overlap and are in order, and a binary search finds the
/// one that a time may be in. (Clang has a tree of the regions, and joins them.)
///
/// What the arguments of a call modify is modified before the call has its value; an atomic
/// operation (see Sema_isAtomicOperation()) is no call in Clang, but one more operator, whose
/// operands are not visited in the order of the source.
///
/// The walk has a stack of its own. Its working memory is Sema's, and is used again for the next
/// expression, but for the hash table of an expression that names more than a few objects.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"

#include <assert.h>

/// The number of objects from which on they are found by a hash table.
#define MANY_OBJECTS 8

/// What is noted of an object.
typedef enum UsageKind {
  /// It is read.
  USAGE_READ,
  /// It is modified, before the value of the expression that has the modification in it is there:
  /// what an operand or a call that is over has modified.
  USAGE_MODIFIED,
  /// It is modified, at any time until the next sequence point.
  USAGE_SIDE_EFFECT,
  /// The number of kinds.
  USAGE_KIND_COUNT,
} UsageKind;

/// One use or modification of an object.
typedef struct Usage {
  /// The expression: the conversion that reads the object, or the operator that modifies it. NULL
  /// if there is none.
  const Expr *e;
  /// When it was noted.
  unsigned time;
  /// Whether it is in an operand that may not run, as subc does not know a constant.
  bool isDoubtful;
} Usage;

/// An object that the expression names.
typedef struct SequencedObject {
  /// The object.
  const Decl *decl;
  /// The usage of each kind that is noted, the one that is least sequenced.
  Usage usages[USAGE_KIND_COUNT];
  /// Whether there was a warning about it, or one that is not certain and not given: no other one
  /// follows.
  bool isDone;
} SequencedObject;

/// A modification that is a side effect of the operand or call being visited, and what it replaced.
typedef struct SideEffect {
  /// The index of the object.
  size_t object;
  /// The usage before it.
  Usage before;
} SideEffect;

/// The operands of an operator that is being visited and whose operands are sequenced.
typedef struct Region {
  /// The clock when the operator was entered.
  unsigned start;
  /// The clock when the operand being visited was entered: what was noted since \c start and before
  /// it is sequenced before what is noted now.
  unsigned current;
} Region;

/// What is known of the values that the conditions within an operand have (Clang's
/// EvaluationTracker). In order: that of an operand is the least of those in it.
typedef enum CondState {
  /// One has none: no other is asked for, and all operands are visited.
  COND_NONE,
  /// One may have none, or have one, that subc does not know.
  COND_DOUBTFUL,
  /// Each has one.
  COND_KNOWN,
} CondState;

/// Whether an operand of `&&`, `||` or `?:` runs.
typedef enum OperandRuns {
  /// It does not.
  RUNS_NEVER,
  /// It may not, as subc does not know a constant.
  RUNS_PERHAPS,
  /// It does, as far as Clang can tell.
  RUNS,
} OperandRuns;

/// A node being visited, whose operands are not all visited yet. One that has a single operand and
/// nothing to do after it has none.
typedef struct SequenceFrame {
  /// The expression: a binary, assignment or conditional operator, a subscript or a call; NULL for
  /// a node of an initializer.
  const Expr *e;
  /// The node: a list or an update.
  const Init *init;
  /// What is next: an operand, an entry, or what is to be done after the last one.
  uint64_t step;
  /// For a call and an operator with regions: the number of side effects noted before it.
  size_t effects;
  /// The visit of a shared node it is in (see mayVisit()), 0 if in none.
  unsigned sharedVisit;
  /// For `&&`, `||` and `?:`: the state around it.
  CondState conds;
  /// For `?:`: whether the third operand runs.
  OperandRuns otherRuns;
  /// Whether it is in an operand that may not run.
  bool isDoubtful;
  /// For a call: whether it is an atomic operation (see Sema_isAtomicOperation()).
  bool isAtomic;
  /// For a list: whether the entry before \c step is to be visited once more.
  bool again;
} SequenceFrame;

/// The walk over a full expression.
typedef struct SequenceWalk {
  /// The state of sema.
  Sema *s;
  /// SequenceFrame[]: the nodes being visited, the innermost last.
  GrowableBuffer *frames;
  /// Region[]: the operators with regions being visited, the innermost last.
  GrowableBuffer *regions;
  /// SequencedObject[]: the objects, in the order in which they are first used or modified.
  GrowableBuffer *objects;
  /// SideEffect[]: the modifications in the operands and calls being visited.
  GrowableBuffer *effects;
  /// By `Decl *`: the index in \c objects plus 1, once there are more than MANY_OBJECTS.
  UintptrVoidTable byDecl;
  /// By `Init *`: the visits of the shared nodes (see mayVisit()), once there is one.
  UintptrVoidTable shared;
  /// The clock.
  unsigned time;
  /// The number of visits of shared nodes.
  unsigned sharedVisits;
  /// The one that the node being visited is in, 0 if in none.
  unsigned sharedVisit;
  /// What is known of the conditions visited so far in the innermost `&&`, `||` or `?:`.
  CondState conds;
  /// Whether the node being visited is in an operand that may not run.
  bool isDoubtful;
  /// Whether \c byDecl and \c shared are there.
  bool hasByDecl, hasShared;
} SequenceWalk;

// ---------------------------------------------------------------------------------------------
// Regions

/// Enter the first operand of an operator whose operands are sequenced.
///
/// \param w The walk.
static void enterRegions(SequenceWalk *w) {
  ++w->time;
  Region r = {w->time, w->time};
  GrowableBuffer_append(w->regions, &r, sizeof(r));
}

/// Enter its next operand.
///
/// \param w The walk.
static void nextRegion(SequenceWalk *w) {
  Region *top = (Region *)(w->regions->data + w->regions->used) - 1;
  top->current = ++w->time;
}

/// Leave the operator.
///
/// \param w The walk.
static void leaveRegions(SequenceWalk *w) {
  w->regions->used -= sizeof(Region);
}

/// \param w The walk.
/// \param time A time that was.
/// \return whether nothing says that what was noted then is sequenced before what is noted now.
static bool isUnsequenced(const SequenceWalk *w, unsigned time) {
  const Region *regions = (const Region *)w->regions->data;
  // The number of operators that were entered by then.
  size_t low = 0, high = w->regions->used / sizeof(Region);
  while (low < high) {
    size_t mid = low + (high - low) / 2;
    if (regions[mid].start <= time)
      low = mid + 1;
    else
      high = mid;
  }
  return low == 0 || time >= regions[low - 1].current;
}

// ---------------------------------------------------------------------------------------------
// Objects

/// \param w The walk.
/// \param decl An object, a parameter or a function.
/// \return the index of what is noted of it, nothing if it is new.
static size_t objectIndex(SequenceWalk *w, const Decl *decl) {
  const SequencedObject *objects = (const SequencedObject *)w->objects->data;
  size_t count = w->objects->used / sizeof(SequencedObject);
  if (count <= MANY_OBJECTS) {
    for (size_t i = 0; i < count; ++i) {
      if (objects[i].decl == decl)
        return i;
    }
  } else {
    if (!w->hasByDecl) {
      UintptrVoidTable_initWithCapacity(&w->byDecl, 4 * MANY_OBJECTS);
      w->hasByDecl = true;
      for (size_t i = 0; i < count; ++i)
        UintptrVoidTable_set(&w->byDecl, (uintptr_t)objects[i].decl, (void *)(uintptr_t)(i + 1));
    }
    bool isNew;
    UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&w->byDecl, (uintptr_t)decl, &isNew);
    if (!isNew)
      return (size_t)(uintptr_t)entry->value - 1;
    entry->value = (void *)(uintptr_t)(count + 1);
  }
  SequencedObject object = {.decl = decl};
  GrowableBuffer_append(w->objects, &object, sizeof(object));
  return count;
}

/// \param w The walk.
/// \param index The index of an object.
/// \return what is noted of it, until the next object is new.
static SequencedObject *objectAt(const SequenceWalk *w, size_t index) {
  return (SequencedObject *)w->objects->data + index;
}

/// Note a use or a modification of an object, unless one of that kind is noted that is not
/// sequenced before it either.
///
/// \param w The walk.
/// \param index The index of the object.
/// \param kind What it is.
/// \param e The expression.
/// \param isDoubtful Whether it is in an operand that may not run.
static void note(SequenceWalk *w, size_t index, UsageKind kind, const Expr *e, bool isDoubtful) {
  Usage *usage = &objectAt(w, index)->usages[kind];
  if (usage->e && isUnsequenced(w, usage->time))
    return;
  // Outside of every such operand and call nothing takes it back.
  if (kind == USAGE_SIDE_EFFECT) {
    SideEffect effect = {index, *usage};
    GrowableBuffer_append(w->effects, &effect, sizeof(effect));
  }
  *usage = (Usage){e, w->time, isDoubtful};
}

/// Warn if a use or a modification of an object conflicts with an earlier one. Nothing is said of
/// it if one of the two may not run and subc does not know it, nor is anything later, which Clang
/// says only if it does not run.
///
/// \param w The walk.
/// \param index The index of the object.
/// \param e The later one.
/// \param modifies Whether it is a modification.
/// \param kind The kind of the earlier one.
static void check(SequenceWalk *w, size_t index, const Expr *e, bool modifies, UsageKind kind) {
  SequencedObject *object = objectAt(w, index);
  const Usage *usage = &object->usages[kind];
  if (object->isDone || !usage->e || !isUnsequenced(w, usage->time))
    return;
  object->isDone = true;
  if (usage->isDoubtful || w->isDoubtful)
    return;
  bool isRead = kind == USAGE_READ;
  const Expr *modification = isRead ? e : usage->e;
  Sema_warnWhenBothRun(
      w->s,
      modification,
      isRead ? usage->e : e,
      modification->loc,
      WARN_UNSEQUENCED,
      modifies && !isRead ? "multiple unsequenced modifications to '%s'"
                          : "unsequenced modification and access to '%s'",
      Decl_name(object->decl));
}

/// Note that an object is read.
///
/// \param w The walk.
/// \param decl The object.
/// \param e The conversion that reads it, or the compound assignment.
static void noteRead(SequenceWalk *w, const Decl *decl, const Expr *e) {
  size_t index = objectIndex(w, decl);
  // The start of an assignment has looked for those.
  if (e->kind != EXPR_ASSIGN)
    check(w, index, e, false, USAGE_MODIFIED);
  check(w, index, e, false, USAGE_SIDE_EFFECT);
  note(w, index, USAGE_READ, e, w->isDoubtful);
}

/// Look for what conflicts with the modification of an object, before its operands are visited.
///
/// \param w The walk.
/// \param decl The object.
/// \param e The operator.
static void startModification(SequenceWalk *w, const Decl *decl, const Expr *e) {
  size_t index = objectIndex(w, decl);
  check(w, index, e, true, USAGE_MODIFIED);
  check(w, index, e, true, USAGE_READ);
}

/// Note that an object is modified, once the operands are visited.
///
/// \param w The walk.
/// \param decl The object.
/// \param e The operator.
static void finishModification(SequenceWalk *w, const Decl *decl, const Expr *e) {
  size_t index = objectIndex(w, decl);
  check(w, index, e, true, USAGE_SIDE_EFFECT);
  note(w, index, USAGE_SIDE_EFFECT, e, w->isDoubtful);
}

/// Come to the sequence point after an operand or in a call: the side effects in it are over, and
/// what they replaced is there again.
///
/// \param w The walk, still in the region of the operand.
/// \param before The number of side effects noted before it.
static void settleEffects(SequenceWalk *w, size_t before) {
  for (size_t i = w->effects->used / sizeof(SideEffect); i-- > before;) {
    const SideEffect *effect = (const SideEffect *)w->effects->data + i;
    Usage *current = &objectAt(w, effect->object)->usages[USAGE_SIDE_EFFECT];
    note(w, effect->object, USAGE_MODIFIED, current->e, current->isDoubtful);
    *current = effect->before;
  }
  w->effects->used = before * sizeof(SideEffect);
}

// ---------------------------------------------------------------------------------------------
// Conditions

/// Evaluate the first operand of `&&`, `||` or `?:`, once it is visited.
///
/// \param w The walk.
/// \param cond The operand.
/// \param whenFalse Receives whether what runs if it is false does.
/// \return whether what runs if it is true does.
static OperandRuns evaluateCond(SequenceWalk *w, const Expr *cond, OperandRuns *whenFalse) {
  *whenFalse = RUNS;
  if (w->conds == COND_NONE)
    return RUNS;
  bool truth;
  if (!Sema_truthForWarning(w->s, cond, &truth)) {
    if (!Sema_hasUnknownValue(w->s, cond, FOLD_SIDE_EFFECTS)) {
      w->conds = COND_NONE;
      return RUNS;
    }
    w->conds = COND_DOUBTFUL;
    *whenFalse = RUNS_PERHAPS;
    return RUNS_PERHAPS;
  }
  OperandRuns other = w->conds == COND_KNOWN ? RUNS_NEVER : RUNS_PERHAPS;
  if (truth)
    *whenFalse = other;
  return truth ? RUNS : other;
}

// ---------------------------------------------------------------------------------------------
// The walk

/// An element of a GNU range is visited for each of its elements, as Clang does: `{[0 ... 2] =
/// i++}` modifies `i` more than once. What a third visit finds, the second one has found; and so
/// has, where the node around is visited again, a single one, after the two in the first visit of
/// that.
///
/// \param w The walk; if the node is to be visited, that visit is from now on the one it is in.
/// \param init A shared node.
/// \return whether it is to be visited here.
static bool mayVisit(SequenceWalk *w, const Init *init) {
  if (!w->hasShared) {
    UintptrVoidTable_initWithCapacity(&w->shared, 8);
    w->hasShared = true;
  }
  // The visit around it in which it was visited last, twice, plus 1 if it may be once more there.
  bool isNew;
  UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&w->shared, (uintptr_t)init, &isNew);
  uintptr_t around = (uintptr_t)w->sharedVisit * 2;
  uintptr_t last = (uintptr_t)entry->value;
  if (!isNew && last == around)
    return false;
  entry->value = (void *)(isNew ? around + 1 : around);
  w->sharedVisit = ++w->sharedVisits;
  return true;
}

/// \param e An expression that is read or modified.
/// \return the object it names, or NULL.
static const Decl *namedObject(const Expr *e) {
  e = Expr_ignoreParensAndSelections(e);
  return e->kind == EXPR_DECL_REF ? e->u.declRef.decl : NULL;
}

/// Visit a node, down to one that has more than one operand: that is on the stack then.
///
/// \param w The walk.
/// \param e An expression, or NULL.
/// \param init If \p e is NULL, a node of an initializer; NULL for a hole.
static void visit(SequenceWalk *w, const Expr *e, const Init *init) {
  bool isAtomic = false;
  for (;;) {
    if (!e) {
      if (!init || (Init_isShared(init) && !mayVisit(w, init)))
        return;
      switch (init->kind) {
      case INIT_EXPR:
        e = init->u.expr;
        continue;
      case INIT_STRING:
        return;
      case INIT_ATOMIC:
        init = init->u.atomic.value;
        continue;
      case INIT_LIST:
        break;
      case INIT_UPDATE:
        // Clang has no base of an update that elided braces made.
        if (init->u.update.elided) {
          init = init->u.update.updater;
          continue;
        }
        break;
      }
      break;
    }
    switch (e->kind) {
    case EXPR_INT_LITERAL:
    case EXPR_FLOAT_LITERAL:
    case EXPR_CHAR_LITERAL:
    case EXPR_STRING_LITERAL:
    case EXPR_PREDEFINED:
    case EXPR_ENUM_CONST:
    case EXPR_DECL_REF:
    case EXPR_OVERLOAD_REF:
    case EXPR_TYPES_COMPATIBLE:
    // The value of the condition of GNU `a ?: b`, which Clang does not look at either.
    case EXPR_OPAQUE_VALUE:
    // Never evaluated; nor does Clang look at the operand of a `sizeof` that is.
    case EXPR_SIZEOF:
    case EXPR_ALIGNOF:
    case EXPR_OFFSETOF:
    // Not in an expression that is checked.
    case EXPR_RECOVERY:
      return;
    case EXPR_PAREN:
      e = e->u.paren.sub;
      continue;
    case EXPR_CAST:
    case EXPR_IMPLICIT_CAST: {
      const Decl *decl =
          e->u.cast.castKind == CAST_LVALUE_TO_RVALUE ? namedObject(e->u.cast.operand) : NULL;
      if (decl) {
        noteRead(w, decl, e);
        return;
      }
      e = e->u.cast.operand;
      continue;
    }
    case EXPR_UNARY: {
      const Decl *decl = e->u.unary.op >= EXPR_OP_PRE_INC ? namedObject(e->u.unary.operand) : NULL;
      if (decl) {
        startModification(w, decl, e);
        finishModification(w, decl, e);
        return;
      }
      e = e->u.unary.operand;
      continue;
    }
    case EXPR_MEMBER:
      e = e->u.member.base;
      continue;
    case EXPR_TRANSPARENT_UNION:
      e = e->u.unionArg.operand;
      continue;
    case EXPR_VA_ARG:
      e = e->u.vaArg.list;
      continue;
    case EXPR_GENERIC:
      e = e->u.generic.assocs[e->u.generic.selected].expr;
      continue;
    case EXPR_CHOOSE:
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      continue;
    case EXPR_COMPOUND_LITERAL:
      init = e->u.compound.init;
      e = NULL;
      continue;
    case EXPR_CALL: {
      const Decl *builtin = Expr_builtinCallee(e);
      if (builtin && Sema_isUnevaluatedBuiltin(builtin))
        return;
      isAtomic = builtin && Sema_isAtomicOperation(builtin);
      break;
    }
    case EXPR_BINARY:
    case EXPR_ASSIGN:
    case EXPR_SUBSCRIPT:
    case EXPR_CONDITIONAL:
      break;
    }
    break;
  }
  SequenceFrame f = {
      .e = e,
      .init = init,
      .effects = w->effects->used / sizeof(SideEffect),
      .sharedVisit = w->sharedVisit,
      .isDoubtful = w->isDoubtful,
      .isAtomic = isAtomic};
  GrowableBuffer_append(w->frames, &f, sizeof(f));
}

/// Go on with the operands of `,`, `&&`, `||` or `?:`.
///
/// \param w The walk.
/// \param f The operator; not to be used after a visit.
/// \param step What is next.
/// \return false once all is done.
static bool stepSequenced(SequenceWalk *w, SequenceFrame *f, uint64_t step) {
  const Expr *e = f->e;
  bool isConditional = e->kind == EXPR_CONDITIONAL;
  bool isComma = !isConditional && e->u.binary.op == EXPR_OP_COMMA;
  const Expr *first = isConditional ? e->u.conditional.cond : e->u.binary.lhs;
  switch (step) {
  case 0:
    enterRegions(w);
    if (!isComma) {
      f->conds = w->conds;
      w->conds = COND_KNOWN;
    }
    // Clang does not look at the condition of GNU `a ?: b`.
    if (!isConditional || !e->u.conditional.omitted)
      visit(w, first, NULL);
    return true;
  case 1: {
    settleEffects(w, f->effects);
    OperandRuns runs = RUNS;
    if (!isComma) {
      OperandRuns whenFalse, whenTrue = evaluateCond(w, first, &whenFalse);
      runs = !isConditional && e->u.binary.op == EXPR_OP_LOR ? whenFalse : whenTrue;
      f->otherRuns = whenFalse;
    }
    nextRegion(w);
    if (runs == RUNS_NEVER)
      return true;
    w->isDoubtful |= runs == RUNS_PERHAPS;
    visit(w, isConditional ? e->u.conditional.lhs : e->u.binary.rhs, NULL);
    return true;
  }
  case 2:
    if (isConditional) {
      nextRegion(w);
      if (f->otherRuns == RUNS_NEVER)
        return true;
      w->isDoubtful |= f->otherRuns == RUNS_PERHAPS;
      visit(w, e->u.conditional.rhs, NULL);
      return true;
    }
    break;
  default:
    break;
  }
  leaveRegions(w);
  if (!isComma && f->conds < w->conds)
    w->conds = f->conds;
  return false;
}

/// Go on with the node on the top of the stack.
///
/// \param w The walk.
/// \param f The node; not to be used after a visit.
/// \return false once all is done.
static bool stepNode(SequenceWalk *w, SequenceFrame *f) {
  w->isDoubtful = f->isDoubtful;
  w->sharedVisit = f->sharedVisit;
  const Expr *e = f->e;
  uint64_t step = f->step++;
  if (!e) {
    const Init *init = f->init;
    if (init->kind == INIT_UPDATE) {
      if (step < 2)
        visit(w, NULL, step ? init->u.update.updater : init->u.update.base);
      return step < 2;
    }
    // A run of a sparse list is one entry for more than one element.
    if (f->again)
      f->step = step--;
    if (step >= Init_entryCount(init))
      return false;
    uint64_t first, last;
    const Init *entry = Init_entry(init, step, &first, &last);
    f->again = !f->again && first < last;
    visit(w, NULL, entry);
    return true;
  }
  switch (e->kind) {
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA || e->u.binary.op == EXPR_OP_LAND ||
        e->u.binary.op == EXPR_OP_LOR)
      return stepSequenced(w, f, step);
    if (step < 2)
      visit(w, step ? e->u.binary.rhs : e->u.binary.lhs, NULL);
    return step < 2;
  case EXPR_CONDITIONAL:
    return stepSequenced(w, f, step);
  case EXPR_SUBSCRIPT:
    if (step < 2)
      visit(w, step ? e->u.subscript.rhs : e->u.subscript.lhs, NULL);
    return step < 2;
  case EXPR_ASSIGN: {
    const Decl *decl = namedObject(e->u.assign.lhs);
    if (step == 0) {
      if (decl)
        startModification(w, decl, e);
      else
        visit(w, e->u.assign.lhs, NULL);
      return true;
    }
    if (step == 1) {
      if (decl && e->u.assign.op != EXPR_OP_ASSIGN)
        noteRead(w, decl, e);
      visit(w, e->u.assign.rhs, NULL);
      return true;
    }
    if (decl)
      finishModification(w, decl, e);
    return false;
  }
  case EXPR_CALL:
    if (f->isAtomic) {
      // No call in Clang: nothing is sequenced at its end, and its operands have another order.
      unsigned count = e->u.call.argCount;
      if (step == count)
        return false;
      visit(w, e->u.call.args[Sema_atomicOperandAt(count, (unsigned)step)], NULL);
      return true;
    }
    if (step <= e->u.call.argCount) {
      visit(w, step ? e->u.call.args[step - 1] : e->u.call.callee, NULL);
      return true;
    }
    settleEffects(w, f->effects);
    return false;
  default:
    assert(false && "a node with one operand has no frame");
    return false;
  }
}

/// Walk over an expression or an initializer.
///
/// \param s The state.
/// \param e The expression, or NULL.
/// \param init The initializer, if \p e is NULL.
static void walk(Sema *s, const Expr *e, const Init *init) {
  SequenceWalk w = {
      .s = s,
      .frames = &s->sequence_[SEQUENCE_FRAMES],
      .regions = &s->sequence_[SEQUENCE_REGIONS],
      .objects = &s->sequence_[SEQUENCE_OBJECTS],
      .effects = &s->sequence_[SEQUENCE_EFFECTS],
      .conds = COND_KNOWN};
  assert(!w.frames->used && !w.regions->used && !w.objects->used && !w.effects->used);
  visit(&w, e, init);
  while (w.frames->used) {
    SequenceFrame *top = (SequenceFrame *)(w.frames->data + w.frames->used) - 1;
    if (!stepNode(&w, top))
      w.frames->used -= sizeof(SequenceFrame);
  }
  assert(!w.regions->used);
  w.objects->used = w.effects->used = 0;
  if (w.hasByDecl)
    UintptrVoidTable_done(&w.byDecl);
  if (w.hasShared)
    UintptrVoidTable_done(&w.shared);
}

/// \param e An expression with EXPR_FLAG_MODIFIES.
/// \return whether it is, in parentheses and conversions perhaps, one modification alone, whose
///   operands have none: nothing is to be found then, and most statements that modify something
///   are so.
static bool isPlainModification(const Expr *e) {
  while (e->kind == EXPR_PAREN || e->kind == EXPR_IMPLICIT_CAST || e->kind == EXPR_CAST)
    e = e->kind == EXPR_PAREN ? e->u.paren.sub : e->u.cast.operand;
  if (e->kind == EXPR_UNARY)
    return e->u.unary.op >= EXPR_OP_PRE_INC &&
        !Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_MODIFIES);
  return e->kind == EXPR_ASSIGN &&
      !((e->u.assign.lhs->flags | e->u.assign.rhs->flags) & EXPR_FLAG_MODIFIES);
}

void Sema_checkSequence(Sema *s, const Expr *e) {
  if (Expr_hasFlag(e, EXPR_FLAG_MODIFIES) && !(e->flags & EXPR_ERROR_MARKS) && Sema_mayRun(s) &&
      !isPlainModification(e))
    walk(s, e, NULL);
}

void Sema_checkSequenceInit(Sema *s, const Init *init, const InitList *list) {
  if (list->modifies && !(list->errorMarks & EXPR_ERROR_MARKS) && Sema_mayRun(s))
    walk(s, NULL, init);
}
