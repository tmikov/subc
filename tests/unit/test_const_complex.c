/// \file test_const_complex.c
/// Unit tests for complex constants, with the values Clang 18 gives (the rows' bits were taken
/// from Clang's static initializers): Clang's multiplication and division of complex floating
/// values with their recoveries one by one, NaN signs and payloads compared bit for bit; the
/// forms with one real operand; the componentwise operators, the comparisons and the
/// conversions; GNU complex integers, which wrap, and their division by zero; and the values
/// this host cannot compute, which are unknown. The operations of a complex floating value
/// report no problem: Clang computes them without the diagnostics of the real operations.

#include "ConstValue.h"

#include "FloatFixture.h"
#include "test_common.h"

#include <string.h>

/// \param f The fixture (must not be NULL).
/// \param kind A real floating kind, the element of the type.
/// \param re The encoding of the real part in the format of \p kind on the fixture's target.
/// \param im The encoding of the imaginary part, likewise.
/// \return the complex value; unknown if this host cannot fold the format.
static ConstValue complexFloat(FloatFixture *f, TypeKind kind, const char *re, const char *im) {
  QualType elem = TypeTable_builtin(&f->tt, kind);
  TargetFloatFormat format = ConstValue_floatFormat(&f->tt, elem);
  ConstFloat r = FloatFixture_decode(format, re), i = FloatFixture_decode(format, im);
  ConstValue v;
  ConstValue_initComplexFloat(&v, &f->tt, TypeTable_complex(&f->tt, kind), &r, &i);
  return v;
}

/// \param f The fixture (must not be NULL).
/// \param kind An integer kind, the element of the type.
/// \param re The real part in decimal.
/// \param im The imaginary part in decimal.
/// \return the complex value.
static ConstValue complexInt(FloatFixture *f, TypeKind kind, const char *re, const char *im) {
  ConstValue v;
  ConstValue_initComplexInt(
      &v, &f->tt, TypeTable_complex(&f->tt, kind), FloatFixture_dec(re), FloatFixture_dec(im));
  return v;
}

/// \param v A known complex floating value.
/// \param re The expected encoding of its real part.
/// \param im The expected encoding of its imaginary part.
/// \return whether it has those parts.
static bool hasParts(const ConstValue *v, const char *re, const char *im) {
  return v->kind == CONST_VALUE_COMPLEX_FLOAT && ConstValue_isKnown(v) &&
      Int128_ucmp(ConstFloat_toBits(ConstValue_complexFloat(v, 0)), FloatFixture_hex(re)) == 0 &&
      Int128_ucmp(ConstFloat_toBits(ConstValue_complexFloat(v, 1)), FloatFixture_hex(im)) == 0;
}

/// \param v A known complex integer value.
/// \param re The expected real part in decimal.
/// \param im The expected imaginary part in decimal.
/// \return whether it has those parts.
static bool hasIntParts(const ConstValue *v, const char *re, const char *im) {
  return v->kind == CONST_VALUE_COMPLEX_INT && ConstValue_isKnown(v) &&
      Int128_ucmp(ConstValue_complexInt(v, 0), FloatFixture_dec(re)) == 0 &&
      Int128_ucmp(ConstValue_complexInt(v, 1), FloatFixture_dec(im)) == 0;
}

/// An operation on complex floating values, or on one real and one complex value, and what
/// Clang 18 gives for it.
typedef struct ComplexRow {
  /// The target.
  const char *target;
  /// The element type.
  TypeKind kind;
  /// The operation, for failure messages.
  const char *expr;
  /// The operator.
  ConstOp op;
  /// The left operand's parts; a real operand has no imaginary part (NULL).
  const char *a[2];
  /// The right operand's parts, likewise.
  const char *b[2];
  /// The result's parts.
  const char *r[2];
} ComplexRow;

#define CX_X86 "x86_64-linux-gnu"
#define CX_A64 "aarch64-linux-gnu"
#define CX_MAC "arm64-apple-macos"
#define CX_INF "7ff0000000000000"
#define CX_NINF "fff0000000000000"
#define CX_QNAN "7ff8000000000000"
#define CX_ONE "3ff0000000000000"
#define CX_ZERO "0000000000000000"
#define CX_NZERO "8000000000000000"
#define CX_E300 "7e37e43c8800759c"
#define CX_EM300 "01a56e1fc2f8f359"

// clang-format off
static const ComplexRow kRows[] = {
    // The values of the float facts.
    {CX_X86, TY_DOUBLE, "(1+2i)*(3-4i)", CONST_OP_MUL, {CX_ONE, "4000000000000000"},
     {"4008000000000000", "c010000000000000"}, {"4026000000000000", "4000000000000000"}},
    {CX_X86, TY_DOUBLE, "(1+2i)/(3-4i)", CONST_OP_DIV, {CX_ONE, "4000000000000000"},
     {"4008000000000000", "c010000000000000"}, {"bfc999999999999a", "3fd999999999999a"}},
    {CX_X86, TY_DOUBLE, "(inf+1i)*(1+1i)", CONST_OP_MUL, {CX_INF, CX_ONE}, {CX_ONE, CX_ONE}, {CX_INF, CX_INF}},
    {CX_X86, TY_DOUBLE, "(1e300+1e300i)*(1e300+1e300i)", CONST_OP_MUL, {CX_E300, CX_E300}, {CX_E300, CX_E300},
     {CX_QNAN, CX_INF}},
    {CX_X86, TY_DOUBLE, "(1e300+1e300i)/(1e-300+1e-300i)", CONST_OP_DIV, {CX_E300, CX_E300},
     {CX_EM300, CX_EM300}, {CX_INF, CX_ZERO}},
    {CX_X86, TY_DOUBLE, "1/(1e-310+1e-310i)", CONST_OP_DIV, {CX_ONE, NULL},
     {"000012688b70e62b", "000012688b70e62b"}, {CX_INF, CX_NINF}},
    {CX_X86, TY_FLOAT, "(1+2i)/(3-4i)", CONST_OP_DIV, {"3f800000", "40000000"},
     {"40400000", "c0800000"}, {"be4ccccd", "3ecccccd"}},
    {CX_X86, TY_FLOAT, "(1e30+1e30i)*(1e30+1e30i)", CONST_OP_MUL, {"7149f2ca", "7149f2ca"},
     {"7149f2ca", "7149f2ca"}, {"7fc00000", "7f800000"}},
    {CX_X86, TY_LDOUBLE, "1/(3+1i)", CONST_OP_DIV, {"3fff8000000000000000", NULL},
     {"4000c000000000000000", "3fff8000000000000000"},
     {"3ffd999999999999999a", "bffbcccccccccccccccd"}},
    {CX_A64, TY_LDOUBLE, "1/(3+1i)", CONST_OP_DIV, {"3fff0000000000000000000000000000", NULL},
     {"40008000000000000000000000000000", "3fff0000000000000000000000000000"},
     {"3ffd3333333333333333333333333333", "bffb999999999999999999999999999a"}},
    {CX_MAC, TY_LDOUBLE, "1/(3+1i)", CONST_OP_DIV, {CX_ONE, NULL}, {"4008000000000000", CX_ONE},
     {"3fd3333333333333", "bfb999999999999a"}},

    // NaN payloads and signs: the left NaN of an operation, quieted, its sign kept.
    {CX_X86, TY_DOUBLE, "(nan:0x123+0i)*(nan:0x456+0i)", CONST_OP_MUL, {"7ff8000000000123", CX_ZERO},
     {"7ff8000000000456", CX_ZERO}, {"7ff8000000000123", "7ff8000000000123"}},
    {CX_X86, TY_DOUBLE, "(-nan:0x5+0i)*(nan:0x6+0i)", CONST_OP_MUL, {"fff8000000000005", CX_ZERO},
     {"7ff8000000000006", CX_ZERO}, {"fff8000000000005", "fff8000000000005"}},
    {CX_X86, TY_DOUBLE, "(-nan:0x2+nan:0x3i)/(0+0i)", CONST_OP_DIV, {"fff8000000000002",
     "7ff8000000000003"}, {CX_ZERO, CX_ZERO}, {"fff8000000000002", "7ff8000000000003"}},
    {CX_X86, TY_DOUBLE, "(inf+1i)+(-inf-nan:0x4i)", CONST_OP_ADD, {CX_INF, CX_ONE},
     {CX_NINF, "fff8000000000004"}, {CX_QNAN, "fff8000000000004"}},
    {CX_X86, TY_DOUBLE, "(1-0i)-(1+0i)", CONST_OP_SUB, {CX_ONE, CX_NZERO}, {CX_ONE, CX_ZERO}, {CX_ZERO, CX_NZERO}},
    {CX_X86, TY_DOUBLE, "(snan:0x1+1i)-(1+1i)", CONST_OP_SUB, {"7ff0000000000001", CX_ONE},
     {CX_ONE, CX_ONE}, {"7ff8000000000001", CX_ZERO}},

    // Multiplication: both parts NaN, without a recovery.
    {CX_X86, TY_DOUBLE, "(-nan:0x5+1i)*(1+1i)", CONST_OP_MUL, {"fff8000000000005", CX_ONE}, {CX_ONE, CX_ONE},
     {"fff8000000000005", "fff8000000000005"}},
    {CX_X86, TY_DOUBLE, "(inf+0i)*(0+0i)", CONST_OP_MUL, {CX_INF, CX_ZERO}, {CX_ZERO, CX_ZERO}, {CX_QNAN, CX_QNAN}},
    // An infinite left part, with a NaN partner on either side.
    {CX_X86, TY_DOUBLE, "(inf+nan i)*(1+0i)", CONST_OP_MUL, {CX_INF, CX_QNAN}, {CX_ONE, CX_ZERO}, {CX_INF, CX_QNAN}},
    {CX_X86, TY_DOUBLE, "(inf+1i)*(nan+1i)", CONST_OP_MUL, {CX_INF, CX_ONE}, {CX_QNAN, CX_ONE}, {CX_QNAN, CX_INF}},
    {CX_X86, TY_DOUBLE, "(inf-nan:0x9i)*(-1+0i)", CONST_OP_MUL, {CX_INF, "fff8000000000009"},
     {"bff0000000000000", CX_ZERO}, {CX_NINF, CX_QNAN}},
    {CX_X86, TY_LDOUBLE, "(inf+nan i)*(1+0i)", CONST_OP_MUL,
     {"7fff8000000000000000", "7fffc000000000000000"},
     {"3fff8000000000000000", "00000000000000000000"},
     {"7fff8000000000000000", "7fffc000000000000000"}},
    // An infinite right part.
    {CX_X86, TY_DOUBLE, "(nan+inf i)*(nan+inf i)", CONST_OP_MUL, {CX_QNAN, CX_INF}, {CX_QNAN, CX_INF},
     {CX_NINF, CX_QNAN}},
    {CX_X86, TY_DOUBLE, "(nan:0x3+1i)*(inf+1i)", CONST_OP_MUL, {"7ff8000000000003", CX_ONE}, {CX_INF, CX_ONE},
     {CX_QNAN, CX_INF}},
    // An infinite product of finite parts.
    {CX_X86, TY_DOUBLE, "(1e300+nan i)*(1e300+1e300i)", CONST_OP_MUL, {CX_E300, CX_QNAN}, {CX_E300, CX_E300},
     {CX_INF, CX_INF}},

    // Division by a zero denominator, of either sign, which skips the scaling.
    {CX_X86, TY_DOUBLE, "(1+1i)/(0+0i)", CONST_OP_DIV, {CX_ONE, CX_ONE}, {CX_ZERO, CX_ZERO}, {CX_INF, CX_INF}},
    {CX_X86, TY_DOUBLE, "(1+1i)/(-0+0i)", CONST_OP_DIV, {CX_ONE, CX_ONE}, {CX_NZERO, CX_ZERO}, {CX_NINF, CX_NINF}},
    {CX_X86, TY_DOUBLE, "(nan:0x7+1i)/(0+0i)", CONST_OP_DIV, {"7ff8000000000007", CX_ONE}, {CX_ZERO, CX_ZERO},
     {"7ff8000000000007", CX_INF}},
    {CX_X86, TY_FLOAT, "(1+1i)/(0+0i)", CONST_OP_DIV, {"3f800000", "3f800000"},
     {"00000000", "00000000"}, {"7f800000", "7f800000"}},
    // An infinite dividend by finite parts.
    {CX_X86, TY_DOUBLE, "(inf+nan i)/(1+1i)", CONST_OP_DIV, {CX_INF, CX_QNAN}, {CX_ONE, CX_ONE}, {CX_INF, CX_NINF}},
    // An infinite MaxCD by finite parts.
    {CX_X86, TY_DOUBLE, "(1+1i)/(inf+inf i)", CONST_OP_DIV, {CX_ONE, CX_ONE}, {CX_INF, CX_INF}, {CX_ZERO, CX_ZERO}},
    {CX_X86, TY_DOUBLE, "(1+1i)/(nan+inf i)", CONST_OP_DIV, {CX_ONE, CX_ONE}, {CX_QNAN, CX_INF}, {CX_ZERO, CX_NZERO}},

    // One real operand: Clang's forms, which keep -0.0 and a NaN's sign.
    {CX_X86, TY_DOUBLE, "1+(1-0i)", CONST_OP_ADD, {CX_ONE, NULL}, {CX_ONE, CX_NZERO},
     {"4000000000000000", CX_NZERO}},
    {CX_X86, TY_DOUBLE, "(1-0i)+1", CONST_OP_ADD, {CX_ONE, CX_NZERO}, {CX_ONE, NULL},
     {"4000000000000000", CX_NZERO}},
    {CX_X86, TY_DOUBLE, "1-(1+0i)", CONST_OP_SUB, {CX_ONE, NULL}, {CX_ONE, CX_ZERO}, {CX_ZERO, CX_NZERO}},
    {CX_X86, TY_DOUBLE, "1-(1+nan:0x5i)", CONST_OP_SUB, {CX_ONE, NULL}, {CX_ONE, "7ff8000000000005"},
     {CX_ZERO, "fff8000000000005"}},
    {CX_X86, TY_DOUBLE, "1+(1+snan:0x5i)", CONST_OP_ADD, {CX_ONE, NULL}, {CX_ONE, "7ff0000000000005"},
     {"4000000000000000", "7ff0000000000005"}},
    {CX_X86, TY_DOUBLE, "(1-0i)-1", CONST_OP_SUB, {CX_ONE, CX_NZERO}, {CX_ONE, NULL}, {CX_ZERO, CX_NZERO}},
    {CX_X86, TY_DOUBLE, "nan:0x2*(nan:0x1+1i)", CONST_OP_MUL, {"7ff8000000000002", NULL},
     {"7ff8000000000001", CX_ONE}, {"7ff8000000000002", "7ff8000000000002"}},
    {CX_X86, TY_DOUBLE, "(nan:0x1+1i)*nan:0x2", CONST_OP_MUL, {"7ff8000000000001", CX_ONE},
     {"7ff8000000000002", NULL}, {"7ff8000000000002", "7ff8000000000002"}},
    {CX_X86, TY_DOUBLE, "1*(inf+nan:0x7i)", CONST_OP_MUL, {CX_ONE, NULL}, {CX_INF, "7ff8000000000007"},
     {CX_INF, "7ff8000000000007"}},
    {CX_X86, TY_DOUBLE, "(nan:0x3+1i)/-0", CONST_OP_DIV, {"7ff8000000000003", CX_ONE}, {CX_NZERO, NULL},
     {"7ff8000000000003", CX_NINF}},
    {CX_X86, TY_DOUBLE, "1/(0+0i)", CONST_OP_DIV, {CX_ONE, NULL}, {CX_ZERO, CX_ZERO}, {CX_INF, CX_QNAN}},
    {CX_X86, TY_DOUBLE, "1/(-0+0i)", CONST_OP_DIV, {CX_ONE, NULL}, {CX_NZERO, CX_ZERO}, {CX_NINF, CX_QNAN}},
    {CX_X86, TY_FLOAT, "(nan:0x1+nan:0x3i)*-nan:0x2", CONST_OP_MUL, {"7fc00001", "7fc00003"},
     {"ffc00002", NULL}, {"ffc00002", "ffc00002"}},
};
// clang-format on

/// Each row on its target where this host folds the format, and twice: into a new value and over
/// its left operand; no row reports a problem. Elsewhere the result is unknown.
static void testRows(void) {
  unsigned run = 0, unknown = 0;
  for (size_t i = 0; i < COUNT_OF(kRows); ++i) {
    const ComplexRow *r = &kRows[i];
    FloatFixture f;
    FloatFixture_init(&f, r->target);
    ConstValue a = r->a[1] ? complexFloat(&f, r->kind, r->a[0], r->a[1])
                           : FloatFixture_float(&f, r->kind, r->a[0]);
    ConstValue b = r->b[1] ? complexFloat(&f, r->kind, r->b[0], r->b[1])
                           : FloatFixture_float(&f, r->kind, r->b[0]);
    ConstValue out;
    ConstDetail d;
    ConstProblem p = ConstValue_binary(&f.tt, r->op, &a, &b, &out, &d);
    QualType complexType = TypeTable_complex(&f.tt, r->kind);
    if (!ConstFloat_canFold(ConstValue_floatFormat(&f.tt, TypeTable_builtin(&f.tt, r->kind)))) {
      TEST_ASSERT(p == CONST_PROBLEM_NOT_EVALUABLE && !ConstValue_isKnown(&out), "unknown");
      TEST_ASSERT(QualType_isSame(ConstValue_type(&out), complexType), "of the complex type");
      TEST_ASSERT(QualType_kind(d.floatType) == r->kind, "naming the element type");
      ++unknown;
      FloatFixture_done(&f);
      continue;
    }
    ++run;
    bool ok = p == CONST_PROBLEM_NONE && d.problem == p && d.hasValue && !d.undefined &&
        QualType_isSame(ConstValue_type(&out), complexType) && hasParts(&out, r->r[0], r->r[1]);
    if (!ok && out.kind == CONST_VALUE_COMPLEX_FLOAT && ConstValue_isKnown(&out)) {
      char re[40], im[40];
      FloatFixture_writeHex(ConstFloat_toBits(ConstValue_complexFloat(&out, 0)), re);
      FloatFixture_writeHex(ConstFloat_toBits(ConstValue_complexFloat(&out, 1)), im);
      printf(
          "  %s, %s: got (%s, %s) problem %d; expected (%s, %s)\n",
          r->target,
          r->expr,
          re,
          im,
          (int)p,
          r->r[0],
          r->r[1]);
    } else if (!ok) {
      printf("  %s, %s: not a known complex value, problem %d\n", r->target, r->expr, (int)p);
    }
    TEST_ASSERT(ok, "the operation gives Clang's value, without a problem");
    ConstValue_binary(&f.tt, r->op, &a, &b, &a, &d);
    TEST_ASSERT(hasParts(&a, r->r[0], r->r[1]), "the result over the left operand");
    FloatFixture_done(&f);
  }
  printf("  %u complex rows run, %u not foldable on this host\n", run, unknown);
  TEST_ASSERT(run > 0 && unknown > 0, "rows of both kinds");
}

/// The primitives give the same values as the operators, accept their output over an operand,
/// and give unknown parts for an unknown operand.
static void testPrimitives(void) {
  const TargetFloatFormat fmt = TARGET_FLOAT_IEEE_DOUBLE;
  ConstFloat a[2] = {FloatFixture_decode(fmt, CX_INF), FloatFixture_decode(fmt, CX_QNAN)};
  ConstFloat b[2] = {FloatFixture_decode(fmt, CX_ONE), FloatFixture_decode(fmt, CX_ZERO)};
  ConstFloat out[2];
  ConstFloat_complexMul(a, b, out);
  TEST_ASSERT(
      Int128_ucmp(ConstFloat_toBits(&out[0]), FloatFixture_hex(CX_INF)) == 0 &&
          Int128_ucmp(ConstFloat_toBits(&out[1]), FloatFixture_hex(CX_QNAN)) == 0,
      "(inf+nan i)*(1+0i)");
  ConstFloat c[2] = {FloatFixture_decode(fmt, CX_ONE), FloatFixture_decode(fmt, CX_ONE)};
  ConstFloat z[2] = {FloatFixture_decode(fmt, CX_NZERO), FloatFixture_decode(fmt, CX_ZERO)};
  ConstFloat_complexDiv(c, z, c);
  TEST_ASSERT(
      Int128_ucmp(ConstFloat_toBits(&c[0]), FloatFixture_hex(CX_NINF)) == 0 &&
          Int128_ucmp(ConstFloat_toBits(&c[1]), FloatFixture_hex(CX_NINF)) == 0,
      "(1+1i)/(-0+0i) over its left operand");
  ConstFloat unknown[2];
  memset(unknown, 0, sizeof(unknown));
  unknown[0].format = unknown[1].format = fmt;
  unknown[0].cls = unknown[1].cls = CONST_FLOAT_UNKNOWN;
  ConstFloat_complexDiv(b, unknown, out);
  TEST_ASSERT(
      out[0].cls == CONST_FLOAT_UNKNOWN && out[1].cls == CONST_FLOAT_UNKNOWN, "unknown parts");
}

/// The componentwise operators, `!`, the truth and the comparisons of complex floating values;
/// `__real__` and `__imag__` give the element type.
static void testFloatUnary(void) {
  FloatFixture f;
  FloatFixture_init(&f, CX_X86);
  ConstValue v = complexFloat(&f, TY_DOUBLE, CX_ZERO, CX_NZERO), out;
  ConstDetail d;
  TEST_ASSERT(
      ConstValue_unary(&f.tt, CONST_OP_NEG, &v, &out, &d) == CONST_PROBLEM_NONE &&
          hasParts(&out, CX_NZERO, CX_ZERO),
      "-(0-0i)");
  v = complexFloat(&f, TY_DOUBLE, CX_ONE, "7ff0000000000003");
  TEST_ASSERT(
      ConstValue_unary(&f.tt, CONST_OP_CONJ, &v, &out, &d) == CONST_PROBLEM_NONE &&
          hasParts(&out, CX_ONE, "fff0000000000003"),
      "~(1+snan:0x3i) keeps the NaN signaling");
  ConstValue_unary(&f.tt, CONST_OP_IMAG, &v, &out, &d);
  TEST_ASSERT(
      out.kind == CONST_VALUE_FLOAT && QualType_kind(ConstValue_type(&out)) == TY_DOUBLE &&
          Int128_ucmp(FloatFixture_bitsOf(&out), FloatFixture_hex("7ff0000000000003")) == 0,
      "__imag__");
  ConstValue_unary(&f.tt, CONST_OP_REAL, &v, &out, &d);
  TEST_ASSERT(
      QualType_isSame(ConstValue_type(&out), ComplexType_element(v.type)) &&
          Int128_ucmp(FloatFixture_bitsOf(&out), FloatFixture_hex(CX_ONE)) == 0,
      "__real__");

  static const struct {
    const char *re;
    const char *im;
    int lnot;
  } kLnot[] = {
      {CX_ZERO, CX_NZERO, 1},
      {CX_NZERO, CX_ONE, 0},
      {CX_ZERO, CX_QNAN, 0},
      {"0000000000000001", CX_ZERO, 0},
  };
  for (size_t i = 0; i < COUNT_OF(kLnot); ++i) {
    v = complexFloat(&f, TY_DOUBLE, kLnot[i].re, kLnot[i].im);
    TEST_ASSERT(ConstValue_unary(&f.tt, CONST_OP_LNOT, &v, &out, &d) == CONST_PROBLEM_NONE, "!");
    TEST_ASSERT(
        QualType_kind(out.type) == TY_INT &&
            Int128_ucmp(ConstValue_int(&out), Int128_fromU64((uint64_t)kLnot[i].lnot)) == 0,
        "! of either part");
    bool truth;
    ConstDetail td;
    TEST_ASSERT(ConstValue_isTrue(&v, &truth, &td) == CONST_PROBLEM_NONE, "no problem");
    TEST_ASSERT(truth == !kLnot[i].lnot, "the truth of either part");
  }

  static const struct {
    ConstOp op;
    const char *a[2];
    const char *b[2];
    int result;
  } kCompare[] = {
      {CONST_OP_EQ, {CX_ONE, CX_ZERO}, {CX_ONE, CX_NZERO}, 1},
      {CONST_OP_EQ, {CX_ONE, CX_QNAN}, {CX_ONE, CX_QNAN}, 0},
      {CONST_OP_NE, {CX_ONE, CX_QNAN}, {CX_ONE, CX_QNAN}, 1},
      {CONST_OP_NE, {CX_ONE, "4000000000000000"}, {CX_ONE, "4000000000000000"}, 0},
      {CONST_OP_EQ, {CX_ONE, NULL}, {CX_ONE, CX_NZERO}, 1},
      {CONST_OP_EQ, {CX_ONE, "0000000000000001"}, {CX_ONE, NULL}, 0},
      {CONST_OP_NE, {CX_ONE, CX_QNAN}, {CX_ONE, NULL}, 1},
  };
  for (size_t i = 0; i < COUNT_OF(kCompare); ++i) {
    ConstValue a = kCompare[i].a[1]
        ? complexFloat(&f, TY_DOUBLE, kCompare[i].a[0], kCompare[i].a[1])
        : FloatFixture_float(&f, TY_DOUBLE, kCompare[i].a[0]);
    ConstValue b = kCompare[i].b[1]
        ? complexFloat(&f, TY_DOUBLE, kCompare[i].b[0], kCompare[i].b[1])
        : FloatFixture_float(&f, TY_DOUBLE, kCompare[i].b[0]);
    ConstProblem p = ConstValue_binary(&f.tt, kCompare[i].op, &a, &b, &out, &d);
    TEST_ASSERT(p == CONST_PROBLEM_NONE && QualType_kind(out.type) == TY_INT, "an int");
    TEST_ASSERT(
        Int128_ucmp(ConstValue_int(&out), Int128_fromU64((uint64_t)kCompare[i].result)) == 0,
        "the comparison of both parts");
  }
  FloatFixture_done(&f);
}

/// GNU complex integers: Clang's operators wrap in the element's width without a problem; the
/// division divides by the sum of the squares, in that width too, and by `0+0i`, or by a sum
/// that wraps to zero (which crashes Clang 18), it has no value.
static void testIntegers(void) {
  FloatFixture f;
  FloatFixture_init(&f, CX_X86);
  static const struct {
    TypeKind kind;
    const char *expr;
    ConstOp op;
    const char *a[2];
    const char *b[2];
    const char *r[2];
  } kRows[] = {
      {TY_INT, "(1+2i)*(3-4i)", CONST_OP_MUL, {"1", "2"}, {"3", "-4"}, {"11", "2"}},
      {TY_INT, "(7+3i)/(2+1i)", CONST_OP_DIV, {"7", "3"}, {"2", "1"}, {"3", "0"}},
      {TY_INT, "(-7+3i)/(2-1i)", CONST_OP_DIV, {"-7", "3"}, {"2", "-1"}, {"-3", "0"}},
      {TY_INT,
       "(MIN+2i)/(-1+0i)",
       CONST_OP_DIV,
       {"-2147483648", "2"},
       {"-1", "0"},
       {"-2147483648", "-2"}},
      {TY_INT, "(100000+0i)/(46341+0i)", CONST_OP_DIV, {"100000", "0"}, {"46341", "0"}, {"0", "0"}},
      {TY_INT,
       "(MAX+MAXi)/(2+1i)",
       CONST_OP_DIV,
       {"2147483647", "2147483647"},
       {"2", "1"},
       {"429496729", "429496729"}},
      {TY_INT,
       "(MIN+0i)*(-1+0i)",
       CONST_OP_MUL,
       {"-2147483648", "0"},
       {"-1", "0"},
       {"-2147483648", "0"}},
      {TY_INT,
       "(65536+65536i)*(65536-65536i)",
       CONST_OP_MUL,
       {"65536", "65536"},
       {"65536", "-65536"},
       {"0", "0"}},
      {TY_INT,
       "(MAX+0i)+(1+0i)",
       CONST_OP_ADD,
       {"2147483647", "0"},
       {"1", "0"},
       {"-2147483648", "0"}},
      {TY_INT,
       "(1+MINi)-(0+1i)",
       CONST_OP_SUB,
       {"1", "-2147483648"},
       {"0", "1"},
       {"1", "2147483647"}},
      {TY_SCHAR, "(100+0i)*(3+0i)", CONST_OP_MUL, {"100", "0"}, {"3", "0"}, {"44", "0"}},
      {TY_UINT, "1/(0+1i)", CONST_OP_DIV, {"1", "0"}, {"0", "1"}, {"0", "4294967295"}},
      {TY_UINT, "(10+4i)/(2+0i)", CONST_OP_DIV, {"10", "4"}, {"2", "0"}, {"5", "2"}},
      {TY_INT128,
       "(MIN+0i)/(-1+0i)",
       CONST_OP_DIV,
       {"-170141183460469231731687303715884105728", "0"},
       {"-1", "0"},
       {"-170141183460469231731687303715884105728", "0"}},
  };
  for (size_t i = 0; i < COUNT_OF(kRows); ++i) {
    ConstValue a = complexInt(&f, kRows[i].kind, kRows[i].a[0], kRows[i].a[1]);
    ConstValue b = complexInt(&f, kRows[i].kind, kRows[i].b[0], kRows[i].b[1]), out;
    ConstDetail d;
    ConstProblem p = ConstValue_binary(&f.tt, kRows[i].op, &a, &b, &out, &d);
    bool ok = p == CONST_PROBLEM_NONE && !d.undefined && d.hasValue &&
        QualType_isSame(out.type, a.type) && hasIntParts(&out, kRows[i].r[0], kRows[i].r[1]);
    if (!ok)
      printf("  %s: problem %d\n", kRows[i].expr, (int)p);
    TEST_ASSERT(ok, "the complex integer operation wraps as Clang's");
  }

  static const struct {
    const char *b[2];
  } kZero[] = {{{"0", "0"}}, {{"65536", "0"}}, {{"0", "65536"}}};
  for (size_t i = 0; i < COUNT_OF(kZero); ++i) {
    ConstValue a = complexInt(&f, TY_INT, "1", "1");
    ConstValue b = complexInt(&f, TY_INT, kZero[i].b[0], kZero[i].b[1]), out;
    ConstDetail d;
    ConstProblem p = ConstValue_binary(&f.tt, CONST_OP_DIV, &a, &b, &out, &d);
    TEST_ASSERT(p == CONST_PROBLEM_DIV_BY_ZERO && d.problem == p, "division by zero");
    TEST_ASSERT(!d.hasValue && !d.undefined, "no value");
    TEST_ASSERT(strcmp(FloatFixture_note(&f, p, &d), "division by zero") == 0, "the note");
  }

  ConstValue v = complexInt(&f, TY_INT, "-2147483648", "5"), out;
  ConstDetail d;
  TEST_ASSERT(
      ConstValue_unary(&f.tt, CONST_OP_NEG, &v, &out, &d) == CONST_PROBLEM_NONE && !d.undefined &&
          hasIntParts(&out, "-2147483648", "-5"),
      "-(MIN+5i) wraps without a problem");
  TEST_ASSERT(
      ConstValue_unary(&f.tt, CONST_OP_CONJ, &v, &out, &d) == CONST_PROBLEM_NONE &&
          hasIntParts(&out, "-2147483648", "-5"),
      "~(MIN+5i)");
  ConstValue_unary(&f.tt, CONST_OP_IMAG, &v, &out, &d);
  TEST_ASSERT(
      out.kind == CONST_VALUE_INT && QualType_kind(out.type) == TY_INT &&
          Int128_ucmp(ConstValue_int(&out), Int128_fromU64(5)) == 0,
      "__imag__");
  ConstValue_unary(&f.tt, CONST_OP_LNOT, &v, &out, &d);
  TEST_ASSERT(Int128_isZero(ConstValue_int(&out)), "!(MIN+5i)");
  v = complexInt(&f, TY_INT, "0", "0");
  ConstValue_unary(&f.tt, CONST_OP_LNOT, &v, &out, &d);
  TEST_ASSERT(Int128_ucmp(ConstValue_int(&out), Int128_fromU64(1)) == 0, "!(0+0i)");
  bool truth = true;
  ConstDetail td;
  TEST_ASSERT(ConstValue_isTrue(&v, &truth, &td) == CONST_PROBLEM_NONE && !truth, "0+0i is false");
  ConstValue a = complexInt(&f, TY_INT, "1", "2"), b = complexInt(&f, TY_INT, "1", "3");
  ConstValue_binary(&f.tt, CONST_OP_EQ, &a, &b, &out, &d);
  TEST_ASSERT(Int128_isZero(ConstValue_int(&out)), "(1+2i) == (1+3i)");
  ConstValue_binary(&f.tt, CONST_OP_NE, &a, &b, &out, &d);
  TEST_ASSERT(Int128_ucmp(ConstValue_int(&out), Int128_fromU64(1)) == 0, "(1+2i) != (1+3i)");
  FloatFixture_done(&f);
}

/// Conversions between real and complex types and between complex types: a complex value to a
/// real type through its real part, to `_Bool` true if either part is not zero; a real value to
/// a complex type with a zero imaginary part; between complex types part by part, a part out of
/// the range of an integer element saturating with the problem of the real conversion, which
/// names the element type.
static void testConversions(void) {
  FloatFixture f;
  FloatFixture_init(&f, CX_X86);
  QualType cflt = TypeTable_complex(&f.tt, TY_FLOAT), cdbl = TypeTable_complex(&f.tt, TY_DOUBLE);
  QualType cint = TypeTable_complex(&f.tt, TY_INT);
  ConstValue out;
  ConstDetail d;

  ConstValue v = complexFloat(&f, TY_DOUBLE, CX_E300, CX_EM300);
  TEST_ASSERT(
      ConstValue_convert(&f.tt, &v, cflt, &out, &d) == CONST_PROBLEM_NONE &&
          QualType_isSame(out.type, cflt) && hasParts(&out, "7f800000", "00000000"),
      "(_Complex float)(1e300+1e-300i)");

  v = complexFloat(&f, TY_DOUBLE, "4202a05f20000000", CX_ONE);
  ConstProblem p = ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, TY_INT), &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_FLOAT_RANGE && d.undefined, "(int)(1e10+1i) is out of range");
  TEST_ASSERT(Int128_ucmp(ConstValue_int(&out), Int128_fromU64(2147483647)) == 0, "it saturates");

  v = complexFloat(&f, TY_DOUBLE, CX_ONE, "c270000000000000");
  p = ConstValue_convert(&f.tt, &v, cint, &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_FLOAT_RANGE && d.undefined && d.hasValue, "the imaginary part");
  TEST_ASSERT(hasIntParts(&out, "1", "-2147483648"), "(_Complex int)(1-2^40 i) saturates");
  TEST_ASSERT(QualType_isSame(out.type, cint), "of the complex type");
  TEST_ASSERT(
      strcmp(
          FloatFixture_note(&f, p, &d),
          "value -1099511627776 is outside the range of representable values of type 'int'") == 0,
      "the note names the element type");
  v = complexFloat(&f, TY_DOUBLE, CX_QNAN, CX_INF);
  p = ConstValue_convert(&f.tt, &v, cint, &out, &d);
  TEST_ASSERT(
      p == CONST_PROBLEM_FLOAT_RANGE && hasIntParts(&out, "0", "2147483647"), "(nan+inf i)");
  TEST_ASSERT(d.floatValue.cls == CONST_FLOAT_NAN, "the real part is noted first");

  static const struct {
    const char *re;
    const char *im;
    int result;
  } kBool[] = {{CX_ZERO, CX_QNAN, 1}, {CX_NZERO, CX_NZERO, 0}, {CX_ZERO, "0000000000000001", 1}};
  for (size_t i = 0; i < COUNT_OF(kBool); ++i) {
    v = complexFloat(&f, TY_DOUBLE, kBool[i].re, kBool[i].im);
    p = ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, TY_BOOL), &out, &d);
    TEST_ASSERT(p == CONST_PROBLEM_NONE && QualType_kind(out.type) == TY_BOOL, "a _Bool");
    TEST_ASSERT(
        Int128_ucmp(ConstValue_int(&out), Int128_fromU64((uint64_t)kBool[i].result)) == 0,
        "true if either part is not zero");
  }
  ConstValue ci = complexInt(&f, TY_INT, "0", "-1");
  ConstValue_convert(&f.tt, &ci, TypeTable_builtin(&f.tt, TY_BOOL), &out, &d);
  TEST_ASSERT(Int128_ucmp(ConstValue_int(&out), Int128_fromU64(1)) == 0, "(_Bool)(0-1i)");
  ConstValue_convert(&f.tt, &ci, TypeTable_builtin(&f.tt, TY_INT), &out, &d);
  TEST_ASSERT(Int128_isZero(ConstValue_int(&out)), "(int)(0-1i) is the real part");
  ci = complexInt(&f, TY_INT, "16777217", "-16777219");
  TEST_ASSERT(
      ConstValue_convert(&f.tt, &ci, cflt, &out, &d) == CONST_PROBLEM_NONE &&
          hasParts(&out, "4b800000", "cb800002"),
      "(_Complex float)(16777217-16777219i)");
  ConstValue_convert(&f.tt, &ci, TypeTable_complex(&f.tt, TY_SCHAR), &out, &d);
  TEST_ASSERT(hasIntParts(&out, "1", "-3"), "(_Complex signed char) keeps the low bits");

  ConstValue three = FloatFixture_value(&f, TY_INT, "3");
  TEST_ASSERT(
      ConstValue_convert(&f.tt, &three, cdbl, &out, &d) == CONST_PROBLEM_NONE &&
          hasParts(&out, "4008000000000000", CX_ZERO),
      "(_Complex double)3");
  ConstValue_convert(&f.tt, &three, cint, &out, &d);
  TEST_ASSERT(hasIntParts(&out, "3", "0"), "(_Complex int)3");
  ConstValue negZero = FloatFixture_float(&f, TY_DOUBLE, CX_NZERO);
  ConstValue_convert(&f.tt, &negZero, cflt, &out, &d);
  TEST_ASSERT(hasParts(&out, "80000000", "00000000"), "(_Complex float)-0.0");
  ConstValue big = FloatFixture_float(&f, TY_DOUBLE, "4202a05f20000000");
  p = ConstValue_convert(&f.tt, &big, cint, &out, &d);
  TEST_ASSERT(
      p == CONST_PROBLEM_FLOAT_RANGE && hasIntParts(&out, "2147483647", "0"), "(_Complex int)1e10");
  FloatFixture_done(&f);
}

/// On a target whose `long double` this host cannot fold, every operation on a complex value of
/// it, and every conversion to its complex type, gives an unknown value naming `long double`.
static void testNotEvaluable(void) {
  static const char *const kCandidates[] = {CX_X86, CX_A64};
  const char *name = NULL;
  for (size_t t = 0; t < COUNT_OF(kCandidates); ++t) {
    const Target *target = Target_find(StringRef_fromCString(kCandidates[t]));
    if (!ConstFloat_canFold(target->longDoubleFormat))
      name = kCandidates[t];
  }
  TEST_ASSERT(name, "every host lacks some target's long double");
  FloatFixture f;
  FloatFixture_init(&f, name);
  ConstValue v = complexFloat(&f, TY_LDOUBLE, "0", "0"), out;
  TEST_ASSERT(!ConstValue_isKnown(&v) && v.kind == CONST_VALUE_COMPLEX_FLOAT, "unknown");
  TEST_ASSERT(
      v.u.cf[0].cls == CONST_FLOAT_UNKNOWN && v.u.cf[1].cls == CONST_FLOAT_UNKNOWN, "parts");
  ConstDetail d;
  ConstProblem p = ConstValue_binary(&f.tt, CONST_OP_MUL, &v, &v, &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_COMPLEX, TY_LDOUBLE, "z * z");
  p = ConstValue_binary(&f.tt, CONST_OP_EQ, &v, &v, &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_INT, TY_LDOUBLE, "z == z");
  p = ConstValue_unary(&f.tt, CONST_OP_REAL, &v, &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_LDOUBLE, TY_LDOUBLE, "__real__ z");
  p = ConstValue_unary(&f.tt, CONST_OP_LNOT, &v, &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_INT, TY_LDOUBLE, "!z");
  p = ConstValue_convert(&f.tt, &v, TypeTable_complex(&f.tt, TY_INT), &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_COMPLEX, TY_LDOUBLE, "(_Complex int)z");
  TEST_ASSERT(out.kind == CONST_VALUE_COMPLEX_INT, "an unknown complex integer");
  bool truth;
  ConstDetail td;
  TEST_ASSERT(
      ConstValue_isTrue(&v, &truth, &td) == CONST_PROBLEM_NOT_EVALUABLE, "z as a condition");
  ConstValue one = FloatFixture_value(&f, TY_INT, "1");
  p = ConstValue_convert(&f.tt, &one, TypeTable_complex(&f.tt, TY_LDOUBLE), &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_COMPLEX, TY_LDOUBLE, "(_Complex long double)1");
  ConstValue x = FloatFixture_float(&f, TY_LDOUBLE, "0");
  ConstValue c = complexFloat(&f, TY_DOUBLE, CX_ONE, CX_ONE);
  p = ConstValue_convert(&f.tt, &c, TypeTable_complex(&f.tt, TY_LDOUBLE), &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_COMPLEX, TY_LDOUBLE, "(_Complex long double)(1+1i)");
  p = ConstValue_binary(&f.tt, CONST_OP_ADD, &x, &v, &out, &d);
  FloatFixture_expectUnknown(p, &d, &out, TY_COMPLEX, TY_LDOUBLE, "x + z");
  FloatFixture_done(&f);
}

int test_const_complex_main(void) {
  testRows();
  testPrimitives();
  testFloatUnary();
  testIntegers();
  testConversions();
  testNotEvaluable();
  TEST_PASS();
  return 0;
}
