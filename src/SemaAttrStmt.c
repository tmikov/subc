/// \file SemaAttrStmt.c
/// The attributes of statements, as Clang 18's ProcessStmtAttribute() takes them.

#include "SemaAttrInternal.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"

/// \param stmt A statement.
/// \return what it is for its attributes (ATTR_ON_* bits).
static unsigned stmtOn(const Stmt *stmt) {
  switch (stmt->kind) {
  case STMT_NULL:
    return ATTR_ON_STMT | ATTR_ON_NULL_STMT;
  case STMT_CASE:
  case STMT_DEFAULT:
    return ATTR_ON_STMT | ATTR_ON_CASE_STMT;
  case STMT_RETURN:
    return ATTR_ON_STMT | ATTR_ON_RETURN_STMT;
  case STMT_FOR:
  case STMT_WHILE:
  case STMT_DO:
    return ATTR_ON_STMT | ATTR_ON_LOOP_STMT;
  default:
    return ATTR_ON_STMT;
  }
}

/// Check an attribute of a statement before what is particular to it, in the order of Clang's
/// checkCommonAttributeFeatures().
///
/// \param s The state.
/// \param a The attribute.
/// \param on What the statement is.
/// \return whether the attribute stays.
static bool checkStmtAttr(Sema *s, const Attr *a, unsigned on) {
  if (!Sema_isKnownAttr(s, a) || a->info->action == ATTR_IGNORE ||
      (a->info->flags & ATTR_FLAG_SILENT))
    return Sema_checkAttr(s, a, on);
  // The parser has reported it.
  if (a->info->action == ATTR_REJECT && a->kind == ATTR_OTHER)
    return false;
  const AttrSubjects *subjects = Attr_subjects(a->info);
  // Clang looks at the arguments first where the attribute has no subjects.
  if (!subjects->text && !Sema_checkAttrArgCount(s, a))
    return false;
  const char *name = a->name->name->str.data;
  if (!(subjects->on & ATTR_ON_STATEMENTS)) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute cannot be applied to a statement", name);
    return false;
  }
  if (!(subjects->on & on)) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute only applies to %s", name, subjects->text);
    return false;
  }
  return Sema_checkAttrArgCount(s, a);
}

/// Check the argument of `opencl_unroll_hint`.
///
/// \param s The state.
/// \param a The attribute.
/// \return whether the attribute stays.
static bool checkUnrollHint(Sema *s, const Attr *a) {
  if (!a->argCount)
    return true;
  const char *name = a->name->name->str.data;
  Expr *e = Attr_firstArg(a)->expr;
  ConstValue v;
  if (Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR))
    return false;
  if (!QualType_isIntegerType(e->type) || !Sema_foldConstant(s, e, &v)) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute requires an integer constant", name);
    return false;
  }
  // Clang reads the value as an `int`.
  if ((int32_t)(uint32_t)ConstValue_int(&v).lo <= 0) {
    SourceMgr_reportError(
        s->sm,
        a->loc,
        "'%s' attribute requires a positive integral compile time constant expression",
        name);
    return false;
  }
  return true;
}

/// Take an attribute of a statement.
///
/// \param s The state.
/// \param a The attribute.
/// \param stmt The attributes with it, of kind STMT_ATTRIBUTED.
/// \param body The statement.
/// \param target The innermost `switch` around it, or NULL.
/// \return whether the attribute stays on it.
static bool
takeStmtAttr(Sema *s, const Attr *a, const Stmt *stmt, const Stmt *body, const Stmt *target) {
  if (!checkStmtAttr(s, a, stmtOn(body)))
    return false;
  const char *name = a->name->name->str.data;
  switch (a->kind) {
  case ATTR_FALLTHROUGH:
    if (body->kind == STMT_NULL && target) {
      s->function->hasFallthrough = true;
      return true;
    }
    if (body->kind == STMT_NULL) {
      SourceMgr_reportError(s->sm, a->loc, "fallthrough annotation is outside switch statement");
      return false;
    }
    SourceMgr_reportError(
        s->sm, a->loc, "'%s' attribute is only allowed on empty statements", name);
    SourceMgr_reportNote(s->sm, stmt->range.end, "did you forget ';'?");
    return false;
  case ATTR_INLINE_HINT:
    SourceMgr_reportWarning(
        s->sm,
        body->range.start,
        WARN_IGNORED_ATTRIBUTE,
        "attribute is ignored on this statement as it only applies to functions; use "
        "'[[clang::%s]]' on statements",
        a->info->name);
    return false;
  case ATTR_NOMERGE:
    if (s->function->callCount != stmt->u.attributed.callsBefore)
      return true;
    SourceMgr_reportWarning(
        s->sm,
        body->range.start,
        WARN_IGNORED_ATTRIBUTE,
        "'%s' attribute is ignored because there exists no call expression inside the statement",
        name);
    return false;
  case ATTR_UNROLL_HINT:
    return checkUnrollHint(s, a);
  case ATTR_MUSTTAIL:
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute is not supported yet", name);
    return false;
  default:
    return true;
  }
}

Stmt *Sema_actOnAttributed(Sema *s, Stmt *stmt, Stmt *body, const Stmt *target) {
  AttrList kept;
  AttrList_init(&kept);
  for (Attr *a = stmt->u.attributed.attrs, *next; a; a = next) {
    next = a->next;
    if (takeStmtAttr(s, a, stmt, body, target))
      AttrList_append(&kept, a);
  }
  if (!kept.first)
    return body;
  stmt->u.attributed.attrs = kept.first;
  stmt->u.attributed.body = body;
  stmt->range.end = body->range.end;
  stmt->hasError = body->hasError;
  return stmt;
}
