/// \file SemaConstStatic.c
/// The static initializers (Sema_checkStaticInitializer(), Sema_checkStaticInit(), Clang's
/// isConstantInitializer()), with Clang 18's diagnostics, and the values of constant objects that
/// later constant expressions read (Sema_cacheConstantObject()). The evaluation itself is
/// SemaConst.c's.

#include "SemaConstInternal.h"

#include "Init.h"

#include <string.h>

/// How the expressions of an initializer are evaluated, and what that gives.
typedef struct InitCheck {
  /// The state.
  Sema *s;
  /// The mode, under which the values are kept.
  ConstMode mode;
  /// Of an automatic compound literal: its evaluation, started in \c mode, which receives what
  /// those of the expressions report; any expression with a value is then constant. NULL for an
  /// object, whose expressions are evaluated each by itself, and whose values are kept as those of
  /// its one evaluation, whatever \c mode is.
  Evaluation *found;
  /// Whether the expressions must be constant as in the initializer of a static object.
  bool isStatic;
  /// Whether the values are kept in the leaves (Init::value).
  bool keepsValues;
  /// Receives, if an expression has no value, whether that is only because subc does not compute it
  /// (NodeResult::notComputed).
  bool notComputed;
} InitCheck;

/// Evaluate \p e as a value where Clang's EvaluateAsRValue() with its checks of a constant
/// expression does it (its isEvaluatable() allowing undefined behaviour, as in a static
/// initializer, and VarDecl::evaluateValue()): the evaluation must succeed, a signed overflow and
/// a floating division by zero keeping their values, and an address must be one an address
/// constant may have (see ConstAddress_isGlobal()), unless what it initializes is automatic. A
/// value this host cannot compute counts.
///
/// \param c How.
/// \param e The expression, an rvalue.
/// \param out Receives the value (may be NULL).
/// \return whether it is a constant.
static bool evaluateRvalue(InitCheck *c, const Expr *e, ConstValue *out) {
  Evaluation *found = c->found;
  if (!found && Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_startMode(&ev, c->s, found ? SemaConst_mode(found, true) : c->mode);
  SemaConst_evaluate(&ev, e, &r);
  c->s->evalOverflows_.used = 0;
  c->notComputed = !r.hasValue && r.notComputed;
  if (found) {
    if (!r.hasValue && !ev.state.failed)
      SemaConst_recordFailure(&ev, true, NULL);
    SemaConst_recordState(found, &ev.state, ev.noteLoc);
    found->usesConstantP = found->usesConstantP || ev.usesConstantP;
    found->sideEffects = ev.sideEffects;
    found->passedNotComputed = found->passedNotComputed || ev.passedNotComputed;
  }
  if (!r.hasValue || (ev.state.failed && !ev.ignoreSideEffects))
    return false;
  if (r.undecidedCause.type && !found && c->mode == CONST_MODE_WARNING) {
    // It may have none for Clang.
    c->notComputed = true;
    return false;
  }
  if (r.value.kind == CONST_VALUE_ADDRESS && !found && !ConstAddress_isGlobal(&r.value.u.a))
    return false;
  if (out)
    *out = r.value;
  return true;
}

/// \param c How.
/// \param init An initializer converted to its object's type.
/// \param literal Receives an automatic compound literal whose value is that of \p init: its own
///   initializer is still to be checked; NULL if there is none.
/// \return where the first expression in it is that a static initializer may not have (see
///   Sema_checkStaticInitializer()); NULL if there is none.
static SMLoc notConstantAt(InitCheck *c, const Expr *init, const Expr **literal) {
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
  if (evaluateRvalue(c, e->category == VALUE_LVALUE && read ? read : e, NULL))
    return NULL;
  return SemaConst_exprLoc(e);
}

static SMLoc checkInit(InitCheck *c, Init *init);

/// Report an expression that is not a constant in a static initializer.
///
/// \param s The state.
/// \param loc Where it is.
static void reportNotConstant(Sema *s, SMLoc loc) {
  Sema_error(s, loc, "initializer element is not a compile-time constant");
}

bool Sema_checkStaticInitializer(Sema *s, const Expr *init) {
  InitCheck c = {.s = s, .isStatic = true};
  const Expr *literal;
  SMLoc loc = notConstantAt(&c, init, &literal);
  if (literal)
    loc = checkInit(&c, literal->u.compound.init);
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

/// SemaConst_objectAddress() in any mode.
///
/// \param s The state.
/// \param lvalue The lvalue, or a value of a structure, union or array type.
/// \param mode The mode; receives that in which a compound literal there is then read.
/// \param out Receives the address.
/// \return whether it is a constant.
static bool objectAddress(Sema *s, const Expr *lvalue, ConstMode *mode, ConstAddress *out) {
  if (Expr_hasFlag(lvalue, EXPR_FLAG_VALUE_UNKNOWN))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_startMode(&ev, s, *mode);
  SemaConst_evaluateAddress(&ev, lvalue, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue || (ev.state.failed && !ev.ignoreSideEffects) ||
      r.value.kind != CONST_VALUE_ADDRESS || r.value.u.a.invalid)
    return false;
  *out = r.value.u.a;
  *mode = out->readMode ? (ConstMode)(out->readMode - 1) : SemaConst_mode(&ev, true);
  out->readMode = 0;
  return true;
}

bool SemaConst_objectAddress(Sema *s, const Expr *lvalue, ConstAddress *out) {
  ConstMode mode = CONST_MODE_REQUIRED;
  return objectAddress(s, lvalue, &mode, out);
}

/// \param s The state.
/// \param leaf A leaf that has a value.
/// \param mode The mode in which it is evaluated; receives that in which the object is read
///   (Init::sourceMode).
/// \return for a leaf of a structure, union or array type whose expression reads an object (an
///   lvalue converted, or a member of the value read from one), the address of that object, maybe
///   an automatic one, in the arena of the leaf (Sema::cur); NULL otherwise (see Init::source).
static const ConstAddress *sourceObject(Sema *s, const Init *leaf, ConstMode *mode) {
  if (!SemaConst_isAggregate(QualType_valueType(leaf->type)))
    return NULL;
  ConstAddress a;
  if (!objectAddress(s, leaf->u.expr, mode, &a))
    return NULL;
  // What an element of an array of a value holds is read from the object.
  a.isOfValue = false;
  ConstAddress *copy = BumpAlloc_alloc(s->cur, sizeof(ConstAddress));
  *copy = a;
  return copy;
}

/// Keep the value of an expression in its leaf (Init::value).
///
/// \param c How it was evaluated.
/// \param leaf An INIT_EXPR.
/// \param member The member it initializes, or NULL: a bit-field has the bits of the value that fit
///   (Clang's truncateBitfieldValue()).
/// \param v Its value.
/// \param before The mode in which it was evaluated, by what was passed over before it.
static void keepValue(
    const InitCheck *c,
    Init *leaf,
    const RecordMember *member,
    const ConstValue *v,
    ConstMode before) {
  BumpAlloc *alloc = c->s->cur;
  ConstValue *copy = BumpAlloc_alloc(alloc, sizeof(ConstValue));
  *copy = *v;
  if (isBitField(member) && v->kind == CONST_VALUE_INT && ConstValue_isKnown(v))
    copy->u.i = Int128_truncate(
        v->u.i, (unsigned)member->bitWidth, TypeTable_isSignedInteger(c->s->types, v->type));
  InitReading r = {
      .value = copy, .mode = (unsigned char)(c->found ? c->mode : CONST_MODE_REQUIRED)};
  r.source = sourceObject(c->s, leaf, &before);
  r.sourceMode = (unsigned char)before;
  SemaConst_keepReading(alloc, leaf, &r);
}

/// Clang's EvaluateAsInt(), with which its isConstantInitializer() checks the initializer of a
/// bit-field, and it alone: not where a constant is required (see CONST_MODE_WARNING), and with
/// neither side effects nor undefined behaviour.
///
/// \param s The state.
/// \param e The expression.
/// \return whether it has a value.
static bool evaluatesAsInt(Sema *s, const Expr *e) {
  Evaluation ev;
  NodeResult r;
  SemaConst_startMode(&ev, s, CONST_MODE_WARNING);
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  return r.hasValue && !ev.state.failed && !ev.state.undefined && r.value.kind == CONST_VALUE_INT;
}

/// Check a leaf of the initializer of an object.
///
/// \param c How.
/// \param leaf The leaf.
/// \param literal Receives what notConstantAt() gives.
/// \return where the first expression in it is that is not a constant; NULL if there is none.
static SMLoc checkLeaf(InitCheck *c, const SemaConstLeaf *leaf, const Expr **literal) {
  *literal = NULL;
  Init *n = leaf->init;
  Evaluation *found = c->found;
  ConstMode before = found ? SemaConst_mode(found, true) : c->mode;
  ConstValue v;
  if (n->kind == INIT_EXPR) {
    if (isBitField(leaf->member)) {
      // A bit-field must evaluate to an integer, else the element is the culprit.
      SMLoc loc = SemaConst_exprLoc(n->u.expr);
      if (c->isStatic) {
        if (!evaluatesAsInt(c->s, n->u.expr))
          return loc;
      } else if (!evaluateRvalue(c, n->u.expr, &v)) {
        return loc;
      } else if (v.kind != CONST_VALUE_INT) {
        if (found)
          SemaConst_recordFailure(found, true, loc);
        return loc;
      }
    } else if (found) {
      if (!evaluateRvalue(c, n->u.expr, &v))
        return SemaConst_exprLoc(n->u.expr);
    } else {
      SMLoc loc = notConstantAt(c, n->u.expr, literal);
      if (loc)
        return loc;
    }
    if (c->keepsValues && (found || evaluateRvalue(c, n->u.expr, &v)))
      keepValue(c, n, leaf->member, &v, before);
    return NULL;
  }
  // A scalar in braces (a complex number's parts): Clang evaluates the list, the culprit at its
  // `{`, or of an automatic object the part itself. A part of a complex number must be a number, no
  // address.
  for (uint64_t i = 0; i < Init_entryCount(n); ++i) {
    Init *part = SemaConst_unbracedPart(Init_entry(n, i, NULL, NULL));
    if (!part || part->kind != INIT_EXPR)
      continue;
    before = found ? SemaConst_mode(found, true) : c->mode;
    bool isConstant = evaluateRvalue(c, part->u.expr, &v);
    if (isConstant && QualType_kind(n->type) == TY_COMPLEX && v.kind == CONST_VALUE_ADDRESS) {
      isConstant = false;
      if (found)
        SemaConst_recordFailure(found, true, SemaConst_exprLoc(part->u.expr));
    }
    bool hasValue = isConstant;
    if (c->isStatic && isBitField(leaf->member))
      isConstant = evaluatesAsInt(c->s, part->u.expr);
    if (!isConstant)
      return found ? SemaConst_exprLoc(part->u.expr) : n->range.start;
    if (c->keepsValues && hasValue)
      keepValue(c, part, leaf->member, &v, before);
  }
  return NULL;
}

/// Check what elided braces updated, which Clang has no more in the initializer: an expression
/// there may be no constant as long as nothing of it is left in the value of the object.
///
/// \param c How; nothing is reported (what Clang evaluates is the list alone), but whether a
///   `__builtin_constant_p` was evaluated.
/// \param updates The updates (const Init *) of an initializer.
/// \return where the first expression of which something is left is that is not constant; NULL if
///   there is none.
static SMLoc checkReplaced(InitCheck *c, const GrowableBuffer *updates) {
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
    InitCheck alone = *c;
    SemaConst_startMode(&dropped, c->s, c->mode);
    if (c->found)
      alone.found = &dropped;
    const Expr *literal;
    SMLoc loc = checkLeaf(&alone, &leaf, &literal);
    // Not walked, as it may have such updates too: it is a constant if it has a value.
    if (literal && !evaluateRvalue(&alone, leaf.init->u.expr, NULL))
      loc = SemaConst_exprLoc(leaf.init->u.expr);
    if (c->found && dropped.usesConstantP)
      c->found->usesConstantP = true;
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

/// Sema_checkStaticInit() without its error, or the evaluation of a compound literal in one mode.
///
/// \param c How.
/// \param init The tree.
/// \return where the first expression in it is that is not constant; NULL if there is none.
static SMLoc checkInit(InitCheck *c, Init *init) {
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
  bool keepsValues = c->keepsValues;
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
        c->keepsValues = keepsValues && literalAt == SIZE_MAX;
        loc = checkLeaf(c, &cur, &literal);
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
  c->keepsValues = keepsValues;
  if (!loc && updates.used)
    loc = checkReplaced(c, &updates);
  GrowableBuffer_done(&work);
  GrowableBuffer_done(&updates);
  UintptrVoidTable_done(&seen);
  return loc;
}

bool Sema_checkStaticInit(Sema *s, Init *init, bool cacheValues) {
  InitCheck c = {.s = s, .isStatic = true, .keepsValues = cacheValues};
  SMLoc loc = checkInit(&c, init);
  if (loc)
    reportNotConstant(s, loc);
  return !loc;
}

/// Evaluate the initializer of a compound literal in one mode.
///
/// \param s The state.
/// \param init The tree.
/// \param mode The mode.
/// \param cacheValues Whether the values are kept.
/// \param found Receives what is reported.
/// \return what it gives.
static ConstInitOutcome
evaluateInit(Sema *s, Init *init, ConstMode mode, bool cacheValues, Evaluation *found) {
  InitCheck c = {.s = s, .mode = mode, .found = found, .keepsValues = cacheValues};
  SemaConst_startMode(found, s, mode);
  bool hasValues = !checkInit(&c, init);
  return (ConstInitOutcome){
      .hasValues = hasValues,
      .failed = found->state.failed,
      .undefined = found->state.undefined,
      .sideEffects = found->sideEffects,
      .passedNotComputed = found->passedNotComputed,
      .notComputed = !hasValues && c.notComputed,
      .values = (unsigned char)mode};
}

/// Evaluate the initializer of a compound literal in each mode but CONST_MODE_REQUIRED. Without a
/// `__builtin_constant_p` in it, it is the same in all that pass over side effects in the same way,
/// and in all of them if nothing failed.
///
/// \param s The state.
/// \param init The tree.
/// \param cacheValues Whether the values are kept.
/// \param p Its outcome where a constant is required, and ConstInitProblem::usesConstantP of that;
///   receives the others.
static void evaluateModes(Sema *s, Init *init, bool cacheValues, ConstInitProblem *p) {
  // The modes that are not evaluated if they are as one before: the first of each kind.
  enum {
    REQUIRED = CONST_MODE_REQUIRED,
    IGNORES = CONST_MODE_WARNING | CONST_MODE_IGNORES,
    FOLDS = CONST_MODE_WARNING | CONST_MODE_FOLDS,
    AFTER = CONST_MODE_LATER | CONST_MODE_WARNING
  };
  static const struct {
    /// The mode, and the one it is as.
    unsigned char mode, as;
  } kModes[] = {
      {CONST_MODE_WARNING, REQUIRED},
      {IGNORES, REQUIRED},
      {CONST_MODE_IGNORES, IGNORES},
      {CONST_MODE_IGNORES | CONST_MODE_LATER, IGNORES},
      {CONST_MODE_IGNORES | AFTER, IGNORES},
      {FOLDS, REQUIRED},
      {CONST_MODE_FOLDS, FOLDS},
      {CONST_MODE_FOLDS | CONST_MODE_LATER, FOLDS},
      {CONST_MODE_FOLDS | AFTER, FOLDS},
  };
  ConstInitOutcome *o = p->outcomes;
  for (size_t i = 0; i < sizeof(kModes) / sizeof(kModes[0]); ++i) {
    unsigned mode = kModes[i].mode, as = kModes[i].as;
    // Whether subc or Clang has no value is asked where none is required (Evaluation::forWarning).
    bool isSame = !p->usesConstantP && (mode != CONST_MODE_WARNING || o[REQUIRED].hasValues);
    if (isSame && o[0].failed && (mode == IGNORES || mode == FOLDS)) {
      // What has no value where all is passed over has none where less is.
      isSame = mode == FOLDS && !o[IGNORES].hasValues;
      as = IGNORES;
    }
    if (isSame) {
      o[mode] = o[as];
      continue;
    }
    Evaluation found;
    o[mode] = evaluateInit(s, init, (ConstMode)mode, cacheValues, &found);
    p->usesConstantP = p->usesConstantP || found.usesConstantP;
  }
}

const ConstInitProblem *Sema_evaluateStaticInit(Sema *s, Init *init) {
  Evaluation found;
  ConstInitOutcome required = evaluateInit(s, init, CONST_MODE_REQUIRED, false, &found);
  if (!found.usesConstantP)
    return NULL;
  ConstInitProblem *problem = BumpAlloc_alloc(s->cur, sizeof(*problem));
  *problem = (ConstInitProblem){.usesConstantP = true};
  ConstEvalState_init(&problem->state);
  if (required.hasValues) {
    // They were kept by the check that accepted it.
    problem->outcomes[0] = (ConstInitOutcome){.hasValues = true, .undefined = required.undefined};
  } else {
    // A bit-field without a value (see evaluatesAsInt()).
    problem->state = found.state;
    problem->loc = found.noteLoc;
    problem->outcomes[0] = required;
  }
  evaluateModes(s, init, true, problem);
  return problem;
}

const ConstInitProblem *Sema_evaluateAutomaticInit(Sema *s, Init *init, bool cacheValues) {
  Evaluation found;
  ConstInitOutcome required = evaluateInit(s, init, CONST_MODE_REQUIRED, cacheValues, &found);
  if (!found.state.failed && found.state.problem == CONST_PROBLEM_NONE && !found.usesConstantP)
    return NULL;
  ConstInitProblem *problem = BumpAlloc_alloc(s->cur, sizeof(*problem));
  *problem = (ConstInitProblem){
      .state = found.state, .loc = found.noteLoc, .usesConstantP = found.usesConstantP};
  problem->outcomes[0] = required;
  evaluateModes(s, init, cacheValues, problem);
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
  // Clang's VarDecl::hasConstantInitialization(): in C, all but an automatic object.
  bool isAutomatic = decl->duration == STORAGE_AUTOMATIC;
  InitCheck c = {
      .s = s, .mode = isAutomatic ? CONST_MODE_WARNING : CONST_MODE_REQUIRED, .keepsValues = true};
  // That of another was checked, which kept the values of the leaves.
  if (isAutomatic)
    checkInit(&c, decl->u.var.init);
  VarConstStatus notConstant = c.notComputed ? VAR_CONST_NOT_COMPUTED : VAR_CONST_NOT_CONSTANT;
  if (SemaConst_isAggregate(type)) {
    decl->u.var.constStatus = allLeavesConstant(init) ? VAR_CONST_VALUE : notConstant;
    return;
  }
  ConstValue v;
  if (init->kind == INIT_LIST && QualType_kind(type) == TY_COMPLEX) {
    // The parts' values were kept by the check of the initializer.
    if (!SemaConst_complexOfList(s->types, init, CONST_MODE_REQUIRED, type, &v)) {
      decl->u.var.constStatus = notConstant;
      return;
    }
    init = NULL;
  } else if (init->kind == INIT_LIST) {
    // A scalar in braces.
    init = Init_slot(init, 0);
    if (!init)
      SemaConst_zeroValue(s->types, type, &v);
  }
  if (init && (init->kind != INIT_EXPR || !evaluateRvalue(&c, init->u.expr, &v))) {
    decl->u.var.constStatus = c.notComputed ? VAR_CONST_NOT_COMPUTED : VAR_CONST_NOT_CONSTANT;
    return;
  }
  ConstValue *copy = BumpAlloc_alloc(s->cur, sizeof(ConstValue));
  *copy = v;
  decl->u.var.constValue = copy;
  decl->u.var.constStatus = VAR_CONST_VALUE;
}
