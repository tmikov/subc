/// \file ConstComplex.c
/// The complex values of ConstValue.h, integer and floating, and their operators, as Clang 18's
/// `ComplexExprEvaluator` computes them (the floating multiplication and division in
/// `ConstFloat.c`).

#include "ConstValueInternal.h"

#include <assert.h>
#include <string.h>

/// Set \p out to a complex integer.
///
/// \param out The value to set.
/// \param tt The table that made \p type.
/// \param type A complex type of an integer element.
/// \param re The real part, wrapped to the element type.
/// \param im The imaginary part, likewise.
static void setComplexInt(ConstValue *out, TypeTable *tt, QualType type, Int128 re, Int128 im) {
  IntInfo info = ConstValue_intInfo(tt, ComplexType_element(type));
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
    ConstValue_initUnknown(v, tt, type, elem);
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

void ConstValue_complexPart(ConstValue *out, TypeTable *tt, const ConstValue *v, unsigned part) {
  QualType elem = ComplexType_element(v->type);
  if (v->kind == CONST_VALUE_COMPLEX_FLOAT) {
    ConstFloat f = v->u.cf[part];
    ConstValue_initFloat(out, tt, elem, &f);
  } else {
    ConstValue_setInt(out, tt, elem, v->u.ci[part]);
  }
}

bool ConstValue_complexIsTrue(const ConstValue *v) {
  if (v->kind == CONST_VALUE_COMPLEX_FLOAT)
    return !ConstFloat_isZero(&v->u.cf[0]) || !ConstFloat_isZero(&v->u.cf[1]);
  return !Int128_isZero(v->u.ci[0]) || !Int128_isZero(v->u.ci[1]);
}

ConstProblem ConstValue_complexUnary(
    TypeTable *tt,
    ConstOp op,
    const ConstValue *a,
    ConstValue *out,
    ConstDetail *detail) {
  ConstValue v = *a;
  switch (op) {
  case CONST_OP_LNOT:
    ConstValue_setResult(
        out,
        detail,
        tt,
        TypeTable_builtin(tt, TY_INT),
        Int128_fromU64(!ConstValue_complexIsTrue(&v)));
    return CONST_PROBLEM_NONE;
  case CONST_OP_REAL:
  case CONST_OP_IMAG:
    ConstValue_complexPart(out, tt, &v, op == CONST_OP_IMAG);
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
  IntInfo info = ConstValue_intInfo(tt, ComplexType_element(type));
  Int128 A = a->u.ci[0], B = a->u.ci[1], C = b->u.ci[0], D = b->u.ci[1];
#define WRAP(x) Int128_truncate((x), info.width, info.isSigned)
  Int128 re, im;
  switch (op) {
  case CONST_OP_EQ:
  case CONST_OP_NE: {
    bool equal = Int128_ucmp(A, C) == 0 && Int128_ucmp(B, D) == 0;
    ConstValue_setResult(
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
      return ConstValue_setProblem(detail, CONST_PROBLEM_DIV_BY_ZERO, false);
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
    ConstValue_setResult(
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

ConstProblem ConstValue_complexBinary(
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

ConstProblem ConstValue_convertToComplex(
    TypeTable *tt,
    const ConstValue *v,
    QualType to,
    ConstValue *out,
    ConstDetail *detail) {
  QualType elem = ComplexType_element(to);
  ConstValue parts[2];
  ConstProblem p = CONST_PROBLEM_NONE;
  unsigned count = ConstValue_isComplex(v) ? 2 : 1;
  for (unsigned i = 0; i < count; ++i) {
    ConstValue src = *v;
    if (count == 2)
      ConstValue_complexPart(&src, tt, v, i);
    ConstDetail d;
    ConstValue_detailInit(&d);
    ConstProblem pi = ConstValue_convertReal(tt, &src, elem, &parts[i], &d);
    // The destination's format is the one this host lacks: v is known.
    if (pi == CONST_PROBLEM_NOT_EVALUABLE)
      return ConstValue_notEvaluable(out, detail, tt, to, d.floatType);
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
