/// \file SemaConvert.c
/// The conversions of operands (C11 6.3): the default conversions of a value (decay and lvalue
/// conversion), the integer promotions and the usual arithmetic conversions, the conversions of
/// scalar values and their kinds as Clang names them, null pointer constants. Each conversion is
/// an implicit conversion node.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include <assert.h>

QualType Sema_targetIntType(Sema *s, TargetIntType t) {
  static const TypeKind kinds[] = {
      [TARGET_INT_SCHAR] = TY_SCHAR,
      [TARGET_INT_UCHAR] = TY_UCHAR,
      [TARGET_INT_SHORT] = TY_SHORT,
      [TARGET_INT_USHORT] = TY_USHORT,
      [TARGET_INT_INT] = TY_INT,
      [TARGET_INT_UINT] = TY_UINT,
      [TARGET_INT_LONG] = TY_LONG,
      [TARGET_INT_ULONG] = TY_ULONG,
      [TARGET_INT_LLONG] = TY_LLONG,
      [TARGET_INT_ULLONG] = TY_ULLONG,
  };
  return Sema_builtinType(s, kinds[t]);
}

/// \param t A type.
/// \return whether it is a pointer or a block pointer type, which convert alike.
static bool isPointerLike(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_POINTER || k == TY_BLOCK_POINTER;
}

bool Sema_isScalarType(QualType t) {
  return QualType_isArithmeticType(t) || isPointerLike(t);
}

QualType Sema_pointerTo(Sema *s, QualType t) {
  return TypeTable_pointer(s->types, t);
}

QualType Sema_pointee(Sema *s, QualType t) {
  (void)s;
  return PointerType_pointeeAsWritten(t);
}

/// \param kind A cast kind.
/// \return whether a conversion of that kind is made even between types that are the same: it
///   changes the value category, decays, or is that of a cast to a union.
static bool keepsSameType(CastKind kind) {
  switch (kind) {
  case CAST_LVALUE_TO_RVALUE:
  case CAST_ARRAY_TO_POINTER_DECAY:
  case CAST_FUNCTION_TO_POINTER_DECAY:
  case CAST_BUILTIN_FN_TO_FN_PTR:
  case CAST_TO_UNION:
    return true;
  default:
    return false;
  }
}

Expr *Sema_implicitCast(Sema *s, Expr *e, QualType to, CastKind kind) {
  if (!keepsSameType(kind) && QualType_isSame(e->type, to))
    return e;
  // The first of two conversions of a kind is left out, whatever type it is to: `unsigned char` to
  // `int`, by the promotions, then to `unsigned int` is one from `unsigned char`.
  if (e->kind == EXPR_IMPLICIT_CAST && e->u.cast.castKind == kind)
    e = e->u.cast.operand;
  Expr *c = Expr_create(s->cur, EXPR_IMPLICIT_CAST, to, e->range, e->range.start);
  c->u.cast.castKind = kind;
  c->u.cast.operand = e;
  return Sema_finishExpr(c);
}

Expr *Sema_implicitStore(Sema *s, Expr *e, QualType to, CastKind kind) {
  if (QualType_kind(to) != TY_ATOMIC)
    return Sema_implicitCast(s, e, to, kind);
  if (kind != CAST_NOOP)
    e = Sema_implicitCast(s, e, QualType_valueType(to), kind);
  return Sema_implicitCast(s, e, to, CAST_NON_ATOMIC_TO_ATOMIC);
}

// ---------------------------------------------------------------------------------------------
// The default conversions

/// Sema_defaultConversion().
///
/// \param s The state.
/// \param e An expression, or NULL.
/// \param isRead Whether an lvalue is read, and not only its type looked at.
/// \return the converted expression, or NULL.
static Expr *defaultConversion(Sema *s, Expr *e, bool isRead) {
  if (!e || QualType_kind(e->type) == TY_UNKNOWN)
    return e;
  const Expr *ovl = Sema_overloadPlaceholder(e);
  if (ovl) {
    Sema_reportUnresolvedOverload(s, ovl, e->range.start);
    return NULL;
  }
  TypeKind k = QualType_kind(e->type);
  if (e->category == VALUE_FUNCTION) {
    if (!Sema_checkNotBuiltinName(s, e))
      return NULL;
    return Sema_implicitCast(s, e, Sema_pointerTo(s, e->type), CAST_FUNCTION_TO_POINTER_DECAY);
  }
  if (k == TY_ARRAY) {
    // C11 footnote 121: the address of a register array is not computed, implicitly either. Clang
    // looks at the name alone: not at one in parentheses, nor at a member.
    if (e->kind == EXPR_DECL_REF && (e->u.declRef.decl->storage & SC_REGISTER)) {
      SourceMgr_reportError(s->sm, e->range.start, "address of register variable requested");
      return NULL;
    }
    QualType elem = ArrayType_elementAsWritten(e->type);
    return Sema_implicitCast(s, e, Sema_pointerTo(s, elem), CAST_ARRAY_TO_POINTER_DECAY);
  }
  QualType value = QualType_valueType(e->type);
  if (k == TY_ATOMIC && QualType_kind(value) == TY_VOID)
    return Sema_implicitCast(s, e, value, CAST_TO_VOID);
  if (e->category == VALUE_LVALUE && k != TY_VOID) {
    if (isRead)
      Sema_warnNullDereference(s, e);
    e = Sema_implicitCast(s, e, QualType_unqualified(e->type), CAST_LVALUE_TO_RVALUE);
  }
  // An atomic value that was not read from an lvalue, `(ai = bad)`: as Clang, which has no
  // conversion for it, one that is not checked stays so.
  if (k == TY_ATOMIC && !Expr_isUnchecked(e))
    e = Sema_implicitCast(s, e, value, CAST_ATOMIC_TO_NON_ATOMIC);
  return e;
}

Expr *Sema_defaultConversion(Sema *s, Expr *e) {
  return defaultConversion(s, e, true);
}

Expr *Sema_unreadConversion(Sema *s, Expr *e) {
  return defaultConversion(s, e, false);
}

Expr *Sema_readIfAtomic(Sema *s, Expr *e) {
  return QualType_kind(e->type) == TY_ATOMIC ? Sema_defaultConversion(s, e) : e;
}

Expr *Sema_usualUnaryConversion(Sema *s, Expr *e) {
  return Sema_promoteOperand(s, Sema_defaultConversion(s, e));
}

Expr *Sema_promoteOperand(Sema *s, Expr *e) {
  if (!e || !QualType_isIntegerType(e->type))
    return e;
  const RecordMember *bf = Expr_sourceBitField(e);
  QualType t = QualType_unqualified(e->type);
  QualType promoted = bf && bf->bitWidth > 0
      ? TypeTable_promoteBitField(s->types, t, (unsigned)bf->bitWidth)
      : TypeTable_promote(s->types, t);
  // One that needs no promotion has none in Clang, whatever its qualifiers: it stays unchecked.
  if (Expr_isUnchecked(e) && QualType_isSame(t, promoted))
    return e;
  return Sema_implicitCast(s, e, promoted, CAST_INTEGRAL);
}

/// \param t An arithmetic type.
/// \return whether it is a complex type.
static bool isComplex(QualType t) {
  return QualType_kind(t) == TY_COMPLEX;
}

/// \param t The type of an operand.
/// \param other The type of the other operand.
/// \param common Their common type.
/// \return the type the operand is converted to: the common type, but for a real floating operand
///   whose other operand is complex floating, which keeps its domain and gets the element type.
static QualType operandType(QualType t, QualType other, QualType common) {
  bool keepsDomain = QualType_isRealFloatingType(t) && isComplex(other) &&
      QualType_isRealFloatingType(ComplexType_element(other));
  return keepsDomain ? ComplexType_element(common) : common;
}

void Sema_convertScalar(Sema *s, Expr **e, QualType to) {
  if (QualType_isSame((*e)->type, to))
    return;
  // It may replace *e, so that it comes before *e is read.
  CastKind kind = Sema_prepareScalarCast(s, e, to);
  *e = Sema_implicitCast(s, *e, to, kind);
}

QualType Sema_usualArithmetic(Sema *s, Expr **lhs, Expr **rhs) {
  QualType common = TypeTable_usualArithmetic(s->types, (*lhs)->type, (*rhs)->type);
  QualType toL = operandType((*lhs)->type, (*rhs)->type, common);
  QualType toR = operandType((*rhs)->type, (*lhs)->type, common);
  Sema_convertScalar(s, lhs, toL);
  Sema_convertScalar(s, rhs, toR);
  return common;
}

// ---------------------------------------------------------------------------------------------
// Scalar conversions

/// The classes of scalar types that decide the kind of a conversion (Clang's ScalarTypeKind).
typedef enum ScalarClass {
  /// A pointer or a block pointer, whose conversions have the same kinds.
  SCALAR_POINTER,
  /// `_Bool`.
  SCALAR_BOOL,
  /// An integer type other than `_Bool`, an enumeration included.
  SCALAR_INTEGRAL,
  /// A real floating type.
  SCALAR_FLOATING,
  /// A complex integer type (GNU).
  SCALAR_INTEGRAL_COMPLEX,
  /// A complex floating type.
  SCALAR_FLOATING_COMPLEX,
} ScalarClass;

/// \param t A scalar type, not an atomic one: the type of a value (or, of an operand that a
///   constraint rejects later, any other type, taken for an integer one).
/// \return its class.
static ScalarClass scalarClass(QualType t) {
  switch (QualType_kind(t)) {
  case TY_POINTER:
  case TY_BLOCK_POINTER:
    return SCALAR_POINTER;
  case TY_BOOL:
    return SCALAR_BOOL;
  case TY_FLOAT16:
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    return SCALAR_FLOATING;
  case TY_COMPLEX:
    return QualType_isRealFloatingType(ComplexType_element(t)) ? SCALAR_FLOATING_COMPLEX
                                                               : SCALAR_INTEGRAL_COMPLEX;
  default:
    assert(QualType_kind(t) != TY_ATOMIC && "the type of a value");
    return SCALAR_INTEGRAL;
  }
}

bool Sema_cvrSimilar(QualType a, QualType b) {
  for (;;) {
    a = QualType_unqualified(QualType_canonical(a));
    b = QualType_unqualified(QualType_canonical(b));
    TypeKind ak = QualType_kind(a), bk = QualType_kind(b);
    if (ak == TY_POINTER && bk == TY_POINTER) {
      a = PointerType_pointee(a);
      b = PointerType_pointee(b);
    } else if (
        ak == TY_ARRAY && bk == TY_ARRAY && ArrayType_bound(a) == ArrayType_bound(b) &&
        ArrayType_size(a) == ArrayType_size(b) && !QualType_isVariableArray(a) &&
        ArrayType_bound(a) != ARRAY_BOUND_STAR) {
      a = ArrayType_element(a);
      b = ArrayType_element(b);
    } else {
      return QualType_isSame(a, b);
    }
  }
}

CastKind Sema_prepareScalarCast(Sema *s, Expr **e, QualType to) {
  QualType from = (*e)->type;
  if (QualType_isSameUnqualified(from, to))
    // A member of a value has the qualifiers it is declared with.
    return CAST_NOOP;
  ScalarClass src = scalarClass(from);
  ScalarClass dst = scalarClass(to);
  QualType toElem = dst >= SCALAR_INTEGRAL_COMPLEX ? ComplexType_element(to) : to;
  QualType fromElem = src >= SCALAR_INTEGRAL_COMPLEX ? ComplexType_element(from) : from;
  switch (src) {
  case SCALAR_POINTER:
    if (dst == SCALAR_POINTER)
      return Sema_cvrSimilar(from, to) ? CAST_NOOP : CAST_BITCAST;
    if (dst == SCALAR_BOOL)
      return CAST_POINTER_TO_BOOLEAN;
    return CAST_POINTER_TO_INTEGRAL;
  case SCALAR_BOOL:
  case SCALAR_INTEGRAL:
    switch (dst) {
    case SCALAR_POINTER:
      return Sema_isNullPointerConstant(s, *e) ? CAST_NULL_TO_POINTER : CAST_INTEGRAL_TO_POINTER;
    case SCALAR_BOOL:
      return CAST_INTEGRAL_TO_BOOLEAN;
    case SCALAR_INTEGRAL:
      return CAST_INTEGRAL;
    case SCALAR_FLOATING:
      return CAST_INTEGRAL_TO_FLOATING;
    case SCALAR_INTEGRAL_COMPLEX:
      *e = Sema_implicitCast(s, *e, toElem, CAST_INTEGRAL);
      return CAST_INTEGRAL_REAL_TO_COMPLEX;
    case SCALAR_FLOATING_COMPLEX:
      *e = Sema_implicitCast(s, *e, toElem, CAST_INTEGRAL_TO_FLOATING);
      return CAST_FLOATING_REAL_TO_COMPLEX;
    }
    break;
  case SCALAR_FLOATING:
    switch (dst) {
    case SCALAR_BOOL:
      return CAST_FLOATING_TO_BOOLEAN;
    case SCALAR_INTEGRAL:
      return CAST_FLOATING_TO_INTEGRAL;
    case SCALAR_FLOATING:
      return CAST_FLOATING;
    case SCALAR_FLOATING_COMPLEX:
      *e = Sema_implicitCast(s, *e, toElem, CAST_FLOATING);
      return CAST_FLOATING_REAL_TO_COMPLEX;
    case SCALAR_INTEGRAL_COMPLEX:
      *e = Sema_implicitCast(s, *e, toElem, CAST_FLOATING_TO_INTEGRAL);
      return CAST_INTEGRAL_REAL_TO_COMPLEX;
    case SCALAR_POINTER:
      break;
    }
    break;
  case SCALAR_FLOATING_COMPLEX:
    switch (dst) {
    case SCALAR_BOOL:
      return CAST_FLOATING_COMPLEX_TO_BOOLEAN;
    case SCALAR_FLOATING_COMPLEX:
      return CAST_FLOATING_COMPLEX;
    case SCALAR_INTEGRAL_COMPLEX:
      return CAST_FLOATING_COMPLEX_TO_INTEGRAL_COMPLEX;
    case SCALAR_FLOATING:
      if (QualType_isSame(fromElem, to))
        return CAST_FLOATING_COMPLEX_TO_REAL;
      *e = Sema_implicitCast(s, *e, fromElem, CAST_FLOATING_COMPLEX_TO_REAL);
      return CAST_FLOATING;
    case SCALAR_INTEGRAL:
      *e = Sema_implicitCast(s, *e, fromElem, CAST_FLOATING_COMPLEX_TO_REAL);
      return CAST_FLOATING_TO_INTEGRAL;
    case SCALAR_POINTER:
      break;
    }
    break;
  case SCALAR_INTEGRAL_COMPLEX:
    switch (dst) {
    case SCALAR_BOOL:
      return CAST_INTEGRAL_COMPLEX_TO_BOOLEAN;
    case SCALAR_INTEGRAL_COMPLEX:
      return CAST_INTEGRAL_COMPLEX;
    case SCALAR_FLOATING_COMPLEX:
      return CAST_INTEGRAL_COMPLEX_TO_FLOATING_COMPLEX;
    case SCALAR_INTEGRAL:
      if (QualType_isSame(fromElem, to))
        return CAST_INTEGRAL_COMPLEX_TO_REAL;
      *e = Sema_implicitCast(s, *e, fromElem, CAST_INTEGRAL_COMPLEX_TO_REAL);
      return CAST_INTEGRAL;
    case SCALAR_FLOATING:
      *e = Sema_implicitCast(s, *e, fromElem, CAST_INTEGRAL_COMPLEX_TO_REAL);
      return CAST_INTEGRAL_TO_FLOATING;
    case SCALAR_POINTER:
      break;
    }
    break;
  }
  assert(false && "not a conversion between scalar types");
  return CAST_NOOP;
}

/// \param e An expression.
/// \return what Clang's isNullPointerConstant() looks at: parentheses, implicit conversions, the
///   selected operand of `_Generic` and `__builtin_choose_expr`, a cast of an integer to an
///   unqualified `void *`, and the source of the second operand of GNU `a ?: b` are looked through.
static const Expr *nullPointerOperand(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_OPAQUE_VALUE)
      e = e->u.opaque.source;
    else if (e->kind == EXPR_GENERIC)
      e = e->u.generic.assocs[e->u.generic.selected].expr;
    else if (e->kind == EXPR_CHOOSE)
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
    else if (
        e->kind == EXPR_CAST && QualType_kind(e->type) == TY_POINTER &&
        QualType_kind(PointerType_pointee(e->type)) == TY_VOID &&
        QualType_quals(PointerType_pointee(e->type)) == 0 &&
        QualType_isIntegerType(e->u.cast.operand->type))
      e = e->u.cast.operand;
    else
      return e;
  }
}

NullPointerKind Sema_nullPointerKind(Sema *s, const Expr *e) {
  e = nullPointerOperand(e);
  ConstValue v;
  if (!QualType_isIntegerType(e->type) || !Sema_isIntegerConstantExpr(s, e, &v) ||
      !ConstValue_isKnown(&v) || !Int128_isZero(ConstValue_int(&v)))
    return NULL_POINTER_NONE;
  return e->kind == EXPR_INT_LITERAL ? NULL_POINTER_ZERO_LITERAL : NULL_POINTER_ZERO_EXPRESSION;
}

bool Sema_isNullPointerConstant(Sema *s, const Expr *e) {
  return Sema_nullPointerKind(s, e) != NULL_POINTER_NONE;
}

bool Sema_mayBeNullPointerConstant(Sema *s, const Expr *e) {
  e = nullPointerOperand(e);
  ConstValue v;
  return QualType_isIntegerType(e->type) && Sema_mayBeIntegerConstantExpr(s, e) &&
      (!Sema_foldForWarning(s, e, FOLD_STRICT, &v) || Int128_isZero(ConstValue_int(&v)));
}

// ---------------------------------------------------------------------------------------------
// Casts

/// \param s The state.
/// \param u A complete union type.
/// \param t The type of a value.
/// \return whether a member of \p u has a type compatible with \p t, qualifiers aside: a cast
///   of the value to \p u initializes that member (GNU).
static bool unionHasMemberOfType(Sema *s, QualType u, QualType t) {
  (void)s;
  size_t n = RecordType_memberCount(u);
  for (size_t i = 0; i < n; ++i) {
    const RecordMember *m = RecordType_member(u, i);
    if (QualType_compatible(QualType_unqualified(m->type), QualType_unqualified(t)))
      return true;
  }
  return false;
}

/// Clang's warnings about a cast between a pointer and an integer of another size: from a
/// pointer to a smaller integer type (not `_Bool`), `cast to smaller integer type 'int' from 'int
/// *'`; from a smaller integer that is not a constant, `_Bool` or an enumeration, to a pointer,
/// `cast to 'int *' from smaller integer type 'int'`; at the `(`.
///
/// \param s The state.
/// \param lparenLoc The `(` of the cast.
/// \param operand The operand, converted.
/// \param from The operand's type.
/// \param to The type cast to.
static void
warnPointerIntegerCast(Sema *s, SMLoc lparenLoc, const Expr *operand, QualType from, QualType to) {
  bool toPtr = isPointerLike(to), fromPtr = isPointerLike(from);
  if (toPtr && QualType_isIntegerType(from)) {
    TypeKind k = QualType_kind(from);
    ConstValue v;
    if (k != TY_BOOL && k != TY_ENUM && QualType_sizeOf(to) > QualType_sizeOf(from) &&
        !Sema_isIntegerConstantExpr(s, operand, &v)) {
      Sema_warning(
          s,
          lparenLoc,
          WARN_INT_TO_POINTER_CAST,
          "cast to %T from smaller integer type %T",
          to,
          from);
    }
  } else if (
      fromPtr && !toPtr && QualType_kind(to) != TY_BOOL &&
      QualType_sizeOf(from) > QualType_sizeOf(to)) {
    Sema_warning(
        s,
        lparenLoc,
        QualType_kind(to) == TY_ENUM ? WARN_POINTER_TO_ENUM_CAST : WARN_POINTER_TO_INT_CAST,
        "cast to smaller integer type %T from %T",
        to,
        from);
  }
}

Expr *Sema_unusedValue(Sema *s, Expr *e) {
  if (Expr_isUnchecked(e))
    return e;
  TypeKind kind = QualType_kind(e->type);
  if (e->category != VALUE_LVALUE && kind != TY_FUNCTION && !Sema_overloadPlaceholder(e))
    return e;
  if (kind == TY_ENUM && !QualType_isComplete(e->type))
    return Sema_implicitCast(s, e, Sema_builtinType(s, TY_VOID), CAST_TO_VOID);
  Expr *value = Sema_defaultConversion(s, e);
  // The name of a register array, whose address is an error, stays as it is in Clang.
  if (!value && kind == TY_ARRAY)
    return e;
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

Expr *Sema_actOnCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand) {
  if (!operand)
    return NULL;
  // Clang checks no cast of an operand whose value depends on an error, nor one to a type that has
  // an error.
  if (Expr_hasFlag(operand, EXPR_FLAG_VALUE_UNKNOWN) || QualType_hasError(type))
    return Sema_uncheckedCast(s, lparenLoc, type, operand);
  // The result has the type of a value, which an atomic type is not (C17 6.5.4p5); Clang's
  // diagnostics name that type too.
  QualType written = type, to = QualType_valueType(type);
  if (QualType_kind(type) == TY_ATOMIC)
    type = to;
  TypeKind k = QualType_kind(to);
  CastKind kind;
  if ((k == TY_ARRAY && QualType_isComplete(to)) || k == TY_FUNCTION) {
    Sema_error(s, lparenLoc, "used type %T where arithmetic or pointer type is required", type);
    return NULL;
  }
  if (k != TY_VOID && !QualType_isComplete(to)) {
    Sema_errorIncomplete(s, lparenLoc, to, "cast to incomplete type %T", type);
    return NULL;
  }
  operand = k == TY_VOID ? Sema_unusedValue(s, operand) : Sema_defaultConversion(s, operand);
  if (!operand)
    return NULL;
  QualType from = operand->type;
  if (k == TY_VOID) {
    kind = CAST_TO_VOID;
  } else if (k == TY_STRUCT || k == TY_UNION) {
    if (QualType_isSame(QualType_unqualified(from), to)) {
      Sema_warning(
          s,
          lparenLoc,
          WARN_CAST_NONSCALAR,
          "C99 forbids casting nonscalar type %T to the same type",
          type);
      kind = CAST_NOOP;
    } else if (k == TY_UNION && unionHasMemberOfType(s, to, from)) {
      SourceMgr_reportWarning(
          s->sm, lparenLoc, WARN_GNU_UNION_CAST, "cast to union type is a GNU extension");
      kind = CAST_TO_UNION;
    } else if (k == TY_UNION) {
      Sema_error(s, lparenLoc, "cast to union type from type %T not present in union", from);
      return NULL;
    } else {
      Sema_error(s, lparenLoc, "used type %T where arithmetic or pointer type is required", type);
      return NULL;
    }
  } else {
    if (!Sema_isScalarType(from)) {
      // At the name of a member that is no lvalue, as Clang.
      Sema_error(
          s,
          operand->kind == EXPR_MEMBER ? operand->loc : operand->range.start,
          "operand of type %T where arithmetic or pointer type is required",
          from);
      return NULL;
    }
    bool toPtr = isPointerLike(to), fromPtr = isPointerLike(from);
    if (fromPtr && !toPtr && !QualType_isIntegerType(to)) {
      Sema_error(s, operand->range.start, "pointer cannot be cast to type %T", type);
      return NULL;
    }
    if (toPtr && !fromPtr && !QualType_isIntegerType(from)) {
      Sema_error(
          s, operand->range.start, "operand of type %T cannot be cast to a pointer type", from);
      return NULL;
    }
    kind = QualType_isSame(from, to) ? CAST_NOOP : Sema_prepareScalarCast(s, &operand, to);
    warnPointerIntegerCast(s, lparenLoc, operand, from, to);
  }
  SMRange range = {lparenLoc, operand->range.end};
  Expr *e = Expr_create(s->cur, EXPR_CAST, to, range, lparenLoc);
  e->u.cast.castKind = kind;
  e->u.cast.operand = operand;
  e->u.cast.writtenType = written;
  return Sema_finishExpr(e);
}
