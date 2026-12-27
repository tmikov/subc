/// \file SemaExprBinary.c
/// The binary operators (C11 6.5.5-6.5.14, 6.5.17) and the conditional operator (6.5.15) with
/// Clang 18's constraints and diagnostics: pointer arithmetic (`void *` and function pointers as
/// GNU extensions, incomplete types, incompatible pointers subtracted), pointer comparisons
/// (distinct pointer types, pointers and integers, null pointer constants, block pointers), the
/// conditional operator's composite pointer types and its mismatches, a string plus an integer,
/// and, in evaluated expressions, divisions by zero and shift counts out of range.

#include "PP.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "StringBuffer.h"

#include <assert.h>

/// \param t A type.
/// \return whether it is a pointer type.
static bool isPointer(QualType t) {
  return QualType_kind(t) == TY_POINTER;
}

/// \param t A type.
/// \return whether it is a block pointer type.
static bool isBlockPointer(QualType t) {
  return QualType_kind(t) == TY_BLOCK_POINTER;
}

/// \param t A type.
/// \return whether it is a pointer to a function.
static bool isFunctionPointer(QualType t) {
  return isPointer(t) && QualType_kind(PointerType_pointee(t)) == TY_FUNCTION;
}

/// \param t A type.
/// \return whether it is a pointer to `void`, qualified or not.
static bool isVoidPointer(QualType t) {
  return isPointer(t) && QualType_kind(PointerType_pointee(t)) == TY_VOID;
}

/// \return a NULL type.
static QualType noType(void) {
  QualType none = {NULL, 0};
  return none;
}

/// \param e An operand.
/// \return \p e without the implicit conversions around it (Clang's getSubExprAsWritten()).
static const Expr *asWritten(const Expr *e) {
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  return e;
}

/// Report operands of the wrong types for a binary operator: Clang's `invalid operands to
/// binary expression ('T1' and 'T2')`, with the types of the operands as written, before their
/// conversions (an array, not the pointer it decays to).
///
/// \param s The state.
/// \param loc The operator.
/// \param lhs The left operand.
/// \param rhs The right operand.
static void invalidOperands(Sema *s, SMLoc loc, const Expr *lhs, const Expr *rhs) {
  Sema_error(
      s,
      loc,
      "invalid operands to binary expression (%T and %T)",
      asWritten(lhs)->type,
      asWritten(rhs)->type);
}

// ---------------------------------------------------------------------------------------------
// Pointer arithmetic

/// Report arithmetic on pointers to `void`: Clang's extension `arithmetic on a pointer to void
/// is a GNU extension` (`on pointers to void` for two).
///
/// \param s The state.
/// \param loc The operator.
/// \param two Whether both operands are such pointers.
static void warnVoidArithmetic(Sema *s, SMLoc loc, bool two) {
  SourceMgr_reportWarning(
      s->sm,
      loc,
      WARN_GNU_POINTER_ARITH,
      two ? "arithmetic on pointers to void is a GNU extension"
          : "arithmetic on a pointer to void is a GNU extension");
}

/// Report arithmetic on pointers to functions: Clang's extension `arithmetic on a pointer to the
/// function type 'T' is a GNU extension` (`on pointers to the function type 'T'` for two of one
/// type, `on pointers to function types 'T' and 'U'` for two of two).
///
/// \param s The state.
/// \param loc The operator.
/// \param a The pointer's type.
/// \param b The other pointer's type, or a NULL type for one pointer.
static void warnFunctionArithmetic(Sema *s, SMLoc loc, QualType a, QualType b) {
  QualType fa = Sema_pointee(s, a);
  if (!b.type) {
    Sema_warning(
        s,
        loc,
        WARN_GNU_POINTER_ARITH,
        "arithmetic on a pointer to the function type %T is a GNU extension",
        fa);
  } else if (QualType_isSame(QualType_unqualified(a), QualType_unqualified(b))) {
    Sema_warning(
        s,
        loc,
        WARN_GNU_POINTER_ARITH,
        "arithmetic on pointers to the function type %T is a GNU extension",
        fa);
  } else {
    Sema_warning(
        s,
        loc,
        WARN_GNU_POINTER_ARITH,
        "arithmetic on pointers to function types %T and %T is a GNU extension",
        fa,
        Sema_pointee(s, b));
  }
}

/// Report arithmetic on a pointer to an incomplete type, unless the type is complete: Clang's
/// error `arithmetic on a pointer to an incomplete type 'T'` with the note at its declaration.
///
/// \param s The state.
/// \param loc The operator.
/// \param pointer The pointer's type.
/// \return false after the error.
static bool checkCompletePointee(Sema *s, SMLoc loc, QualType pointer) {
  QualType pointee = Sema_pointee(s, pointer);
  if (QualType_isComplete(pointee))
    return true;
  Sema_errorIncomplete(
      s, loc, pointee, "arithmetic on a pointer to an incomplete type %T", pointee);
  return false;
}

bool Sema_checkArithmeticPointer(Sema *s, SMLoc loc, QualType pointer) {
  QualType pointee = PointerType_pointee(pointer);
  if (Sema_isVoidObject(pointee)) {
    warnVoidArithmetic(s, loc, false);
    return true;
  }
  if (QualType_kind(pointee) == TY_FUNCTION) {
    warnFunctionArithmetic(s, loc, pointer, noType());
    return true;
  }
  return checkCompletePointee(s, loc, pointer);
}

/// Clang's checkArithmeticBinOpPointerOperands() for the difference of two pointers.
///
/// \param s The state.
/// \param loc The operator.
/// \param lhs The left pointer's type.
/// \param rhs The right pointer's type.
/// \return false after an error.
static bool checkPointerDifference(Sema *s, SMLoc loc, QualType lhs, QualType rhs) {
  bool lv = Sema_isVoidObject(PointerType_pointee(lhs));
  bool rv = Sema_isVoidObject(PointerType_pointee(rhs));
  if (lv || rv) {
    warnVoidArithmetic(s, loc, lv && rv);
    return true;
  }
  bool lf = isFunctionPointer(lhs), rf = isFunctionPointer(rhs);
  if (lf || rf) {
    if (lf && rf)
      warnFunctionArithmetic(s, loc, lhs, rhs);
    else
      warnFunctionArithmetic(s, loc, lf ? lhs : rhs, noType());
    return true;
  }
  return checkCompletePointee(s, loc, lhs) && checkCompletePointee(s, loc, rhs);
}

/// \param e An expression.
/// \return \p e with its implicit conversions looked through.
static const Expr *ignoreImpCasts(const Expr *e) {
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  return e;
}

/// Report a note at \p loc after a warning, both dropped together.
///
/// \param s The state.
/// \param id The warning.
/// \param loc Where both go.
/// \param msg The warning's text.
/// \param note The note's text.
static void warnWithNote(Sema *s, WarningID id, SMLoc loc, const char *msg, const char *note) {
  DiagnosticInfo n = {.kind = DIAG_KIND_NOTE, .message = note, .primaryLoc = loc};
  Sema_reportWithNotes(s, id, loc, msg, &n, 1);
}

/// Clang's diagnoseStringPlusInt() and diagnoseStringPlusChar(): a string literal plus an
/// integer, `adding 'int' to a string does not append to the string`, and a pointer to a
/// character type plus a character constant, `adding 'char' to a string pointer does not append
/// to the string`, each with the note `use array indexing to silence this warning`.
///
/// \param s The state.
/// \param opLoc The `+`.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
static void warnStringPlus(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  const Expr *str = ignoreImpCasts(lhs), *index = rhs;
  if (str->kind != EXPR_STRING_LITERAL) {
    str = ignoreImpCasts(rhs);
    index = lhs;
  }
  StringBuffer msg;
  StringBuffer_init(&msg);
  if (str->kind == EXPR_STRING_LITERAL && QualType_isIntegerType(index->type) &&
      !Expr_hasFlag(index, EXPR_FLAG_VALUE_UNKNOWN)) {
    StringBuffer_append(&msg, "adding ");
    QualType_printQuoted(ignoreImpCasts(index)->type, &msg);
    StringBuffer_append(&msg, " to a string does not append to the string");
    warnWithNote(
        s, WARN_STRING_PLUS_INT, opLoc, msg.data, "use array indexing to silence this warning");
    StringBuffer_clear(&msg);
  }
  const Expr *chr = ignoreImpCasts(rhs), *ref = lhs;
  if (chr->kind != EXPR_CHAR_LITERAL) {
    chr = ignoreImpCasts(lhs);
    ref = rhs;
  }
  if (chr->kind == EXPR_CHAR_LITERAL && isPointer(ref->type)) {
    TypeKind pk = QualType_kind(PointerType_pointee(ref->type));
    const Target *target = TypeTable_target(s->types);
    bool charType = pk == TY_CHAR || pk == TY_SCHAR || pk == TY_UCHAR ||
        QualType_isSame(PointerType_pointee(ref->type), Sema_targetIntType(s, target->wcharType)) ||
        QualType_isSame(PointerType_pointee(ref->type),
                        Sema_targetIntType(s, target->char16Type)) ||
        QualType_isSame(PointerType_pointee(ref->type), Sema_targetIntType(s, target->char32Type));
    if (charType) {
      // A character constant whose value fits a `char` is a `char`, whatever its prefix (in C
      // the types of all of them are integer types, not character types).
      QualType ct = chr->type;
      if (Int128_ucmp(chr->u.intLiteral.value, Int128_fromU64(255)) <= 0)
        ct = Sema_builtinType(s, TY_CHAR);
      StringBuffer_append(&msg, "adding ");
      QualType_printQuoted(ct, &msg);
      StringBuffer_append(&msg, " to a string pointer does not append to the string");
      warnWithNote(
          s, WARN_STRING_PLUS_CHAR, opLoc, msg.data, "use array indexing to silence this warning");
    }
  }
  StringBuffer_done(&msg);
}

/// The type of an additive operator with a pointer operand (C11 6.5.6), as Clang checks it: a
/// pointer plus or minus an integer is of the pointer's type (see Sema_checkArithmeticPointer();
/// a null pointer to a character type plus an integer is a GNU extension); the difference of two
/// pointers to compatible types is ptrdiff_t, of others Clang's error `'T' and 'U' are not
/// pointers to compatible types`. The left operand of a compound assignment is an object that
/// gets the result: an atomic one must hold a pointer and the other operand be an integer (C11
/// 6.5.16.2p1), where Clang's error is about the operands.
///
/// \param s The state.
/// \param op EXPR_OP_ADD or EXPR_OP_SUB.
/// \param opLoc The operator.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
/// \param compound Whether it is the operation of a compound assignment.
/// \param type Receives the type, or a NULL type after an error.
/// \return false if the operands are not of these forms (invalid operands, not reported).
static bool pointerArithmetic(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs,
    bool compound,
    QualType *type) {
  bool lp = isPointer(lhs->type), rp = isPointer(rhs->type);
  *type = noType();
  if (compound && rp && QualType_kind(asWritten(lhs)->type) == TY_ATOMIC)
    return false;
  if (op == EXPR_OP_SUB && lp && rp) {
    QualType a = PointerType_pointee(lhs->type), b = PointerType_pointee(rhs->type);
    if (!QualType_compatibleUnqualified(a, b)) {
      Sema_error(s, opLoc, "%T and %T are not pointers to compatible types", lhs->type, rhs->type);
      return true;
    }
    if (checkPointerDifference(s, opLoc, lhs->type, rhs->type))
      *type = Sema_targetIntType(s, TypeTable_target(s->types)->ptrdiffType);
    return true;
  }
  const Expr *ptr = lhs, *index = rhs;
  if (!lp) {
    if (op != EXPR_OP_ADD || !rp)
      return false;
    ptr = rhs;
    index = lhs;
  }
  if (!QualType_isIntegerType(index->type))
    return false;
  if (op == EXPR_OP_ADD) {
    // The GNU idiom of an integer as an address, `(char *)0 + n`.
    const Expr *p = ptr;
    while (p->kind == EXPR_PAREN || p->kind == EXPR_CAST || p->kind == EXPR_IMPLICIT_CAST)
      p = p->kind == EXPR_PAREN ? p->u.paren.sub : p->u.cast.operand;
    TypeKind pk = QualType_kind(PointerType_pointee(ptr->type));
    if (Sema_isNullPointerConstant(s, p) && (pk == TY_CHAR || pk == TY_SCHAR || pk == TY_UCHAR)) {
      SourceMgr_reportWarning(
          s->sm,
          opLoc,
          WARN_GNU_NULL_POINTER_ARITH,
          "arithmetic on a null pointer treated as a cast from integer to pointer is a GNU "
          "extension");
    }
  }
  if (Sema_checkArithmeticPointer(s, opLoc, ptr->type))
    *type = ptr->type;
  return true;
}

// ---------------------------------------------------------------------------------------------
// What operators do when they run

/// Clang's DiagnoseBadDivideOrRemainderValues(), in an evaluated expression: a right operand that
/// folds to 0, `division by zero is undefined` (`remainder by zero`).
///
/// \param s The state.
/// \param opLoc The operator.
/// \param rhs The right operand, converted.
/// \param isDiv Whether it is `/`.
static void warnDivisionByZero(Sema *s, SMLoc opLoc, const Expr *rhs, bool isDiv) {
  ConstValue v;
  if (!Sema_isEvaluatedContext(s) || !QualType_isIntegerType(rhs->type) ||
      !Sema_foldConstant(s, rhs, &v) || !Int128_isZero(ConstValue_int(&v)))
    return;
  SourceMgr_reportWarning(
      s->sm,
      opLoc,
      WARN_DIVISION_BY_ZERO,
      isDiv ? "division by zero is undefined" : "remainder by zero is undefined");
}

/// Clang's DiagnoseBadShiftValues(): in an evaluated expression, a count that folds to a negative
/// value, `shift count is negative`, or to the width of the left operand's type or more, `shift
/// count >= width of type`, and the negative left operand of `<<`, `shifting a negative signed
/// value is undefined`; then, in any expression, a signed `<<` whose result loses bits (see
/// Sema_warnShiftOverflow()).
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc The operator.
/// \param lhs The promoted left operand.
/// \param rhs The promoted right operand.
static void warnShift(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  ConstValue count;
  if (!Sema_foldConstant(s, rhs, &count))
    return;
  Int128 c = ConstValue_int(&count);
  bool evaluated = Sema_isEvaluatedContext(s);
  if (TypeTable_isSignedInteger(s->types, count.type) && Int128_isNegative(c)) {
    if (evaluated)
      SourceMgr_reportWarning(s->sm, opLoc, WARN_SHIFT_COUNT_NEGATIVE, "shift count is negative");
    return;
  }
  unsigned width = TypeTable_intWidth(s->types, QualType_kind(lhs->type));
  if (Int128_ucmp(c, Int128_fromU64(width)) >= 0) {
    if (evaluated)
      SourceMgr_reportWarning(
          s->sm, opLoc, WARN_SHIFT_COUNT_OVERFLOW, "shift count >= width of type");
    return;
  }
  if (op != EXPR_OP_SHL)
    return;
  ConstValue left;
  if (TypeTable_isSignedInteger(s->types, lhs->type) && Sema_foldConstant(s, lhs, &left) &&
      Int128_isNegative(ConstValue_int(&left))) {
    if (evaluated) {
      SourceMgr_reportWarning(
          s->sm, opLoc, WARN_SHIFT_NEGATIVE_VALUE, "shifting a negative signed value is undefined");
    }
    return;
  }
  Sema_warnShiftOverflow(s, opLoc, lhs, rhs);
}

// ---------------------------------------------------------------------------------------------
// Comparisons

/// \param s The state.
/// \param name A name.
/// \return whether a macro of that name is defined where the parser is.
static bool isMacroDefined(Sema *s, const char *name) {
  const UniqString *u = StringTable_getString(s->strings, StringRef_fromCString(name));
  return u->userData[PP_IDENT_SLOT] != NULL;
}

/// Clang's CheckPtrComparisonWithNullChar(): a pointer compared for equality with a character
/// constant 0 or a cast of 0 to `char`: `comparing a pointer to a null character constant; did
/// you mean to compare to NULL?` (`(void *)0` when NULL is not a macro), at the constant.
///
/// \param s The state.
/// \param e The operand that may be such a constant, converted.
/// \param other The other operand, converted.
static void warnNullCharCompare(Sema *s, const Expr *e, const Expr *other) {
  if (!isPointer(other->type) && !isBlockPointer(other->type))
    return;
  if (isPointer(e->type) || Sema_nullPointerKind(s, e) != NULL_POINTER_ZERO_EXPRESSION)
    return;
  e = ignoreImpCasts(e);
  bool nullChar = false;
  if (e->kind == EXPR_CHAR_LITERAL)
    nullChar = Int128_isZero(e->u.intLiteral.value);
  else if (e->kind == EXPR_CAST)
    nullChar = QualType_kind(e->type) == TY_CHAR;
  if (!nullChar)
    return;
  SourceMgr_reportWarning(
      s->sm,
      e->loc,
      WARN_POINTER_COMPARE,
      "comparing a pointer to a null character constant; did you mean to compare to %s?",
      isMacroDefined(s, "NULL") ? "NULL" : "(void *)0");
}

/// The operands of a comparison, converted by Sema_defaultConversion(), as Clang's
/// CheckCompareOperands() checks and converts them in C: arithmetic operands by the usual
/// arithmetic conversions, not complex ones in `<`, `>`, `<=` and `>=`; two pointers, with
/// `comparison of distinct pointer types ('T' and 'U')` for incompatible types (but `void *`
/// against an object pointer in `==` and `!=`; against a function pointer the extension `equality
/// comparison between function pointer and void pointer`), `ordered comparison of function pointers
/// ('T' and 'U')` first for function pointers in `<`, the right one converted to the left one's
/// type unless the left one is a null pointer constant; a pointer and an integer, `comparison
/// between pointer and integer ('T' and 'U')`
/// (`ordered ...`, and for a null pointer constant in `<` the extension `ordered comparison
/// between pointer and zero ('T' and 'U') is an extension`), the integer converted to the
/// pointer; block pointers in `==` and `!=`, `comparison of distinct block types ('T' and 'U')` for
/// incompatible ones or another pointer than `void *`.
///
/// \param s The state.
/// \param op The comparison.
/// \param opLoc The operator.
/// \param lhsp The left operand, replaced by its conversion.
/// \param rhsp The right operand, replaced by its conversion.
/// \return the type, `int`; a NULL type for invalid operands (not reported).
static QualType checkCompare(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhsp, Expr **rhsp) {
  Expr *lhs = *lhsp, *rhs = *rhsp;
  QualType intType = Sema_builtinType(s, TY_INT);
  bool ordered = op != EXPR_OP_EQ && op != EXPR_OP_NE;
  if (!ordered) {
    warnNullCharCompare(s, lhs, rhs);
    warnNullCharCompare(s, rhs, lhs);
  }
  Sema_warnLogicalNot(s, op, lhs, rhs);
  QualType lt = lhs->type, rt = rhs->type;
  if (QualType_isArithmeticType(lt) && QualType_isArithmeticType(rt)) {
    *lhsp = Sema_usualUnaryConversion(s, lhs);
    *rhsp = Sema_usualUnaryConversion(s, rhs);
    QualType common = Sema_usualArithmetic(s, lhsp, rhsp);
    // Complex values have no order (C11 6.5.8p2).
    if (ordered && QualType_kind(common) == TY_COMPLEX)
      return (QualType){NULL, 0};
    return intType;
  }
  NullPointerKind lk = Sema_nullPointerKind(s, lhs), rk = Sema_nullPointerKind(s, rhs);
  bool lnull = lk != NULL_POINTER_NONE, rnull = rk != NULL_POINTER_NONE;
  if (!ordered && lnull != rnull)
    Sema_warnAlwaysNonNull(s, rnull ? lhs : rhs, op == EXPR_OP_EQ, NULL);
  if (ordered && isFunctionPointer(lt) && isFunctionPointer(rt)) {
    Sema_warning(
        s,
        opLoc,
        WARN_ORDERED_COMPARE_FUNCTION_POINTERS,
        "ordered comparison of function pointers (%T and %T)",
        lt,
        rt);
  }
  bool lint = QualType_isIntegerType(lt), rint = QualType_isIntegerType(rt);
  if (!(lint && !lnull) && !(rint && !rnull) && isPointer(lt) && isPointer(rt)) {
    QualType lp = PointerType_pointee(lt), rp = PointerType_pointee(rt);
    if (QualType_compatibleUnqualified(lp, rp)) {
      // Compatible.
    } else if (!ordered && (QualType_kind(lp) == TY_VOID || QualType_kind(rp) == TY_VOID)) {
      if ((QualType_kind(lp) == TY_FUNCTION || QualType_kind(rp) == TY_FUNCTION) && !lnull &&
          !rnull) {
        Sema_warning(
            s,
            opLoc,
            WARN_FUNCTION_VOID_POINTER_COMPARE,
            "equality comparison between function pointer and void pointer (%T and %T)",
            lt,
            rt);
      }
    } else {
      Sema_warning(
          s,
          opLoc,
          WARN_COMPARE_DISTINCT_POINTER_TYPES,
          "comparison of distinct pointer types (%T and %T)",
          lt,
          rt);
    }
    if (!QualType_isSame(lp, rp)) {
      if (lnull && !rnull)
        *lhsp = Sema_implicitCast(s, lhs, rt, CAST_BITCAST);
      else
        *rhsp = Sema_implicitCast(s, rhs, lt, CAST_BITCAST);
    }
    return intType;
  }
  if (!ordered && (lnull || rnull)) {
    if (lnull && isPointer(rt)) {
      *lhsp = Sema_implicitCast(s, lhs, rt, CAST_NULL_TO_POINTER);
      return intType;
    }
    if (rnull && isPointer(lt)) {
      *rhsp = Sema_implicitCast(s, rhs, lt, CAST_NULL_TO_POINTER);
      return intType;
    }
  }
  if (!ordered && isBlockPointer(lt) && isBlockPointer(rt)) {
    if (!lnull && !rnull &&
        !QualType_compatible(BlockPointerType_pointee(lt), BlockPointerType_pointee(rt)))
      Sema_error(s, opLoc, "comparison of distinct block types (%T and %T)", lt, rt);
    *rhsp = Sema_implicitCast(s, rhs, lt, CAST_BITCAST);
    return intType;
  }
  if (!ordered &&
      ((isBlockPointer(lt) && isPointer(rt)) || (isPointer(lt) && isBlockPointer(rt)))) {
    if (!lnull && !rnull && !isVoidPointer(lt) && !isVoidPointer(rt))
      Sema_error(s, opLoc, "comparison of distinct block types (%T and %T)", lt, rt);
    if (lnull && !rnull)
      *lhsp = Sema_implicitCast(s, lhs, rt, CAST_BITCAST);
    else
      *rhsp = Sema_implicitCast(s, rhs, lt, CAST_BITCAST);
    return intType;
  }
  if ((isPointer(lt) && rint) || (lint && isPointer(rt))) {
    if ((lnull && lint) || (rnull && rint)) {
      if (ordered) {
        Sema_warning(
            s,
            opLoc,
            WARN_ORDERED_POINTER_ZERO_COMPARE,
            "ordered comparison between pointer and zero (%T and %T) is an extension",
            lt,
            rt);
      }
    } else {
      Sema_warning(
          s,
          opLoc,
          ordered ? WARN_ORDERED_POINTER_INTEGER_COMPARE : WARN_POINTER_INTEGER_COMPARE,
          ordered ? "ordered comparison between pointer and integer (%T and %T)"
                  : "comparison between pointer and integer (%T and %T)",
          lt,
          rt);
    }
    if (lint)
      *lhsp =
          Sema_implicitCast(s, lhs, rt, lnull ? CAST_NULL_TO_POINTER : CAST_INTEGRAL_TO_POINTER);
    else
      *rhsp =
          Sema_implicitCast(s, rhs, lt, rnull ? CAST_NULL_TO_POINTER : CAST_INTEGRAL_TO_POINTER);
    return intType;
  }
  if (!ordered && rnull && isBlockPointer(lt) && rint) {
    *rhsp = Sema_implicitCast(s, rhs, lt, CAST_NULL_TO_POINTER);
    return intType;
  }
  if (!ordered && lnull && lint && isBlockPointer(rt)) {
    *lhsp = Sema_implicitCast(s, lhs, rt, CAST_NULL_TO_POINTER);
    return intType;
  }
  return noType();
}

// ---------------------------------------------------------------------------------------------
// The binary operators

/// Make a binary operator node.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param type Its type.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
/// \return the node.
static Expr *makeBinary(Sema *s, ExprOp op, SMLoc opLoc, QualType type, Expr *lhs, Expr *rhs) {
  Expr *e = Expr_create(s->alloc, EXPR_BINARY, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.binary.op = op;
  e->u.binary.lhs = lhs;
  e->u.binary.rhs = rhs;
  return Sema_finishExpr(e);
}

/// The operands of a binary operator other than the comma and the comparisons (C11
/// 6.5.5-6.5.14), converted by Sema_usualUnaryConversion(): checks their types (arithmetic,
/// integer, scalar, or the pointer forms of the additive operators), converts them as the
/// operator does, and gives the type of the result, with Clang's warnings about the operands
/// (but for a compound assignment those about the forms of the operands, `2 ^ 3`, `!x & y`, a
/// string plus an integer). An operand of the wrong type is Clang's `invalid operands to binary
/// expression ('T1' and 'T2')` at the operator.
///
/// \param s The state.
/// \param op The operator, from EXPR_OP_MUL to EXPR_OP_LOR.
/// \param opLoc Where it is.
/// \param lhsp The left operand, replaced by its conversion.
/// \param rhsp The right operand, replaced by its conversion.
/// \param compound Whether it is the operation of a compound assignment.
/// \return the type of the result; a NULL type after an error.
static QualType
checkOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhsp, Expr **rhsp, bool compound) {
  Expr *lhs = *lhsp, *rhs = *rhsp;
  QualType type = noType();
  bool arith = QualType_isArithmeticType(lhs->type) && QualType_isArithmeticType(rhs->type);
  bool integers = QualType_isIntegerType(lhs->type) && QualType_isIntegerType(rhs->type);
  bool reported = false;
  switch (op) {
  case EXPR_OP_MUL:
  case EXPR_OP_DIV:
    if (!arith)
      break;
    type = Sema_usualArithmetic(s, &lhs, &rhs);
    if (op == EXPR_OP_DIV)
      warnDivisionByZero(s, opLoc, rhs, true);
    break;
  case EXPR_OP_ADD:
  case EXPR_OP_SUB:
    if (arith) {
      type = Sema_usualArithmetic(s, &lhs, &rhs);
      break;
    }
    if (op == EXPR_OP_ADD && !compound)
      warnStringPlus(s, opLoc, lhs, rhs);
    reported = pointerArithmetic(s, op, opLoc, lhs, rhs, compound, &type);
    break;
  case EXPR_OP_REM:
  case EXPR_OP_AND:
  case EXPR_OP_XOR:
  case EXPR_OP_OR:
    if (op == EXPR_OP_AND && !compound)
      Sema_warnLogicalNot(s, op, lhs, rhs);
    if (!integers)
      break;
    type = Sema_usualArithmetic(s, &lhs, &rhs);
    if (op == EXPR_OP_REM)
      warnDivisionByZero(s, opLoc, rhs, false);
    if (op == EXPR_OP_XOR && !compound)
      Sema_warnXorAsPow(s, opLoc, lhs, rhs);
    break;
  case EXPR_OP_SHL:
  case EXPR_OP_SHR:
    if (!integers)
      break;
    type = lhs->type;
    warnShift(s, op, opLoc, lhs, rhs);
    break;
  case EXPR_OP_LAND:
  case EXPR_OP_LOR:
    if (!Sema_isScalarType(lhs->type) || !Sema_isScalarType(rhs->type))
      break;
    type = Sema_builtinType(s, TY_INT);
    break;
  default:
    assert(false && "not an arithmetic binary operator");
    break;
  }
  *lhsp = lhs;
  *rhsp = rhs;
  if (!type.type && !reported)
    invalidOperands(s, opLoc, lhs, rhs);
  return type;
}

QualType Sema_checkCompoundOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhs, Expr **rhs) {
  return checkOperands(s, op, opLoc, lhs, rhs, true);
}

/// Sema_actOnBinary() for two operands.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param lhs The left operand.
/// \param rhs The right operand.
/// \return the node, or NULL after an error.
static Expr *checkedBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  Sema_warnPrecedence(s, op, opLoc, lhs, rhs);
  if (Expr_isUnchecked(lhs) || Expr_isUnchecked(rhs))
    return Sema_uncheckedBinary(s, op, opLoc, lhs, rhs);
  Sema_checkArrayAccess(s, lhs);
  Sema_checkArrayAccess(s, rhs);
  if (op == EXPR_OP_COMMA) {
    lhs = Sema_defaultConversion(s, lhs);
    rhs = Sema_defaultConversion(s, rhs);
    if (!lhs || !rhs)
      return NULL;
    Sema_warnUnusedLeft(s, lhs);
    return makeBinary(s, op, opLoc, rhs->type, lhs, rhs);
  }
  if (ExprOp_isComparison(op)) {
    Expr *l = Sema_defaultConversion(s, lhs), *r = Sema_defaultConversion(s, rhs);
    if (!l || !r)
      return NULL;
    QualType type = checkCompare(s, op, opLoc, &l, &r);
    if (!type.type) {
      invalidOperands(s, opLoc, l, r);
      return NULL;
    }
    return makeBinary(s, op, opLoc, type, l, r);
  }
  if (op == EXPR_OP_LAND || op == EXPR_OP_LOR)
    Sema_warnConstantLogicalOperand(s, op, opLoc, lhs, rhs);
  lhs = Sema_usualUnaryConversion(s, lhs);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!lhs || !rhs)
    return NULL;
  QualType type = checkOperands(s, op, opLoc, &lhs, &rhs, false);
  if (!type.type)
    return NULL;
  return makeBinary(s, op, opLoc, type, lhs, rhs);
}

Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!lhs || !rhs)
    return NULL;
  Expr *e = checkedBinary(s, op, opLoc, lhs, rhs);
  return e ? e : Sema_recoveryOver(s, (Expr *[]){lhs, rhs}, 2);
}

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
  bool block = isBlockPointer(lt);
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
  QualType pointee = QualType_withQuals(TypeTable_composite(s->types, ur, ul), quals);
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

/// The type of the conditional operator on two operands converted by
/// Sema_usualUnaryConversion() (C11 6.5.15p3-6, as Clang's CheckConditionalOperands() decides
/// it in C), converting them to it: arithmetic operands, the usual arithmetic conversions; the
/// same structure or union; `void` on either side (on one side Clang's extension `C99 forbids
/// conditional expressions with only one void side` at the other operand); a null pointer
/// constant and a pointer, the pointer's type; a pointer to `void` and an object pointer, `void *`
/// with the qualifiers of both; two pointers, their composite (see pointerComposite()); a block
/// pointer and `void *`, `void *`; a pointer and an integer, the pointer with the warning
/// `pointer/integer type mismatch in conditional expression ('T' and 'U')`; anything else
/// `incompatible operand types ('T' and 'U')`.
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
  if ((lk == TY_STRUCT || lk == TY_UNION) &&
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
    if (isVoidPointer(lt) || isVoidPointer(rt)) {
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
  Sema_warnCondition(s, cond);
  cond = Sema_usualUnaryConversion(s, cond);
  lhs = Sema_usualUnaryConversion(s, lhs);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!cond || !lhs || !rhs)
    return NULL;
  if (!Sema_isScalarType(cond->type)) {
    Sema_error(
        s, questionLoc, "used type %T where arithmetic or pointer type is required", cond->type);
    return NULL;
  }
  QualType type;
  if (!conditionalType(s, questionLoc, &lhs, &rhs, &type))
    return NULL;
  // Clang's CheckBoolLikeConversion() of the condition: an address used as a truth value.
  if (QualType_kind(cond->type) == TY_POINTER)
    Sema_warnAlwaysNonNull(s, cond, -1, questionLoc);
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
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
  // The condition's value, converted, is the second operand: only the third is converted here.
  cond = Sema_usualUnaryConversion(s, cond);
  if (!cond)
    return NULL;
  if (Expr_isUnchecked(cond) || Expr_isUnchecked(rhs))
    return Sema_uncheckedConditional(s, cond, questionLoc, NULL, colonLoc, rhs);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!rhs)
    return NULL;
  if (!Sema_isScalarType(cond->type)) {
    Sema_error(
        s, questionLoc, "used type %T where arithmetic or pointer type is required", cond->type);
    return NULL;
  }
  Expr *middle = cond;
  QualType type;
  if (!conditionalType(s, questionLoc, &middle, &rhs, &type))
    return NULL;
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = NULL;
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
