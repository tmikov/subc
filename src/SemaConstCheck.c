/// \file SemaConstCheck.c
/// Constant expressions where declarations need them, with Clang 18's diagnostics: the integer
/// constant expressions of each declaration context (Sema_checkConstant()) and their GNU folding
/// (Sema_foldConstant()), the values that Clang's warnings go by (Sema_foldForWarning()), the
/// integer constant expressions that sema's own rules need (Sema_isIntegerConstantExpr()) and the
/// overflows in evaluated expressions (Sema_checkIntOverflow()). The static initializers are
/// SemaConstStatic.c's, the evaluation itself is SemaConst.c's.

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

/// Report an expression of another type than an integer type where a constant one is needed. The
/// name of a builtin that must be called and that of a set of overloads have no type for Clang.
///
/// \param s The state.
/// \param e The expression.
static void reportNotIntegerConstant(Sema *s, const Expr *e) {
  static const char kFormat[] = "integer constant expression must have integer type, not %s";
  if (Sema_overloadPlaceholder(e))
    SourceMgr_reportError(s->sm, e->range.start, kFormat, "'<overloaded function type>'");
  else if (Sema_isUncalledBuiltin(e))
    SourceMgr_reportError(s->sm, e->range.start, kFormat, "'<builtin fn type>'");
  else
    Sema_error(
        s, e->range.start, "integer constant expression must have integer type, not %T", e->type);
}

/// Report an expression of another type than an integer type where \p ctx needs one.
///
/// \param s The state.
/// \param e The expression.
/// \param ctx The context.
static void reportNotInteger(Sema *s, const Expr *e, ConstContext ctx) {
  switch (ctx) {
  case CONST_ARRAY_SIZE_FILE:
  case CONST_ARRAY_SIZE_FIELD:
    Sema_error(s, e->range.start, "size of array has non-integer type %T", e->type);
    break;
  case CONST_ENUMERATOR:
  case CONST_BIT_WIDTH:
  case CONST_CASE:
  case CONST_STATIC_ASSERT:
    reportNotIntegerConstant(s, e);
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
  // Its error was reported; a bound's type is checked if it is known.
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) && (Expr_isUnchecked(e) || !bound))
    return CONST_STATUS_UNKNOWN;
  if (!QualType_isIntegerType(e->type)) {
    reportNotInteger(s, e, ctx);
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
    if (ctx != CONST_ATTRIBUTE_ARG && ctx != CONST_CASE)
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
    case CONST_CASE:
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

/// Sema_foldConstant() and Sema_foldWrapped().
///
/// \param s The state.
/// \param e An expression.
/// \param allowUndefined Whether undefined behaviour is allowed.
/// \param out Receives the value, an integer.
/// \return whether \p e folded.
static bool foldInteger(Sema *s, const Expr *e, bool allowUndefined, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_FOLD_FAILED))
    return false;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  ev.quiet = true;
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  rememberFailure(e, &r, &ev);
  if (!r.hasValue || ev.state.failed || (ev.state.undefined && !allowUndefined) ||
      !ConstValue_isKnown(&r.value) || r.value.kind != CONST_VALUE_INT)
    return false;
  *out = r.value;
  return true;
}

bool Sema_foldConstant(Sema *s, const Expr *e, ConstValue *out) {
  return foldInteger(s, e, false, out);
}

bool Sema_foldWrapped(Sema *s, const Expr *e, ConstValue *out) {
  return foldInteger(s, e, true, out);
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

/// Evaluate \p e as Clang's EvaluateAsRValue() does with side effects ignored (see
/// Evaluation::ignoreSideEffects), without a diagnostic.
///
/// \param s The state.
/// \param e An expression of a type that has a value.
/// \param r Receives its result.
static void evaluateIgnoringEffects(Sema *s, const Expr *e, NodeResult *r) {
  // The flags of the nodes known to have no value (see Evaluation::quiet) do not hold here.
  Evaluation ev;
  SemaConst_start(&ev, s);
  ev.ignoreSideEffects = ev.forWarning = true;
  SemaConst_evaluate(&ev, e, r);
  s->evalOverflows_.used = 0;
}

bool Sema_foldTruth(Sema *s, const Expr *e, bool *truth) {
  QualType t = QualType_valueType(e->type);
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) ||
      (!QualType_isArithmeticType(t) && QualType_kind(t) != TY_POINTER))
    return false;
  NodeResult r;
  evaluateIgnoringEffects(s, e, &r);
  // An address must be a constant, as in Clang: that of an automatic object is not.
  if (r.hasValue && r.value.kind == CONST_VALUE_ADDRESS && !ConstAddress_isGlobal(&r.value.u.a))
    return false;
  return SemaConst_truth(&r, truth);
}

bool Sema_foldsToFalse(Sema *s, const Expr *e) {
  bool truth;
  return Sema_foldTruth(s, e, &truth) && !truth;
}

bool Sema_foldIgnoringEffects(Sema *s, const Expr *e, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) ||
      !QualType_isIntegerType(QualType_valueType(e->type)))
    return false;
  NodeResult r;
  evaluateIgnoringEffects(s, e, &r);
  if (!r.hasValue || !ConstValue_isKnown(&r.value) || r.value.kind != CONST_VALUE_INT)
    return false;
  *out = r.value;
  return true;
}

/// \param e An expression.
/// \return whether a look at a few nodes shows that it has no value even if side effects are passed
///   over, as for most expressions: a read of an object, a call, an operator over one of them.
///   Those are then not walked.
static bool isPlainlyUnknown(const Expr *e) {
  const unsigned never = EXPR_FLAG_NEVER_CONSTANT;
  if (!Expr_hasFlag(e, never))
    return false;
  // Down through what needs the value of the operand that is never a constant.
  for (unsigned i = 0; i < 8; ++i) {
    const Expr *operand;
    switch (e->kind) {
    case EXPR_PAREN:
      operand = e->u.paren.sub;
      break;
    case EXPR_CAST:
    case EXPR_IMPLICIT_CAST:
      operand = e->u.cast.operand;
      break;
    case EXPR_MEMBER:
      operand = e->u.member.base;
      break;
    case EXPR_UNARY:
      operand = e->u.unary.operand;
      break;
    case EXPR_BINARY:
      if (e->u.binary.op == EXPR_OP_COMMA || e->u.binary.op == EXPR_OP_LAND ||
          e->u.binary.op == EXPR_OP_LOR)
        return false;
      operand = Expr_hasFlag(e->u.binary.lhs, never) ? e->u.binary.lhs : e->u.binary.rhs;
      break;
    case EXPR_CALL:
      // A side effect in an argument may be passed over.
      return !SemaConst_isCallNotComputed(e);
    case EXPR_ASSIGN:
      return true;
    default:
      return false;
    }
    // It is the node itself that is never a constant: a read, `++`.
    if (!Expr_hasFlag(operand, never))
      return true;
    e = operand;
  }
  return false;
}

/// What an evaluation for a warning finds.
typedef enum WarnedValue {
  /// No value, for Clang either.
  WARNED_NONE,
  /// Clang may have a value, which subc does not know (see Sema_hasUnknownValue()).
  WARNED_UNKNOWN,
  /// A value.
  WARNED_KNOWN,
} WarnedValue;

/// Evaluate an expression for a warning.
///
/// \param s The state.
/// \param e An expression.
/// \param allow What is passed over.
/// \param out Receives a known value.
/// \return what is found.
static WarnedValue warnedValue(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out) {
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return WARNED_UNKNOWN;
  if (isPlainlyUnknown(e))
    return WARNED_NONE;
  if (Expr_hasFlag(e, EXPR_FLAG_NO_WARNED_VALUE))
    return Expr_hasFlag(e, EXPR_FLAG_NOT_COMPUTED) ? WARNED_UNKNOWN : WARNED_NONE;
  Evaluation ev;
  NodeResult r;
  SemaConst_start(&ev, s);
  ev.ignoreSideEffects = ev.forWarning = ev.keeps = true;
  SemaConst_evaluate(&ev, e, &r);
  s->evalOverflows_.used = 0;
  if (!r.hasValue)
    return r.notComputed ? WARNED_UNKNOWN : WARNED_NONE;
  // Clang's hasUnacceptableSideEffect(), once the whole is evaluated.
  if (allow == FOLD_STRICT && ev.state.undefined)
    return WARNED_NONE;
  if (allow == FOLD_STRICT && ev.sideEffects)
    return ev.passedNotComputed ? WARNED_UNKNOWN : WARNED_NONE;
  if (!ConstValue_isKnown(&r.value))
    return WARNED_UNKNOWN;
  assert((!ev.state.failed || ev.sideEffects) && "what failed was passed over");
  *out = r.value;
  return WARNED_KNOWN;
}

/// Sema_foldForWarning() and Sema_evaluateForWarning().
///
/// \param s The state.
/// \param e An expression.
/// \param allow What is passed over.
/// \param out Receives the value.
/// \return whether \p e has a value that is known.
static bool knownValue(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out) {
  return !(allow == FOLD_STRICT && Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT)) &&
      warnedValue(s, e, allow, out) == WARNED_KNOWN;
}

bool Sema_foldForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out) {
  return QualType_isIntegerType(QualType_valueType(e->type)) && knownValue(s, e, allow, out) &&
      out->kind == CONST_VALUE_INT;
}

bool Sema_evaluateForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out) {
  return knownValue(s, e, allow, out) && out->kind != CONST_VALUE_ADDRESS;
}

bool Sema_truthForWarning(Sema *s, const Expr *e, bool *truth) {
  NodeResult r;
  if (warnedValue(s, e, FOLD_SIDE_EFFECTS, &r.value) != WARNED_KNOWN)
    return false;
  // As in Sema_foldTruth().
  if (r.value.kind == CONST_VALUE_ADDRESS && !ConstAddress_isGlobal(&r.value.u.a))
    return false;
  r.hasValue = true;
  return SemaConst_truth(&r, truth);
}

bool Sema_hasUnknownValue(Sema *s, const Expr *e, FoldAllow allow) {
  ConstValue v;
  return warnedValue(s, e, allow, &v) == WARNED_UNKNOWN;
}

/// Evaluate an expression as an integer constant expression, without a diagnostic, and keep what is
/// found.
///
/// \param s The state.
/// \param e An expression.
/// \param r Receives its result; not written if a flag of \p e says that it is none.
/// \return whether it is one, or may be.
static bool evaluateIce(Sema *s, const Expr *e, NodeResult *r) {
  if (Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_NOT_ICE) ||
      !QualType_isIntegerType(e->type))
    return false;
  Evaluation ev;
  SemaConst_start(&ev, s);
  ev.keeps = true;
  SemaConst_evaluate(&ev, e, r);
  s->evalOverflows_.used = 0;
  return r->ice == ICE_YES || r->ice == ICE_NOT_COMPUTED;
}

bool Sema_isIntegerConstantExpr(Sema *s, const Expr *e, ConstValue *out) {
  NodeResult r;
  if (!evaluateIce(s, e, &r) || r.ice != ICE_YES || !r.hasValue)
    return false;
  if (out)
    *out = r.value;
  return true;
}

bool Sema_mayBeIntegerConstantExpr(Sema *s, const Expr *e) {
  NodeResult r;
  // One that goes by a `__builtin_constant_p` which may be 1 is not known there.
  return evaluateIce(s, e, &r) ||
      (!Expr_hasFlag(e, EXPR_FLAG_NEVER_CONSTANT | EXPR_FLAG_NOT_ICE) &&
       Sema_hasUnknownValue(s, e, FOLD_STRICT));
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

/// Find the children of an expression that Clang's CheckForIntOverflow() looks into: the arguments
/// of a call, but not those of an AtomicExpr, the index of a subscript and the initializer of a
/// compound literal.
///
/// \param e An expression that is no operator.
/// \param first Receives the index of the first one (see Tree_childAt()).
/// \return the index after the last one, \p first if there is none.
static size_t overflowChildren(const Expr *e, size_t *first) {
  *first = 0;
  switch (e->kind) {
  case EXPR_CALL: {
    const Decl *builtin = Expr_builtinCallee(e);
    // The called expression is the first child.
    *first = 1;
    return builtin && Sema_isAtomicOperation(builtin) ? 1 : (size_t)e->u.call.argCount + 1;
  }
  case EXPR_SUBSCRIPT:
    *first = e->u.subscript.swapped ? 0 : 1;
    return *first + 1;
  case EXPR_COMPOUND_LITERAL:
    return 1;
  default:
    return 0;
  }
}

static void checkInitOverflow(Sema *s, const Init *init, bool directOnly);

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
    // An assignment is a binary operator for Clang.
    if (cur->kind == EXPR_BINARY || cur->kind == EXPR_UNARY || cur->kind == EXPR_ASSIGN) {
      Evaluation ev;
      NodeResult r;
      SemaConst_start(&ev, s);
      ev.goesOn = ev.ignoreSideEffects = ev.forWarning = true;
      SemaConst_evaluate(&ev, cur, &r);
      SemaConst_reportOverflows(s);
      s->evalOverflows_.used = 0;
      continue;
    }
    // The last argument is taken first.
    TreeRef ref = {.sort = TREE_EXPR, .node = cur};
    size_t first, end = overflowChildren(cur, &first);
    for (size_t i = first; i < end; ++i) {
      TreeRef child = Tree_childAt(ref, i);
      if (child.sort == TREE_INIT)
        checkInitOverflow(s, child.node, cur->u.compound.object->isStatic);
      else
        GrowableBuffer_append(&work, &child.node, sizeof(const Expr *));
    }
  }
  GrowableBuffer_done(&work);
}

void Sema_checkIntOverflowInit(Sema *s, const Init *init) {
  checkInitOverflow(s, init, false);
}

/// Sema_checkIntOverflowInit(), of the initializer of a compound literal too.
///
/// \param s The state.
/// \param init The initializer.
/// \param directOnly Whether the lists in it are left out: Clang makes a ConstantExpr of each
///   element of the list of a literal outside of a function, through which it finds an operator,
///   but no list.
static void checkInitOverflow(Sema *s, const Init *init, bool directOnly) {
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
      DiagRecorder_begin(&s->recorder, s->cur);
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
    case INIT_ATOMIC:
    case INIT_LIST: {
      // Clang looks into no update, which has only the list of the changes if braces were elided.
      bool isUpdate = cur->kind == INIT_UPDATE;
      if ((isUpdate && !cur->u.update.elided) || (cur->kind == INIT_LIST && cur->u.list.overridden))
        break;
      TreeRef ref = {.sort = TREE_INIT, .node = cur};
      size_t count = Tree_childCount(ref);
      for (size_t i = isUpdate ? 1 : 0; i < count; ++i) {
        TreeRef child = Tree_childAt(ref, i);
        const Init *part = child.node;
        if (!part || (directOnly && part->kind != INIT_EXPR))
          continue;
        bool shared = Init_isShared(part);
        Item kid = {part, shared, shared, child.last - child.first};
        GrowableBuffer_append(&work, &kid, sizeof(kid));
      }
      break;
    }
    }
  }
  GrowableBuffer_done(&work);
  UintptrVoidTable_done(&seen);
}
