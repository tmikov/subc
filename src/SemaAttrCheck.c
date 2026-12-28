/// \file SemaAttrCheck.c
/// The checks that every attribute goes through before what is particular to it: what it can be on
/// and the number of its arguments, both from the table of attributes, with Clang 18's
/// diagnostics.

#include "SemaAttrInternal.h"

unsigned Sema_attrOn(DeclKind kind, QualType type) {
  unsigned on = 0;
  switch (kind) {
  case DECL_FUNCTION:
    on = ATTR_ON_FUNCTION;
    break;
  case DECL_VAR:
    on = ATTR_ON_VAR;
    break;
  case DECL_PARAM:
    on = ATTR_ON_VAR | ATTR_ON_PARAM;
    break;
  case DECL_FIELD:
    on = ATTR_ON_FIELD;
    break;
  case DECL_TYPEDEF:
    on = ATTR_ON_TYPEDEF;
    break;
  case DECL_TAG:
    return QualType_kind(type) == TY_ENUM ? ATTR_ON_ENUM
        : QualType_kind(type) == TY_UNION ? ATTR_ON_RECORD
                                          : ATTR_ON_RECORD | ATTR_ON_STRUCT;
  default:
    return 0;
  }
  bool isBlock = QualType_kind(type) == TY_BLOCK_POINTER;
  if (QualType_kind(type) == TY_POINTER)
    type = PointerType_pointee(type);
  else if (isBlock)
    type = BlockPointerType_pointee(type);
  if (QualType_kind(type) != TY_FUNCTION)
    return on;
  if (!isBlock)
    on |= ATTR_ON_FUNCTION_LIKE;
  return on | (FunctionType_isPrototyped(type) ? ATTR_ON_PROTOTYPED : 0);
}

bool Sema_isKnownAttr(const Sema *s, const Attr *a) {
  return a->info &&
      (a->kind != ATTR_NOCF_CHECK || TypeTable_target(s->types)->arch == TARGET_ARCH_X86_64);
}

bool Sema_checkAttrArgCount(Sema *s, const Attr *a) {
  if (a->info->flags & ATTR_FLAG_SKIP_ARGS && a->argCount)
    return true;
  unsigned min = a->info->minArgs, max = a->info->maxArgs, n = a->argCount;
  if (n >= min && (n <= max || max == ATTR_ARGS_MANY))
    return true;
  const char *name = a->name->name->str.data;
  if (min == max && min == 0) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute takes no arguments", name);
  } else if (min == max && min == 1) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute takes one argument", name);
  } else if (min == max) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute requires exactly %u arguments", name, min);
  } else {
    unsigned limit = n < min ? min : max;
    SourceMgr_reportError(
        s->sm,
        a->loc,
        "'%s' attribute takes %s %u argument%s",
        name,
        n < min ? "at least" : "no more than",
        limit,
        limit == 1 ? "" : "s");
  }
  return false;
}

bool Sema_checkAttr(Sema *s, const Attr *a, unsigned on) {
  const char *name = a->name->name->str.data;
  if (!Sema_isKnownAttr(s, a)) {
    SourceMgr_reportWarning(
        s->sm, a->loc, WARN_UNKNOWN_ATTRIBUTE, "unknown attribute '%s' ignored", name);
    return false;
  }
  if (a->info->flags & ATTR_FLAG_SILENT)
    return false;
  if (a->info->action == ATTR_IGNORE) {
    Sema_warnIgnoredAttr(s, a, "'%s' attribute ignored");
    return false;
  }
  if (Attr_isStatementOnly(a->info)) {
    SourceMgr_reportError(s->sm, a->loc, "'%s' attribute cannot be applied to a declaration", name);
    return false;
  }
  const AttrSubjects *subjects = Attr_subjects(a->info);
  if (subjects->text && !(subjects->on & on)) {
    static const char kText[] = "'%s' attribute only applies to %s";
    if (subjects->isError)
      SourceMgr_reportError(s->sm, a->loc, kText, name, subjects->text);
    else
      SourceMgr_reportWarning(s->sm, a->loc, WARN_IGNORED_ATTRIBUTE, kText, name, subjects->text);
    return false;
  }
  return Sema_checkAttrArgCount(s, a);
}
