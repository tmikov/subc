/// \file Decl.c
/// The declarations of the compiler proper.

#include "Decl.h"

#include "Attr.h"

#include <assert.h>
#include <limits.h>
#include <string.h>

Decl *Decl_create(
    BumpAlloc *alloc,
    DeclKind kind,
    Ident *ident,
    SMRange nameRange,
    SMRange range,
    QualType type) {
  Decl *d = BumpAlloc_alloc(alloc, sizeof(Decl));
  memset(d, 0, sizeof(*d));
  d->kind = kind;
  d->ident = ident;
  d->nameRange = nameRange;
  d->range = range;
  d->type = type;
  d->first = d;
  if (kind == DECL_TYPEDEF)
    d->storage = SC_TYPEDEF;
  else if (kind == DECL_VAR)
    d->duration = STORAGE_STATIC;
  else if (kind == DECL_PARAM)
    d->duration = STORAGE_AUTOMATIC;
  return d;
}

void Decl_setParams(
    Decl *fn,
    BumpAlloc *alloc,
    Decl *const *params,
    size_t count,
    bool hasPrototype) {
  assert(fn->kind == DECL_FUNCTION && "not a function");
  fn->u.function.params = NULL;
  if (count) {
    fn->u.function.params = BumpAlloc_alloc(alloc, count * sizeof(Decl *));
    memcpy(fn->u.function.params, params, count * sizeof(Decl *));
  }
  assert(count <= UINT_MAX && "too many parameters");
  fn->u.function.paramCount = (unsigned)count;
  fn->u.function.hasPrototype = hasPrototype;
  fn->u.function.prototypeOrigin = hasPrototype ? PROTOTYPE_WRITTEN
      : count                                   ? PROTOTYPE_LISTED
                                                : PROTOTYPE_NONE;
}

void Decl_setParamType(
    Decl *param,
    TypeTable *tt,
    QualType written,
    unsigned bracketQuals,
    bool bracketAtomic,
    bool bracketStatic,
    struct Expr *bound) {
  assert(param->kind == DECL_PARAM && "not a parameter");
  param->type = TypeTable_paramType(tt, written, bracketQuals, bracketAtomic);
  param->u.param.writtenType = written;
  param->u.param.bracketStatic = bracketStatic;
  param->u.param.bound = bound;
}

const char *Decl_name(const Decl *d) {
  assert(d->ident && "an unnamed declaration");
  return d->ident->name->data;
}

bool Decl_isNoReturn(const Decl *d) {
  assert(d->kind == DECL_FUNCTION && "a function");
  return d->noreturn || Type_isNoReturn(d->type.type);
}

const DeclExtra *Decl_extra(const Decl *d) {
  static const DeclExtra kNone = {.deprecatedMessage = {NULL, 0}};
  return d->extra ? d->extra : &kNone;
}

/// \param d An object or a function.
/// \param a An attribute of its latest declaration.
/// \return whether the attribute makes it weak (see Decl_isWeak()).
static bool makesWeak(const Decl *d, const Attr *a) {
  if (a->kind != ATTR_WEAK_IMPORT)
    return a->kind == ATTR_WEAK || a->kind == ATTR_WEAKREF;
  if (d->kind == DECL_VAR)
    return d->definition == DEF_NONE;
  const Decl *def = Decl_defs(d)->last;
  return !def || def->isAlias;
}

bool Decl_isWeak(const Decl *d) {
  if (d->kind != DECL_VAR && d->kind != DECL_FUNCTION)
    return false;
  const Decl *newest = Decl_defs(d)->newest;
  const DeclExtra *extra = Decl_extra(newest ? newest : d);
  for (size_t i = 0; i < extra->attrCount; ++i) {
    if (makesWeak(d, extra->attrs[i]))
      return true;
  }
  for (size_t i = 0; i < extra->inheritedCount; ++i) {
    if (makesWeak(d, extra->inherited[i]))
      return true;
  }
  return false;
}

DeclExtra *Decl_extraForWrite(Decl *d, BumpAlloc *alloc) {
  if (!d->extra) {
    d->extra = BumpAlloc_alloc(alloc, sizeof(DeclExtra));
    memset(d->extra, 0, sizeof(*d->extra));
  }
  return d->extra;
}

void Decl_enumValue(const Decl *d, TypeTable *tt, ConstValue *out) {
  assert(d->kind == DECL_ENUM_CONST && "not an enumeration constant");
  ConstValue_initInt(out, tt, d->type, d->u.enumConst.value);
}

void Decl_setEnumValue(Decl *d, TypeTable *tt, QualType type, Int128 value) {
  assert(d->kind == DECL_ENUM_CONST && "not an enumeration constant");
  ConstValue v;
  ConstValue_initInt(&v, tt, type, value);
  d->type = type;
  d->u.enumConst.value = ConstValue_int(&v);
}
