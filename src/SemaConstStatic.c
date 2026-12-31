/// \file SemaConstStatic.c
/// The static initializers (Sema_checkStaticInitializer(), Sema_checkStaticInit(), Clang's
/// isConstantInitializer()), with Clang 18's diagnostics, and the values of constant objects that
/// later constant expressions read (Sema_cacheConstantObject()). The evaluation itself is
/// SemaConst.c's.

#include "SemaConstInternal.h"

#include "Init.h"

#include <string.h>

/// Evaluate \p e as a value where Clang's EvaluateAsRValue() with its checks of a constant
/// expression does it (its isEvaluatable() allowing undefined behaviour, as in a static
/// initializer, and VarDecl::evaluateValue()): the evaluation must succeed, a signed overflow and
/// a floating division by zero keeping their values, and an address must be one an address
/// constant may have (see ConstAddress_isGlobal()), unless what it initializes is automatic. A
/// value this host cannot compute counts.
///
/// \param s The state.
/// \param e The expression, an rvalue.
/// \param found If it initializes an automatic object, whether side effects are ignored, and
///   receives what the evaluation reports, after what is there; NULL if not.
/// \param out Receives the value (may be NULL).
/// \return whether it is a constant.
static bool evaluateRvalue(Sema *s, const Expr *e, Evaluation *found, ConstValue *out) {
  if (!found && Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  if (found) {
    ev.ignoreSideEffects = found->ignoreSideEffects;
    ev.forWarning = found->forWarning;
    ev.sideEffects = found->sideEffects;
  }
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (found) {
    if (!r.hasValue && !ev.state.failed)
      SemaConst_recordFailure(&ev, true, NULL);
    ConstInitProblem problem = {
        .state = ev.state, .loc = ev.noteLoc, .usesConstantP = ev.usesConstantP};
    SemaConst_recordProblem(found, true, &problem);
    // That of any operation, not only of the problem kept.
    found->state.undefined = found->state.undefined || ev.state.undefined;
    found->sideEffects = ev.sideEffects;
  }
  if (!r.hasValue || (ev.state.failed && !ev.ignoreSideEffects))
    return false;
  if (r.value.kind == CONST_VALUE_ADDRESS && !found && !ConstAddress_isGlobal(&r.value.u.a))
    return false;
  if (out)
    *out = r.value;
  return true;
}

/// \param s The state.
/// \param init An initializer converted to its object's type.
/// \param literal Receives an automatic compound literal whose value is that of \p init: its own
///   initializer is still to be checked; NULL if there is none.
/// \return where the first expression in it is that a static initializer may not have (see
///   Sema_checkStaticInitializer()); NULL if there is none.
static SMLoc notConstantAt(Sema *s, const Expr *init, const Expr **literal) {
  *literal = NULL;
  // Clang's isConstantInitializer(): through the nodes that do not change the value, to the first
  // that must evaluate; the last lvalue-to-rvalue conversion passed reads the lvalue there.
  const Expr *e = init, *read = NULL;
  for (;;) {
    switch (e->kind) {
    case EXPR_PAREN:
      e = e->u.paren.sub;
      continue;
    case EXPR_GENERIC:
      e = e->u.generic.assocs[e->u.generic.selected].expr;
      continue;
    case EXPR_CHOOSE:
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      continue;
    case EXPR_UNARY:
      if (e->u.unary.op == EXPR_OP_EXTENSION) {
        e = e->u.unary.operand;
        continue;
      }
      break;
    case EXPR_CAST:
    case EXPR_IMPLICIT_CAST:
      switch (e->u.cast.castKind) {
      case CAST_LVALUE_TO_RVALUE:
        read = e;
        // fall through
      case CAST_NOOP:
      case CAST_ATOMIC_TO_NON_ATOMIC:
      case CAST_NON_ATOMIC_TO_ATOMIC:
      case CAST_TO_UNION:
      case CAST_NULL_TO_POINTER:
        e = e->u.cast.operand;
        continue;
      default:
        break;
      }
      break;
    case EXPR_STRING_LITERAL:
      return NULL;
    case EXPR_COMPOUND_LITERAL:
      // That of a static one was checked when it was made (see Sema_actOnCompoundLiteral()).
      if (!e->u.compound.object->isStatic)
        *literal = e;
      return NULL;
    default:
      break;
    }
    break;
  }
  if (evaluateRvalue(s, e->category == VALUE_LVALUE && read ? read : e, NULL, NULL))
    return NULL;
  return SemaConst_exprLoc(e);
}

static SMLoc checkInit(Sema *s, Init *init, Evaluation *found, bool cacheValues);

/// Report an expression that is not a constant in a static initializer.
///
/// \param s The state.
/// \param loc Where it is.
static void reportNotConstant(Sema *s, SMLoc loc) {
  Sema_error(s, loc, "initializer element is not a compile-time constant");
}

bool Sema_checkStaticInitializer(Sema *s, const Expr *init) {
  const Expr *literal;
  SMLoc loc = notConstantAt(s, init, &literal);
  if (literal)
    loc = checkInit(s, literal->u.compound.init, NULL, false);
  if (loc)
    reportNotConstant(s, loc);
  return !loc;
}

/// \param m A member of a structure or union, or NULL.
/// \return whether it is a bit-field.
static bool isBitField(const RecordMember *m) {
  return m && m->bitWidth >= 0;
}

const Expr *SemaConst_copiedLvalue(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN) {
      e = e->u.paren.sub;
      continue;
    }
    if (e->kind != EXPR_CAST && e->kind != EXPR_IMPLICIT_CAST)
      return NULL;
    if (e->u.cast.castKind == CAST_LVALUE_TO_RVALUE)
      return e->u.cast.operand;
    if (e->u.cast.castKind != CAST_NOOP && e->u.cast.castKind != CAST_ATOMIC_TO_NON_ATOMIC &&
        e->u.cast.castKind != CAST_NON_ATOMIC_TO_ATOMIC)
      return NULL;
    e = e->u.cast.operand;
  }
}

bool SemaConst_objectAddress(Sema *s, const Expr *lvalue, ConstAddress *out) {
  if (Expr_hasFlag(lvalue, EXPR_FLAG_VALUE_UNKNOWN))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  SemaConst_evaluateAddress(&ev, lvalue, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue || ev.state.failed || r.value.kind != CONST_VALUE_ADDRESS || r.value.u.a.invalid)
    return false;
  *out = r.value.u.a;
  return true;
}

/// \param s The state.
/// \param leaf A leaf whose value the evaluation kept.
/// \return for a leaf of a structure, union or array type whose expression reads an object (an
///   lvalue converted, or a member of the value read from one), the address of that object, maybe
///   an automatic one, in the arena of the leaf (Sema::cur); NULL otherwise (see Init::source).
static const ConstAddress *sourceObject(Sema *s, const Init *leaf) {
  if (!SemaConst_isAggregate(QualType_valueType(leaf->type)))
    return NULL;
  ConstAddress a;
  if (!SemaConst_objectAddress(s, leaf->u.expr, &a))
    return NULL;
  // What an element of an array of a value holds is read from the object.
  a.isOfValue = false;
  ConstAddress *copy = BumpAlloc_alloc(s->cur, sizeof(ConstAddress));
  *copy = a;
  return copy;
}

/// Keep the value of an expression in its leaf (Init::value).
///
/// \param s The state.
/// \param leaf An INIT_EXPR.
/// \param v Its value.
static void keepValue(Sema *s, Init *leaf, const ConstValue *v) {
  ConstValue *copy = BumpAlloc_alloc(s->cur, sizeof(ConstValue));
  *copy = *v;
  leaf->value = copy;
}

/// Check a leaf of the initializer of an object.
///
/// \param s The state.
/// \param leaf The leaf.
/// \param found If the object is automatic, receives what the evaluation of the leaf reports: any
///   expression with a value is then constant. NULL if it is not.
/// \param cacheValues Whether to keep its value, or those of its parts.
/// \param literal Receives what notConstantAt() gives.
/// \return where the first expression in it is that is not a constant; NULL if there is none.
static SMLoc checkLeaf(
    Sema *s,
    const SemaConstLeaf *leaf,
    Evaluation *found,
    bool cacheValues,
    const Expr **literal) {
  *literal = NULL;
  Init *n = leaf->init;
  ConstValue v;
  if (n->kind == INIT_EXPR) {
    if (isBitField(leaf->member)) {
      // A bit-field must evaluate to an integer (Clang's EvaluateAsInt()), without an overflow if
      // the object is static, else the element is the culprit.
      SMLoc loc = SemaConst_exprLoc(n->u.expr);
      if (!evaluateRvalue(s, n->u.expr, found, &v))
        return loc;
      if (v.kind != CONST_VALUE_INT) {
        if (found)
          SemaConst_recordFailure(found, true, loc);
        return loc;
      }
      ConstValue folded;
      if (!found && ConstValue_isKnown(&v) && !Sema_foldConstant(s, n->u.expr, &folded))
        return loc;
    } else if (found) {
      if (!evaluateRvalue(s, n->u.expr, found, &v))
        return SemaConst_exprLoc(n->u.expr);
    } else {
      SMLoc loc = notConstantAt(s, n->u.expr, literal);
      if (loc)
        return loc;
    }
    if (cacheValues && (found || evaluateRvalue(s, n->u.expr, NULL, &v))) {
      keepValue(s, n, &v);
      n->source = sourceObject(s, n);
    }
    return NULL;
  }
  // A scalar in braces (a complex number's parts): Clang evaluates the list, the culprit at its
  // `{`, or of an automatic object the part itself. A part of a complex number must be a number, no
  // address.
  for (uint64_t i = 0; i < Init_entryCount(n); ++i) {
    Init *part = SemaConst_unbracedPart(Init_entry(n, i, NULL, NULL));
    if (!part || part->kind != INIT_EXPR)
      continue;
    bool isConstant = evaluateRvalue(s, part->u.expr, found, &v);
    if (isConstant && QualType_kind(n->type) == TY_COMPLEX && v.kind == CONST_VALUE_ADDRESS) {
      isConstant = false;
      if (found)
        SemaConst_recordFailure(found, true, SemaConst_exprLoc(part->u.expr));
    }
    if (!isConstant)
      return found ? SemaConst_exprLoc(part->u.expr) : n->range.start;
    if (cacheValues)
      keepValue(s, part, &v);
  }
  return NULL;
}

/// Check what elided braces updated, which Clang has no more in the initializer: an expression
/// there may be no constant as long as nothing of it is left in the value of the object.
///
/// \param s The state.
/// \param updates The updates (const Init *) of an initializer.
/// \param found If the object is automatic, whether side effects are ignored (see checkInit());
///   nothing is reported (what Clang evaluates is the list alone). NULL if it is not.
/// \param cacheValues Whether to keep the values of the leaves.
/// \return where the first expression of which something is left is that is not constant; NULL if
///   there is none.
static SMLoc
checkReplaced(Sema *s, const GrowableBuffer *updates, const Evaluation *found, bool cacheValues) {
  GrowableBuffer leaves;
  GrowableBuffer_init(&leaves, 16 * sizeof(SemaConstLeaf));
  SemaConst_replacedLeaves(updates, &leaves);
  // Where each leaf that is not a constant has the culprit.
  UintptrVoidTable notConstant;
  UintptrVoidTable_initWithCapacity(&notConstant, 8);
  bool any = false;
  for (size_t i = 0; i < leaves.used; i += sizeof(SemaConstLeaf)) {
    SemaConstLeaf leaf;
    memcpy(&leaf, leaves.data + i, sizeof(leaf));
    Evaluation dropped;
    SemaConst_start(&dropped, s);
    dropped.ignoreSideEffects = found && found->ignoreSideEffects;
    dropped.forWarning = found && found->forWarning;
    const Expr *literal;
    SMLoc loc = checkLeaf(s, &leaf, found ? &dropped : NULL, cacheValues, &literal);
    // Not walked, as it may have such updates too: it is a constant if it has a value.
    if (literal && !evaluateRvalue(s, leaf.init->u.expr, NULL, NULL))
      loc = SemaConst_exprLoc(leaf.init->u.expr);
    if (loc) {
      UintptrVoidTable_set(&notConstant, (uintptr_t)leaf.init, (void *)loc);
      any = true;
    }
  }
  const Init *left = any ? SemaConst_replacedLeafLeft(updates, &notConstant) : NULL;
  SMLoc loc = left ? UintptrVoidTable_find(&notConstant, (uintptr_t)left)->value : NULL;
  UintptrVoidTable_done(&notConstant);
  GrowableBuffer_done(&leaves);
  return loc;
}

/// Sema_checkStaticInit() without its error, or Sema_evaluateAutomaticInit().
///
/// \param s The state.
/// \param init The tree.
/// \param found If the object is automatic, whether side effects are ignored, and receives what is
///   reported (see checkLeaf()); NULL if it is not.
/// \param cacheValues Whether the values are kept.
/// \return where the first expression in it is that is not constant; NULL if there is none.
static SMLoc checkInit(Sema *s, Init *init, Evaluation *found, bool cacheValues) {
  // Clang's isConstantInitializer() on an initializer list: each subobject in order, to the
  // first that is not a constant; off the machine stack. The bases that Clang has no more in the
  // initializer (Init::u.update.elided), which may be part of the value here, are checked after
  // the rest, so that the error is Clang's if it has one.
  GrowableBuffer work, updates;
  GrowableBuffer_init(&work, 16 * sizeof(SemaConstLeaf));
  GrowableBuffer_init(&updates, 16 * sizeof(const Init *));
  // A node, a leaf or not, and the member it initializes.
  SemaConstLeaf cur = {init, NULL};
  GrowableBuffer_append(&work, &cur, sizeof(cur));
  // The nodes held by several places checked (to the member they are under): once is enough.
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  SMLoc loc = NULL;
  // From where on the stack has nodes of an automatic compound literal, whose values are kept with
  // the literal if at all.
  size_t literalAt = SIZE_MAX;
  while (work.used && !loc) {
    work.used -= sizeof(cur);
    memcpy(&cur, work.data + work.used, sizeof(cur));
    if (work.used < literalAt)
      literalAt = SIZE_MAX;
    Init *n = cur.init;
    if (Init_isShared(n)) {
      bool inserted;
      UintptrVoidTableEntry *entry = UintptrVoidTable_insertKey(&seen, (uintptr_t)n, &inserted);
      if (!inserted && entry->value == (void *)cur.member)
        continue;
      entry->value = (void *)cur.member;
    }
    switch (n->kind) {
    case INIT_STRING:
      break;
    case INIT_UPDATE:
      if (n->u.update.elided)
        GrowableBuffer_append(&updates, &n, sizeof(n));
      SemaConst_pushParts(&cur, !n->u.update.elided, &work);
      break;
    case INIT_ATOMIC:
      SemaConst_pushParts(&cur, true, &work);
      break;
    case INIT_EXPR:
    case INIT_LIST: {
      if (n->kind == INIT_EXPR || !SemaConst_isAggregate(n->type)) {
        const Expr *literal;
        loc = checkLeaf(s, &cur, found, cacheValues && literalAt == SIZE_MAX, &literal);
        if (literal) {
          // Clang's walk goes on in its initializer.
          if (literalAt == SIZE_MAX)
            literalAt = work.used;
          SemaConstLeaf inside = {literal->u.compound.init, NULL};
          GrowableBuffer_append(&work, &inside, sizeof(inside));
        }
        break;
      }
      SemaConst_pushParts(&cur, true, &work);
      if (n->u.list.overridden) {
        // Clang checks it, as the base of an update.
        SemaConstLeaf base = {n->u.list.overridden, cur.member};
        GrowableBuffer_append(&work, &base, sizeof(base));
      }
      break;
    }
    }
  }
  if (!loc && updates.used)
    loc = checkReplaced(s, &updates, found, cacheValues);
  GrowableBuffer_done(&work);
  GrowableBuffer_done(&updates);
  UintptrVoidTable_done(&seen);
  return loc;
}

bool Sema_checkStaticInit(Sema *s, Init *init, bool cacheValues) {
  SMLoc loc = checkInit(s, init, NULL, cacheValues);
  if (loc)
    reportNotConstant(s, loc);
  return !loc;
}

void Sema_evaluateConstInit(Sema *s, Init *init) {
  checkInit(s, init, NULL, true);
}

/// Evaluate the initializer of a compound literal as Clang does with a warning that reads it: with
/// its side effects ignored, and where some were skipped before.
///
/// \param s The state.
/// \param init The tree.
/// \param cacheValues Whether the values are kept.
/// \param problem Receives whether there are values, and whether side effects are skipped.
static void evaluateWarnedInit(Sema *s, Init *init, bool cacheValues, ConstInitProblem *problem) {
  Evaluation warned;
  SemaConst_start(&warned, s);
  warned.ignoreSideEffects = warned.forWarning = true;
  problem->hasWarnedValues = !checkInit(s, init, &warned, cacheValues);
  problem->skipsSideEffects = warned.sideEffects;
  problem->warnedUndefined = warned.state.undefined;
  SemaConst_start(&warned, s);
  warned.ignoreSideEffects = warned.forWarning = warned.sideEffects = true;
  problem->hasWarnedValuesLater = problem->hasWarnedValues && !checkInit(s, init, &warned, false);
}

const ConstInitProblem *Sema_evaluateStaticInit(Sema *s, Init *init) {
  Evaluation found;
  SemaConst_start(&found, s);
  checkInit(s, init, &found, false);
  if (!found.usesConstantP)
    return NULL;
  ConstInitProblem *problem = BumpAlloc_alloc(s->cur, sizeof(*problem));
  *problem = (ConstInitProblem){.usesConstantP = true};
  ConstEvalState_init(&problem->state);
  evaluateWarnedInit(s, init, false, problem);
  return problem;
}

const ConstInitProblem *Sema_evaluateAutomaticInit(Sema *s, Init *init, bool cacheValues) {
  Evaluation found;
  SemaConst_start(&found, s);
  checkInit(s, init, &found, cacheValues);
  if (!found.state.failed && found.state.problem == CONST_PROBLEM_NONE && !found.usesConstantP)
    return NULL;
  ConstInitProblem *problem = BumpAlloc_alloc(s->cur, sizeof(*problem));
  *problem = (ConstInitProblem){
      .state = found.state, .loc = found.noteLoc, .usesConstantP = found.usesConstantP};
  if (!found.state.failed && !found.usesConstantP) {
    problem->hasWarnedValues = problem->hasWarnedValuesLater = true;
    problem->warnedUndefined = found.state.undefined;
    return problem;
  }
  evaluateWarnedInit(s, init, cacheValues && found.state.failed, problem);
  return problem;
}

/// \param leaf A leaf (see SemaConstLeaf).
/// \return whether the evaluation kept its value, or those of its parts.
static bool leafHasValue(const Init *leaf) {
  if (leaf->kind == INIT_EXPR)
    return leaf->value;
  for (uint64_t i = 0; i < Init_entryCount(leaf); ++i) {
    const Init *part = SemaConst_unbracedPart(Init_entry(leaf, i, NULL, NULL));
    if (part && part->kind == INIT_EXPR && !part->value)
      return false;
  }
  return true;
}

/// \param updates The updates of an initializer that elided braces made (const Init *).
/// \return whether the evaluation kept the value of every leaf they updated of which something is
///   left.
static bool replacedHaveValues(const GrowableBuffer *updates) {
  GrowableBuffer leaves;
  GrowableBuffer_init(&leaves, 16 * sizeof(SemaConstLeaf));
  SemaConst_replacedLeaves(updates, &leaves);
  UintptrVoidTable without;
  UintptrVoidTable_initWithCapacity(&without, 8);
  bool any = false;
  for (size_t i = 0; i < leaves.used; i += sizeof(SemaConstLeaf)) {
    SemaConstLeaf leaf;
    memcpy(&leaf, leaves.data + i, sizeof(leaf));
    if (!leafHasValue(leaf.init)) {
      UintptrVoidTable_set(&without, (uintptr_t)leaf.init, NULL);
      any = true;
    }
  }
  bool have = !any || !SemaConst_replacedLeafLeft(updates, &without);
  UintptrVoidTable_done(&without);
  GrowableBuffer_done(&leaves);
  return have;
}

/// Push the nodes under one of an initializer tree on a stack, the first first: all but the base of
/// an update.
///
/// \param init The node, not a leaf.
/// \param work The stack (const Init *).
static void pushNodes(const Init *init, GrowableBuffer *work) {
  TreeRef ref = {.sort = TREE_INIT, .node = init};
  size_t count = Tree_childCount(ref);
  for (size_t i = init->kind == INIT_UPDATE ? 1 : 0; i < count; ++i) {
    TreeRef part = Tree_childAt(ref, i);
    if (part.node)
      GrowableBuffer_append(work, &part.node, sizeof(const Init *));
  }
}

/// \param init A node of an initializer tree.
/// \return whether every leaf under it that gives the object a value has the one the evaluation
///   kept, and Clang has no update in it (its evaluator does not take a DesignatedInitUpdateExpr:
///   the object's initializer is not a constant expression). What an update with
///   Init::u.update.elided goes over may hold any update, as it is no more in Clang's initializer.
///   Off the machine stack, a node held by several places looked at once.
static bool allLeavesConstant(const Init *init) {
  GrowableBuffer work, updates;
  GrowableBuffer_init(&work, 16 * sizeof(const Init *));
  GrowableBuffer_init(&updates, 16 * sizeof(const Init *));
  GrowableBuffer_append(&work, &init, sizeof(init));
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  bool constant = true;
  while (work.used && constant) {
    const Init *cur;
    work.used -= sizeof(cur);
    memcpy(&cur, work.data + work.used, sizeof(cur));
    if (Init_isShared(cur)) {
      bool inserted;
      UintptrVoidTable_insertKey(&seen, (uintptr_t)cur, &inserted);
      if (!inserted)
        continue;
    }
    switch (cur->kind) {
    case INIT_STRING:
      break;
    case INIT_EXPR:
      constant = cur->value != NULL;
      break;
    case INIT_UPDATE:
      constant = cur->u.update.elided;
      GrowableBuffer_append(&updates, &cur, sizeof(cur));
      pushNodes(cur, &work);
      break;
    case INIT_ATOMIC:
      pushNodes(cur, &work);
      break;
    case INIT_LIST:
      if (cur->u.list.overridden) {
        // An update in Clang.
        constant = false;
        break;
      }
      pushNodes(cur, &work);
      break;
    }
  }
  if (constant && updates.used)
    constant = replacedHaveValues(&updates);
  GrowableBuffer_done(&work);
  GrowableBuffer_done(&updates);
  UintptrVoidTable_done(&seen);
  return constant;
}

SMLoc Sema_firstUpdate(const Init *init) {
  // A node held by several places is looked at once (it has no update, or the walk stopped there).
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  TreeWalk w;
  TreeWalk_init(&w, (TreeRef){.sort = TREE_INIT, .node = init});
  TreeStep step;
  SMLoc loc = NULL;
  while (!loc && TreeWalk_next(&w, &step)) {
    if (!step.entering || !step.ref.node)
      continue;
    const Init *cur = step.ref.sort == TREE_INIT ? step.ref.node : NULL;
    // The walk goes into no update but one that elided braces made, which has only its changes.
    bool isBase = cur && step.depth && !step.index &&
        ((const Init *)TreeWalk_ancestor(&w, 1).node)->kind == INIT_UPDATE;
    bool skip = !cur || isBase;
    if (!skip && Init_isShared(cur)) {
      bool inserted;
      UintptrVoidTable_insertKey(&seen, (uintptr_t)cur, &inserted);
      skip = !inserted;
    }
    if (skip) {
      TreeWalk_skip(&w);
      continue;
    }
    if ((cur->kind == INIT_UPDATE && !cur->u.update.elided) ||
        (cur->kind == INIT_LIST && cur->u.list.overridden))
      loc = Init_start(cur);
  }
  TreeWalk_done(&w);
  UintptrVoidTable_done(&seen);
  return loc;
}

void Sema_cacheConstantObject(Sema *s, Decl *decl) {
  const Init *init = Init_valueNode(decl->u.var.init);
  decl->u.var.constStatus = VAR_CONST_NONE;
  if (!init || decl->invalid || !QualType_hasElementQual(decl->type, QUAL_CONST))
    return;
  QualType type = QualType_valueType(decl->type);
  if (SemaConst_isAggregate(type)) {
    // The values of the leaves were kept by the check of the initializer.
    decl->u.var.constStatus = allLeavesConstant(init) ? VAR_CONST_VALUE : VAR_CONST_NOT_CONSTANT;
    return;
  }
  ConstValue v;
  if (init->kind == INIT_LIST && QualType_kind(type) == TY_COMPLEX) {
    // The parts' values were kept by the check of the initializer.
    if (!SemaConst_complexOfList(s->types, init, type, &v)) {
      decl->u.var.constStatus = VAR_CONST_NOT_CONSTANT;
      return;
    }
    init = NULL;
  } else if (init->kind == INIT_LIST) {
    // A scalar in braces.
    init = Init_slot(init, 0);
    if (!init)
      SemaConst_zeroValue(s->types, type, &v);
  }
  if (init && (init->kind != INIT_EXPR || !evaluateRvalue(s, init->u.expr, NULL, &v))) {
    decl->u.var.constStatus = VAR_CONST_NOT_CONSTANT;
    return;
  }
  ConstValue *copy = BumpAlloc_alloc(s->cur, sizeof(ConstValue));
  *copy = v;
  decl->u.var.constValue = copy;
  decl->u.var.constStatus = VAR_CONST_VALUE;
}
