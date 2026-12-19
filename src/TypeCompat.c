/// \file TypeCompat.c
/// Compatible types and composite types (C11 6.2.7).

#include "Type.h"

#include "TypeInternal.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// The number of parameters a composite function type builds in a local array before it needs
/// the heap.
#define LOCAL_PARAMS 8

/// \param t A type.
/// \return the canonical form of \p t with a TY_ALIGNED type looked through; the qualifiers
///   kept (on the element of an array).
static QualType canonicalBase(QualType t) {
  QualType c = QualType_canonical(t);
  if (c.type->kind == TY_ALIGNED)
    c.type = c.type->u.aligned.underlying;
  return c;
}

/// \param t A canonical type, unqualified.
/// \return the compatible integer type of \p t if it is a complete enumeration, else NULL.
static const Type *enumIntegerType(const Type *t) {
  return t->kind == TY_ENUM ? t->u.tag.compatible : NULL;
}

/// \param param The type of a parameter of a prototype.
/// \return whether the default argument promotions leave \p param unchanged, as a prototype
///   compatible with a function without one needs (C11 6.7.6.3p15). An enumeration is judged
///   by its compatible integer type; an incomplete one is not left unchanged (Clang).
static bool survivesPromotions(QualType param) {
  const Type *base = canonicalBase(param).type;
  if (base->kind == TY_ENUM) {
    base = enumIntegerType(base);
    if (!base)
      return false;
  }
  switch (base->kind) {
  case TY_BOOL:
  case TY_CHAR:
  case TY_SCHAR:
  case TY_UCHAR:
  case TY_SHORT:
  case TY_USHORT:
  case TY_FLOAT:
    return false;
  default:
    return true;
  }
}

/// \param a A canonical array type.
/// \param b A canonical array type.
/// \return whether they are compatible.
static bool compatibleArrays(const Type *a, const Type *b) {
  if (!QualType_compatible(a->u.array.elem, b->u.array.elem))
    return false;
  return a->u.array.bound != ARRAY_BOUND_CONSTANT || b->u.array.bound != ARRAY_BOUND_CONSTANT ||
      a->u.array.size == b->u.array.size;
}

/// \param proto A canonical function type with a prototype.
/// \return whether it is compatible with a function type without one of a compatible return
///   type.
static bool prototypeMatchesNone(const Type *proto) {
  if (proto->u.function.variadic)
    return false;
  for (size_t i = 0; i < proto->u.function.count; ++i) {
    if (!survivesPromotions(proto->u.function.params[i]))
      return false;
  }
  return true;
}

/// \param a A canonical function type.
/// \param b A canonical function type.
/// \return whether they are compatible.
static bool compatibleFunctions(const Type *a, const Type *b) {
  if (!QualType_compatible(a->u.function.ret, b->u.function.ret))
    return false;
  if (!a->u.function.prototyped || !b->u.function.prototyped) {
    if (a->u.function.prototyped)
      return prototypeMatchesNone(a);
    if (b->u.function.prototyped)
      return prototypeMatchesNone(b);
    return true;
  }
  if (a->u.function.count != b->u.function.count ||
      a->u.function.variadic != b->u.function.variadic)
    return false;
  for (size_t i = 0; i < a->u.function.count; ++i) {
    if (!QualType_compatible(a->u.function.params[i], b->u.function.params[i]))
      return false;
  }
  return true;
}

bool QualType_compatible(QualType a, QualType b) {
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (ca.quals != cb.quals)
    return false;
  if (ca.type == cb.type)
    return true;
  if (ca.type->kind != cb.type->kind) {
    // An enumeration and its compatible integer type (C11 6.7.2.2p4).
    return enumIntegerType(ca.type) == cb.type || enumIntegerType(cb.type) == ca.type;
  }
  switch (ca.type->kind) {
  case TY_POINTER:
    return QualType_compatible(ca.type->u.pointer.pointee, cb.type->u.pointer.pointee);
  case TY_ARRAY:
    return compatibleArrays(ca.type, cb.type);
  case TY_FUNCTION:
    return compatibleFunctions(ca.type, cb.type);
  default:
    // The built-in and complex types are unique, records and enumerations unique by identity.
    return false;
  }
}

/// \param a A type.
/// \param b A type.
/// \return whether \p a and \p b are the same type once every TY_ALIGNED type in them is
///   looked through: the same type for Clang, which keeps that alignment as sugar.
static bool sameIgnoringAlignment(QualType a, QualType b) {
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (ca.quals != cb.quals)
    return false;
  if (ca.type == cb.type)
    return true;
  if (ca.type->kind != cb.type->kind)
    return false;
  const Type *ta = ca.type;
  const Type *tb = cb.type;
  switch (ta->kind) {
  case TY_POINTER:
    return sameIgnoringAlignment(ta->u.pointer.pointee, tb->u.pointer.pointee);
  case TY_ARRAY:
    return ta->u.array.bound == tb->u.array.bound && ta->u.array.size == tb->u.array.size &&
        ta->u.array.vlaOrigin == tb->u.array.vlaOrigin &&
        sameIgnoringAlignment(ta->u.array.elem, tb->u.array.elem);
  case TY_FUNCTION:
    if (ta->u.function.prototyped != tb->u.function.prototyped ||
        ta->u.function.variadic != tb->u.function.variadic ||
        ta->u.function.count != tb->u.function.count ||
        !sameIgnoringAlignment(ta->u.function.ret, tb->u.function.ret))
      return false;
    for (size_t i = 0; i < ta->u.function.count; ++i) {
      if (!sameIgnoringAlignment(ta->u.function.params[i], tb->u.function.params[i]))
        return false;
    }
    return true;
  default:
    return false;
  }
}

/// \param tt The table.
/// \param a A type.
/// \param b The type preferred, compatible with \p a.
/// \return their composite type (see TypeTable_composite()).
static QualType composite(TypeTable *tt, QualType a, QualType b);

/// \param bound The bound of an array.
/// \return how strongly the bound decides the bound of a composite array type (C11 6.2.7p3):
///   a constant bound most, then a variable one, then `[*]`, then an unknown one.
static unsigned boundRank(ArrayBound bound) {
  switch (bound) {
  case ARRAY_BOUND_CONSTANT:
    return 3;
  case ARRAY_BOUND_VARIABLE:
    return 2;
  case ARRAY_BOUND_STAR:
    return 1;
  case ARRAY_BOUND_UNKNOWN:
  default:
    return 0;
  }
}

/// \param tt The table.
/// \param a A canonical array type, its TY_ALIGNED type looked through.
/// \param b The canonical array type preferred, its TY_ALIGNED type looked through.
/// \param wholeA \p a with its TY_ALIGNED type, if it has one.
/// \param wholeB \p b with its TY_ALIGNED type, if it has one.
/// \return their composite type: the side with the bound the composite takes, whole, if its
///   element already is the composite element (\p b first); else a new array of the composite
///   element with that bound.
static QualType
compositeArray(TypeTable *tt, const Type *a, const Type *b, QualType wholeA, QualType wholeB) {
  QualType elem = composite(tt, a->u.array.elem, b->u.array.elem);
  unsigned rankA = boundRank(a->u.array.bound);
  unsigned rankB = boundRank(b->u.array.bound);
  if (rankB >= rankA && sameIgnoringAlignment(b->u.array.elem, elem))
    return wholeB;
  if (rankA >= rankB && sameIgnoringAlignment(a->u.array.elem, elem))
    return wholeA;
  const Type *pick = rankB >= rankA ? b : a;
  if (pick->u.array.bound == ARRAY_BOUND_VARIABLE)
    return (QualType){TypeTable_vlaForm(tt, pick, elem), 0};
  return TypeTable_array(tt, elem, pick->u.array.bound, pick->u.array.size, NULL);
}

/// \param tt The table.
/// \param a A canonical function type, its TY_ALIGNED type looked through.
/// \param b The canonical function type preferred, its TY_ALIGNED type looked through.
/// \param wholeA \p a with its TY_ALIGNED type and qualifiers.
/// \param wholeB \p b with its TY_ALIGNED type and qualifiers.
/// \return their composite type: \p b whole if each of its parts already is the composite
///   part, else \p a whole if each of its parts is, else a new function type of the composite
///   parts (a prototype if either has one).
static QualType
compositeFunction(TypeTable *tt, const Type *a, const Type *b, QualType wholeA, QualType wholeB) {
  QualType ret = composite(tt, a->u.function.ret, b->u.function.ret);
  bool allA = sameIgnoringAlignment(a->u.function.ret, ret);
  bool allB = sameIgnoringAlignment(b->u.function.ret, ret);
  if (!a->u.function.prototyped || !b->u.function.prototyped) {
    // The prototype, if either has one, with its own parameter types: the side without one
    // is not the composite.
    allA = allA && !b->u.function.prototyped;
    allB = allB && !a->u.function.prototyped;
    if (allB)
      return wholeB;
    if (allA)
      return wholeA;
    const Type *p = b->u.function.prototyped ? b : a;
    return QualType_withQuals(
        TypeTable_function(
            tt,
            ret,
            p->u.function.params,
            p->u.function.count,
            p->u.function.variadic,
            p->u.function.prototyped),
        wholeB.quals);
  }
  size_t count = a->u.function.count;
  QualType local[LOCAL_PARAMS];
  QualType *params = count <= LOCAL_PARAMS ? local : xmalloc(count * sizeof(QualType));
  for (size_t i = 0; i < count; ++i) {
    params[i] = composite(tt, a->u.function.params[i], b->u.function.params[i]);
    allA = allA && sameIgnoringAlignment(a->u.function.params[i], params[i]);
    allB = allB && sameIgnoringAlignment(b->u.function.params[i], params[i]);
  }
  QualType result;
  if (allB) {
    result = wholeB;
  } else if (allA) {
    result = wholeA;
  } else {
    result = QualType_withQuals(
        TypeTable_function(tt, ret, params, count, a->u.function.variadic, true), wholeB.quals);
  }
  if (params != local)
    free(params);
  return result;
}

static QualType composite(TypeTable *tt, QualType a, QualType b) {
  QualType wholeA = QualType_canonical(a);
  QualType wholeB = QualType_canonical(b);
  if (sameIgnoringAlignment(wholeA, wholeB))
    return wholeB;
  QualType ca = canonicalBase(a);
  QualType cb = canonicalBase(b);
  if (ca.type->kind != cb.type->kind) {
    // An enumeration and its compatible integer type: the integer type, as Clang gives it.
    assert(
        (enumIntegerType(ca.type) == cb.type || enumIntegerType(cb.type) == ca.type) &&
        "the types are not compatible");
    return ca.type->kind == TY_ENUM ? wholeB : wholeA;
  }
  switch (ca.type->kind) {
  case TY_POINTER: {
    QualType pointee = composite(tt, ca.type->u.pointer.pointee, cb.type->u.pointer.pointee);
    if (sameIgnoringAlignment(cb.type->u.pointer.pointee, pointee))
      return wholeB;
    if (sameIgnoringAlignment(ca.type->u.pointer.pointee, pointee))
      return wholeA;
    return QualType_withQuals(TypeTable_pointer(tt, pointee), cb.quals);
  }
  case TY_ARRAY:
    return compositeArray(tt, ca.type, cb.type, wholeA, wholeB);
  case TY_FUNCTION:
    return compositeFunction(tt, ca.type, cb.type, wholeA, wholeB);
  default:
    assert(false && "the types are not compatible");
    return wholeB;
  }
}

QualType TypeTable_composite(TypeTable *tt, QualType a, QualType b) {
  assert(QualType_compatible(a, b) && "the types are not compatible");
  return composite(tt, a, b);
}
