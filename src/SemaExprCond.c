/// \file SemaExprCond.c
/// The conditional operator (C11 6.5.15), GNU's without its second operand too, with Clang 18's
/// constraints and diagnostics: the type of its operands, the composite pointer types and the
/// mismatches.

#include "SemaExprInternal.h"

// ---------------------------------------------------------------------------------------------
// The conditional operator

/// Clang's checkConditionalPointerCompatibility(): two pointers (or two block pointers) of
/// different types give a pointer to the composite type of what they point to with the
/// qualifiers of both, both operands converted (BitCast); of incompatible types, `void *` with
/// the warning `pointer type mismatch ('T' and 'U')`.
///
/// \param s The state.
/// \param questionLoc The `?`.
/// \param lhs The second operand, replaced by its conversion.
/// \param rhs The third operand, replaced by its conversion.
/// \return the type.
static QualType pointerComposite(Sema *s, SMLoc questionLoc, Expr **lhs, Expr **rhs) {
  QualType lt = (*lhs)->type, rt = (*rhs)->type;
  if (QualType_isSame(lt, rt))
    return TypeTable_commonType(s->types, lt, rt);
  bool block = Sema_isBlockPointer(lt);
  QualType lp = block ? BlockPointerType_pointee(lt) : PointerType_pointeeAsWritten(lt);
  QualType rp = block ? BlockPointerType_pointee(rt) : PointerType_pointeeAsWritten(rt);
  // As in Clang, the qualifiers are dropped from the types as written: those of `const A`, `A` an
  // array type, but not those of the elements of `const int[2]`, which is not compatible with
  // `int[2]`.
  unsigned quals = QualType_elementQuals(lp) | QualType_elementQuals(rp);
  QualType ul = QualType_unqualified(lp), ur = QualType_unqualified(rp);
  if (!QualType_compatible(ul, ur)) {
    QualType vp = Sema_pointerTo(s, Sema_builtinType(s, TY_VOID));
    *lhs = Sema_implicitCast(s, *lhs, vp, CAST_BITCAST);
    *rhs = Sema_implicitCast(s, *rhs, vp, CAST_BITCAST);
    Sema_warning(
        s, questionLoc, WARN_POINTER_TYPE_MISMATCH, "pointer type mismatch (%T and %T)", lt, rt);
    return vp;
  }
  // Clang prefers the second operand's type.
  QualType pointee = QualType_withQuals(TypeTable_conditionalComposite(s->types, ur, ul), quals);
  QualType common = block ? TypeTable_blockPointer(s->types, pointee) : Sema_pointerTo(s, pointee);
  *lhs = Sema_implicitCast(s, *lhs, common, CAST_BITCAST);
  *rhs = Sema_implicitCast(s, *rhs, common, CAST_BITCAST);
  return common;
}

/// \param t A type.
/// \return whether it is an object or incomplete type: not a function type.
static bool isObjectOrIncomplete(QualType t) {
  return QualType_kind(t) != TY_FUNCTION;
}

/// The type of the conditional operator on two operands converted by Sema_usualUnaryConversion()
/// (C11 6.5.15p3-6, as Clang's CheckConditionalOperands() decides it in C), converting them to it:
/// arithmetic operands, the usual arithmetic conversions; the same structure, union or (GNU, as in
/// Clang) incomplete enumeration; `void` on either side (on one side Clang's extension `C99 forbids
/// conditional expressions with only one void side` at the other operand); a null pointer constant
/// and a pointer, the pointer's type; a pointer to `void` and an object pointer, `void *` with the
/// qualifiers of both; two pointers, their composite (see pointerComposite()); a block pointer and
/// `void *`, `void *`; a pointer and an integer, the pointer with the warning `pointer/integer type
/// mismatch in conditional expression ('T' and 'U')`; anything else `incompatible operand types
/// ('T' and 'U')`.
///
/// \param s The state.
/// \param questionLoc The `?`.
/// \param lhs The second operand, replaced by its conversion.
/// \param rhs The third operand, replaced by its conversion.
/// \param type Receives the type.
/// \return false after an error.
static bool conditionalType(Sema *s, SMLoc questionLoc, Expr **lhs, Expr **rhs, QualType *type) {
  QualType lt = (*lhs)->type, rt = (*rhs)->type;
  TypeKind lk = QualType_kind(lt), rk = QualType_kind(rt);
  if (QualType_isArithmeticType(lt) && QualType_isArithmeticType(rt)) {
    *type = Sema_usualArithmetic(s, lhs, rhs);
    // Either may be the value, so that a real one is made complex here.
    Sema_convertScalar(s, lhs, *type);
    Sema_convertScalar(s, rhs, *type);
    return true;
  }
  // An enumeration that comes here is incomplete.
  if ((lk == TY_STRUCT || lk == TY_UNION || lk == TY_ENUM) &&
      QualType_isSame(QualType_unqualified(lt), QualType_unqualified(rt))) {
    *type = TypeTable_commonType(s->types, QualType_unqualified(lt), QualType_unqualified(rt));
    return true;
  }
  if (lk == TY_VOID || rk == TY_VOID) {
    *type = QualType_isSame(lt, rt) ? TypeTable_commonType(s->types, lt, rt)
        : lk == TY_VOID             ? lt
                                    : rt;
    if (lk != TY_VOID)
      SourceMgr_reportWarning(
          s->sm,
          (*rhs)->range.start,
          WARN_CONDITIONAL_ONE_VOID,
          "C99 forbids conditional expressions with only one void side");
    if (rk != TY_VOID)
      SourceMgr_reportWarning(
          s->sm,
          (*lhs)->range.start,
          WARN_CONDITIONAL_ONE_VOID,
          "C99 forbids conditional expressions with only one void side");
    *lhs = Sema_implicitCast(s, *lhs, *type, CAST_TO_VOID);
    *rhs = Sema_implicitCast(s, *rhs, *type, CAST_TO_VOID);
    return true;
  }
  // C11 6.5.15p6: with a null pointer constant, the type of the other operand.
  if ((lk == TY_POINTER || lk == TY_BLOCK_POINTER) && Sema_isNullPointerConstant(s, *rhs)) {
    *type = lt;
    *rhs = Sema_implicitCast(s, *rhs, lt, CAST_NULL_TO_POINTER);
    return true;
  }
  if ((rk == TY_POINTER || rk == TY_BLOCK_POINTER) && Sema_isNullPointerConstant(s, *lhs)) {
    *type = rt;
    *lhs = Sema_implicitCast(s, *lhs, rt, CAST_NULL_TO_POINTER);
    return true;
  }
  if (lk == TY_BLOCK_POINTER || rk == TY_BLOCK_POINTER) {
    if (lk == TY_BLOCK_POINTER && rk == TY_BLOCK_POINTER) {
      *type = pointerComposite(s, questionLoc, lhs, rhs);
      return true;
    }
    if (Sema_isVoidPointer(lt) || Sema_isVoidPointer(rt)) {
      *type = Sema_pointerTo(s, Sema_builtinType(s, TY_VOID));
      *lhs = Sema_implicitCast(s, *lhs, *type, CAST_BITCAST);
      *rhs = Sema_implicitCast(s, *rhs, *type, CAST_BITCAST);
      return true;
    }
    Sema_error(s, questionLoc, "incompatible operand types (%T and %T)", lt, rt);
    return false;
  }
  if (lk == TY_POINTER && rk == TY_POINTER) {
    QualType lp = PointerType_pointeeAsWritten(lt), rp = PointerType_pointeeAsWritten(rt);
    // A pointer to `void` and an object pointer: `void *` with the qualifiers of both.
    if (QualType_kind(lp) == TY_VOID && isObjectOrIncomplete(rp)) {
      *type = Sema_pointerTo(s, QualType_withQuals(lp, QualType_elementQuals(rp)));
      *lhs = Sema_implicitCast(s, *lhs, *type, CAST_NOOP);
      *rhs = Sema_implicitCast(s, *rhs, *type, CAST_BITCAST);
      return true;
    }
    if (QualType_kind(rp) == TY_VOID && isObjectOrIncomplete(lp)) {
      *type = Sema_pointerTo(s, QualType_withQuals(rp, QualType_elementQuals(lp)));
      *lhs = Sema_implicitCast(s, *lhs, *type, CAST_BITCAST);
      *rhs = Sema_implicitCast(s, *rhs, *type, CAST_NOOP);
      return true;
    }
    *type = pointerComposite(s, questionLoc, lhs, rhs);
    return true;
  }
  // GCC's pointer/integer mismatch, softened.
  if (lk == TY_POINTER && QualType_isIntegerType(rt)) {
    Sema_warning(
        s,
        questionLoc,
        WARN_CONDITIONAL_TYPE_MISMATCH,
        "pointer/integer type mismatch in conditional expression (%T and %T)",
        lt,
        rt);
    *type = lt;
    *rhs = Sema_implicitCast(s, *rhs, lt, CAST_INTEGRAL_TO_POINTER);
    return true;
  }
  if (rk == TY_POINTER && QualType_isIntegerType(lt)) {
    Sema_warning(
        s,
        questionLoc,
        WARN_CONDITIONAL_TYPE_MISMATCH,
        "pointer/integer type mismatch in conditional expression (%T and %T)",
        lt,
        rt);
    *type = rt;
    *lhs = Sema_implicitCast(s, *lhs, rt, CAST_INTEGRAL_TO_POINTER);
    return true;
  }
  Sema_error(s, questionLoc, "incompatible operand types (%T and %T)", lt, rt);
  return false;
}

/// \param s The state.
/// \param cond The condition of a `?:`, converted.
/// \param questionLoc The `?`.
/// \return whether it is a scalar; else it is an error.
static bool checkCondition(Sema *s, const Expr *cond, SMLoc questionLoc) {
  if (Sema_isScalarType(cond->type))
    return true;
  Sema_error(
      s, questionLoc, "used type %T where arithmetic or pointer type is required", cond->type);
  return false;
}

/// Sema_actOnConditional() for three operands.
///
/// \param s The state.
/// \param cond The condition.
/// \param questionLoc The `?`.
/// \param lhs The second operand.
/// \param colonLoc The `:`.
/// \param rhs The third operand.
/// \return the node, or NULL after an error.
static Expr *
checkedConditional(Sema *s, Expr *cond, SMLoc questionLoc, Expr *lhs, SMLoc colonLoc, Expr *rhs) {
  if (Expr_isUnchecked(cond) || Expr_isUnchecked(lhs) || Expr_isUnchecked(rhs))
    return Sema_uncheckedConditional(s, cond, questionLoc, lhs, colonLoc, rhs);
  if (!Sema_checkUnevaluatedOperand(s, lhs) || !Sema_checkUnevaluatedOperand(s, rhs))
    return NULL;
  cond = Sema_usualUnaryConversion(s, cond);
  if (!cond || !checkCondition(s, cond, questionLoc))
    return NULL;
  lhs = Sema_usualUnaryConversion(s, lhs);
  rhs = lhs ? Sema_usualUnaryConversion(s, rhs) : NULL;
  if (!rhs)
    return NULL;
  QualType type;
  if (!conditionalType(s, questionLoc, &lhs, &rhs, &type))
    return NULL;
  // Clang's CheckBoolLikeConversion() of the condition, once the whole expression is valid.
  Sema_warnCondition(s, cond);
  if (QualType_kind(cond->type) == TY_POINTER)
    Sema_warnAlwaysNonNull(s, cond, NULL_POINTER_NONE, false, questionLoc, true);
  Expr *e = Expr_create(s->cur, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = lhs;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnConditional(
    Sema *s,
    Expr *cond,
    SMLoc questionLoc,
    Expr *lhs,
    SMLoc colonLoc,
    Expr *rhs) {
  if (!cond || !lhs || !rhs)
    return NULL;
  Expr *e = checkedConditional(s, cond, questionLoc, lhs, colonLoc, rhs);
  return e ? e : Sema_recoveryOver(s, (Expr *[]){cond, lhs, rhs}, 3);
}

Expr *Sema_opaqueValue(Sema *s, Expr *source) {
  Expr *e = Expr_create(s->cur, EXPR_OPAQUE_VALUE, source->type, source->range, source->loc);
  e->category = source->category;
  e->u.opaque.source = source;
  return Sema_finishExpr(e);
}

/// Sema_actOnGnuConditional() for two operands.
///
/// \param s The state.
/// \param cond The condition.
/// \param questionLoc The `?`.
/// \param colonLoc The `:`.
/// \param rhs The third operand.
/// \return the node, or NULL after an error.
static Expr *
checkedGnuConditional(Sema *s, Expr *cond, SMLoc questionLoc, SMLoc colonLoc, Expr *rhs) {
  // The value of the condition, converted as an operand, is the second operand.
  cond = Sema_usualUnaryConversion(s, cond);
  if (!cond)
    return NULL;
  if (Expr_isUnchecked(cond) || Expr_isUnchecked(rhs))
    return Sema_uncheckedConditional(s, cond, questionLoc, NULL, colonLoc, rhs);
  if (!Sema_checkUnevaluatedOperand(s, rhs) || !checkCondition(s, cond, questionLoc))
    return NULL;
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!rhs)
    return NULL;
  Expr *lhs = Sema_opaqueValue(s, cond);
  QualType type;
  if (!conditionalType(s, questionLoc, &lhs, &rhs, &type))
    return NULL;
  Expr *e = Expr_create(s->cur, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = lhs;
  e->u.conditional.omitted = true;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnGnuConditional(Sema *s, Expr *cond, SMLoc questionLoc, SMLoc colonLoc, Expr *rhs) {
  SourceMgr_reportWarning(
      s->sm,
      colonLoc,
      WARN_GNU_CONDITIONAL_OMITTED,
      "use of GNU ?: conditional expression extension, omitting middle operand");
  if (!cond || !rhs)
    return NULL;
  Expr *e = checkedGnuConditional(s, cond, questionLoc, colonLoc, rhs);
  return e ? e : Sema_recoveryOver(s, (Expr *[]){cond, rhs}, 2);
}
