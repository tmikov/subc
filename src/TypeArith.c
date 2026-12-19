/// \file TypeArith.c
/// The arithmetic of types: the widths and signedness of the integer kinds, the integer
/// promotions and the usual arithmetic conversions (C11 6.3.1), as Clang 18 does them.

#include "Type.h"

#include "TypeInternal.h"

#include <assert.h>

/// \param kind A kind.
/// \return whether it is an integer kind, TY_BOOL to TY_UINT128.
static bool isIntegerKind(TypeKind kind) {
  return kind >= TY_BOOL && kind <= TY_UINT128;
}

/// \param kind An integer kind.
/// \return its integer conversion rank (C11 6.3.1.1p1): 0 for `_Bool`, 1 for the character
///   types, then `short`, `int`, `long`, `long long` and 6 for `__int128`, signed or not.
static unsigned rankOf(TypeKind kind) {
  assert(isIntegerKind(kind) && "an integer kind");
  if (kind == TY_BOOL)
    return 0;
  if (kind <= TY_UCHAR)
    return 1;
  // TY_SHORT, TY_USHORT, ... TY_UINT128 come in signed/unsigned pairs.
  return 2 + (unsigned)(kind - TY_SHORT) / 2;
}

unsigned TypeTable_intWidth(const TypeTable *tt, TypeKind kind) {
  const Target *target = tt->target_;
  switch (kind) {
  case TY_BOOL:
    return 1;
  case TY_CHAR:
  case TY_SCHAR:
  case TY_UCHAR:
    return 8;
  case TY_SHORT:
  case TY_USHORT:
    return 8u * target->shortSize;
  case TY_INT:
  case TY_UINT:
    return 8u * target->intSize;
  case TY_LONG:
  case TY_ULONG:
    return 8u * target->longSize;
  case TY_LLONG:
  case TY_ULLONG:
    return 8u * target->longLongSize;
  case TY_INT128:
  case TY_UINT128:
    return 8u * target->int128Size;
  default:
    assert(false && "not an integer kind");
    return 0;
  }
}

bool TypeTable_isUnsignedKind(const TypeTable *tt, TypeKind kind) {
  assert(isIntegerKind(kind) && "an integer kind");
  QualType t = {tt->builtin_[kind], 0};
  return !TypeTable_isSignedInteger(tt, t);
}

bool QualType_isIntegerType(QualType t) {
  const Type *c = QualType_canonBase(t);
  if (c->kind == TY_ENUM)
    return c->u.tag.complete;
  return isIntegerKind(c->kind);
}

bool QualType_isRealFloatingType(QualType t) {
  TypeKind kind = QualType_kind(t);
  return kind >= TY_FLOAT && kind <= TY_LDOUBLE;
}

bool QualType_isArithmeticType(QualType t) {
  return QualType_isIntegerType(t) || QualType_isRealFloatingType(t) ||
      QualType_kind(t) == TY_COMPLEX;
}

/// \param tt The table.
/// \param kind An integer kind of rank below `int`.
/// \return `int` if it can represent all the values of \p kind, else `unsigned int`.
static QualType promoteSmall(TypeTable *tt, TypeKind kind) {
  unsigned width = TypeTable_intWidth(tt, kind);
  unsigned intWidth = TypeTable_intWidth(tt, TY_INT);
  bool fits = TypeTable_isUnsignedKind(tt, kind) ? width < intWidth : width <= intWidth;
  return TypeTable_builtin(tt, fits ? TY_INT : TY_UINT);
}

QualType TypeTable_promote(TypeTable *tt, QualType t) {
  TypeKind kind = QualType_kind(t);
  if (kind == TY_ENUM) {
    QualType compatible = EnumType_compatibleType(t);
    TypeKind ck = QualType_kind(compatible);
    return rankOf(ck) < rankOf(TY_INT) ? promoteSmall(tt, ck) : compatible;
  }
  if (isIntegerKind(kind) && rankOf(kind) < rankOf(TY_INT))
    return promoteSmall(tt, kind);
  return t;
}

QualType TypeTable_promoteBitField(TypeTable *tt, QualType t, unsigned width) {
  assert(QualType_isIntegerType(t) && "an integer type or a complete enumeration");
#ifndef NDEBUG
  QualType base = QualType_kind(t) == TY_ENUM ? EnumType_compatibleType(t) : t;
  assert(
      width >= 1 && width <= TypeTable_intWidth(tt, QualType_kind(base)) &&
      "a width from 1 to that of the type");
#endif
  unsigned intWidth = TypeTable_intWidth(tt, TY_INT);
  TypeKind result;
  if (width < intWidth)
    result = TY_INT;
  else if (width == intWidth)
    result = TypeTable_isSignedInteger(tt, t) ? TY_INT : TY_UINT;
  else
    return TypeTable_promote(tt, t);
  if (QualType_kind(t) == result)
    return t;
  return TypeTable_builtin(tt, result);
}

/// \param t A type.
/// \return \p t without qualifiers, as Clang removes them: those written on \p t go, and a
///   typedef whose underlying type carries qualifiers is looked through, down to the type under
///   the last qualifiers of the chain (after `typedef const int CI;` `CI` gives `int`; after
///   `typedef const I CJ;` `CJ` gives `I`).
static QualType unqualified(QualType t) {
  const Type *result = t.type;
  for (const Type *cur = t.type; cur->kind == TY_TYPEDEF;) {
    QualType next = cur->u.typedef_.underlying;
    if (next.quals)
      result = next.type;
    cur = next.type;
  }
  return (QualType){result, 0};
}

/// \param a A type without qualifiers.
/// \param b A type without qualifiers, the same type as \p a.
/// \return the first type of the typedef chain of \p a that is in that of \p b too, without
///   qualifiers: the sugar the two share.
static QualType commonSugar(QualType a, QualType b) {
  for (const Type *x = a.type;; x = x->u.typedef_.underlying.type) {
    for (const Type *y = b.type;; y = y->u.typedef_.underlying.type) {
      if (x == y)
        return (QualType){x, 0};
      if (y->kind != TY_TYPEDEF)
        break;
    }
    if (x->kind != TY_TYPEDEF)
      break;
  }
  return (QualType){QualType_canonBase(a), 0};
}

/// The integer conversion of two integer kinds, the last step of the usual arithmetic
/// conversions.
///
/// \param tt The table.
/// \param a An integer kind.
/// \param b An integer kind.
/// \return the kind of the common type.
static TypeKind integerConversion(const TypeTable *tt, TypeKind a, TypeKind b) {
  if (a == b)
    return a;
  bool aUnsigned = TypeTable_isUnsignedKind(tt, a);
  bool bUnsigned = TypeTable_isUnsignedKind(tt, b);
  if (aUnsigned == bUnsigned)
    return rankOf(a) >= rankOf(b) ? a : b;
  TypeKind u = aUnsigned ? a : b;
  TypeKind s = aUnsigned ? b : a;
  if (rankOf(u) >= rankOf(s))
    return u;
  if (TypeTable_intWidth(tt, s) > TypeTable_intWidth(tt, u))
    return s;
  // The unsigned type corresponding to s; plain and signed char have unsigned char.
  return s == TY_CHAR || s == TY_SCHAR ? TY_UCHAR : (TypeKind)(s + 1);
}

/// \param t A canonical type, not TY_ALIGNED.
/// \return whether it is a complex type of a real floating element.
static bool isComplexFloating(const Type *t) {
  return t->kind == TY_COMPLEX && t->u.complex.elem->kind >= TY_FLOAT;
}

/// \param t A canonical type, not TY_ALIGNED: real floating or complex floating.
/// \return the kind of its real type.
static TypeKind realKind(const Type *t) {
  return t->kind == TY_COMPLEX ? t->u.complex.elem->kind : t->kind;
}

QualType TypeTable_usualArithmetic(TypeTable *tt, QualType a, QualType b) {
  assert(QualType_isArithmeticType(a) && QualType_isArithmeticType(b) && "arithmetic types");
  a = unqualified(TypeTable_promote(tt, a));
  b = unqualified(TypeTable_promote(tt, b));
  const Type *ca = QualType_canonBase(a), *cb = QualType_canonBase(b);
  if (ca == cb)
    return commonSugar(a, b);

  if (isComplexFloating(ca) || isComplexFloating(cb)) {
    // With an integer or complex integer operand, the complex floating type.
    if (!isComplexFloating(cb) && !QualType_isRealFloatingType(b))
      return a;
    if (!isComplexFloating(ca) && !QualType_isRealFloatingType(a))
      return b;
    QualType longer = realKind(ca) < realKind(cb) ? b : a;
    const Type *cl = QualType_canonBase(longer);
    return cl->kind == TY_COMPLEX ? longer : TypeTable_complex(tt, cl->kind);
  }

  bool aFloat = QualType_isRealFloatingType(a), bFloat = QualType_isRealFloatingType(b);
  if (aFloat && bFloat)
    return ca->kind > cb->kind ? a : b;
  if (aFloat || bFloat) {
    QualType f = aFloat ? a : b;
    const Type *other = aFloat ? cb : ca;
    return other->kind == TY_COMPLEX ? TypeTable_complex(tt, QualType_kind(f)) : f;
  }

  if (ca->kind == TY_COMPLEX || cb->kind == TY_COMPLEX) {
    TypeKind ea = ca->kind == TY_COMPLEX ? ca->u.complex.elem->kind : ca->kind;
    TypeKind eb = cb->kind == TY_COMPLEX ? cb->u.complex.elem->kind : cb->kind;
    return TypeTable_complex(tt, integerConversion(tt, ea, eb));
  }

  TypeKind result = integerConversion(tt, ca->kind, cb->kind);
  if (result == ca->kind)
    return a;
  if (result == cb->kind)
    return b;
  return TypeTable_builtin(tt, result);
}
