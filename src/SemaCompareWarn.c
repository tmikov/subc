/// \file SemaCompareWarn.c
/// Clang 18's warnings on by default about comparisons whose result is always the same, or says
/// something else than it seems to: of an operand with itself, of two arrays, of a string literal,
/// of two enumeration types, of a floating value with a literal that its type does not have, given
/// when the operator is built (diagnoseTautologicalComparison(), CheckFloatComparison()); and with
/// an integer constant that is out of the range of the other side, given when the expression around
/// it is complete (CheckTautologicalComparison(), called from the walk of SemaExprConv.c).

#include "SemaExprInternal.h"

#include "GrowableBuffer.h"
#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Whether two operands are the same

/// Compare the objects two values are read from: names, members of members of a name or of the same
/// name's object, or elements.
///
/// \param a An lvalue.
/// \param b Another one.
/// \param work Receives two pairs of expressions that must be the same too, for elements.
/// \return whether they are the same as far as this goes.
static bool isSameObject(const Expr *a, const Expr *b, GrowableBuffer *work) {
  if (a->kind == EXPR_SUBSCRIPT && b->kind == EXPR_SUBSCRIPT) {
    const Expr *more[4] = {
        a->u.subscript.swapped ? a->u.subscript.rhs : a->u.subscript.lhs,
        b->u.subscript.swapped ? b->u.subscript.rhs : b->u.subscript.lhs,
        a->u.subscript.swapped ? a->u.subscript.lhs : a->u.subscript.rhs,
        b->u.subscript.swapped ? b->u.subscript.lhs : b->u.subscript.rhs,
    };
    bool literals = more[2]->kind == EXPR_INT_LITERAL && more[3]->kind == EXPR_INT_LITERAL;
    if (literals && Int128_ucmp(more[2]->u.intLiteral.value, more[3]->u.intLiteral.value))
      return false;
    GrowableBuffer_append(work, more, (literals ? 2 : 4) * sizeof(more[0]));
    return true;
  }
  while (a->kind == EXPR_MEMBER && b->kind == EXPR_MEMBER) {
    // A member that is not known, because of an error, is the same as none.
    if (!a->u.member.record.type || !b->u.member.record.type ||
        a->u.member.memberIndex != b->u.member.memberIndex ||
        !QualType_isSameUnqualified(a->u.member.record, b->u.member.record))
      return false;
    a = Sema_ignoreParenImpCasts(a->u.member.base);
    b = Sema_ignoreParenImpCasts(b->u.member.base);
  }
  return a->kind == EXPR_DECL_REF && b->kind == EXPR_DECL_REF &&
      a->u.declRef.decl->first == b->u.declRef.decl->first;
}

bool Sema_isSameOperand(const Expr *a, const Expr *b) {
  // The pairs still to compare, but for the one in a and b.
  GrowableBuffer work = {NULL, 0, 0};
  bool same = true;
  for (;;) {
    a = Expr_ignoreParensAndSelections(a);
    b = Expr_ignoreParensAndSelections(b);
    if (a->kind == EXPR_ENUM_CONST && b->kind == EXPR_ENUM_CONST) {
      same = a->u.enumConst.decl == b->u.enumConst.decl;
    } else {
      bool read = false;
      while (!read && same) {
        same = a->kind == EXPR_IMPLICIT_CAST && b->kind == EXPR_IMPLICIT_CAST &&
            a->u.cast.castKind == b->u.cast.castKind;
        if (!same)
          break;
        CastKind kind = a->u.cast.castKind;
        read = kind == CAST_LVALUE_TO_RVALUE || kind == CAST_ARRAY_TO_POINTER_DECAY ||
            kind == CAST_FUNCTION_TO_POINTER_DECAY;
        a = Expr_ignoreParensAndSelections(a->u.cast.operand);
        b = Expr_ignoreParensAndSelections(b->u.cast.operand);
      }
      same = same && isSameObject(a, b, &work);
    }
    if (!same || !work.used)
      break;
    const Expr *pair[2];
    work.used -= sizeof(pair);
    memcpy(pair, work.data + work.used, sizeof(pair));
    a = pair[0];
    b = pair[1];
  }
  GrowableBuffer_done(&work);
  return same;
}

// ---------------------------------------------------------------------------------------------
// The operands as they are written

/// \param e An operand, its parentheses and implicit conversions looked through.
/// \return whether it names an array that is somewhere (Clang's checkForArray()).
static bool isNamedArray(const Expr *e) {
  return e->kind == EXPR_DECL_REF && QualType_kind(e->type) == TY_ARRAY &&
      !Decl_isWeak(e->u.declRef.decl);
}

/// \param op A comparison.
/// \return whether it holds between equal values.
static bool holdsIfEqual(ExprOp op) {
  return op == EXPR_OP_EQ || op == EXPR_OP_LE || op == EXPR_OP_GE;
}

void Sema_warnTautologicalCompare(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs) {
  QualType lt = lhs->type;
  bool ordered = op != EXPR_OP_EQ && op != EXPR_OP_NE;
  QualType part = QualType_kind(lt) == TY_COMPLEX ? ComplexType_element(lt) : lt;
  if (!Sema_mayRun(s) || QualType_isRealFloatingType(part) || (ordered && Sema_isBlockPointer(lt)))
    return;
  const Expr *l = Sema_ignoreParenImpCasts(lhs), *r = Sema_ignoreParenImpCasts(rhs);
  const char *format = NULL, *result = NULL;
  if (Sema_isSameOperand(lhs, rhs)) {
    format = "self-comparison always evaluates to %s";
    result = holdsIfEqual(op) ? "true" : "false";
  } else if (isNamedArray(l) && isNamedArray(r)) {
    format = "array comparison always evaluates to %s";
    result = ordered ? "a constant" : op == EXPR_OP_EQ ? "false" : "true";
  }
  // A macro may be given anything.
  if (format && !Sema_isInMacro(s, lhs->range.start) && !Sema_isInMacro(s, rhs->range.start))
    Sema_warnWhenRun(s, NULL, opLoc, WARN_TAUTOLOGICAL_COMPARE, format, result);
  l = Sema_ignoreParenCasts(l);
  r = Sema_ignoreParenCasts(r);
  if ((l->kind == EXPR_STRING_LITERAL && !Sema_mayBeNullPointerConstant(s, r)) ||
      (r->kind == EXPR_STRING_LITERAL && !Sema_mayBeNullPointerConstant(s, l))) {
    Sema_warnWhenRun(
        s,
        NULL,
        opLoc,
        WARN_STRING_COMPARE,
        "result of comparison against a string literal is unspecified (use an explicit string "
        "comparison function instead)");
  }
}

void Sema_warnEnumCompare(Sema *s, SMLoc opLoc, QualType lt, QualType rt) {
  if (QualType_kind(lt) != TY_ENUM || QualType_kind(rt) != TY_ENUM ||
      QualType_isSameUnqualified(lt, rt) || !Sema_enumHasName(lt) || !Sema_enumHasName(rt))
    return;
  Sema_warning(
      s, opLoc, WARN_ENUM_COMPARE, "comparison of different enumeration types (%T and %T)", lt, rt);
}

/// \param s The state.
/// \param literal A side of `==` or `!=`, converted.
/// \param cast The other side.
/// \param from Receives the type \p cast converts from, if the result is true.
/// \return whether \p literal is a floating literal and \p cast converts a value of a floating type
///   that does not have the value of the literal.
static bool isLiteralLost(Sema *s, const Expr *literal, const Expr *cast, QualType *from) {
  literal = Expr_ignoreParensAndSelections(literal);
  cast = Expr_ignoreParensAndSelections(cast);
  if (literal->kind != EXPR_FLOAT_LITERAL ||
      (cast->kind != EXPR_CAST && cast->kind != EXPR_IMPLICIT_CAST))
    return false;
  QualType type = QualType_unqualified(QualType_canonical(cast->u.cast.operand->type));
  const ConstValue *v = literal->u.floatLiteral.value;
  if (!QualType_isRealFloatingType(type) || !ConstValue_isKnown(v))
    return false;
  const ConstFloat *value = ConstValue_float(v);
  ConstFloat there, back;
  ConstFloat_convert(value, ConstValue_floatFormat(s->types, type), &there);
  ConstFloat_convert(&there, ConstValue_floatFormat(s->types, literal->type), &back);
  *from = type;
  // Neither is unknown, nor a NaN, which no literal is.
  return ConstFloat_compare(value, &back) == CONST_FLOAT_LESS ||
      ConstFloat_compare(value, &back) == CONST_FLOAT_GREATER;
}

void Sema_warnFloatCompare(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  assert((op == EXPR_OP_EQ || op == EXPR_OP_NE) && "an order may hold");
  QualType from;
  if (!isLiteralLost(s, lhs, rhs, &from) && !isLiteralLost(s, rhs, lhs, &from))
    return;
  Sema_warning(
      s,
      opLoc,
      WARN_LITERAL_RANGE,
      "floating-point comparison is always %s; constant cannot be represented exactly in type %T",
      op == EXPR_OP_EQ ? "false" : "true",
      from);
}

// ---------------------------------------------------------------------------------------------
// The range of the values of an expression

/// A step of Sema_exprRange().
typedef struct RangeStep {
  /// The expression.
  const Expr *e;
  /// The width its value is truncated to.
  unsigned maxWidth;
  /// Whether the ranges of its operands are there, the last ones of the results: they are then to
  /// be combined.
  bool combine;
} RangeStep;

/// \param s The state.
/// \param t The type of an expression, atomic or complex perhaps.
/// \return the integer type its values, or their parts, have.
static QualType partType(QualType t) {
  t = QualType_canonical(QualType_valueType(t));
  if (QualType_kind(t) == TY_COMPLEX)
    t = QualType_canonical(ComplexType_element(t));
  return QualType_unqualified(t);
}

/// \param r A range.
/// \return its number of bits but the sign bit (Clang's valueBits()).
static unsigned valueBits(IntRange r) {
  return r.nonNegative ? r.width : r.width - 1;
}

/// \param bits A number of bits.
/// \param nonNegative Whether a value of so many bits and no sign is meant.
/// \return the range: a bit more for the sign if there is one.
static IntRange rangeOfBits(unsigned bits, bool nonNegative) {
  return (IntRange){bits + !nonNegative, nonNegative};
}

/// \param a A range.
/// \param b Another one.
/// \return one that has both.
static IntRange joinRanges(IntRange a, IntRange b) {
  unsigned bits = valueBits(a) > valueBits(b) ? valueBits(a) : valueBits(b);
  return rangeOfBits(bits, a.nonNegative && b.nonNegative);
}

/// \param op A binary operator that combines the ranges of its operands: `&`, `+`, `-`, `*`, `%`,
///   `^` or `|`, or `&=`.
/// \param approximate See Sema_exprRange().
/// \param a The range of the left operand.
/// \param b That of the right one.
/// \return that of the result, before it is truncated.
static IntRange combineRanges(ExprOp op, bool approximate, IntRange a, IntRange b) {
  unsigned bits = valueBits(a) > valueBits(b) ? valueBits(a) : valueBits(b);
  bool nonNegative = a.nonNegative && b.nonNegative;
  if (approximate && (op == EXPR_OP_ADD || op == EXPR_OP_SUB || op == EXPR_OP_MUL))
    return joinRanges(a, b);
  switch (op) {
  case EXPR_OP_AND:
  case EXPR_OP_AND_ASSIGN: {
    IntRange r = {a.width > b.width ? a.width : b.width, a.nonNegative || b.nonNegative};
    if (a.nonNegative && a.width < r.width)
      r.width = a.width;
    if (b.nonNegative && b.width < r.width)
      r.width = b.width;
    return r;
  }
  case EXPR_OP_ADD:
    return rangeOfBits(bits + 1, nonNegative);
  case EXPR_OP_SUB:
    return rangeOfBits(bits + !nonNegative, a.nonNegative && b.width == 0);
  case EXPR_OP_MUL:
    return rangeOfBits(
        valueBits(a) + valueBits(b) + (!a.nonNegative && !b.nonNegative), nonNegative);
  case EXPR_OP_REM:
    return rangeOfBits(valueBits(a) < valueBits(b) ? valueBits(a) : valueBits(b), a.nonNegative);
  default:
    return joinRanges(a, b);
  }
}

/// \param s The state.
/// \param v A known integer constant, complex perhaps.
/// \param maxWidth The width it is truncated to unless it is negative.
/// \return its range (Clang's GetValueRange()).
static IntRange constantRange(Sema *s, const ConstValue *v, unsigned maxWidth) {
  bool isSigned = TypeTable_isSignedInteger(s->types, partType(v->type));
  unsigned count = v->kind == CONST_VALUE_COMPLEX_INT ? 2 : 1;
  IntRange r[2];
  for (unsigned i = 0; i < count; ++i) {
    Int128 part = count == 2 ? ConstValue_complexInt(v, i) : ConstValue_int(v);
    if (!isSigned || !Int128_isNegative(part))
      part = Int128_truncate(part, maxWidth, false);
    r[i] = Sema_valueRange(part, isSigned && Int128_isNegative(part));
  }
  return count == 2 ? joinRanges(r[0], r[1]) : r[0];
}

/// \param s The state.
/// \param e A conditional operator with a second operand of its own.
/// \return the operand that it chooses if the condition has a value, else NULL.
static const Expr *chosenArm(Sema *s, const Expr *e) {
  bool truth;
  if (!Sema_truthForWarning(s, e->u.conditional.cond, &truth))
    return NULL;
  return truth ? e->u.conditional.lhs : e->u.conditional.rhs;
}

/// Narrow the range of the left operand of `>>`, `>>=` or `/` by the right one, if that is an
/// integer constant expression.
///
/// \param s The state.
/// \param e The operator.
/// \param maxWidth The width its value is truncated to.
/// \param r The range, narrowed.
/// \return whether the right operand is one, whose value is known.
static bool narrowRange(Sema *s, const Expr *e, unsigned maxWidth, IntRange *r) {
  bool divides = e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_DIV;
  const Expr *right = e->kind == EXPR_BINARY ? e->u.binary.rhs : e->u.assign.rhs;
  ConstValue v;
  if (!Sema_isIntegerConstantExpr(s, right, &v) || !ConstValue_isKnown(&v))
    return false;
  QualType type = partType(right->type);
  Int128 value = ConstValue_int(&v);
  if (!divides && TypeTable_isSignedInteger(s->types, type) && Int128_isNegative(value))
    return true;
  // As Clang takes a negative divisor: for its bits.
  value = Int128_truncate(value, Sema_typeRange(s, type).width, false);
  unsigned less = divides                                 ? Int128_bitLength(value) - 1
      : Int128_ucmp(value, Int128_fromU64(r->width)) >= 0 ? r->width
                                                          : (unsigned)value.lo;
  if (less >= r->width)
    r->width = r->nonNegative ? 0 : 1;
  else
    r->width -= less;
  if (divides && r->width > maxWidth)
    r->width = maxWidth;
  return true;
}

/// The first step into an expression.
///
/// \param s The state.
/// \param st The step.
/// \param enough See Sema_exprRange().
/// \param steps Receives the steps for its operands, and one to combine what they give.
/// \param out Receives the range if none is needed.
/// \return whether none is.
static bool
enterRange(Sema *s, RangeStep st, unsigned enough, GrowableBuffer *steps, IntRange *out) {
  const Expr *e = st.e;
  const Expr *first = NULL, *second = NULL;
  unsigned width = st.maxWidth;
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    ConstValue v;
    if (Sema_evaluateForWarning(s, e, FOLD_SIDE_EFFECTS, &v) &&
        (v.kind == CONST_VALUE_INT || v.kind == CONST_VALUE_COMPLEX_INT)) {
      *out = constantRange(s, &v, st.maxWidth);
      return true;
    }
    IntRange whole = Sema_typeRange(s, partType(e->type));
    *out = whole;
    const Expr *through = NULL;
    switch (e->kind) {
    case EXPR_IMPLICIT_CAST:
      if (e->u.cast.castKind == CAST_NOOP || e->u.cast.castKind == CAST_LVALUE_TO_RVALUE) {
        through = e->u.cast.operand;
      } else if (e->u.cast.castKind == CAST_INTEGRAL) {
        first = e->u.cast.operand;
        if (whole.width < width)
          width = whole.width;
      } else {
        return true;
      }
      break;
    case EXPR_CONDITIONAL:
      if (e->u.conditional.omitted)
        return true;
      through = chosenArm(s, e);
      if (!through) {
        first = e->u.conditional.lhs;
        second = e->u.conditional.rhs;
      }
      break;
    case EXPR_ASSIGN:
      if (whole.width <= enough)
        return true;
      if (e->u.assign.op == EXPR_OP_ASSIGN) {
        through = e->u.assign.rhs;
      } else if (e->u.assign.op == EXPR_OP_AND_ASSIGN) {
        first = e->u.assign.lhs;
        second = e->u.assign.rhs;
        width = whole.width;
      } else if (e->u.assign.op == EXPR_OP_SHR_ASSIGN) {
        first = e->u.assign.lhs;
      } else {
        return true;
      }
      break;
    case EXPR_BINARY: {
      ExprOp op = e->u.binary.op;
      if (op == EXPR_OP_LAND || op == EXPR_OP_LOR || ExprOp_isComparison(op)) {
        *out = (IntRange){1, true};
        return true;
      }
      if (op == EXPR_OP_SHL) {
        // `1 << n` is meant to be positive.
        const Expr *l = Sema_ignoreParenCasts(e->u.binary.lhs);
        if (l->kind == EXPR_INT_LITERAL &&
            Int128_ucmp(l->u.intLiteral.value, Int128_fromU64(1)) == 0)
          out->nonNegative = true;
        return true;
      }
      if (op == EXPR_OP_SUB && QualType_kind(e->u.binary.lhs->type) == TY_POINTER)
        return true;
      if (op == EXPR_OP_COMMA) {
        through = e->u.binary.rhs;
        break;
      }
      first = e->u.binary.lhs;
      if (op == EXPR_OP_SHR)
        break;
      second = e->u.binary.rhs;
      // Clang takes the width of both parts for that of a complex type.
      width =
          QualType_kind(QualType_valueType(e->type)) == TY_COMPLEX ? 2 * whole.width : whole.width;
      break;
    }
    case EXPR_UNARY:
      if (e->u.unary.op == EXPR_OP_LNOT) {
        *out = (IntRange){1, true};
        return true;
      }
      if (e->u.unary.op == EXPR_OP_DEREF || e->u.unary.op == EXPR_OP_ADDR)
        return true;
      through = e->u.unary.operand;
      break;
    case EXPR_OPAQUE_VALUE:
      through = e->u.opaque.source;
      break;
    default: {
      const RecordMember *bf = Expr_sourceBitField(e);
      if (bf)
        out->width = (unsigned)bf->bitWidth;
      return true;
    }
    }
    if (!through)
      break;
    e = through;
  }
  RangeStep more[3] = {{e, st.maxWidth, true}, {first, width, false}, {second, width, false}};
  // The left operand is taken first, so that the last result is the right one's.
  if (second) {
    more[1].e = second;
    more[2].e = first;
  }
  GrowableBuffer_append(steps, more, (second ? 3 : 2) * sizeof(more[0]));
  return false;
}

/// The range of an operator, from those of its operands.
///
/// \param s The state.
/// \param st The step.
/// \param approximate See Sema_exprRange().
/// \param r The ranges of the operands.
/// \return the range.
static IntRange leaveRange(Sema *s, RangeStep st, bool approximate, const IntRange *r) {
  const Expr *e = st.e;
  QualType type = partType(e->type);
  IntRange whole = Sema_typeRange(s, type), out = r[0];
  if (e->kind == EXPR_IMPLICIT_CAST) {
    if (out.width >= whole.width)
      return whole;
    out.nonNegative = out.nonNegative || whole.nonNegative;
    return out;
  }
  if (e->kind == EXPR_CONDITIONAL)
    return joinRanges(r[0], r[1]);
  ExprOp op = e->kind == EXPR_BINARY ? e->u.binary.op : e->u.assign.op;
  if (op == EXPR_OP_SHR || op == EXPR_OP_SHR_ASSIGN || op == EXPR_OP_DIV) {
    if (!narrowRange(s, e, st.maxWidth, &out) && op == EXPR_OP_DIV)
      out.nonNegative = out.nonNegative && r[1].nonNegative;
    return out;
  }
  out = combineRanges(op, approximate, r[0], r[1]);
  // The sign of a complex type is none for Clang.
  if (whole.nonNegative && QualType_kind(QualType_valueType(e->type)) != TY_COMPLEX)
    out.nonNegative = true;
  if (out.width > st.maxWidth)
    out.width = st.maxWidth;
  return out;
}

IntRange Sema_exprRange(Sema *s, const Expr *e, bool approximate, unsigned enough) {
  GrowableBuffer steps = {NULL, 0, 0}, results = {NULL, 0, 0};
  RangeStep st = {e, Sema_typeRange(s, partType(e->type)).width, false};
  IntRange r;
  for (;;) {
    bool done = true;
    if (st.combine) {
      size_t count = st.e->kind == EXPR_IMPLICIT_CAST ||
              (st.e->kind == EXPR_BINARY && st.e->u.binary.op == EXPR_OP_SHR) ||
              (st.e->kind == EXPR_ASSIGN && st.e->u.assign.op == EXPR_OP_SHR_ASSIGN)
          ? 1
          : 2;
      results.used -= count * sizeof(IntRange);
      r = leaveRange(s, st, approximate, (const IntRange *)(results.data + results.used));
    } else {
      done = enterRange(s, st, enough, &steps, &r);
    }
    if (!steps.used)
      break;
    if (done)
      GrowableBuffer_append(&results, &r, sizeof(r));
    steps.used -= sizeof(st);
    memcpy(&st, steps.data + steps.used, sizeof(st));
  }
  GrowableBuffer_done(&steps);
  GrowableBuffer_done(&results);
  return r;
}

// ---------------------------------------------------------------------------------------------
// Comparisons with a constant out of range

/// What a comparison with a constant gives for every value of a range.
typedef enum RangeVerdict {
  /// Not the same for all.
  RANGE_OPEN,
  /// False.
  RANGE_FALSE,
  /// True.
  RANGE_TRUE,
} RangeVerdict;

/// Compare the values of a range, converted to the type of a comparison, with a constant (Clang's
/// PromotedRange). Those of a signed range in an unsigned type leave a hole in the middle.
///
/// \param r The range.
/// \param width The width of the type.
/// \param isSigned Whether it is signed.
/// \param op The comparison, the constant on its right.
/// \param c The constant, of that type.
/// \param inRange Receives whether the constant is one of the values.
/// \return what it gives.
static RangeVerdict
compareRange(IntRange r, unsigned width, bool isSigned, ExprOp op, Int128 c, bool *inRange) {
  const Int128 zero = Int128_fromU64(0), one = Int128_fromU64(1);
  Int128 min = zero, max = zero;
  if (r.width > width || (isSigned && r.width == width))
    r = (IntRange){width, !isSigned};
  if (r.width) {
    unsigned bits = valueBits(r);
    // Bits past the 128th are lost.
    max = Int128_sub(bits < 128 ? Int128_shl(one, bits) : zero, one);
    if (!r.nonNegative)
      min = Int128_truncate(Int128_not(max), width, isSigned);
  }
  int (*compare)(Int128 a, Int128 b) = isSigned ? Int128_scmp : Int128_ucmp;
  int toMin = compare(c, min), toMax = compare(c, max);
  bool isEquality = op == EXPR_OP_EQ || op == EXPR_OP_NE;
  if (compare(min, max) > 0) {
    // The values are those from 0 to max and from min to the largest of the type.
    *inRange = toMin >= 0 || toMax <= 0;
    if (!*inRange)
      return op == EXPR_OP_EQ ? RANGE_FALSE : op == EXPR_OP_NE ? RANGE_TRUE : RANGE_OPEN;
    toMin = Int128_isZero(c) ? 0 : 1;
    toMax = Int128_isZero(Int128_truncate(Int128_not(c), width, false)) ? 0 : -1;
  } else {
    *inRange = toMin >= 0 && toMax <= 0;
  }
  if (isEquality) {
    if (*inRange && (toMin || toMax))
      return RANGE_OPEN;
    return *inRange == (op == EXPR_OP_EQ) ? RANGE_TRUE : RANGE_FALSE;
  }
  // Whether every value is less than the constant, and so on.
  bool less = toMax > 0, lessOrEqual = toMax >= 0, greater = toMin < 0, greaterOrEqual = toMin <= 0;
  switch (op) {
  case EXPR_OP_LT:
    return less ? RANGE_TRUE : greaterOrEqual ? RANGE_FALSE : RANGE_OPEN;
  case EXPR_OP_LE:
    return lessOrEqual ? RANGE_TRUE : greater ? RANGE_FALSE : RANGE_OPEN;
  case EXPR_OP_GT:
    return greater ? RANGE_TRUE : lessOrEqual ? RANGE_FALSE : RANGE_OPEN;
  default:
    assert(op == EXPR_OP_GE && "a comparison");
    return greaterOrEqual ? RANGE_TRUE : less ? RANGE_FALSE : RANGE_OPEN;
  }
}

/// \param op A comparison.
/// \return the one that gives the same with its operands exchanged.
static ExprOp exchanged(ExprOp op) {
  switch (op) {
  case EXPR_OP_LT:
    return EXPR_OP_GT;
  case EXPR_OP_GT:
    return EXPR_OP_LT;
  case EXPR_OP_LE:
    return EXPR_OP_GE;
  case EXPR_OP_GE:
    return EXPR_OP_LE;
  default:
    return op;
  }
}

/// Find the innermost macro that a location comes from (Clang's Lexer::getImmediateMacroName()): of
/// what is in an argument, the one it was in when it was given.
///
/// \param s The state.
/// \param loc A location.
/// \return its name; NULL if \p loc is in no expansion. Of what is in the arguments of too many
///   macros in each other, one of those.
static const UniqString *innermostMacro(Sema *s, SMLoc loc) {
  SourceExpansionInfo info, origin, invocation;
  if (!SourceMgr_getExpansionInfo(s->sm, loc, &info))
    return NULL;
  for (unsigned depth = 0; info.isArgument && depth < SEMA_MAX_EXPANSION_DEPTH &&
       SourceMgr_getExpansionInfo(s->sm, info.originLoc, &origin);
       ++depth) {
    // An argument written with the invocation itself, in one replacement list or in one argument,
    // is of no further macro.
    if (SourceMgr_getExpansionInfo(s->sm, info.invocationLoc, &invocation) &&
        invocation.line.start == origin.line.start && invocation.isArgument == origin.isArgument)
      break;
    info = origin;
  }
  return info.macroName;
}

/// \param s The state.
/// \param constant The constant side of a comparison, its implicit conversions looked through.
/// \return whether it may be another one elsewhere: an enumeration constant, or from a macro other
///   than those that name truth values (Clang's IsEnumConstOrFromMacro()).
static bool isNamedConstant(Sema *s, const Expr *constant) {
  if (constant->kind == EXPR_ENUM_CONST)
    return true;
  const UniqString *name = innermostMacro(s, constant->range.start);
  if (!name)
    return false;
  static const char *const truthValues[] = {"YES", "NO", "true", "false"};
  for (size_t i = 0; i < sizeof(truthValues) / sizeof(truthValues[0]); ++i) {
    if (strcmp(name->data, truthValues[i]) == 0)
      return false;
  }
  return true;
}

void Sema_checkConstantCompare(Sema *s, const Expr *e) {
  assert(e->kind == EXPR_BINARY && ExprOp_isComparison(e->u.binary.op) && "a comparison");
  const Expr *lhs = e->u.binary.lhs, *rhs = e->u.binary.rhs;
  QualType type = QualType_unqualified(QualType_canonical(lhs->type));
  if (!Sema_mayRun(s) || Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) ||
      !QualType_isIntegerType(type) || !QualType_isSameUnqualified(type, rhs->type))
    return;
  ConstValue v;
  bool constantOnRight = Sema_isIntegerConstantExpr(s, rhs, &v);
  ConstValue left;
  if (Sema_isIntegerConstantExpr(s, lhs, constantOnRight ? &left : &v) == constantOnRight ||
      !ConstValue_isKnown(&v))
    return;
  const Expr *constant = Sema_ignoreParenImpCasts(constantOnRight ? rhs : lhs);
  const Expr *other = constantOnRight ? lhs : rhs;
  // A `__builtin_constant_p` that may be 1 for Clang.
  if (Sema_hasUnknownValue(s, constant, FOLD_STRICT))
    return;
  // Another integer constant expression for Clang, perhaps, whose value subc does not know.
  if (!Expr_hasFlag(other, EXPR_FLAG_NEVER_CONSTANT) &&
      (Sema_hasUnknownValue(s, other, FOLD_STRICT) || Sema_mayBeIntegerConstantExpr(s, other)))
    return;
  other = Sema_ignoreParenImpCasts(other);
  if (QualType_kind(constant->type) == TY_ENUM &&
      QualType_isSameUnqualified(constant->type, other->type))
    return;
  // The qualifiers of an atomic object alone are dropped.
  QualType otherType =
      QualType_kind(other->type) == TY_ATOMIC ? QualType_valueType(other->type) : other->type;
  bool isTruth = Expr_hasFlag(other, EXPR_FLAG_BOOLEAN);
  bool isTruthOfOtherType = isTruth && QualType_kind(otherType) != TY_BOOL;
  IntRange range =
      isTruthOfOtherType ? (IntRange){1, true} : Sema_typeRange(s, partType(otherType));
  ExprOp op = constantOnRight ? e->u.binary.op : exchanged(e->u.binary.op);
  Int128 value = ConstValue_int(&v);
  IntRange common = Sema_typeRange(s, type);
  bool inRange, unused;
  RangeVerdict verdict =
      compareRange(range, common.width, !common.nonNegative, op, value, &inRange);
  // `u >= 0` is given by -Wtautological-unsigned-zero-compare alone, and so on.
  if (verdict == RANGE_OPEN || (inRange && (!isTruth || isNamedConstant(s, constant))))
    return;
  // Clang goes by the values of the expression first, of which there may be more.
  if (!isTruthOfOtherType) {
    range = Sema_exprRange(s, other, false, 0);
    if (compareRange(range, common.width, !common.nonNegative, op, value, &unused) == RANGE_OPEN)
      return;
  }
  char digits[INT128_DECIMAL_SIZE];
  Int128_toDecimal(value, !common.nonNegative, digits);
  StringBuffer text;
  StringBuffer_init(&text);
  if (constant->kind == EXPR_ENUM_CONST)
    StringBuffer_appendSprintf(&text, "'%s' (%s)", Decl_name(constant->u.enumConst.decl), digits);
  else
    StringBuffer_append(&text, digits);
  const char *result = verdict == RANGE_TRUE ? "true" : "false";
  WarningID id = inRange ? WARN_TAUTOLOGICAL_CONSTANT_COMPARE
                         : WARN_TAUTOLOGICAL_CONSTANT_OUT_OF_RANGE_COMPARE;
  if (isTruthOfOtherType) {
    Sema_warnWhenRun(
        s,
        e,
        e->loc,
        id,
        "result of comparison of constant %s with boolean expression is always %s",
        text.data,
        result);
  } else {
    Sema_warnWhenRun(
        s,
        e,
        e->loc,
        id,
        "result of comparison of constant %s with expression of type %T is always %s",
        text.data,
        otherType,
        result);
  }
  StringBuffer_done(&text);
}
