/// \file ConstValue.c
/// The operators of C on constant values: integers in the target's widths and real floating
/// values (computed by `ConstFloat.c`), with the problems Clang 18's constant evaluator notes
/// (`HandleOverflow`, `handleIntIntBinOp`, `handleFloatFloatBinOp`, `HandleFloatToIntCast` and
/// the unary operators of its `IntExprEvaluator` and `FloatExprEvaluator`), and the unknown
/// values of the formats this host lacks. The complex values are in `ConstComplex.c`.

#include "ConstValueInternal.h"

#include <assert.h>
#include <string.h>

IntInfo ConstValue_intInfo(TypeTable *tt, QualType t) {
  TypeKind kind = QualType_kind(t);
  if (kind == TY_ENUM)
    kind = QualType_kind(EnumType_compatibleType(t));
  assert(kind >= TY_BOOL && kind <= TY_UINT128 && "an integer type");
  IntInfo info = {TypeTable_intWidth(tt, kind), !TypeTable_isUnsignedKind(tt, kind)};
  return info;
}

#ifndef NDEBUG
/// \param t A type.
/// \return whether it is an integer type that the integer promotions leave alone: `int` or a
///   type of greater rank.
static bool isPromotedInteger(QualType t) {
  TypeKind kind = QualType_kind(t);
  return kind >= TY_INT && kind <= TY_UINT128;
}
#endif

void ConstValue_setInt(ConstValue *out, TypeTable *tt, QualType type, Int128 value) {
  IntInfo info = ConstValue_intInfo(tt, type);
  memset(out, 0, sizeof(*out));
  out->type = type;
  out->kind = CONST_VALUE_INT;
  out->known = true;
  out->u.i = Int128_truncate(value, info.width, info.isSigned);
}

void ConstValue_setResult(
    ConstValue *out,
    ConstDetail *d,
    TypeTable *tt,
    QualType type,
    Int128 value) {
  ConstValue_setInt(out, tt, type, value);
  d->type = type;
}

TargetFloatFormat ConstValue_floatFormat(TypeTable *tt, QualType type) {
  const Target *target = TypeTable_target(tt);
  switch (QualType_kind(type)) {
  case TY_FLOAT16:
    return TARGET_FLOAT_IEEE_HALF;
  case TY_FLOAT:
    return target->floatFormat;
  case TY_DOUBLE:
    return target->doubleFormat;
  case TY_LDOUBLE:
    return target->longDoubleFormat;
  default:
    break;
  }
  assert(false && "a real floating type");
  return target->doubleFormat;
}

/// Set \p out to an unknown value of type \p type.
///
/// \param out The value to set.
/// \param tt The table that made \p type.
/// \param type An arithmetic type.
/// \param cause The floating type whose format this host lacks.
static void setUnknown(ConstValue *out, TypeTable *tt, QualType type, QualType cause) {
  memset(out, 0, sizeof(*out));
  out->type = type;
  out->known = false;
  out->unknownCause = cause;
  if (QualType_isRealFloatingType(type)) {
    out->kind = CONST_VALUE_FLOAT;
    out->u.f.format = ConstValue_floatFormat(tt, type);
    out->u.f.cls = CONST_FLOAT_UNKNOWN;
  } else if (QualType_kind(type) == TY_COMPLEX) {
    QualType elem = ComplexType_element(type);
    if (QualType_isRealFloatingType(elem)) {
      out->kind = CONST_VALUE_COMPLEX_FLOAT;
      for (unsigned i = 0; i < 2; ++i) {
        out->u.cf[i].format = ConstValue_floatFormat(tt, elem);
        out->u.cf[i].cls = CONST_FLOAT_UNKNOWN;
      }
    } else {
      out->kind = CONST_VALUE_COMPLEX_INT;
    }
  } else {
    assert(QualType_isIntegerType(type) && "an arithmetic type");
    out->kind = CONST_VALUE_INT;
  }
}

void ConstValue_detailInit(ConstDetail *d) {
  memset(d, 0, sizeof(*d));
  d->hasValue = true;
}

ConstProblem ConstValue_setProblem(ConstDetail *d, ConstProblem p, bool undefined) {
  d->problem = p;
  d->undefined = undefined;
  return p;
}

ConstProblem ConstValue_notEvaluable(
    ConstValue *out,
    ConstDetail *d,
    TypeTable *tt,
    QualType type,
    QualType cause) {
  setUnknown(out, tt, type, cause);
  d->type = type;
  d->floatType = cause;
  return ConstValue_setProblem(d, CONST_PROBLEM_NOT_EVALUABLE, false);
}

/// Set \p out to the floating result of an operation, and the type in its detail. A result of
/// class CONST_FLOAT_UNKNOWN makes an unknown value.
///
/// \param out The value to set.
/// \param d The operation's detail.
/// \param tt The table that made \p type.
/// \param type A real floating type, the type of the result.
/// \param f The value, in the format of \p type.
static void
setFloatResult(ConstValue *out, ConstDetail *d, TypeTable *tt, QualType type, const ConstFloat *f) {
  ConstValue_initFloat(out, tt, type, f);
  d->type = type;
}

/// \param width A width, 1 to 128.
/// \return the smallest value of a signed type of that width, sign-extended.
static Int128 signedMin(unsigned width) {
  return Int128_truncate(Int128_shl(Int128_fromU64(1), width - 1), width, true);
}

void ConstValue_initInt(ConstValue *v, TypeTable *tt, QualType type, Int128 value) {
  ConstValue_setInt(v, tt, type, value);
}

void ConstValue_initUnknown(ConstValue *v, TypeTable *tt, QualType type, QualType cause) {
  assert(QualType_isRealFloatingType(cause) && "a real floating type");
  setUnknown(v, tt, type, cause);
}

void ConstValue_initAggregate(ConstValue *v, TypeTable *tt, QualType type) {
  (void)tt;
  memset(v, 0, sizeof(*v));
  v->type = type;
  v->known = false;
  v->kind = CONST_VALUE_INT;
}

Int128 ConstValue_int(const ConstValue *v) {
  assert(v->kind == CONST_VALUE_INT && v->known && "a known integer");
  return v->u.i;
}

QualType ConstValue_type(const ConstValue *v) {
  return v->type;
}

bool ConstValue_isKnown(const ConstValue *v) {
  return v->known;
}

void ConstValue_initFloat(ConstValue *v, TypeTable *tt, QualType type, const ConstFloat *f) {
  assert(QualType_isRealFloatingType(type) && "a real floating type");
  assert(f->format == ConstValue_floatFormat(tt, type) && "the format of the type");
  if (f->cls == CONST_FLOAT_UNKNOWN || !ConstFloat_canFold(f->format)) {
    setUnknown(v, tt, type, type);
    return;
  }
  ConstFloat copy = *f;
  memset(v, 0, sizeof(*v));
  v->type = type;
  v->kind = CONST_VALUE_FLOAT;
  v->known = true;
  v->u.f = copy;
}

const ConstFloat *ConstValue_float(const ConstValue *v) {
  assert(v->kind == CONST_VALUE_FLOAT && v->known && "a known floating value");
  return &v->u.f;
}

bool ConstValue_isComplex(const ConstValue *v) {
  return v->kind == CONST_VALUE_COMPLEX_INT || v->kind == CONST_VALUE_COMPLEX_FLOAT;
}

bool ConstValue_floatLiteralFitsInteger(TypeTable *tt, const ConstValue *literal, QualType to) {
  assert(literal->kind == CONST_VALUE_FLOAT && literal->known && "a known floating value");
  // `_Bool` is an unsigned type of one bit here.
  IntInfo info = ConstValue_intInfo(tt, to);
  Int128 ignored;
  return ConstFloat_toInt(&literal->u.f, info.width, info.isSigned, &ignored);
}

/// Apply a unary operator to a known real floating value.
///
/// \param tt The table that made the operand's type.
/// \param op The operator.
/// \param a The operand.
/// \param out Receives the result (may be \p a).
/// \param detail Receives what the operation reports.
/// \return the problem.
static ConstProblem
floatUnary(TypeTable *tt, ConstOp op, const ConstValue *a, ConstValue *out, ConstDetail *detail) {
  QualType type = a->type;
  ConstFloat r;
  switch (op) {
  case CONST_OP_LNOT:
    ConstValue_setResult(
        out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(ConstFloat_isZero(&a->u.f)));
    return CONST_PROBLEM_NONE;
  case CONST_OP_NEG:
    // A NaN keeps its payload and is not a problem.
    ConstFloat_neg(&a->u.f, &r);
    break;
  case CONST_OP_REAL:
    r = a->u.f;
    break;
  case CONST_OP_IMAG:
    memset(&r, 0, sizeof(r));
    r.format = a->u.f.format;
    r.cls = CONST_FLOAT_ZERO;
    break;
  default:
    assert(false && "not a unary operator of real floating values");
    return CONST_PROBLEM_NONE;
  }
  setFloatResult(out, detail, tt, type, &r);
  return CONST_PROBLEM_NONE;
}

ConstProblem ConstValue_unary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    ConstValue *out,
    ConstDetail *detail) {
  ConstValue_detailInit(detail);
  if (!a->known) {
    QualType type = op == CONST_OP_LNOT ? TypeTable_builtin(tt, TY_INT)
        : ConstValue_isComplex(a) && (op == CONST_OP_REAL || op == CONST_OP_IMAG)
        ? ComplexType_element(a->type)
        : a->type;
    return ConstValue_notEvaluable(out, detail, tt, type, a->unknownCause);
  }
  if (ConstValue_isComplex(a))
    return ConstValue_complexUnary(tt, op, a, out, detail);
  if (a->kind == CONST_VALUE_FLOAT)
    return floatUnary(tt, op, a, out, detail);
  QualType type = a->type;
  Int128 x = a->u.i;
  switch (op) {
  case CONST_OP_LNOT:
    ConstValue_setResult(
        out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(Int128_isZero(x)));
    return CONST_PROBLEM_NONE;
  case CONST_OP_REAL:
    ConstValue_setResult(out, detail, tt, type, x);
    return CONST_PROBLEM_NONE;
  case CONST_OP_IMAG:
    ConstValue_setResult(out, detail, tt, type, Int128_fromU64(0));
    return CONST_PROBLEM_NONE;
  case CONST_OP_NOT:
    assert(isPromotedInteger(type) && "~ takes a promoted operand");
    ConstValue_setResult(out, detail, tt, type, Int128_not(x));
    return CONST_PROBLEM_NONE;
  case CONST_OP_NEG: {
    assert(isPromotedInteger(type) && "- takes a promoted operand");
    IntInfo info = ConstValue_intInfo(tt, type);
    ConstValue_setResult(out, detail, tt, type, Int128_neg(x));
    if (!info.isSigned)
      return CONST_PROBLEM_NONE;
    Int256 exact = Int256_neg(Int256_fromInt128(x, true));
    if (Int256_equals(Int256_fromInt128(out->u.i, true), exact))
      return CONST_PROBLEM_NONE;
    detail->exact = exact;
    return ConstValue_setProblem(detail, CONST_PROBLEM_OVERFLOW, true);
  }
  default:
    assert(false && "not a unary operator of integers");
    return CONST_PROBLEM_NONE;
  }
}

/// Apply `<<` or `>>` as Clang's evaluator does: a negative count shifts the other way, a count
/// at or above the width is clamped to width - 1, and the first problem found is noted, as
/// Clang notes only the first of the problems that keep a value.
///
/// \param tt The table that made the operands' types.
/// \param op CONST_OP_SHL or CONST_OP_SHR.
/// \param a The left operand, of a promoted integer type.
/// \param b The count, of a promoted integer type.
/// \param out Receives the result, of the type of \p a.
/// \param detail Receives the problem and its data.
/// \return the problem.
static ConstProblem shift(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  assert(isPromotedInteger(a->type) && isPromotedInteger(b->type) && "promoted operands");
  QualType type = a->type;
  IntInfo info = ConstValue_intInfo(tt, type);
  IntInfo countInfo = ConstValue_intInfo(tt, b->type);
  Int128 x = a->u.i, count = b->u.i;
  bool left = op == CONST_OP_SHL;
  ConstProblem p = CONST_PROBLEM_NONE;

  if (countInfo.isSigned && Int128_isNegative(count)) {
    detail->operand = count;
    detail->operandSigned = true;
    p = CONST_PROBLEM_SHIFT_NEGATIVE_COUNT;
    // Negated in the count's own width: the smallest value stays negative, and as an unsigned
    // count it is then too large.
    count = Int128_truncate(Int128_neg(count), countInfo.width, true);
    left = !left;
  }
  bool tooLarge = Int128_ucmp(count, Int128_fromU64(info.width - 1)) > 0;
  unsigned amount = tooLarge ? info.width - 1 : (unsigned)count.lo;
  if (tooLarge && p == CONST_PROBLEM_NONE) {
    detail->operand = count;
    detail->operandSigned = countInfo.isSigned;
    detail->width = info.width;
    p = CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE;
  }

  Int128 r;
  if (left) {
    if (!tooLarge && info.isSigned && p == CONST_PROBLEM_NONE) {
      if (Int128_isNegative(x)) {
        detail->operand = x;
        detail->operandSigned = true;
        p = CONST_PROBLEM_SHIFT_NEGATIVE_VALUE;
      } else if (amount && !Int128_isZero(Int128_lshr(x, info.width - amount))) {
        // Set bits reach bit width or above, beyond the sign bit.
        detail->exact = Int256_shl(Int256_fromInt128(x, true), amount);
        detail->exactBits = Int256_significantBits(detail->exact);
        detail->width = info.width;
        p = CONST_PROBLEM_SHIFT_DISCARDS_BITS;
      }
    }
    r = Int128_shl(x, amount);
  } else {
    r = info.isSigned ? Int128_ashr(x, amount) : Int128_lshr(x, amount);
  }
  ConstValue_setResult(out, detail, tt, type, r);
  return ConstValue_setProblem(detail, p, false);
}

/// \param op An operator.
/// \return whether it is a comparison, whose result is an `int`.
static bool isComparison(ConstOp op) {
  switch (op) {
  case CONST_OP_LT:
  case CONST_OP_GT:
  case CONST_OP_LE:
  case CONST_OP_GE:
  case CONST_OP_EQ:
  case CONST_OP_NE:
    return true;
  default:
    return false;
  }
}

/// Apply an arithmetic or comparison operator to two known real floating values of the same
/// type, as Clang's `handleFloatFloatBinOp` does: a division by zero is noted as such (and is
/// undefined if its result is a NaN), any other NaN result is noted and undefined.
///
/// \param tt The table that made the operands' type.
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (may be \p a or \p b).
/// \param detail Receives what the operation reports.
/// \return the problem.
static ConstProblem floatBinary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  QualType type = a->type;
  if (isComparison(op)) {
    // Both are known, so of a format this host folds.
    ConstFloatCmp c = ConstFloat_compare(&a->u.f, &b->u.f);
    assert(c != CONST_FLOAT_NOT_COMPARED && "known operands are compared");
    bool r = op == CONST_OP_LT ? c == CONST_FLOAT_LESS
        : op == CONST_OP_GT    ? c == CONST_FLOAT_GREATER
        : op == CONST_OP_LE    ? c == CONST_FLOAT_LESS || c == CONST_FLOAT_EQUAL
        : op == CONST_OP_GE    ? c == CONST_FLOAT_GREATER || c == CONST_FLOAT_EQUAL
        : op == CONST_OP_EQ    ? c == CONST_FLOAT_EQUAL
                               : c != CONST_FLOAT_EQUAL;
    ConstValue_setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(r));
    return CONST_PROBLEM_NONE;
  }
  bool divByZero = op == CONST_OP_DIV && ConstFloat_isZero(&b->u.f);
  ConstFloat r;
  switch (op) {
  case CONST_OP_ADD:
    ConstFloat_add(&a->u.f, &b->u.f, &r);
    break;
  case CONST_OP_SUB:
    ConstFloat_sub(&a->u.f, &b->u.f, &r);
    break;
  case CONST_OP_MUL:
    ConstFloat_mul(&a->u.f, &b->u.f, &r);
    break;
  case CONST_OP_DIV:
    ConstFloat_div(&a->u.f, &b->u.f, &r);
    break;
  default:
    assert(false && "not a binary operator of real floating values");
    return CONST_PROBLEM_NONE;
  }
  setFloatResult(out, detail, tt, type, &r);
  bool nan = r.cls == CONST_FLOAT_NAN;
  if (divByZero)
    return ConstValue_setProblem(detail, CONST_PROBLEM_FLOAT_DIV_BY_ZERO, nan);
  if (nan)
    return ConstValue_setProblem(detail, CONST_PROBLEM_FLOAT_NAN, true);
  return CONST_PROBLEM_NONE;
}

ConstProblem ConstValue_binary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  ConstValue_detailInit(detail);
  if (!a->known || !b->known) {
    // With one real operand of a complex operator, the result has the complex operand's type.
    QualType type = isComparison(op)                          ? TypeTable_builtin(tt, TY_INT)
        : !ConstValue_isComplex(a) && ConstValue_isComplex(b) ? b->type
                                                              : a->type;
    return ConstValue_notEvaluable(
        out, detail, tt, type, !a->known ? a->unknownCause : b->unknownCause);
  }
  if (ConstValue_isComplex(a) || ConstValue_isComplex(b))
    return ConstValue_complexBinary(tt, op, a, b, out, detail);
  if (a->kind == CONST_VALUE_FLOAT) {
    assert(QualType_kind(a->type) == QualType_kind(b->type) && "operands of the same type");
    return floatBinary(tt, op, a, b, out, detail);
  }
  if (op == CONST_OP_SHL || op == CONST_OP_SHR)
    return shift(tt, op, a, b, out, detail);
  assert(QualType_kind(a->type) == QualType_kind(b->type) && "operands of the same type");
  assert(isPromotedInteger(a->type) && "promoted operands");

  QualType type = a->type;
  IntInfo info = ConstValue_intInfo(tt, type);
  Int128 x = a->u.i, y = b->u.i;
  switch (op) {
  case CONST_OP_ADD:
  case CONST_OP_SUB:
  case CONST_OP_MUL: {
    Int256 wx = Int256_fromInt128(x, info.isSigned), wy = Int256_fromInt128(y, info.isSigned);
    Int256 exact = op == CONST_OP_ADD ? Int256_add(wx, wy)
        : op == CONST_OP_SUB          ? Int256_sub(wx, wy)
                                      : Int128_mulWide(x, y, info.isSigned);
    ConstValue_setResult(out, detail, tt, type, Int256_low128(exact));
    if (!info.isSigned || Int256_equals(Int256_fromInt128(out->u.i, true), exact))
      return CONST_PROBLEM_NONE;
    detail->exact = exact;
    return ConstValue_setProblem(detail, CONST_PROBLEM_OVERFLOW, true);
  }
  case CONST_OP_DIV:
  case CONST_OP_REM: {
    if (Int128_isZero(y)) {
      ConstValue_setResult(out, detail, tt, type, Int128_fromU64(0));
      detail->hasValue = false;
      return ConstValue_setProblem(detail, CONST_PROBLEM_DIV_BY_ZERO, false);
    }
    if (info.isSigned && Int128_ucmp(y, Int128_fromS64(-1)) == 0 &&
        Int128_ucmp(x, signedMin(info.width)) == 0) {
      // The quotient wraps to MIN, the remainder is 0.
      ConstValue_setResult(out, detail, tt, type, op == CONST_OP_DIV ? x : Int128_fromU64(0));
      detail->exact = Int256_neg(Int256_fromInt128(x, true));
      return ConstValue_setProblem(detail, CONST_PROBLEM_DIV_OVERFLOW, true);
    }
    Int128 quot, rem;
    if (info.isSigned)
      Int128_sdivmod(x, y, &quot, &rem);
    else
      Int128_udivmod(x, y, &quot, &rem);
    ConstValue_setResult(out, detail, tt, type, op == CONST_OP_DIV ? quot : rem);
    return CONST_PROBLEM_NONE;
  }
  case CONST_OP_AND:
    ConstValue_setResult(out, detail, tt, type, Int128_and(x, y));
    return CONST_PROBLEM_NONE;
  case CONST_OP_OR:
    ConstValue_setResult(out, detail, tt, type, Int128_or(x, y));
    return CONST_PROBLEM_NONE;
  case CONST_OP_XOR:
    ConstValue_setResult(out, detail, tt, type, Int128_xor(x, y));
    return CONST_PROBLEM_NONE;
  case CONST_OP_LT:
  case CONST_OP_GT:
  case CONST_OP_LE:
  case CONST_OP_GE:
  case CONST_OP_EQ:
  case CONST_OP_NE: {
    // Sign- and zero-extension make the 128-bit comparison that of the type.
    int c = info.isSigned ? Int128_scmp(x, y) : Int128_ucmp(x, y);
    bool r = op == CONST_OP_LT ? c < 0
        : op == CONST_OP_GT    ? c > 0
        : op == CONST_OP_LE    ? c <= 0
        : op == CONST_OP_GE    ? c >= 0
        : op == CONST_OP_EQ    ? c == 0
                               : c != 0;
    ConstValue_setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(r));
    return CONST_PROBLEM_NONE;
  }
  default:
    assert(false && "not a binary operator");
    return CONST_PROBLEM_NONE;
  }
}

ConstProblem ConstValue_convertReal(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail) {
  if (QualType_isRealFloatingType(to)) {
    ConstFloat r;
    if (v->kind == CONST_VALUE_FLOAT) {
      ConstFloat_convert(&v->u.f, ConstValue_floatFormat(tt, to), &r);
    } else {
      bool isSigned = ConstValue_intInfo(tt, v->type).isSigned;
      ConstFloat_fromInt(v->u.i, isSigned, ConstValue_floatFormat(tt, to), &r);
    }
    // The operand is known: the destination's format is the one this host lacks.
    if (r.cls == CONST_FLOAT_UNKNOWN)
      return ConstValue_notEvaluable(out, detail, tt, to, to);
    setFloatResult(out, detail, tt, to, &r);
    return CONST_PROBLEM_NONE;
  }

  if (v->kind == CONST_VALUE_FLOAT) {
    ConstFloat f = v->u.f;
    if (QualType_kind(to) == TY_BOOL) {
      ConstValue_setResult(out, detail, tt, to, Int128_fromU64(!ConstFloat_isZero(&f)));
      return CONST_PROBLEM_NONE;
    }
    IntInfo info = ConstValue_intInfo(tt, to);
    Int128 x;
    bool inRange = ConstFloat_toInt(&f, info.width, info.isSigned, &x);
    ConstValue_setResult(out, detail, tt, to, x);
    if (inRange)
      return CONST_PROBLEM_NONE;
    detail->floatValue = f;
    return ConstValue_setProblem(detail, CONST_PROBLEM_FLOAT_RANGE, true);
  }

  Int128 x = v->u.i;
  if (QualType_kind(to) == TY_BOOL)
    x = Int128_fromU64(!Int128_isZero(x));
  ConstValue_setResult(out, detail, tt, to, x);
  return CONST_PROBLEM_NONE;
}

ConstProblem ConstValue_convert(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail) {
  ConstValue_detailInit(detail);
  assert(QualType_isArithmeticType(to) && "an arithmetic destination");
  if (!v->known)
    return ConstValue_notEvaluable(out, detail, tt, to, v->unknownCause);
  if (QualType_kind(to) == TY_COMPLEX)
    return ConstValue_convertToComplex(tt, v, to, out, detail);
  if (!ConstValue_isComplex(v))
    return ConstValue_convertReal(tt, v, to, out, detail);
  if (QualType_kind(to) == TY_BOOL) {
    ConstValue_setResult(out, detail, tt, to, Int128_fromU64(ConstValue_complexIsTrue(v)));
    return CONST_PROBLEM_NONE;
  }
  ConstValue re;
  ConstValue_complexPart(&re, tt, v, 0);
  return ConstValue_convertReal(tt, &re, to, out, detail);
}

ConstProblem ConstValue_isTrue(const ConstValue *v, bool *result, ConstDetail *detail) {
  ConstValue_detailInit(detail);
  detail->type = v->type;
  *result = false;
  if (v->kind == CONST_VALUE_ADDRESS) {
    detail->hasValue = ConstAddress_isTrue(&v->u.a, result);
    return CONST_PROBLEM_NONE;
  }
  if (!v->known) {
    detail->floatType = v->unknownCause;
    return ConstValue_setProblem(detail, CONST_PROBLEM_NOT_EVALUABLE, false);
  }
  if (ConstValue_isComplex(v)) {
    *result = ConstValue_complexIsTrue(v);
    return CONST_PROBLEM_NONE;
  }
  // A NaN is not zero, so it is true.
  *result = v->kind == CONST_VALUE_FLOAT ? !ConstFloat_isZero(&v->u.f) : !Int128_isZero(v->u.i);
  return CONST_PROBLEM_NONE;
}

void ConstEvalState_init(ConstEvalState *s) {
  memset(s, 0, sizeof(*s));
  s->problem = CONST_PROBLEM_NONE;
}

void ConstEvalState_record(ConstEvalState *s, ConstProblem p, const ConstDetail *d) {
  if (d->undefined)
    s->undefined = true;
  if (p == CONST_PROBLEM_NONE || s->failed)
    return;
  if (!d->hasValue) {
    // A failure replaces a problem that keeps a value.
    s->failed = true;
    s->problem = p;
    s->detail = *d;
  } else if (p == CONST_PROBLEM_NOT_EVALUABLE) {
    // The first value this host cannot compute replaces a problem that keeps a value.
    if (s->problem != CONST_PROBLEM_NOT_EVALUABLE) {
      s->problem = p;
      s->detail = *d;
    }
  } else if (s->problem == CONST_PROBLEM_NONE) {
    s->problem = p;
    s->detail = *d;
  }
}

void ConstEvalState_recordFailure(ConstEvalState *s) {
  if (s->failed)
    return;
  s->failed = true;
  s->problem = CONST_PROBLEM_NONE;
}
