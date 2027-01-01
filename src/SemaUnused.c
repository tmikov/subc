/// \file SemaUnused.c
/// Clang's warnings on by default about a value that nothing uses: that of an expression statement,
/// of the first and the third clause of a `for`, and of the left operand of a comma (its
/// DiagnoseUnusedExprResult() and Expr::isUnusedResultAWarning()).
///
/// Whether an expression is worth a warning is a flag of its node, computed when it is made
/// (Sema_isUnusedQuiet()), so that no warning looks at both operands of `&&`, `||` or `?:`. A
/// warning walks down to the part whose value is unused, along right operands that no other warning
/// walks.

#include "SemaExprInternal.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// What is worth a warning

/// \param call A call.
/// \return whether its result is to be used: the type the function returns has the attribute
///   `warn_unused_result`, by its tag or by a typedef that names it, or else what is called has it
///   (Clang's CallExpr::getUnusedResultAttr()).
static bool hasResultToUse(const Expr *call) {
  QualType callee = call->u.call.callee->type;
  QualType fn = QualType_kind(callee) == TY_BLOCK_POINTER
      ? BlockPointerType_pointeeAsWritten(callee)
      : PointerType_pointeeAsWritten(callee);
  QualType result = FunctionType_returnAsWritten(fn);
  TypeKind kind = QualType_kind(result);
  if (kind == TY_STRUCT || kind == TY_UNION || kind == TY_ENUM) {
    const Decl *tag = TagType_decl(result);
    if (tag && tag->warnUnusedResult)
      return true;
  }
  if (QualType_warnsIfUnused(result))
    return true;
  const Decl *decl = Expr_calleeDecl(call);
  return decl && decl->warnUnusedResult;
}

/// \param call A call.
/// \return whether an unused value of it draws no warning: it calls nothing that has a declaration,
///   or what it calls may have an effect and its result need not be used.
static bool isQuietCall(const Expr *call) {
  const Decl *decl = Expr_calleeDecl(call);
  return !decl || (!decl->isPure && !decl->isConst && !hasResultToUse(call));
}

bool Sema_isUnusedQuiet(const Expr *e) {
  // Clang says nothing of an expression whose type depends on an error, nor of a recovery
  // expression whose type is known.
  if (Expr_isUnchecked(e))
    return true;
  switch (e->kind) {
  case EXPR_RECOVERY:
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
    return true;
  case EXPR_CALL:
    return isQuietCall(e);
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_IMPLICIT_CAST:
    // The read of a volatile object is an effect.
    return (e->u.cast.castKind == CAST_LVALUE_TO_RVALUE &&
            (QualType_quals(e->u.cast.operand->type) & QUAL_VOLATILE)) ||
        Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_CAST:
    // A cast to void says that the value is discarded; nothing is said of one that is not checked.
    return e->u.cast.castKind == CAST_TO_VOID ||
        Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_VALUE_UNKNOWN);
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    case EXPR_OP_EXTENSION:
      return Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_UNUSED_QUIET);
    default:
      return false;
    }
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA) {
      // `(e, 0)` hides the value of e.
      const Expr *r = Expr_ignoreParensAndSelections(e->u.binary.rhs);
      if (r->kind == EXPR_INT_LITERAL && Int128_isZero(r->u.intLiteral.value))
        return true;
      return Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    }
    if (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)
      return Expr_hasFlag(e->u.binary.lhs, EXPR_FLAG_UNUSED_QUIET) ||
          Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    return false;
  case EXPR_CONDITIONAL:
    // The second operand of GNU `a ?: b` is a node of its own, that may be warned about.
    return Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_UNUSED_QUIET) ||
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_GENERIC:
  case EXPR_CHOOSE:
    return Expr_hasFlag(Sema_selectedExpr(e), EXPR_FLAG_UNUSED_QUIET);
  case EXPR_MEMBER:
  case EXPR_SUBSCRIPT:
    return false;
  default:
    // A name of type `void`.
    return QualType_kind(e->type) == TY_VOID;
  }
}

// ---------------------------------------------------------------------------------------------
// The warnings

/// \param e An expression whose unused value is worth a warning.
/// \return the part of it that the warning is about, looked for through parentheses, implicit
///   conversions, `__extension__`, the selections, the right operand of a comma and the third one
///   of a conditional.
static const Expr *unusedPart(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA)
      e = e->u.binary.rhs;
    else if (e->kind == EXPR_CONDITIONAL)
      e = e->u.conditional.rhs;
    else if (Sema_selectedExpr(e))
      e = Sema_selectedExpr(e);
    else
      return e;
  }
}

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc comes out of an invocation, as written in a file, of the macro
///   UNREFERENCED_PARAMETER of the Windows headers, whose `(P)` hides that a parameter is not used;
///   or perhaps, from too many expansions.
static bool isUnreferencedParameter(Sema *s, SMLoc loc) {
  static const char kName[] = "UNREFERENCED_PARAMETER";
  const size_t length = sizeof(kName) - 1;
  if (!Sema_isInMacro(s, loc))
    return false;
  SMLoc name = Sema_getExpansionLoc(s, loc);
  if (!name)
    return true;
  char next = strncmp(name, kName, length) == 0 ? name[length] : '_';
  return !(
      (next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z') ||
      (next >= '0' && next <= '9') || next == '_' || next == '$' || (next & 0x80));
}

/// Warn about a comparison that is a statement or the left operand of a comma as it is, not in
/// parentheses: an assignment may have been meant.
///
/// \param s The state.
/// \param e The comparison.
static void warnComparison(Sema *s, const Expr *e) {
  ExprOp op = e->u.binary.op;
  Sema_warnWhenRun(
      s,
      NULL,
      e->loc,
      WARN_UNUSED_COMPARISON,
      "%s comparison result unused",
      op == EXPR_OP_EQ       ? "equality"
          : op == EXPR_OP_NE ? "inequality"
                             : "relational");
  if (Sema_ignoreParenImpCasts(e->u.binary.lhs)->category != VALUE_LVALUE)
    return;
  if (op == EXPR_OP_EQ)
    Sema_noteWaiting(s, e->loc, "use '=' to turn this equality comparison into an assignment");
  else if (op == EXPR_OP_NE)
    Sema_noteWaiting(
        s, e->loc, "use '|=' to turn this inequality comparison into an or-assignment");
}

/// Warn about a call.
///
/// \param s The state.
/// \param call The call.
/// \param loc Where the warning goes.
/// \param isHidden Whether what the unused value is of was written in a macro (see warnUnused()).
/// \return whether nothing more is to be said of it.
static bool warnCall(Sema *s, const Expr *call, SMLoc loc, bool isHidden) {
  if (QualType_kind(call->type) == TY_VOID)
    return true;
  if (hasResultToUse(call)) {
    Sema_warnWhenRun(
        s,
        NULL,
        loc,
        WARN_UNUSED_RESULT,
        "ignoring return value of function declared with 'warn_unused_result' attribute");
    return true;
  }
  // As in Clang, a cast of a call of what has no declaration is reported from a macro too.
  const Decl *decl = Expr_calleeDecl(call);
  if (!decl)
    return false;
  if (!isHidden && (decl->isPure || decl->isConst)) {
    Sema_warnWhenRun(
        s,
        NULL,
        loc,
        WARN_UNUSED_VALUE,
        "ignoring return value of function declared with %s attribute",
        decl->isPure ? "pure" : "const");
  }
  return isHidden || decl->isPure || decl->isConst;
}

/// \param s The state.
/// \param cast A cast.
/// \return whether its type name is `void *` as such: `(void *)x` may have been meant as `(void)x`.
static bool isCastToVoidPointer(Sema *s, const Expr *cast) {
  return QualType_equals(
      cast->u.cast.writtenType, TypeTable_pointer(s->types, TypeTable_builtin(s->types, TY_VOID)));
}

/// Clang's DiagnoseUnusedExprResult().
///
/// \param s The state.
/// \param whole The expression, its value converted (see Sema_unusedValue()).
/// \param text What is said of an expression that is none of the special ones.
static void warnUnused(Sema *s, const Expr *whole, const char *text) {
  if ((s->context.kind == EVAL_UNEVALUATED && !Sema_mayRun(s)) ||
      Expr_hasFlag(whole, EXPR_FLAG_UNUSED_QUIET))
    return;
  const Expr *e = unusedPart(whole);
  // Clang points at the `]` of a subscript.
  SMLoc loc = e->kind == EXPR_SUBSCRIPT ? e->u.subscript.rbracketLoc : e->loc;
  const Expr *outer = whole;
  while (outer->kind == EXPR_IMPLICIT_CAST)
    outer = outer->u.cast.operand;
  if (outer->kind == EXPR_PAREN && isUnreferencedParameter(s, loc))
    return;
  if (whole->kind == EXPR_BINARY && ExprOp_isComparison(whole->u.binary.op) &&
      !Sema_isInMacroBody(s, whole->loc)) {
    warnComparison(s, whole);
    return;
  }
  // What is written in a macro is not the user's, unless it is a result that must be used.
  SMLoc wholeLoc = Sema_exprLoc(Sema_ignoreParenImpCasts(whole));
  bool isHidden = Sema_isInMacroBody(s, wholeLoc) || Sema_isInSystemMacro(s, wholeLoc);
  // A cast that changes nothing is about the call in it.
  const Expr *call = e;
  if (e->kind == EXPR_CAST && e->u.cast.castKind == CAST_NOOP) {
    call = e->u.cast.operand;
    while (call->kind == EXPR_IMPLICIT_CAST)
      call = call->u.cast.operand;
  }
  if (call->kind == EXPR_CALL ? warnCall(s, call, loc, isHidden) : isHidden)
    return;
  if (e->kind == EXPR_CAST && isCastToVoidPointer(s, e)) {
    Sema_warnWhenRun(
        s,
        NULL,
        loc,
        WARN_UNUSED_VALUE,
        "expression result unused; should this cast be to 'void'?");
    return;
  }
  // A `volatile` lvalue left as it is, of type `void`, as `*p`, or of an incomplete enumeration.
  if (e->category == VALUE_LVALUE && (QualType_quals(e->type) & QUAL_VOLATILE)) {
    Sema_warnWhenRun(
        s,
        NULL,
        loc,
        WARN_UNUSED_VOLATILE_LVALUE,
        "expression result unused; assign into a variable to force a volatile load");
    return;
  }
  Sema_warnWhenRun(s, whole, loc, WARN_UNUSED_VALUE, "%s", text);
}

void Sema_warnUnusedLeft(Sema *s, const Expr *lhs, bool isCorrected) {
  EvalContext around = s->context;
  // As if it were not evaluated: what is built again has the corrected name, and is warned of.
  if (isCorrected)
    s->context.kind = EVAL_UNEVALUATED;
  warnUnused(s, lhs, "left operand of comma operator has no effect");
  s->context = around;
}

void Sema_warnUnusedStmt(Sema *s, const Expr *e) {
  warnUnused(s, e, "expression result unused");
}
