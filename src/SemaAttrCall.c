/// \file SemaAttrCall.c
/// The attributes that say which arguments a call must have: `nonnull` and `sentinel`, as Clang
/// 18's handleNonNullAttr(), handleNonNullAttrParameter() and handleSentinelAttr() take them, and
/// what a later declaration has of them and of `returns_nonnull` from the earlier ones (its
/// mergeDeclAttribute() and mergeParamDeclAttributes()). SemaCallWarn.c asks for them.

#include "SemaAttrInternal.h"
#include "SemaExprInternal.h"

#include "xmalloc.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/// Evaluate an argument of `nonnull` or `sentinel`, which must be an integer constant expression.
///
/// \param s The state.
/// \param a The attribute.
/// \param i The index of the argument.
/// \param out Receives its value.
/// \return whether there is one; if not, the attribute goes: with an error, but for an expression
///   that the parser has reported, and for one that may have a value that is not known.
static bool argValue(Sema *s, const Attr *a, size_t i, ConstValue *out) {
  const Expr *e = a->args[i].expr;
  if (!e)
    return false;
  // Whatever is around an error, the whole is no constant for Clang.
  bool hasError = Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR);
  if (!hasError && Sema_isIntegerConstantExpr(s, e, out))
    return true;
  if (hasError || !Sema_hasUnknownValue(s, e, FOLD_STRICT))
    SourceMgr_reportError(
        s->sm,
        a->loc,
        "'%s' attribute requires parameter %zu to be an integer constant",
        a->name->name->str.data,
        i + 1);
  return false;
}

bool Sema_isNonNullType(QualType type) {
  if (QualType_kind(type) == TY_UNION && RecordType_isTransparentUnion(type)) {
    for (size_t i = 0; i < RecordType_memberCount(type); ++i) {
      TypeKind k = QualType_kind(RecordType_member(type, i)->type);
      if (k == TY_POINTER || k == TY_BLOCK_POINTER)
        return true;
    }
  }
  return QualType_kind(type) == TY_POINTER || QualType_kind(type) == TY_BLOCK_POINTER;
}

/// `'nonnull' attribute only applies to pointer arguments`.
///
/// \param s The state.
/// \param a The attribute.
static void warnNoPointer(Sema *s, const Attr *a) {
  Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to pointer arguments");
}

/// \param fn A function type with a prototype, or {NULL, 0}.
/// \return whether one of the arguments it takes may be a pointer.
static bool takesPointers(QualType fn) {
  if (!fn.type)
    return false;
  if (FunctionType_isVariadic(fn))
    return true;
  for (size_t i = 0; i < FunctionType_paramCount(fn); ++i) {
    if (Sema_isNonNullType(FunctionType_param(fn, i)))
      return true;
  }
  return false;
}

/// Put an attribute `nonnull` after the others of its declaration.
///
/// \param s The state.
/// \param a The attribute.
/// \param params The indexes of the arguments.
/// \param count Their number; 0 for all.
/// \param out What the attributes give.
static void
addNonNull(Sema *s, const Attr *a, const unsigned *params, size_t count, DeclAttrs *out) {
  NonNullAttr *made =
      BumpAlloc_alloc(s->alloc, sizeof(NonNullAttr) + count * sizeof(made->params[0]));
  made->before = out->nonNull;
  made->loc = a->loc;
  made->count = count;
  if (count)
    memcpy(made->params, params, count * sizeof(made->params[0]));
  out->nonNull = made;
}

/// `nonnull` on a function, or with arguments on a parameter that is a function (see
/// Sema_actOnCallAttr()).
///
/// \param s The state.
/// \param a The attribute.
/// \param fn The type of the function.
/// \param out What the attributes give.
/// \return whether it stays.
static bool actOnFunctionNonNull(Sema *s, const Attr *a, QualType fn, DeclAttrs *out) {
  if (!FunctionType_isPrototyped(fn) && !FunctionType_paramCount(fn))
    fn = (QualType){NULL, 0};
  size_t paramCount = fn.type ? FunctionType_paramCount(fn) : 0;
  bool isVariadic = fn.type && FunctionType_isVariadic(fn);
  unsigned *params = a->argCount ? xmallocArray(a->argCount, sizeof(unsigned)) : NULL;
  size_t count = 0;
  bool isValid = true;
  for (size_t i = 0; isValid && i < a->argCount; ++i) {
    ConstValue v;
    if (!argValue(s, a, i, &v)) {
      isValid = false;
      break;
    }
    // As in Clang a value that is negative or too large for `unsigned` is the largest one.
    Int128 value = ConstValue_int(&v);
    unsigned number = value.hi || value.lo > UINT_MAX ? UINT_MAX : (unsigned)value.lo;
    if (!number || (!isVariadic && number > paramCount)) {
      SourceMgr_reportError(
          s->sm,
          a->loc,
          "'%s' attribute parameter %zu is out of bounds",
          a->name->name->str.data,
          i + 1);
      isValid = false;
    } else if (number <= paramCount && !Sema_isNonNullType(FunctionType_param(fn, number - 1))) {
      warnNoPointer(s, a);
    } else {
      params[count++] = number - 1;
    }
  }
  if (isValid) {
    // Not one that a macro makes: it may be on any function.
    if (!count && !Sema_isInMacro(s, a->loc) && !takesPointers(fn))
      Sema_warnIgnoredAttr(s, a, "'%s' attribute applied to function with no pointer arguments");
    addNonNull(s, a, params, count, out);
  }
  free(params);
  return isValid;
}

/// `nonnull` (see Sema_actOnCallAttr()).
///
/// \param s The state.
/// \param owner The declaration, a function or a parameter.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether it stays.
static bool actOnNonNull(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  QualType type = *owner->type;
  QualType fn = Sema_functionTypeOf(type);
  if (owner->kind == DECL_FUNCTION || (a->argCount && fn.type))
    return actOnFunctionNonNull(s, a, fn, out);
  if (a->argCount) {
    Sema_warnIgnoredAttr(s, a, "'%s' attribute when used on parameters takes no arguments");
    return false;
  }
  // The type is the one written: an array and a function are pointers as parameters.
  TypeKind k = QualType_kind(type);
  if (k != TY_ARRAY && k != TY_FUNCTION && !Sema_isNonNullType(type)) {
    warnNoPointer(s, a);
    return false;
  }
  addNonNull(s, a, NULL, 0, out);
  return true;
}

/// `sentinel` (see Sema_actOnCallAttr()).
///
/// \param s The state.
/// \param owner The declaration.
/// \param a The attribute.
/// \param out What the attributes give.
/// \return whether it stays.
static bool actOnSentinel(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  SentinelAttr made = {0, false};
  for (size_t i = 0; i < a->argCount; ++i) {
    ConstValue v;
    if (!argValue(s, a, i, &v))
      return false;
    Int128 value = ConstValue_int(&v);
    bool isNegative = TypeTable_isSignedInteger(s->types, v.type) && Int128_isNegative(value);
    // As in Clang the lower 32 bits of a value that is not negative count.
    unsigned number = (unsigned)value.lo;
    if (i == 0 && isNegative) {
      SourceMgr_reportError(s->sm, a->loc, "'sentinel' parameter 1 less than zero");
      return false;
    }
    if (i == 1 && (isNegative || number > 1)) {
      SourceMgr_reportError(s->sm, a->loc, "'sentinel' parameter 2 not 0 or 1");
      return false;
    }
    if (i == 0)
      made.after = number;
    else
      made.mayBeParam = number;
  }
  QualType fn = Sema_functionTypeOf(*owner->type);
  bool isFunction = owner->kind == DECL_FUNCTION;
  if (!fn.type || (!isFunction && owner->kind != DECL_VAR && owner->kind != DECL_PARAM)) {
    Sema_warnIgnoredAttr(s, a, "'%s' attribute only applies to functions, methods and blocks");
    return false;
  }
  if (isFunction && !FunctionType_isPrototyped(fn) && !FunctionType_paramCount(fn)) {
    Sema_warnIgnoredAttr(s, a, "'%s' attribute requires named arguments");
    return false;
  }
  if (!FunctionType_isVariadic(fn)) {
    Sema_warnIgnoredAttr(
        s,
        a,
        QualType_kind(*owner->type) == TY_BLOCK_POINTER
            ? "'%s' attribute only supported for variadic blocks"
            : "'%s' attribute only supported for variadic functions");
    return false;
  }
  if (!out->sentinel) {
    SentinelAttr *kept = BumpAlloc_alloc(s->alloc, sizeof(*kept));
    *kept = made;
    out->sentinel = kept;
  }
  return true;
}

bool Sema_actOnCallAttr(Sema *s, const AttrOwner *owner, const Attr *a, DeclAttrs *out) {
  return a->kind == ATTR_NONNULL ? actOnNonNull(s, owner, a, out) : actOnSentinel(s, owner, a, out);
}

const Attr *Sema_withoutArgExprs(Sema *s, const Attr *a) {
  if ((a->kind != ATTR_NONNULL && a->kind != ATTR_SENTINEL) || !a->argCount)
    return a;
  AttrArg *args = BumpAlloc_alloc(s->alloc, a->argCount * sizeof(*args));
  memcpy(args, a->args, a->argCount * sizeof(*args));
  for (size_t i = 0; i < a->argCount; ++i)
    args[i].expr = NULL;
  Attr *made = BumpAlloc_alloc(s->alloc, sizeof(*made));
  *made = *a;
  made->next = NULL;
  made->args = args;
  return made;
}

// ---------------------------------------------------------------------------------------------
// The declarations of one entity

/// \param d A parameter.
/// \return its first `nonnull`; NULL for none.
static SMLoc firstNonNull(const Decl *d) {
  SMLoc loc = NULL;
  for (const NonNullAttr *a = Decl_extra(d)->nonNull; a; a = a->before)
    loc = a->loc;
  return loc;
}

void Sema_takeParamAttrs(Sema *s, Decl *fn) {
  NonNullParams *made = NULL;
  size_t count = fn->u.function.paramCount;
  for (size_t i = 0; i < count; ++i) {
    const Decl *param = fn->u.function.params[i];
    if (!param || !Decl_extra(param)->nonNull)
      continue;
    if (!made) {
      made = BumpAlloc_alloc(s->alloc, sizeof(*made) + count * sizeof(made->locs[0]));
      made->count = count;
      memset(made->locs, 0, count * sizeof(made->locs[0]));
    }
    made->locs[i] = firstNonNull(param);
  }
  if (made)
    Decl_extraForWrite(fn, s->alloc)->nonNullParams = made;
}

/// \param s The state.
/// \param own The parameters of a declaration with `nonnull`.
/// \param old Those of an earlier declaration.
/// \return both, \p own counting for a parameter in both.
static const NonNullParams *
mergeParams(Sema *s, const NonNullParams *own, const NonNullParams *old) {
  if (own->count != old->count)
    return own;
  size_t size = sizeof(*own) + own->count * sizeof(own->locs[0]);
  NonNullParams *made = BumpAlloc_alloc(s->alloc, size);
  memcpy(made, own, size);
  for (size_t i = 0; i < own->count; ++i) {
    if (!made->locs[i])
      made->locs[i] = old->locs[i];
  }
  return made;
}

/// Give the parameters of a declaration without `nonnull` that of the same parameter of an earlier
/// declaration.
///
/// \param s The state.
/// \param decl The declaration.
/// \param old The earlier one.
static void inheritParams(Sema *s, Decl *decl, const Decl *old) {
  const NonNullParams *inherited = Decl_extra(old)->nonNullParams;
  for (size_t i = 0; i < decl->u.function.paramCount && i < old->u.function.paramCount; ++i) {
    Decl *param = decl->u.function.params[i];
    const Decl *before = old->u.function.params[i];
    if (!param || Decl_extra(param)->nonNull)
      continue;
    const NonNullAttr *a = before ? Decl_extra(before)->nonNull : NULL;
    if (a)
      Decl_extraForWrite(param, s->alloc)->nonNull = a;
  }
  // An earlier declaration without parameters of its own has only where the attributes are.
  if (!inherited || old->u.function.paramCount)
    return;
  for (size_t i = 0; i < decl->u.function.paramCount && i < inherited->count; ++i) {
    Decl *param = decl->u.function.params[i];
    if (!param || Decl_extra(param)->nonNull || !inherited->locs[i])
      continue;
    NonNullAttr *a = BumpAlloc_alloc(s->alloc, sizeof(*a));
    *a = (NonNullAttr){NULL, inherited->locs[i], 0};
    Decl_extraForWrite(param, s->alloc)->nonNull = a;
  }
}

void Sema_inheritArgumentAttrs(Sema *s, Decl *decl, const Decl *old) {
  const DeclExtra *o = Decl_extra(old);
  if (!o->nonNull && !o->nonNullParams && !o->sentinel && !o->returnsNonNullLoc)
    return;
  DeclExtra *e = Decl_extraForWrite(decl, s->alloc);
  if (!e->nonNull) {
    e->nonNull = o->nonNull;
  } else {
    // Its own are not shared yet.
    NonNullAttr *first = (NonNullAttr *)e->nonNull;
    while (first->before)
      first = (NonNullAttr *)first->before;
    first->before = o->nonNull;
  }
  if (o->nonNullParams)
    inheritParams(s, decl, old);
  if (!e->nonNullParams)
    e->nonNullParams = o->nonNullParams;
  else if (o->nonNullParams)
    e->nonNullParams = mergeParams(s, e->nonNullParams, o->nonNullParams);
  if (!e->sentinel)
    e->sentinel = o->sentinel;
  if (!e->returnsNonNullLoc)
    e->returnsNonNullLoc = o->returnsNonNullLoc;
}
