/// \file SemaStmt.c
/// The statements of a function body: what sema makes of the expressions in them, and the jumps.

#include "SemaStmt.h"

#include "SemaExpr.h"
#include "SemaExprInternal.h"

#include <assert.h>

/// Convert the value of an expression that nothing uses, as Clang's IgnoredValueConversions() does
/// in C: a function designator decays, an lvalue is read (one of an incomplete enumeration type
/// becomes `void`), its type must be complete; any other value stays as it is.
///
/// \param s The state.
/// \param e The expression.
/// \return its value, or NULL after an error that leaves none (a builtin function not called).
static Expr *unusedValue(Sema *s, Expr *e) {
  if (Expr_isUnchecked(e))
    return e;
  TypeKind kind = QualType_kind(e->type);
  if (e->category != VALUE_LVALUE && kind != TY_FUNCTION && !Sema_overloadPlaceholder(e))
    return e;
  if (kind == TY_ENUM && !QualType_isComplete(e->type))
    return Sema_implicitCast(s, e, Sema_builtinType(s, TY_VOID), CAST_TO_VOID);
  Expr *value = Sema_defaultConversion(s, e);
  if (value && QualType_kind(value->type) != TY_VOID && !QualType_isComplete(value->type)) {
    Sema_errorIncomplete(
        s,
        Sema_exprLoc(value),
        value->type,
        "incomplete type %T where a complete type is required",
        value->type);
  }
  return value;
}

Expr *Sema_finishFullExpr(Sema *s, UndeclaredMark open, Expr *e, SMLoc ctx) {
  Sema_closeUndeclared(s, open, NULL);
  if (e)
    e = unusedValue(s, e);
  if (!e)
    return NULL;
  Sema_checkCompletedExpr(s, e, ctx);
  if (!Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    Sema_checkIntOverflow(s, e);
  return e;
}

bool Sema_actOnCondition(Sema *s, SMLoc kwLoc, UndeclaredMark open, Expr **e) {
  bool ok = true;
  if (!Expr_isUnchecked(*e)) {
    Expr *value = Sema_defaultConversion(s, *e);
    if (value && !Sema_isScalarType(value->type)) {
      Sema_error(
          s, kwLoc, "statement requires expression of scalar type (%T invalid)", value->type);
      value = NULL;
    } else if (value) {
      Sema_warnCondition(s, *e);
      if (QualType_kind(value->type) == TY_POINTER)
        Sema_warnAlwaysNonNull(s, value, -1, kwLoc);
    }
    ok = value != NULL;
    *e = ok ? value : Sema_recoveryOver(s, e, 1);
  }
  *e = Sema_finishFullExpr(s, open, *e, kwLoc);
  assert(*e && "a value, or a recovery expression");
  return ok;
}

/// Check the value of a `return` in a function that returns `void`, and convert it to `void`.
///
/// \param s The state.
/// \param loc The `return`.
/// \param value The value.
/// \return its conversion.
static Expr *valueForVoid(Sema *s, SMLoc loc, Expr *value) {
  // Nothing is known of a value whose type depends on an error.
  if (Expr_isUnchecked(value))
    return value;
  const char *name = Decl_name(s->function->fn);
  if (QualType_kind(value->type) == TY_VOID) {
    Sema_warning(
        s,
        loc,
        WARN_RETURN_VOID_EXPRESSION,
        "void function '%s' should not return void expression",
        name);
    return value;
  }
  Expr *unused = unusedValue(s, value);
  Sema_warning(s, loc, WARN_RETURN_MISMATCH, "void function '%s' should not return a value", name);
  if (!unused)
    return Sema_recoveryOver(s, &value, 1);
  return Sema_implicitCast(s, unused, Sema_builtinType(s, TY_VOID), CAST_TO_VOID);
}

Stmt *Sema_actOnReturn(Sema *s, SMRange range, UndeclaredMark open, Expr *value) {
  assert(s->function && "a return is in a function");
  const FunctionState *f = s->function;
  QualType result = f->resultType;
  bool known = result.type && !Sema_typeHasError(result);
  bool returnsVoid = known && QualType_kind(result) == TY_VOID;
  if (!value) {
    // An invalid function may return anything.
    if (known && !returnsVoid && !f->fn->invalid) {
      Sema_warning(
          s,
          range.start,
          WARN_RETURN_MISMATCH,
          "non-void function '%s' should return a value",
          Decl_name(f->fn));
    }
  } else if (returnsVoid) {
    value = valueForVoid(s, range.start, value);
  } else if (known) {
    AssignSite site = {ASSIGN_RETURNING, value->range.start, NULL, NULL};
    Expr *converted = Sema_checkAssignment(s, result, value, &site);
    value = converted ? converted : Sema_recoveryOver(s, &value, 1);
  }
  Stmt *ret = Stmt_create(s->cur, STMT_RETURN, range);
  ret->u.ret.value = Sema_finishFullExpr(s, open, value, range.start);
  Stmt_noteErrors(ret);
  return ret;
}

Stmt *Sema_actOnJump(Sema *s, StmtKind kind, SMRange range, Stmt *target) {
  assert((kind == STMT_BREAK || kind == STMT_CONTINUE) && "a jump out of a statement around it");
  if (!target) {
    SourceMgr_reportError(
        s->sm,
        range.start,
        kind == STMT_BREAK ? "'break' statement not in loop or switch statement"
                           : "'continue' statement not in loop statement");
    return NULL;
  }
  Stmt *jump = Stmt_create(s->cur, kind, range);
  jump->u.jump.target = target;
  return jump;
}
