/// \file SemaConstCheck.c
/// Constant expressions where declarations need them, with Clang 18's diagnostics: the integer
/// constant expressions of each declaration context (Sema_checkConstant()) and their GNU folding,
/// the static initializers (Sema_checkStaticInitializer(), Clang's isConstantInitializer()), the
/// values of constant objects that later constant expressions read (Sema_cacheConstantObject()),
/// the folding that Clang's warnings need (Sema_foldConstant()) and the integer constant
/// expressions that sema's own rules need (Sema_isIntegerConstantExpr()). The evaluation itself
/// is SemaConst.c's.

#include "SemaConstInternal.h"

#include "Init.h"
#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Reporting

/// Report a diagnostic, with a note when \p note is not NULL, dropped with it, and for the
/// problems of a read of a constant object Clang's second note `declared here` at the object.
///
/// \param s The state.
/// \param kind DIAG_KIND_ERROR or DIAG_KIND_WARNING.
/// \param id The warning, or WARN_NONE for an error.
/// \param loc Where.
/// \param message The text.
/// \param note The note's text, or NULL.
/// \param noteLoc Where the note is.
/// \param declared Where the note `declared here` points: the object read, or NULL for none.
static void reportWithNote(
    Sema *s,
    DiagnosticKind kind,
    WarningID id,
    SMLoc loc,
    const char *message,
    const char *note,
    SMLoc noteLoc,
    SMLoc declared) {
  DiagnosticInfo n = {.kind = DIAG_KIND_NOTE, .message = note, .primaryLoc = noteLoc};
  DiagnosticInfo d = {.kind = DIAG_KIND_NOTE, .message = "declared here"};
  DiagnosticInfo info = {.kind = kind, .warningId = id, .message = message, .primaryLoc = loc};
  if (note)
    DiagnosticInfo_addNote(&info, &n);
  if (note && declared) {
    d.primaryLoc = declared;
    DiagnosticInfo_addNote(&info, &d);
  }
  SourceMgr_reportDiagnostic(s->sm, &info);
}

/// \param p A problem.
/// \return whether its report adds Clang's note `declared here` at the object read.
static bool notesDeclaration(ConstProblem p) {
  return p == CONST_PROBLEM_VAR_INIT_UNKNOWN || p == CONST_PROBLEM_VAR_INIT_NOT_CONSTANT ||
      p == CONST_PROBLEM_VAR_INIT_ERROR || p == CONST_PROBLEM_VAR_INIT_WEAK ||
      p == CONST_PROBLEM_READ_COMPOUND_LITERAL;
}

/// \param d The detail of a problem whose report adds the note `declared here`.
/// \return where the note goes: the object read, or the compound literal.
static SMLoc declaredLoc(const ConstDetail *d) {
  return d->literal ? d->literal->loc : d->decl->first->nameRange.start;
}

/// Report that an expression is not an integer constant expression, as Clang's
/// VerifyIntegerConstantExpression() does: at its start with the evaluator's note, or, when the
/// evaluation failed on an operand that is not a constant (a failure without a note) or kept
/// only Clang's note without a text (CONST_PROBLEM_READ_CONST), at that operand without a note
/// (at the start of the expression if the failure has no location).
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
  if ((st->failed && st->problem == CONST_PROBLEM_NONE) ||
      st->problem == CONST_PROBLEM_READ_CONST) {
    SMLoc loc = ev->noteLoc ? ev->noteLoc : e->range.start;
    reportWithNote(ev->s, kind, id, loc, message, NULL, NULL, NULL);
    return;
  }
  // The value is known: a value this host cannot compute is not why it is not a constant.
  if (st->problem == CONST_PROBLEM_NONE || st->problem == CONST_PROBLEM_NOT_EVALUABLE) {
    reportWithNote(ev->s, kind, id, e->range.start, message, NULL, NULL, NULL);
    return;
  }
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(st->problem, &st->detail, &note);
  reportWithNote(
      ev->s,
      kind,
      id,
      e->range.start,
      message,
      note.data,
      ev->noteLoc,
      notesDeclaration(st->problem) ? declaredLoc(&st->detail) : NULL);
  StringBuffer_done(&note);
}

void SemaConst_reportOverflows(Sema *s) {
  const OverflowWarning *w = (const OverflowWarning *)s->evalOverflows_.data;
  size_t count = s->evalOverflows_.used / sizeof(OverflowWarning);
  StringBuffer value;
  StringBuffer_init(&value);
  for (size_t i = 0; i < count; ++i) {
    StringBuffer_clear(&value);
    ConstValue_format(s->types, &w[i].value, &value);
    Sema_warning(
        s,
        w[i].loc,
        WARN_INTEGER_OVERFLOW,
        "overflow in expression; result is %s with type %T",
        value.data,
        w[i].type);
  }
  StringBuffer_done(&value);
}

/// Report an expression of another type than an integer type where \p ctx needs one.
///
/// \param s The state.
/// \param e The expression.
/// \param type Its type, that of its value for an array size.
/// \param ctx The context.
static void reportNotInteger(Sema *s, const Expr *e, QualType type, ConstContext ctx) {
  switch (ctx) {
  case CONST_ARRAY_SIZE_FILE:
  case CONST_ARRAY_SIZE_FIELD:
    Sema_error(s, e->range.start, "size of array has non-integer type %T", type);
    break;
  case CONST_ENUMERATOR:
  case CONST_BIT_WIDTH:
  case CONST_STATIC_ASSERT:
    Sema_error(
        s, e->range.start, "integer constant expression must have integer type, not %T", type);
    break;
  case CONST_ALIGNMENT:
    SourceMgr_reportError(s->sm, e->range.start, "'aligned' attribute requires integer constant");
    break;
  case CONST_ATTRIBUTE_ARG:
    break;
  case CONST_CHOOSE_EXPR:
    SourceMgr_reportError(
        s->sm, e->range.start, "'__builtin_choose_expr' requires a constant expression");
    break;
  }
}

/// Report an expression whose value depends on one this host cannot compute, where its value
/// is required: subc's own error, with the note that names the floating type.
///
/// \param ev The evaluation of \p e.
/// \param e The expression.
static void reportNotEvaluable(Evaluation *ev, const Expr *e) {
  const char *message = "constant expression cannot be evaluated on this host";
  if (ev->state.problem != CONST_PROBLEM_NOT_EVALUABLE) {
    reportWithNote(ev->s, DIAG_KIND_ERROR, WARN_NONE, e->range.start, message, NULL, NULL, NULL);
    return;
  }
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(ev->state.problem, &ev->state.detail, &note);
  reportWithNote(
      ev->s, DIAG_KIND_ERROR, WARN_NONE, e->range.start, message, note.data, ev->noteLoc, NULL);
  StringBuffer_done(&note);
}

// ---------------------------------------------------------------------------------------------
// The contexts

ConstStatus Sema_checkConstant(Sema *s, Expr *e, ConstContext ctx, ConstValue *out) {
  bool bound = ctx == CONST_ARRAY_SIZE_FILE || ctx == CONST_ARRAY_SIZE_FIELD;
  // As Clang, the size of an array is the value read from an lvalue, whose type may be known where
  // the lvalue is not checked. An array is not read.
  bool read = bound && e->category == VALUE_LVALUE && QualType_kind(e->type) != TY_ARRAY;
  QualType type = read ? QualType_unqualified(e->type) : e->type;
  bool checked = read ? !Sema_typeHasError(type) : !Expr_isUnchecked(e);
  // Its error was reported; a bound's type is checked if it is known.
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) && (!checked || !bound))
    return CONST_STATUS_UNKNOWN;
  if (!QualType_isIntegerType(type)) {
    reportNotInteger(s, e, type, ctx);
    return CONST_STATUS_INVALID;
  }
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return CONST_STATUS_UNKNOWN;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  SemaConst_evaluate(&ev, e, &r);
  ConstStatus status;
  // An address converted to an integer is not an integer (Clang's EvalResult.Val.isInt()).
  bool folded = r.hasValue && !ev.state.failed && r.value.kind != CONST_VALUE_ADDRESS;
  if (r.hasValue && !ConstValue_isKnown(&r.value)) {
    reportNotEvaluable(&ev, e);
    status = CONST_STATUS_INVALID;
  } else if (r.ice == ICE_YES) {
    if (ctx != CONST_ATTRIBUTE_ARG)
      SemaConst_reportOverflows(s);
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
    case CONST_CHOOSE_EXPR:
      reportNotIce(
          &ev,
          e,
          DIAG_KIND_ERROR,
          WARN_NONE,
          "'__builtin_choose_expr' requires a constant expression");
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

/// Remember that a quiet evaluation of \p e failed (see EXPR_FLAG_FOLD_FAILED): an rvalue of
/// another type than `void`, whose evaluation as an operand is the same as alone.
///
/// \param e The expression.
/// \param r Its result.
/// \param ev Its evaluation.
static void rememberFailure(const Expr *e, const NodeResult *r, const Evaluation *ev) {
  if ((!r->hasValue || ev->state.failed) && e->category == VALUE_RVALUE &&
      QualType_kind(e->type) != TY_VOID)
    ((Expr *)e)->flags |= EXPR_FLAG_FOLD_FAILED;
}

bool Sema_foldConstant(Sema *s, const Expr *e, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_FOLD_FAILED))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  ev.quiet = true;
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  rememberFailure(e, &r, &ev);
  if (!r.hasValue || ev.state.failed || ev.state.undefined || !ConstValue_isKnown(&r.value) ||
      r.value.kind != CONST_VALUE_INT)
    return false;
  *out = r.value;
  return true;
}

bool Sema_evaluateConstant(Sema *s, const Expr *e, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_FOLD_FAILED))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  ev.quiet = true;
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  rememberFailure(e, &r, &ev);
  if (!r.hasValue || ev.state.failed || !ConstValue_isKnown(&r.value) ||
      r.value.kind == CONST_VALUE_ADDRESS)
    return false;
  *out = r.value;
  return true;
}

bool Sema_foldsToFalse(Sema *s, const Expr *e) {
  QualType t = QualType_valueType(e->type);
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) ||
      (!QualType_isArithmeticType(t) && QualType_kind(t) != TY_POINTER))
    return false;
  // The flags of the nodes known to have no value (see Evaluation::quiet) do not hold here.
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  ev.ignoreSideEffects = true;
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  bool truth;
  return SemaConst_truth(&r, &truth) && !truth;
}

bool Sema_isIntegerConstantExpr(Sema *s, const Expr *e, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT) || Expr_hasFlag(e, EXPR_FLAG_NOT_ICE))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (r.ice != ICE_YES || !r.hasValue || !QualType_isIntegerType(e->type))
    return false;
  if (out)
    *out = r.value;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Static initializers and constant objects

/// Evaluate \p e as a value where Clang's EvaluateAsRValue() with its checks of a constant
/// expression does it (its isEvaluatable() allowing undefined behaviour, as in a static
/// initializer, and VarDecl::evaluateValue()): the evaluation must succeed, a signed overflow and
/// a floating division by zero keeping their values, and an address must be one an address
/// constant may have (see ConstAddress_isGlobal()). A value this host cannot compute counts.
///
/// \param s The state.
/// \param e The expression, an rvalue.
/// \param out Receives the value (may be NULL).
/// \return whether it is a constant.
static bool evaluateRvalue(Sema *s, const Expr *e, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue || ev.state.failed)
    return false;
  if (r.value.kind == CONST_VALUE_ADDRESS && !ConstAddress_isGlobal(&r.value.u.a))
    return false;
  if (out)
    *out = r.value;
  return true;
}

/// \param s The state.
/// \param init An initializer converted to its object's type.
/// \return where the first expression in it is that a static initializer may not have (see
///   Sema_checkStaticInitializer()); NULL if there is none.
static SMLoc notConstantAt(Sema *s, const Expr *init) {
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
      // Its initializer, a constant: checked when it was made (Clang walks it again).
      return NULL;
    default:
      break;
    }
    break;
  }
  if (evaluateRvalue(s, e->category == VALUE_LVALUE && read ? read : e, NULL))
    return NULL;
  return SemaConst_exprLoc(e);
}

/// Report an expression that is not a constant in a static initializer.
///
/// \param s The state.
/// \param loc Where it is.
static void reportNotConstant(Sema *s, SMLoc loc) {
  Sema_error(s, loc, "initializer element is not a compile-time constant");
}

bool Sema_checkStaticInitializer(Sema *s, const Expr *init) {
  SMLoc loc = notConstantAt(s, init);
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
///   lvalue converted, or a member of the value read from one), the address of that object, a
///   constant one, in the compilation's arena; NULL otherwise (see Init::source).
static const ConstAddress *sourceObject(Sema *s, const Init *leaf) {
  if (!SemaConst_isAggregate(QualType_valueType(leaf->type)))
    return NULL;
  ConstAddress a;
  if (!SemaConst_objectAddress(s, leaf->u.expr, &a))
    return NULL;
  // What an element of an array of a value holds is read from the object.
  a.isOfValue = false;
  if (!ConstAddress_isGlobal(&a))
    return NULL;
  ConstAddress *copy = BumpAlloc_alloc(s->alloc, sizeof(ConstAddress));
  *copy = a;
  return copy;
}

/// Keep the value of an expression in its leaf (Init::value).
///
/// \param s The state.
/// \param leaf An INIT_EXPR.
/// \param v Its value.
static void keepValue(Sema *s, Init *leaf, const ConstValue *v) {
  ConstValue *copy = BumpAlloc_alloc(s->alloc, sizeof(ConstValue));
  *copy = *v;
  leaf->value = copy;
}

/// Check a leaf of the initializer of an object with static storage duration.
///
/// \param s The state.
/// \param leaf The leaf.
/// \param cacheValues Whether to keep its value, or those of its parts.
/// \return where the first expression in it is that is not a constant; NULL if there is none.
static SMLoc checkLeaf(Sema *s, const SemaConstLeaf *leaf, bool cacheValues) {
  Init *n = leaf->init;
  ConstValue v;
  if (n->kind == INIT_EXPR) {
    if (isBitField(leaf->member)) {
      // A bit-field must evaluate to an integer (Clang's EvaluateAsInt()), else the element is
      // the culprit.
      if (!evaluateRvalue(s, n->u.expr, &v) || v.kind != CONST_VALUE_INT)
        return SemaConst_exprLoc(n->u.expr);
    } else {
      SMLoc loc = notConstantAt(s, n->u.expr);
      if (loc)
        return loc;
    }
    if (cacheValues && evaluateRvalue(s, n->u.expr, &v)) {
      keepValue(s, n, &v);
      n->source = sourceObject(s, n);
    }
    return NULL;
  }
  // A scalar in braces (a complex number's parts): Clang evaluates the list, the culprit at its
  // `{`. A part of a complex number must be a number, no address.
  for (uint64_t i = 0; i < Init_entryCount(n); ++i) {
    Init *part = SemaConst_unbracedPart(Init_entry(n, i, NULL, NULL));
    if (!part || part->kind != INIT_EXPR)
      continue;
    if (!evaluateRvalue(s, part->u.expr, &v) ||
        (QualType_kind(n->type) == TY_COMPLEX && v.kind == CONST_VALUE_ADDRESS))
      return n->range.start;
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
/// \param cacheValues Whether to keep the values of the leaves.
/// \return false after an error.
static bool checkReplaced(Sema *s, const GrowableBuffer *updates, bool cacheValues) {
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
    SMLoc loc = checkLeaf(s, &leaf, cacheValues);
    if (loc) {
      UintptrVoidTable_set(&notConstant, (uintptr_t)leaf.init, (void *)loc);
      any = true;
    }
  }
  const Init *left = any ? SemaConst_replacedLeafLeft(updates, &notConstant) : NULL;
  if (left)
    reportNotConstant(s, UintptrVoidTable_find(&notConstant, (uintptr_t)left)->value);
  UintptrVoidTable_done(&notConstant);
  GrowableBuffer_done(&leaves);
  return !left;
}

bool Sema_checkStaticInit(Sema *s, Init *init, bool cacheValues) {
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
  bool ok = true;
  while (work.used && ok) {
    work.used -= sizeof(cur);
    memcpy(&cur, work.data + work.used, sizeof(cur));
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
    case INIT_UPDATE: {
      SemaConstLeaf updater = {n->u.update.updater, NULL}, base = {n->u.update.base, cur.member};
      GrowableBuffer_append(&work, &updater, sizeof(updater));
      if (n->u.update.elided)
        GrowableBuffer_append(&updates, &n, sizeof(n));
      else
        GrowableBuffer_append(&work, &base, sizeof(base));
      break;
    }
    case INIT_ATOMIC: {
      SemaConstLeaf value = {n->u.atomic.value, NULL};
      GrowableBuffer_append(&work, &value, sizeof(value));
      break;
    }
    case INIT_EXPR:
    case INIT_LIST: {
      if (n->kind == INIT_EXPR || !SemaConst_isAggregate(n->type)) {
        SMLoc loc = checkLeaf(s, &cur, cacheValues);
        if (loc)
          reportNotConstant(s, loc);
        ok = !loc;
        break;
      }
      TypeKind k = QualType_kind(n->type);
      for (uint64_t e = Init_entryCount(n); e-- > 0;) {
        uint64_t i;
        Init *slot = Init_entry(n, e, &i, NULL);
        if (!slot || (k == TY_UNION && i != n->u.list.unionMember))
          continue;
        SemaConstLeaf kid = {slot, k != TY_ARRAY ? RecordType_member(n->type, i) : NULL};
        GrowableBuffer_append(&work, &kid, sizeof(kid));
      }
      if (n->u.list.overridden) {
        // Clang checks it, as the base of an update.
        SemaConstLeaf base = {n->u.list.overridden, cur.member};
        GrowableBuffer_append(&work, &base, sizeof(base));
      }
      break;
    }
    }
  }
  if (ok && updates.used)
    ok = checkReplaced(s, &updates, cacheValues);
  GrowableBuffer_done(&work);
  GrowableBuffer_done(&updates);
  UintptrVoidTable_done(&seen);
  return ok;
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
      GrowableBuffer_append(&work, &cur->u.update.updater, sizeof(const Init *));
      GrowableBuffer_append(&updates, &cur, sizeof(cur));
      break;
    case INIT_ATOMIC:
      GrowableBuffer_append(&work, &cur->u.atomic.value, sizeof(const Init *));
      break;
    case INIT_LIST:
      if (cur->u.list.overridden) {
        // An update in Clang.
        constant = false;
        break;
      }
      for (uint64_t i = 0; i < Init_entryCount(cur); ++i) {
        const Init *slot = Init_entry(cur, i, NULL, NULL);
        if (slot)
          GrowableBuffer_append(&work, &slot, sizeof(slot));
      }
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
  // In order, off the machine stack: the children of a list pushed from the last; a node held by
  // several places looked at once (it has no update, or the walk stopped there).
  GrowableBuffer work;
  GrowableBuffer_init(&work, 16 * sizeof(const Init *));
  GrowableBuffer_append(&work, &init, sizeof(init));
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  SMLoc loc = NULL;
  while (work.used && !loc) {
    const Init *cur;
    work.used -= sizeof(cur);
    memcpy(&cur, work.data + work.used, sizeof(cur));
    if (Init_isShared(cur)) {
      bool inserted;
      UintptrVoidTable_insertKey(&seen, (uintptr_t)cur, &inserted);
      if (!inserted)
        continue;
    }
    if (cur->kind == INIT_UPDATE && cur->u.update.elided) {
      GrowableBuffer_append(&work, &cur->u.update.updater, sizeof(const Init *));
    } else if (cur->kind == INIT_UPDATE || (cur->kind == INIT_LIST && cur->u.list.overridden)) {
      loc = Init_start(cur);
    } else if (cur->kind == INIT_ATOMIC) {
      GrowableBuffer_append(&work, &cur->u.atomic.value, sizeof(const Init *));
    } else if (cur->kind == INIT_LIST) {
      for (uint64_t e = Init_entryCount(cur); e-- > 0;) {
        uint64_t i;
        const Init *slot = Init_entry(cur, e, &i, NULL);
        if (slot && (QualType_kind(cur->type) != TY_UNION || i == cur->u.list.unionMember))
          GrowableBuffer_append(&work, &slot, sizeof(slot));
      }
    }
  }
  GrowableBuffer_done(&work);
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
  if (init && (init->kind != INIT_EXPR || !evaluateRvalue(s, init->u.expr, &v))) {
    decl->u.var.constStatus = VAR_CONST_NOT_CONSTANT;
    return;
  }
  ConstValue *copy = BumpAlloc_alloc(s->alloc, sizeof(ConstValue));
  *copy = v;
  decl->u.var.constValue = copy;
  decl->u.var.constStatus = VAR_CONST_VALUE;
}

/// \param e An expression.
/// \return the first node under \p e, \p e included, that is neither a parenthesized expression
///   nor a cast or an implicit conversion, `__extension__`, or a `_Generic` or
///   `__builtin_choose_expr`, which are what they select (Clang's IgnoreParenCasts()).
static const Expr *ignoreParenCasts(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_CAST || e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_GENERIC)
      e = e->u.generic.assocs[e->u.generic.selected].expr;
    else if (e->kind == EXPR_CHOOSE)
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
    else
      return e;
  }
}

void Sema_checkIntOverflow(Sema *s, const Expr *e) {
  // Iterative over the arguments of calls and the indexes of subscripts.
  GrowableBuffer work;
  GrowableBuffer_init(&work, 8 * sizeof(const Expr *));
  GrowableBuffer_append(&work, &e, sizeof(e));
  while (work.used) {
    work.used -= sizeof(const Expr *);
    const Expr *cur;
    memcpy(&cur, work.data + work.used, sizeof(cur));
    cur = ignoreParenCasts(cur);
    if (cur->kind == EXPR_BINARY || cur->kind == EXPR_UNARY) {
      Evaluation ev;
      NodeResult r;
      SemaConst_start(&ev, s);
      SemaConst_evaluate(&ev, cur, &r);
      SemaConst_reportOverflows(s);
      s->evalOverflows_.used = 0;
    } else if (cur->kind == EXPR_CALL) {
      // Not the operands of an AtomicExpr; the arguments of a call, the last first.
      const Decl *builtin = Expr_builtinCallee(cur);
      if (builtin && Sema_isAtomicOperation(builtin))
        continue;
      for (unsigned i = 0; i < cur->u.call.argCount; ++i)
        GrowableBuffer_append(&work, &cur->u.call.args[i], sizeof(const Expr *));
    } else if (cur->kind == EXPR_SUBSCRIPT) {
      const Expr *index = cur->u.subscript.swapped ? cur->u.subscript.lhs : cur->u.subscript.rhs;
      GrowableBuffer_append(&work, &index, sizeof(index));
    } else if (cur->kind == EXPR_COMPOUND_LITERAL) {
      Sema_checkIntOverflowInit(s, cur->u.compound.init);
    }
  }
  GrowableBuffer_done(&work);
}

void Sema_checkIntOverflowInit(Sema *s, const Init *init) {
  // Clang's CheckForIntOverflow() on an initializer list: its elements, the last first; a run of
  // a sparse list as its elements. A node held by several places (Init_isShared()) is checked
  // once, what that reports recorded and reported again for the other places (the record, or
  // OVERFLOW_SEEN_NOTHING, kept in \c seen).
  typedef struct Item {
    /// The node.
    const Init *init;
    /// Whether it is shared: then whether it was not checked yet (the item comes back after its
    /// check), and the number of places after the first the item stands for.
    bool shared, fresh;
    uint64_t repeat;
  } Item;
  static const char seenNothing = 0;
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  GrowableBuffer work;
  GrowableBuffer_init(&work, 16 * sizeof(Item));
  Item first = {init, Init_isShared(init), Init_isShared(init), 0};
  GrowableBuffer_append(&work, &first, sizeof(first));
  while (work.used) {
    work.used -= sizeof(Item);
    Item item;
    memcpy(&item, work.data + work.used, sizeof(item));
    const Init *cur = item.init;
    if (item.shared && item.fresh) {
      UintptrVoidTableEntry *entry = UintptrVoidTable_find(&seen, (uintptr_t)cur);
      if (entry) {
        const DiagRecord *diags = entry->value == &seenNothing ? NULL : entry->value;
        Sema_replayRepeats(s, diags, item.repeat + 1);
        continue;
      }
      // Back once the node is checked.
      DiagRecorder_begin(&s->recorder);
      item.fresh = false;
      Item node = {cur, false, false, 0};
      GrowableBuffer_append(&work, &item, sizeof(item));
      GrowableBuffer_append(&work, &node, sizeof(node));
      continue;
    }
    if (item.shared) {
      const DiagRecord *diags = DiagRecorder_end(&s->recorder);
      UintptrVoidTable_set(&seen, (uintptr_t)cur, diags ? (void *)diags : (void *)&seenNothing);
      Sema_replayRepeats(s, diags, item.repeat);
      continue;
    }
    switch (cur->kind) {
    case INIT_EXPR:
      Sema_checkIntOverflow(s, cur->u.expr);
      break;
    case INIT_STRING:
      break;
    case INIT_UPDATE:
      // Clang looks into no update.
      if (cur->u.update.elided) {
        const Init *updater = cur->u.update.updater;
        Item kid = {updater, Init_isShared(updater), Init_isShared(updater), 0};
        GrowableBuffer_append(&work, &kid, sizeof(kid));
      }
      break;
    case INIT_ATOMIC: {
      const Init *value = cur->u.atomic.value;
      Item kid = {value, Init_isShared(value), Init_isShared(value), 0};
      GrowableBuffer_append(&work, &kid, sizeof(kid));
      break;
    }
    case INIT_LIST:
      if (cur->u.list.overridden)
        break;
      for (uint64_t i = 0; i < Init_entryCount(cur); ++i) {
        uint64_t firstIndex, lastIndex;
        const Init *slot = Init_entry(cur, i, &firstIndex, &lastIndex);
        if (!slot)
          continue;
        bool shared = Init_isShared(slot);
        Item kid = {slot, shared, shared, lastIndex - firstIndex};
        GrowableBuffer_append(&work, &kid, sizeof(kid));
      }
      break;
    }
  }
  GrowableBuffer_done(&work);
  UintptrVoidTable_done(&seen);
}
