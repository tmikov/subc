/// \file SemaRedeclFunction.c
/// The functions that redeclare another (Clang's MergeFunctionDecl(), for C):
/// prototypes, library functions, overload sets (its CheckOverload()), with Clang 18's diagnostics.
/// What they share with the other redeclarations is SemaRedecl.c's.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaFunction.h"
#include "SemaRedeclInternal.h"
#include "xmalloc.h"

#include <stdlib.h>

/// \param fn A function declaration.
/// \return whether its type has a prototype, written or taken from an earlier declaration.
static bool typeHasPrototype(const Decl *fn) {
  return FunctionType_isPrototyped(fn->type);
}

/// \param s The state.
/// \param oldType The type of a prototype.
/// \param old The declaration it is of, or NULL.
/// \param i The index of a parameter.
/// \return the type of the parameter as declared, with its qualifiers.
static QualType declaredParamType(QualType oldType, const Decl *old, size_t i) {
  if (old && i < old->u.function.paramCount)
    return old->u.function.params[i]->type;
  return FunctionType_paramAsWritten(oldType, i);
}

bool Sema_mergeListedParams(
    Sema *s,
    const Decl *d,
    const Decl *old,
    QualType oldType,
    QualType *type) {
  size_t count = d->u.function.paramCount;
  if (!Decl_hasIdentifierList(d) || (old && Decl_hasIdentifierList(old)) ||
      !FunctionType_isPrototyped(oldType) || FunctionType_paramCount(oldType) != count ||
      !QualType_compatible(FunctionType_return(oldType), FunctionType_return(d->type)))
    return false;
  for (size_t i = 0; i < count; ++i) {
    QualType declared = declaredParamType(oldType, old, i);
    if (!QualType_compatible(declared, FunctionType_param(d->type, i)) &&
        !QualType_compatibleButQualifiers(declared, d->u.function.params[i]->type))
      return false;
  }
  QualType *params = xmallocArray(count, sizeof(QualType));
  for (size_t i = 0; i < count; ++i) {
    const Decl *p = d->u.function.params[i];
    params[i] = p->type;
    QualType declared = declaredParamType(oldType, old, i);
    QualType promoted = FunctionType_paramAsWritten(d->type, i);
    if (QualType_compatible(declared, promoted))
      continue;
    Sema_warning(
        s,
        p->nameRange.start,
        WARN_KNR_PROMOTED_PARAMETER,
        "promoted type %T of K&R function parameter is not compatible with the parameter type %T "
        "declared in a previous prototype",
        promoted,
        declared);
    // The parameters of a function declared by a typedef of its type are at its name; those a
    // declaration has from an earlier one are nowhere.
    SMLoc loc = NULL;
    if (old && i < old->u.function.paramCount)
      loc = old->u.function.params[i]->nameRange.start;
    else if (old && old->u.function.hasPrototype)
      loc = old->nameRange.start;
    if (loc)
      SourceMgr_reportNote(s->sm, loc, "previous declaration is here");
  }
  QualType ret = TypeTable_composite(
      s->types, FunctionType_returnAsWritten(d->type), FunctionType_returnAsWritten(oldType));
  QualType merged =
      TypeTable_function(s->types, ret, params, count, FunctionType_isVariadic(oldType), true);
  *type = TypeTable_withNoReturn(
      s->types, merged, Type_isNoReturn(d->type.type) || Type_isNoReturn(oldType.type));
  free(params);
  return true;
}

/// \param s The state.
/// \param listed The type of a function definition with an identifier list.
/// \param bare A function type without a prototype.
/// \return whether they are compatible though the types are not: an atomic parameter, which the
///   promotions leave as it is, says nothing against it (see QualType_compatible()).
static bool matchesBareType(Sema *s, QualType listed, QualType bare) {
  if (!QualType_compatible(FunctionType_return(listed), FunctionType_return(bare)))
    return false;
  for (size_t i = 0; i < FunctionType_paramCount(listed); ++i) {
    QualType t = FunctionType_param(listed, i);
    if (!QualType_compatible(TypeTable_promoteParam(s->types, t), t))
      return false;
  }
  return !FunctionType_isVariadic(listed);
}

/// Warn where one of two declarations of a function has a prototype and the other has none, at the
/// one without (Clang's -Wdeprecated-non-prototype, on by default): it has no meaning, or another
/// one, in C23.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The earlier one.
static void warnNoPrototypeBeside(Sema *s, const Decl *d, const Decl *old) {
  bool newProto = d->u.function.hasPrototype;
  // A declaration sema made where a function was called is not one the user wrote.
  if (newProto == old->u.function.hasPrototype || old->implicit)
    return;
  const Decl *withProto = newProto ? d : old;
  const Decl *withoutProto = newProto ? old : d;
  // An earlier declaration of a builtin has its prototype, written or not: it is not warned of,
  // and is no cause.
  bool builtin = Sema_declaresBuiltin(s, old);
  if (FunctionType_paramCount(withProto->type) == 0 || (builtin && newProto))
    return;
  // As in Clang, only the new declaration is called a definition.
  bool withoutIsDef = withoutProto == d && d->definition == DEF_FULL;
  bool withIsDef = withProto == d && d->definition == DEF_FULL;
  if (FunctionType_paramCount(withoutProto->type) != 0) {
    // Its type has parameters, which a declaration without a prototype cannot have in C23.
    SourceMgr_reportWarning(
        s->sm,
        withoutProto->nameRange.start,
        WARN_DEPRECATED_NON_PROTOTYPE,
        "a function %s without a prototype is deprecated in all versions of C and is not "
        "supported in C23",
        withoutIsDef ? "definition" : "declaration");
  } else {
    // C23 gives `()` the meaning `(void)`, which conflicts with the other declaration.
    SourceMgr_reportWarning(
        s->sm,
        withoutProto->nameRange.start,
        WARN_DEPRECATED_NON_PROTOTYPE,
        "a function %s without a prototype is deprecated in all versions of C and is "
        "treated as a zero-parameter prototype in C23, conflicting with a %s %s",
        withoutIsDef ? "definition" : "declaration",
        withoutProto == old ? "subsequent" : "previous",
        withIsDef ? "definition" : "declaration");
  }
  // A new definition without a prototype is not changed by the earlier prototype: no note.
  if (!withoutIsDef && !builtin)
    SourceMgr_reportNote(s->sm, withProto->nameRange.start, "conflicting prototype is here");
}

void Sema_redeclareFunction(Sema *s, Decl *d, Decl *old, bool merge) {
  // Clang gives up after an invalid declaration, silently: the new one is invalid too.
  if (old->invalid) {
    Sema_keepConflicting(s, d);
    return;
  }
  if (Sema_builtinChecksItsType(old)) {
    Sema_errorBuiltinRedeclared(s, d, old);
    Sema_keepConflicting(s, d);
    return;
  }
  if ((d->storage & SC_STATIC) && old->linkage == LINKAGE_EXTERNAL &&
      !Sema_isGnuInlineDefinition(old)) {
    Sema_errorNamed(s, d, "static declaration of '%s' follows non-static declaration");
    Sema_notePreviousDecl(s, old);
    Sema_keepConflicting(s, d);
    return;
  }
  // The new declaration has the attribute if the earlier one has it, whatever their types, as in
  // Clang.
  if (Type_isNoReturn(old->type.type))
    d->type = TypeTable_withNoReturn(s->types, d->type, true);
  bool compatible = QualType_compatible(old->type, d->type);
  // The earlier declaration's type is preferred.
  QualType type = d->type;
  if (compatible && merge) {
    // As in Clang, one without a prototype takes the whole type of an earlier one that has it: its
    // own `noreturn` is lost.
    if (FunctionType_isPrototyped(old->type) && !FunctionType_isPrototyped(d->type))
      type = TypeTable_withNoReturn(s->types, type, Type_isNoReturn(old->type.type));
    type = TypeTable_composite(s->types, type, old->type);
  }
  // A library function declared with another type replaces the builtin, with Clang's warning.
  if (Sema_isLibraryBuiltin(old) && !compatible &&
      !(compatible = Sema_mergeListedParams(s, d, NULL, old->type, &type))) {
    Sema_warning(
        s,
        d->nameRange.start,
        WARN_INCOMPATIBLE_LIBRARY_REDECLARATION,
        "incompatible redeclaration of library function '%s'",
        Decl_name(d));
    Sema_noteBuiltinType(s, Decl_name(old), old->nameRange.start, old->type);
    Sema_makeVisible(s, d);
    return;
  }
  // An implicit declaration does not have the attribute, and need not.
  if (old->overloadable != d->overloadable && !old->implicit) {
    // Clang's note goes to a declaration that has the attribute written, if any.
    const Decl *noted = old;
    if (old->overloadable) {
      while (noted && (!noted->overloadable || noted->implicitOverloadable))
        noted = noted->prev;
    }
    Sema_errorNamed(
        s,
        d,
        old->overloadable ? "redeclaration of '%s' must have the 'overloadable' attribute"
                          : "redeclaration of '%s' must not have the 'overloadable' attribute");
    if (noted) {
      SourceMgr_reportNote(
          s->sm,
          noted->nameRange.start,
          old->overloadable ? "previous overload of function is here"
                            : "previous unmarked overload of function is here");
    }
    d->overloadable = old->overloadable;
    d->implicitOverloadable = old->overloadable;
  }
  bool newProto = d->u.function.hasPrototype;
  bool oldProto = old->u.function.hasPrototype;
  // A definition without a parameter type list must have as many parameters as an earlier
  // prototype (C11 6.7.6.3p15); the note goes to the declaration that wrote the prototype. That of
  // a builtin does not count, but as in Clang one that a declaration took from it does.
  if (typeHasPrototype(old) && !Decl_hasIdentifierList(old) && !newProto &&
      d->definition == DEF_FULL && !old->implicit &&
      FunctionType_paramCount(old->type) != FunctionType_paramCount(d->type)) {
    Sema_errorNamed(s, d, "conflicting types for '%s'");
    // The location is the prototype's, what the note calls it the earlier declaration's.
    if (oldProto)
      Sema_notePreviousDecl(s, old);
    else
      SourceMgr_reportNote(
          s->sm,
          old->first->nameRange.start,
          old->definition != DEF_NONE ? "previous definition is here"
                                      : "previous declaration is here");
    Sema_keepConflicting(s, d);
    return;
  }
  warnNoPrototypeBeside(s, d, old);
  if (!compatible && !FunctionType_isPrototyped(old->type) && Decl_hasIdentifierList(d)) {
    compatible = matchesBareType(s, d->type, old->type);
  } else if (!compatible && !FunctionType_isPrototyped(d->type) && Decl_isUnprototyped(old)) {
    compatible = matchesBareType(s, old->type, d->type);
    if (compatible && merge)
      type = old->type;
  }
  if (!compatible && !Sema_mergeListedParams(s, d, old, old->type, &type)) {
    Sema_errorNamed(s, d, "conflicting types for '%s'");
    Sema_notePreviousDecl(s, old);
    Sema_keepConflicting(s, d);
    return;
  }
  if (!merge) {
    type = d->type;
  } else if (
      !newProto && old->u.function.prototypeOrigin != PROTOTYPE_NONE &&
      QualType_compatible(type, old->type)) {
    // A definition with an identifier list keeps the prototype declared before it, and `()` after
    // such a definition has none (C11 6.2.7p3): Clang has both the other way round. Where the
    // definition differs from the prototype in qualifiers, which C11 does not allow, there is no
    // composite type, and what the definition says counts alone, as in Clang.
    d->u.function.prototypeOrigin = old->u.function.prototypeOrigin;
  }
  Sema_redeclareUsed(s, d, old);
  Sema_mergeAttrs(s, d, old);
  Sema_linkRedeclaration(s, d, old, type);
}

/// \param a A parameter type.
/// \param b Another.
/// \return whether they are the same for overloading: the same type without its qualifiers,
///   the alignment of `aligned` typedefs looked through (Clang's sugar).
static bool sameParamType(QualType a, QualType b) {
  return QualType_isSame(QualType_unqualified(a), QualType_unqualified(b));
}

bool Sema_isSameOverload(QualType a, QualType b) {
  if (!FunctionType_isPrototyped(a) || !FunctionType_isPrototyped(b))
    return true;
  size_t count = FunctionType_paramCount(a);
  if (count != FunctionType_paramCount(b) ||
      FunctionType_isVariadic(a) != FunctionType_isVariadic(b))
    return false;
  for (size_t i = 0; i < count; ++i) {
    if (!sameParamType(FunctionType_param(a, i), FunctionType_param(b, i)))
      return false;
  }
  return true;
}

void Sema_declareOverload(Sema *s, Decl *d, Decl *head, bool merge) {
  const Decl *unmarked = NULL;
  // As Clang's lookup: the latest declaration of each entity, and those of an entity whose first
  // declaration is invalid only when that is all there is (see previousDecl()).
  bool onlyInvalid = head->first->invalid;
  bool closed = head == d->ident->linked && !merge;
  for (Decl *p = closed ? NULL : head; p; p = Scope_shadowedInScope(p)) {
    if (p->kind != DECL_FUNCTION || p->replaced || p->first->invalid != onlyInvalid)
      continue;
    if (Sema_isSameOverload(p->type, d->type)) {
      Sema_redeclareFunction(s, d, p, merge);
      return;
    }
    if (!p->overloadable && !unmarked)
      unmarked = p;
  }
  // As Clang, which then looks at the one of a closed block, and no more at those of the set.
  Decl *linked = d->ident->linked;
  if (linked) {
    // An object, on purpose: Clang 18 says nothing of it, only because it takes the object for a
    // function there without a look at what it is.
    if (linked->kind != DECL_FUNCTION) {
      Sema_errorOtherKind(s, d, linked);
      Sema_keepConflicting(s, d);
      return;
    }
    if ((!linked->overloadable && !d->overloadable) || Sema_isSameOverload(linked->type, d->type)) {
      Sema_redeclareFunction(s, d, linked, false);
      return;
    }
    unmarked = linked->overloadable ? NULL : linked;
  }
  if (!d->overloadable && unmarked) {
    SourceMgr_reportError(
        s->sm,
        d->nameRange.start,
        "at most one overload for a given name may lack the 'overloadable' attribute");
    SourceMgr_reportNote(
        s->sm, unmarked->nameRange.start, "previous unmarked overload of function is here");
    d->overloadable = d->implicitOverloadable = true;
  }
  Sema_makeVisible(s, d);
}
