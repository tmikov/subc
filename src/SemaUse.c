/// \file SemaUse.c
/// The uses of declarations in expressions. Of objects and functions, as Clang 18 keeps account of
/// them: whether each is used where an expression may be evaluated (its isUsed()), those used that
/// this translation unit must define and does not (its UndefinedButUsed and
/// checkUndefinedButUsed()), and names with internal linkage in inline functions with external
/// linkage (diagnoseUseOfInternalDeclInInlineFunction()). What is deprecated or unavailable is
/// reported by SemaAvailability.c.

#include "SemaFunction.h"

#include "SemaAvailability.h"
#include "SemaExprInternal.h"
#include "SemaTagInternal.h"

/// Record an entity, once, among those used without a definition that this translation unit must
/// have.
///
/// \param s The state.
/// \param first The first declaration of the entity.
/// \param loc Where it is used; NULL if that was before it needed the definition.
static void needDefinition(Sema *s, Decl *first, SMLoc loc) {
  DeclDefs *defs = Decl_defs(first);
  if (defs->needed)
    return;
  defs->needed = true;
  // Few are: a function is mostly defined, or external.
  if (loc)
    Decl_extraForWrite(first, s->alloc)->usedLoc = loc;
  GrowableBuffer_append(&s->undefinedUses_, &first, sizeof(first));
}

/// \param d An object or a function.
/// \return whether another use of it changes nothing: it is used, and not only by what comes before
///   the `static` declaration of a function that was a GNU89 inline one with external linkage. A
///   use after that one needs a definition of the internal function, as in GCC.
static bool isUseKnown(const Decl *d) {
  const Decl *first = d->first;
  return first->used &&
      (first->linkage == LINKAGE_INTERNAL || Decl_entityLinkage(first) != LINKAGE_INTERNAL);
}

void Sema_markUsed(Sema *s, Decl *d, SMLoc loc) {
  if (isUseKnown(d))
    return;
  Decl *first = d->first;
  first->used = true;
  // An object of the file scope without a definition is external, or is completed at the end.
  if (d->kind != DECL_FUNCTION)
    return;
  if (Decl_entityDefinition(first))
    return;
  if (d->linkage == LINKAGE_INTERNAL || (Decl_defs(first)->anyInline && !d->gnuInline))
    needDefinition(s, first, loc);
}

/// \param s The state.
/// \param d An object or a function.
/// \return whether it has internal linkage and the parser is in the body of an inline function with
///   external linkage, but, as in Clang, not in that of a structure or union there.
static bool isInternalInInline(const Sema *s, const Decl *d) {
  if (!s->function || !s->function->isExternalInline || d->linkage != LINKAGE_INTERNAL)
    return false;
  const TagFrame *frames = (const TagFrame *)(const void *)s->tags_.frames_.data;
  for (size_t i = 0; i < s->tags_.frames_.used / sizeof(TagFrame); ++i) {
    if (QualType_kind(frames[i].type) != TY_ENUM)
      return false;
  }
  return true;
}

/// The use of a name with internal linkage in an inline function with external linkage (C11
/// 6.7.4p3), and of no other: Clang's extension warning, only with `-pedantic` in the main file and
/// for a function that is `inline` or `const` itself.
///
/// \param s The state.
/// \param d The object or function.
/// \param loc Where it is named.
static void warnInternalInInline(Sema *s, const Decl *d, SMLoc loc) {
  if (!isInternalInInline(s, d))
    return;
  bool isFunction = d->kind == DECL_FUNCTION;
  bool quiet = !SourceMgr_getIncludeLoc(s->sm, loc) ||
      (isFunction && (Decl_defs(d)->anyInline || d->isConst));
  SourceMgr_reportWarning(
      s->sm,
      loc,
      quiet ? WARN_INTERNAL_IN_INLINE_QUIET : WARN_INTERNAL_IN_INLINE,
      "static %s '%s' is used in an inline function with external linkage",
      isFunction ? "function" : "variable",
      Decl_name(d));
  Sema_noteUseStatic(s);
  SourceMgr_reportNote(s->sm, d->first->nameRange.start, "'%s' declared here", Decl_name(d));
}

void Sema_useDecl(Sema *s, Decl *d, SMLoc loc) {
  Sema_checkAvailability(s, d, loc);
  Sema_useChosen(s, d, loc);
}

void Sema_useChosen(Sema *s, Decl *d, SMLoc loc) {
  bool isKnown = true;
  if (d->kind == DECL_VAR || d->kind == DECL_FUNCTION) {
    warnInternalInInline(s, d, loc);
    if (Sema_isUse(s))
      Sema_markUsed(s, d, loc);
    isKnown = isUseKnown(d) && !isInternalInInline(s, d);
  }
  if (s->context.again != EVAL_AGAIN_NEVER && (!isKnown || Sema_isUseReported(s, d)))
    Sema_pushUse(s, d, loc);
}

void Sema_useCorrected(Sema *s, Decl *d, SMLoc loc) {
  if (s->usesWait_)
    Sema_checkAvailability(s, d, loc);
  Sema_useChosen(s, d, loc);
}

void Sema_useAgain(Sema *s, Decl *d, SMLoc loc, bool evaluated) {
  Sema_checkAvailability(s, d, loc);
  if (d->kind != DECL_VAR && d->kind != DECL_FUNCTION)
    return;
  warnInternalInInline(s, d, loc);
  if (evaluated)
    Sema_markUsed(s, d, loc);
}

void Sema_redeclareUsed(Sema *s, const Decl *d, const Decl *old) {
  DeclDefs *defs = Decl_defs(old);
  if (!d->isInline)
    return;
  if (d->gnuInline) {
    if (defs->anyInline && !old->gnuInline)
      defs->needed = false;
  } else if (!defs->anyInline && old->first->used && !defs->last && d->definition != DEF_FULL) {
    needDefinition(s, old->first, NULL);
  }
}

void Sema_reportUndefined(Sema *s) {
  if (SourceMgr_hasErrors(s->sm))
    return;
  Decl *const *uses = (Decl *const *)(const void *)s->undefinedUses_.data;
  size_t count = s->undefinedUses_.used / sizeof(Decl *);
  for (size_t i = 0; i < count; ++i) {
    const Decl *first = uses[i];
    const DeclDefs *defs = Decl_defs(first);
    bool internal = Decl_entityLinkage(first) == LINKAGE_INTERNAL;
    if (!defs->needed || first->invalid || Decl_entityDefinition(first) ||
        Sema_isBuiltinFunction(s, first))
      continue;
    if (!internal && !defs->anyInline)
      continue;
    SMLoc loc = first->nameRange.start;
    if (internal) {
      SourceMgr_reportWarning(
          s->sm,
          loc,
          WARN_UNDEFINED_INTERNAL,
          "function '%s' has internal linkage but is not defined",
          Decl_name(first));
    } else {
      SourceMgr_reportWarning(
          s->sm,
          loc,
          WARN_UNDEFINED_INLINE,
          "inline function '%s' is not defined",
          Decl_name(first));
    }
    if (Decl_extra(first)->usedLoc)
      SourceMgr_reportNote(s->sm, Decl_extra(first)->usedLoc, "used here");
  }
}
