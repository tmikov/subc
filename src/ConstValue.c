/// \file ConstValue.c
/// The operators of C on constant values: integers in the target's widths and real floating
/// values (computed by `ConstFloat.c`), with the problems Clang 18's constant evaluator notes
/// (`HandleOverflow`, `handleIntIntBinOp`, `handleFloatFloatBinOp`, `HandleFloatToIntCast` and
/// the unary operators of its `IntExprEvaluator` and `FloatExprEvaluator`), and the unknown
/// values of the formats this host lacks; and the complex values, integer and floating, as its
/// `ComplexExprEvaluator` computes them (the floating multiplication and division in
/// `ConstFloat.c`).

#include "ConstValue.h"

#include <assert.h>
#include <string.h>

/// The width and signedness of an integer type.
typedef struct IntInfo {
  /// The width in bits, 1 to 128.
  unsigned width;
  /// Whether the type is signed.
  bool isSigned;
} IntInfo;

/// \param tt The table that made \p t.
/// \param t An integer type or a complete enumeration type.
/// \return its width and signedness.
static IntInfo intInfo(TypeTable *tt, QualType t) {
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

/// Set \p out to an integer.
///
/// \param out The value to set.
/// \param tt The table that made \p type.
/// \param type An integer type.
/// \param value The value, wrapped to the type.
static void setInt(ConstValue *out, TypeTable *tt, QualType type, Int128 value) {
  IntInfo info = intInfo(tt, type);
  memset(out, 0, sizeof(*out));
  out->type = type;
  out->kind = CONST_VALUE_INT;
  out->known = true;
  out->u.i = Int128_truncate(value, info.width, info.isSigned);
}

/// Set \p out to the integer result of an operation, and the type in its detail.
///
/// \param out The value to set.
/// \param d The operation's detail.
/// \param tt The table that made \p type.
/// \param type An integer type, the type of the result.
/// \param value The value, wrapped to the type.
static void setResult(ConstValue *out, ConstDetail *d, TypeTable *tt, QualType type, Int128 value) {
  setInt(out, tt, type, value);
  d->type = type;
}

TargetFloatFormat ConstValue_floatFormat(TypeTable *tt, QualType type) {
  const Target *target = TypeTable_target(tt);
  switch (QualType_kind(type)) {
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

/// Start the detail of an operation: no problem, a value, not undefined.
///
/// \param d The detail.
static void detailInit(ConstDetail *d) {
  memset(d, 0, sizeof(*d));
  d->hasValue = true;
}

/// Record a problem in \p d.
///
/// \param d The detail.
/// \param p The problem.
/// \param undefined Whether Clang treats it as undefined behaviour.
/// \return \p p.
static ConstProblem setProblem(ConstDetail *d, ConstProblem p, bool undefined) {
  d->problem = p;
  d->undefined = undefined;
  return p;
}

/// Give the unknown result of an operation that depends on a floating type whose format this
/// host lacks.
///
/// \param out Receives the result.
/// \param d The operation's detail.
/// \param tt The table that made \p type.
/// \param type The type of the result.
/// \param cause The floating type whose format this host lacks.
/// \return CONST_PROBLEM_NOT_EVALUABLE.
static ConstProblem
notEvaluable(ConstValue *out, ConstDetail *d, TypeTable *tt, QualType type, QualType cause) {
  setUnknown(out, tt, type, cause);
  d->type = type;
  d->floatType = cause;
  return setProblem(d, CONST_PROBLEM_NOT_EVALUABLE, false);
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
  setInt(v, tt, type, value);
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

/// \param v A value.
/// \return whether it is complex.
static bool isComplex(const ConstValue *v) {
  return v->kind == CONST_VALUE_COMPLEX_INT || v->kind == CONST_VALUE_COMPLEX_FLOAT;
}

/// Set \p out to a complex integer.
///
/// \param out The value to set.
/// \param tt The table that made \p type.
/// \param type A complex type of an integer element.
/// \param re The real part, wrapped to the element type.
/// \param im The imaginary part, likewise.
static void setComplexInt(ConstValue *out, TypeTable *tt, QualType type, Int128 re, Int128 im) {
  IntInfo info = intInfo(tt, ComplexType_element(type));
  memset(out, 0, sizeof(*out));
  out->type = type;
  out->kind = CONST_VALUE_COMPLEX_INT;
  out->known = true;
  out->u.ci[0] = Int128_truncate(re, info.width, info.isSigned);
  out->u.ci[1] = Int128_truncate(im, info.width, info.isSigned);
}

void ConstValue_initComplexInt(ConstValue *v, TypeTable *tt, QualType type, Int128 re, Int128 im) {
  setComplexInt(v, tt, type, re, im);
}

Int128 ConstValue_complexInt(const ConstValue *v, unsigned part) {
  assert(v->kind == CONST_VALUE_COMPLEX_INT && v->known && part < 2 && "a known complex integer");
  return v->u.ci[part];
}

void ConstValue_initComplexFloat(
    ConstValue *v,
    TypeTable *tt,
    QualType type,
    const ConstFloat *re,
    const ConstFloat *im) {
  QualType elem = ComplexType_element(type);
  assert(QualType_isRealFloatingType(elem) && "a complex floating type");
  assert(
      re->format == ConstValue_floatFormat(tt, elem) && im->format == re->format &&
      "the format of the element type");
  if (re->cls == CONST_FLOAT_UNKNOWN || im->cls == CONST_FLOAT_UNKNOWN ||
      !ConstFloat_canFold(re->format)) {
    setUnknown(v, tt, type, elem);
    return;
  }
  ConstFloat parts[2] = {*re, *im};
  memset(v, 0, sizeof(*v));
  v->type = type;
  v->kind = CONST_VALUE_COMPLEX_FLOAT;
  v->known = true;
  v->u.cf[0] = parts[0];
  v->u.cf[1] = parts[1];
}

const ConstFloat *ConstValue_complexFloat(const ConstValue *v, unsigned part) {
  assert(v->kind == CONST_VALUE_COMPLEX_FLOAT && v->known && part < 2 && "a known complex value");
  return &v->u.cf[part];
}

/// Set \p out to a part of a known complex value, a real value of the element type.
///
/// \param out The value to set (may be \p v).
/// \param tt The table that made the type of \p v.
/// \param v A known complex value.
/// \param part 0 for the real part, 1 for the imaginary part.
static void complexPart(ConstValue *out, TypeTable *tt, const ConstValue *v, unsigned part) {
  QualType elem = ComplexType_element(v->type);
  if (v->kind == CONST_VALUE_COMPLEX_FLOAT) {
    ConstFloat f = v->u.cf[part];
    ConstValue_initFloat(out, tt, elem, &f);
  } else {
    setInt(out, tt, elem, v->u.ci[part]);
  }
}

/// \param v A known complex value.
/// \return whether either part is not zero (a NaN is not zero).
static bool complexIsTrue(const ConstValue *v) {
  if (v->kind == CONST_VALUE_COMPLEX_FLOAT)
    return !ConstFloat_isZero(&v->u.cf[0]) || !ConstFloat_isZero(&v->u.cf[1]);
  return !Int128_isZero(v->u.ci[0]) || !Int128_isZero(v->u.ci[1]);
}

/// Apply a unary operator to a known complex value, as Clang's complex evaluator does: a
/// complex integer's negation wraps without a problem.
///
/// \param tt The table that made the operand's type.
/// \param op The operator.
/// \param a The operand.
/// \param out Receives the result (may be \p a).
/// \param detail Receives what the operation reports.
/// \return the problem: none.
static ConstProblem
complexUnary(TypeTable *tt, ConstOp op, const ConstValue *a, ConstValue *out, ConstDetail *detail) {
  ConstValue v = *a;
  switch (op) {
  case CONST_OP_LNOT:
    setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(!complexIsTrue(&v)));
    return CONST_PROBLEM_NONE;
  case CONST_OP_REAL:
  case CONST_OP_IMAG:
    complexPart(out, tt, &v, op == CONST_OP_IMAG);
    detail->type = out->type;
    return CONST_PROBLEM_NONE;
  case CONST_OP_NEG:
  case CONST_OP_CONJ:
    break;
  default:
    assert(false && "not a unary operator of complex values");
    return CONST_PROBLEM_NONE;
  }
  // The imaginary part is negated by both, the real part by `-` alone.
  bool negateReal = op == CONST_OP_NEG;
  if (v.kind == CONST_VALUE_COMPLEX_FLOAT) {
    if (negateReal)
      ConstFloat_neg(&v.u.cf[0], &v.u.cf[0]);
    ConstFloat_neg(&v.u.cf[1], &v.u.cf[1]);
    ConstValue_initComplexFloat(out, tt, v.type, &v.u.cf[0], &v.u.cf[1]);
  } else {
    setComplexInt(
        out, tt, v.type, negateReal ? Int128_neg(v.u.ci[0]) : v.u.ci[0], Int128_neg(v.u.ci[1]));
  }
  detail->type = v.type;
  return CONST_PROBLEM_NONE;
}

bool ConstValue_floatLiteralFitsInteger(TypeTable *tt, const ConstValue *literal, QualType to) {
  assert(literal->kind == CONST_VALUE_FLOAT && literal->known && "a known floating value");
  // `_Bool` is an unsigned type of one bit here.
  IntInfo info = intInfo(tt, to);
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
    setResult(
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
  detailInit(detail);
  if (!a->known) {
    QualType type = op == CONST_OP_LNOT ? TypeTable_builtin(tt, TY_INT)
        : isComplex(a) && (op == CONST_OP_REAL || op == CONST_OP_IMAG)
        ? ComplexType_element(a->type)
        : a->type;
    return notEvaluable(out, detail, tt, type, a->unknownCause);
  }
  if (isComplex(a))
    return complexUnary(tt, op, a, out, detail);
  if (a->kind == CONST_VALUE_FLOAT)
    return floatUnary(tt, op, a, out, detail);
  QualType type = a->type;
  Int128 x = a->u.i;
  switch (op) {
  case CONST_OP_LNOT:
    setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(Int128_isZero(x)));
    return CONST_PROBLEM_NONE;
  case CONST_OP_REAL:
    setResult(out, detail, tt, type, x);
    return CONST_PROBLEM_NONE;
  case CONST_OP_IMAG:
    setResult(out, detail, tt, type, Int128_fromU64(0));
    return CONST_PROBLEM_NONE;
  case CONST_OP_NOT:
    assert(isPromotedInteger(type) && "~ takes a promoted operand");
    setResult(out, detail, tt, type, Int128_not(x));
    return CONST_PROBLEM_NONE;
  case CONST_OP_NEG: {
    assert(isPromotedInteger(type) && "- takes a promoted operand");
    IntInfo info = intInfo(tt, type);
    setResult(out, detail, tt, type, Int128_neg(x));
    if (!info.isSigned)
      return CONST_PROBLEM_NONE;
    Int256 exact = Int256_neg(Int256_fromInt128(x, true));
    if (Int256_equals(Int256_fromInt128(out->u.i, true), exact))
      return CONST_PROBLEM_NONE;
    detail->exact = exact;
    return setProblem(detail, CONST_PROBLEM_OVERFLOW, true);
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
  IntInfo info = intInfo(tt, type);
  IntInfo countInfo = intInfo(tt, b->type);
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
  setResult(out, detail, tt, type, r);
  return setProblem(detail, p, false);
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
    ConstFloatCmp c = ConstFloat_compare(&a->u.f, &b->u.f);
    bool r = op == CONST_OP_LT ? c == CONST_FLOAT_LESS
        : op == CONST_OP_GT    ? c == CONST_FLOAT_GREATER
        : op == CONST_OP_LE    ? c == CONST_FLOAT_LESS || c == CONST_FLOAT_EQUAL
        : op == CONST_OP_GE    ? c == CONST_FLOAT_GREATER || c == CONST_FLOAT_EQUAL
        : op == CONST_OP_EQ    ? c == CONST_FLOAT_EQUAL
                               : c != CONST_FLOAT_EQUAL;
    setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(r));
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
    return setProblem(detail, CONST_PROBLEM_FLOAT_DIV_BY_ZERO, nan);
  if (nan)
    return setProblem(detail, CONST_PROBLEM_FLOAT_NAN, true);
  return CONST_PROBLEM_NONE;
}

/// \param x A value of an integer type.
/// \param y A value of the same type, not zero.
/// \param info The width and signedness of the type.
/// \return x / y truncated toward zero, wrapped to the type (`MIN / -1` is MIN, as APInt gives).
static Int128 intQuotient(Int128 x, Int128 y, IntInfo info) {
  Int128 quot, rem;
  if (!info.isSigned) {
    Int128_udivmod(x, y, &quot, &rem);
    return quot;
  }
  if (Int128_ucmp(y, Int128_fromS64(-1)) == 0)
    return Int128_truncate(Int128_neg(x), info.width, true);
  Int128_sdivmod(x, y, &quot, &rem);
  return Int128_truncate(quot, info.width, true);
}

/// Apply an arithmetic or equality operator to two known complex integers of the same type, as
/// Clang's complex evaluator does with APSInt: every operation wraps in the element's width, and
/// only a division by zero is a problem.
///
/// \param tt The table that made the operands' type.
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (may be \p a or \p b).
/// \param detail Receives what the operation reports.
/// \return the problem.
static ConstProblem complexIntBinary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  assert(QualType_isSame(QualType_canonical(a->type), QualType_canonical(b->type)) && "one type");
  QualType type = a->type;
  IntInfo info = intInfo(tt, ComplexType_element(type));
  Int128 A = a->u.ci[0], B = a->u.ci[1], C = b->u.ci[0], D = b->u.ci[1];
#define WRAP(x) Int128_truncate((x), info.width, info.isSigned)
  Int128 re, im;
  switch (op) {
  case CONST_OP_EQ:
  case CONST_OP_NE: {
    bool equal = Int128_ucmp(A, C) == 0 && Int128_ucmp(B, D) == 0;
    setResult(
        out,
        detail,
        tt,
        TypeTable_builtin(tt, TY_INT),
        Int128_fromU64(equal == (op == CONST_OP_EQ)));
    return CONST_PROBLEM_NONE;
  }
  case CONST_OP_ADD:
    re = Int128_add(A, C);
    im = Int128_add(B, D);
    break;
  case CONST_OP_SUB:
    re = Int128_sub(A, C);
    im = Int128_sub(B, D);
    break;
  case CONST_OP_MUL:
    re = Int128_sub(Int128_mul(A, C), Int128_mul(B, D));
    im = Int128_add(Int128_mul(A, D), Int128_mul(B, C));
    break;
  case CONST_OP_DIV: {
    Int128 den = WRAP(Int128_add(Int128_mul(C, C), Int128_mul(D, D)));
    // Clang divides by the sum of the squares however it wrapped, and crashes when it is zero.
    if (Int128_isZero(den)) {
      setComplexInt(out, tt, type, Int128_fromU64(0), Int128_fromU64(0));
      detail->type = type;
      detail->hasValue = false;
      return setProblem(detail, CONST_PROBLEM_DIV_BY_ZERO, false);
    }
    re = intQuotient(WRAP(Int128_add(Int128_mul(A, C), Int128_mul(B, D))), den, info);
    im = intQuotient(WRAP(Int128_sub(Int128_mul(B, C), Int128_mul(A, D))), den, info);
    break;
  }
  default:
    assert(false && "not a binary operator of complex values");
    return CONST_PROBLEM_NONE;
  }
#undef WRAP
  setComplexInt(out, tt, type, re, im);
  detail->type = type;
  return CONST_PROBLEM_NONE;
}

/// Apply an arithmetic or equality operator to known complex floating values, or to one real
/// floating value of their element type and one complex floating value, as Clang's complex
/// evaluator does (see ConstValue_binary()): without a problem.
///
/// \param tt The table that made the operands' types.
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (may be \p a or \p b).
/// \param detail Receives what the operation reports.
/// \return the problem: none.
static ConstProblem complexFloatBinary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  bool aReal = a->kind == CONST_VALUE_FLOAT, bReal = b->kind == CONST_VALUE_FLOAT;
  QualType type = aReal ? b->type : a->type;
  assert(
      (aReal ? QualType_kind(a->type) == QualType_kind(ComplexType_element(type))
             : !bReal || QualType_kind(b->type) == QualType_kind(ComplexType_element(type))) &&
      (aReal || bReal ||
       QualType_kind(ComplexType_element(a->type)) ==
           QualType_kind(ComplexType_element(b->type))) &&
      "operands of one element type");
  // A real operand has the imaginary part +0 where Clang gives it one.
  ConstFloat x[2], y[2], r[2];
  x[0] = aReal ? a->u.f : a->u.cf[0];
  y[0] = bReal ? b->u.f : b->u.cf[0];
  memset(&x[1], 0, sizeof(x[1]));
  x[1].format = x[0].format;
  x[1].cls = CONST_FLOAT_ZERO;
  y[1] = x[1];
  if (!aReal)
    x[1] = a->u.cf[1];
  if (!bReal)
    y[1] = b->u.cf[1];
  switch (op) {
  case CONST_OP_EQ:
  case CONST_OP_NE: {
    bool equal = ConstFloat_compare(&x[0], &y[0]) == CONST_FLOAT_EQUAL &&
        ConstFloat_compare(&x[1], &y[1]) == CONST_FLOAT_EQUAL;
    setResult(
        out,
        detail,
        tt,
        TypeTable_builtin(tt, TY_INT),
        Int128_fromU64(equal == (op == CONST_OP_EQ)));
    return CONST_PROBLEM_NONE;
  }
  case CONST_OP_ADD:
  case CONST_OP_SUB:
    if (op == CONST_OP_ADD)
      ConstFloat_add(&x[0], &y[0], &r[0]);
    else
      ConstFloat_sub(&x[0], &y[0], &r[0]);
    // The imaginary part of the complex operand is copied, negated for `real - complex`.
    if (aReal && op == CONST_OP_ADD)
      r[1] = y[1];
    else if (aReal)
      ConstFloat_neg(&y[1], &r[1]);
    else if (bReal)
      r[1] = x[1];
    else if (op == CONST_OP_ADD)
      ConstFloat_add(&x[1], &y[1], &r[1]);
    else
      ConstFloat_sub(&x[1], &y[1], &r[1]);
    break;
  case CONST_OP_MUL:
    if (aReal) {
      ConstFloat_mul(&x[0], &y[0], &r[0]);
      ConstFloat_mul(&x[0], &y[1], &r[1]);
    } else if (bReal) {
      // The real operand is the left operand of each product.
      ConstFloat_mul(&y[0], &x[0], &r[0]);
      ConstFloat_mul(&y[0], &x[1], &r[1]);
    } else {
      ConstFloat_complexMul(x, y, r);
    }
    break;
  case CONST_OP_DIV:
    if (bReal) {
      ConstFloat_div(&x[0], &y[0], &r[0]);
      ConstFloat_div(&x[1], &y[0], &r[1]);
    } else {
      ConstFloat_complexDiv(x, y, r);
    }
    break;
  default:
    assert(false && "not a binary operator of complex values");
    return CONST_PROBLEM_NONE;
  }
  ConstValue_initComplexFloat(out, tt, type, &r[0], &r[1]);
  detail->type = type;
  return CONST_PROBLEM_NONE;
}

/// Apply an arithmetic or equality operator to known operands, one complex at least (see
/// ConstValue_binary()).
///
/// \param tt The table that made the operands' types.
/// \param op The operator.
/// \param a The left operand.
/// \param b The right operand.
/// \param out Receives the result (may be \p a or \p b).
/// \param detail Receives what the operation reports.
/// \return the problem.
static ConstProblem complexBinary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  if (a->kind == CONST_VALUE_COMPLEX_INT || b->kind == CONST_VALUE_COMPLEX_INT) {
    assert(a->kind == b->kind && "complex integer operands");
    return complexIntBinary(tt, op, a, b, out, detail);
  }
  return complexFloatBinary(tt, op, a, b, out, detail);
}

ConstProblem ConstValue_binary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    const ConstValue *b,
    ConstValue *out,
    ConstDetail *detail) {
  detailInit(detail);
  if (!a->known || !b->known) {
    // With one real operand of a complex operator, the result has the complex operand's type.
    QualType type = isComparison(op)    ? TypeTable_builtin(tt, TY_INT)
        : !isComplex(a) && isComplex(b) ? b->type
                                        : a->type;
    return notEvaluable(out, detail, tt, type, !a->known ? a->unknownCause : b->unknownCause);
  }
  if (isComplex(a) || isComplex(b))
    return complexBinary(tt, op, a, b, out, detail);
  if (a->kind == CONST_VALUE_FLOAT) {
    assert(QualType_kind(a->type) == QualType_kind(b->type) && "operands of the same type");
    return floatBinary(tt, op, a, b, out, detail);
  }
  if (op == CONST_OP_SHL || op == CONST_OP_SHR)
    return shift(tt, op, a, b, out, detail);
  assert(QualType_kind(a->type) == QualType_kind(b->type) && "operands of the same type");
  assert(isPromotedInteger(a->type) && "promoted operands");

  QualType type = a->type;
  IntInfo info = intInfo(tt, type);
  Int128 x = a->u.i, y = b->u.i;
  switch (op) {
  case CONST_OP_ADD:
  case CONST_OP_SUB:
  case CONST_OP_MUL: {
    Int256 wx = Int256_fromInt128(x, info.isSigned), wy = Int256_fromInt128(y, info.isSigned);
    Int256 exact = op == CONST_OP_ADD ? Int256_add(wx, wy)
        : op == CONST_OP_SUB          ? Int256_sub(wx, wy)
                                      : Int128_mulWide(x, y, info.isSigned);
    setResult(out, detail, tt, type, Int256_low128(exact));
    if (!info.isSigned || Int256_equals(Int256_fromInt128(out->u.i, true), exact))
      return CONST_PROBLEM_NONE;
    detail->exact = exact;
    return setProblem(detail, CONST_PROBLEM_OVERFLOW, true);
  }
  case CONST_OP_DIV:
  case CONST_OP_REM: {
    if (Int128_isZero(y)) {
      setResult(out, detail, tt, type, Int128_fromU64(0));
      detail->hasValue = false;
      return setProblem(detail, CONST_PROBLEM_DIV_BY_ZERO, false);
    }
    if (info.isSigned && Int128_ucmp(y, Int128_fromS64(-1)) == 0 &&
        Int128_ucmp(x, signedMin(info.width)) == 0) {
      // The quotient wraps to MIN, the remainder is 0.
      setResult(out, detail, tt, type, op == CONST_OP_DIV ? x : Int128_fromU64(0));
      detail->exact = Int256_neg(Int256_fromInt128(x, true));
      return setProblem(detail, CONST_PROBLEM_DIV_OVERFLOW, true);
    }
    Int128 quot, rem;
    if (info.isSigned)
      Int128_sdivmod(x, y, &quot, &rem);
    else
      Int128_udivmod(x, y, &quot, &rem);
    setResult(out, detail, tt, type, op == CONST_OP_DIV ? quot : rem);
    return CONST_PROBLEM_NONE;
  }
  case CONST_OP_AND:
    setResult(out, detail, tt, type, Int128_and(x, y));
    return CONST_PROBLEM_NONE;
  case CONST_OP_OR:
    setResult(out, detail, tt, type, Int128_or(x, y));
    return CONST_PROBLEM_NONE;
  case CONST_OP_XOR:
    setResult(out, detail, tt, type, Int128_xor(x, y));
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
    setResult(out, detail, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(r));
    return CONST_PROBLEM_NONE;
  }
  default:
    assert(false && "not a binary operator");
    return CONST_PROBLEM_NONE;
  }
}

/// Convert a known real value to a real type (see ConstValue_convert()).
///
/// \param tt The table that made the types.
/// \param v The value, known, real.
/// \param to The destination, an integer or real floating type.
/// \param out Receives the result (may be \p v).
/// \param detail Receives what the conversion reports, initialized.
/// \return the problem.
static ConstProblem
convertReal(TypeTable *tt, const ConstValue *v, QualType to, ConstValue *out, ConstDetail *detail) {
  if (QualType_isRealFloatingType(to)) {
    ConstFloat r;
    if (v->kind == CONST_VALUE_FLOAT) {
      ConstFloat_convert(&v->u.f, ConstValue_floatFormat(tt, to), &r);
    } else {
      bool isSigned = intInfo(tt, v->type).isSigned;
      ConstFloat_fromInt(v->u.i, isSigned, ConstValue_floatFormat(tt, to), &r);
    }
    // The operand is known: the destination's format is the one this host lacks.
    if (r.cls == CONST_FLOAT_UNKNOWN)
      return notEvaluable(out, detail, tt, to, to);
    setFloatResult(out, detail, tt, to, &r);
    return CONST_PROBLEM_NONE;
  }

  if (v->kind == CONST_VALUE_FLOAT) {
    ConstFloat f = v->u.f;
    if (QualType_kind(to) == TY_BOOL) {
      setResult(out, detail, tt, to, Int128_fromU64(!ConstFloat_isZero(&f)));
      return CONST_PROBLEM_NONE;
    }
    IntInfo info = intInfo(tt, to);
    Int128 x;
    bool inRange = ConstFloat_toInt(&f, info.width, info.isSigned, &x);
    setResult(out, detail, tt, to, x);
    if (inRange)
      return CONST_PROBLEM_NONE;
    detail->floatValue = f;
    return setProblem(detail, CONST_PROBLEM_FLOAT_RANGE, true);
  }

  Int128 x = v->u.i;
  if (QualType_kind(to) == TY_BOOL)
    x = Int128_fromU64(!Int128_isZero(x));
  setResult(out, detail, tt, to, x);
  return CONST_PROBLEM_NONE;
}

/// Convert a known value to a complex type: each part of a complex value, or a real value with
/// an imaginary part of zero, converted to the element type as Clang's casts do; of two problems
/// the real part's is noted.
///
/// \param tt The table that made the types.
/// \param v The value, known.
/// \param to The destination, a complex type.
/// \param out Receives the result (may be \p v).
/// \param detail Receives what the conversion reports, initialized.
/// \return the problem.
static ConstProblem convertToComplex(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail) {
  QualType elem = ComplexType_element(to);
  ConstValue parts[2];
  ConstProblem p = CONST_PROBLEM_NONE;
  unsigned count = isComplex(v) ? 2 : 1;
  for (unsigned i = 0; i < count; ++i) {
    ConstValue src = *v;
    if (count == 2)
      complexPart(&src, tt, v, i);
    ConstDetail d;
    detailInit(&d);
    ConstProblem pi = convertReal(tt, &src, elem, &parts[i], &d);
    // The destination's format is the one this host lacks: v is known.
    if (pi == CONST_PROBLEM_NOT_EVALUABLE)
      return notEvaluable(out, detail, tt, to, d.floatType);
    if (pi != CONST_PROBLEM_NONE && p == CONST_PROBLEM_NONE) {
      p = pi;
      *detail = d;
    }
  }
  if (QualType_isRealFloatingType(elem)) {
    ConstFloat im;
    if (count == 2) {
      im = parts[1].u.f;
    } else {
      memset(&im, 0, sizeof(im));
      im.format = parts[0].u.f.format;
      im.cls = CONST_FLOAT_ZERO;
    }
    ConstValue_initComplexFloat(out, tt, to, &parts[0].u.f, &im);
  } else {
    setComplexInt(out, tt, to, parts[0].u.i, count == 2 ? parts[1].u.i : Int128_fromU64(0));
  }
  // A problem names the element type, as Clang's note does.
  if (p == CONST_PROBLEM_NONE)
    detail->type = to;
  return p;
}

ConstProblem ConstValue_convert(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail) {
  detailInit(detail);
  assert(QualType_isArithmeticType(to) && "an arithmetic destination");
  if (!v->known)
    return notEvaluable(out, detail, tt, to, v->unknownCause);
  if (QualType_kind(to) == TY_COMPLEX)
    return convertToComplex(tt, v, to, out, detail);
  if (!isComplex(v))
    return convertReal(tt, v, to, out, detail);
  if (QualType_kind(to) == TY_BOOL) {
    setResult(out, detail, tt, to, Int128_fromU64(complexIsTrue(v)));
    return CONST_PROBLEM_NONE;
  }
  ConstValue re;
  complexPart(&re, tt, v, 0);
  return convertReal(tt, &re, to, out, detail);
}

ConstProblem ConstValue_isTrue(const ConstValue *v, bool *result) {
  *result = false;
  if (!v->known)
    return CONST_PROBLEM_NOT_EVALUABLE;
  if (isComplex(v)) {
    *result = complexIsTrue(v);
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
