/// \file test_float_env.c
/// Unit tests for the floating-point environment subc folds in: under a hostile caller's
/// environment (rounding toward zero, flush-to-zero and denormals-are-zero or their AArch64
/// counterparts, the x87 precision at 53 bits, the invalid and division-by-zero traps unmasked
/// where the host can, a flag already raised) every folded value is the one of the default
/// environment, no trap fires, and afterwards the caller's controls and flags are exactly
/// restored: the fields of the environment this host's layout names, compared before and after.
/// The caller's `errno` is kept too, although the host's `ldexp` and `scalbn` set it.

// glibc declares feenableexcept only with _GNU_SOURCE, which must come before any system
// header.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "ConstValue.h"

#include "FloatEnv.h"
#include "FloatFixture.h"
#include "test_common.h"

#include <errno.h>
#include <fenv.h>
#include <string.h>

/// The controls and flags of the floating-point environment that FloatEnv_leave() must
/// restore, as this host lays them out.
typedef struct EnvFields {
  /// x86: MXCSR (rounding, FTZ, DAZ, masks and flags); AArch64: FPCR.
  unsigned long long control;
  /// x86: the x87 control word; AArch64: 0.
  unsigned long long x87Control;
  /// x86: the exception flags of the x87 status word and of MXCSR, together; AArch64: the
  /// cumulative exception flags of FPSR.
  unsigned long long flags;
} EnvFields;

/// Whether this host's `fenv_t` layout is known here.
#if (defined(__GLIBC__) || defined(__APPLE__)) && \
    (defined(__x86_64__) || defined(__aarch64__) || defined(__arm64__))
#define ENV_LAYOUT_KNOWN 1
#else
#define ENV_LAYOUT_KNOWN 0
#endif

/// \return the fields of the calling thread's environment.
static EnvFields envFields(void) {
  fenv_t e;
  fegetenv(&e);
  EnvFields f = {0, 0, 0};
#if defined(__GLIBC__) && defined(__x86_64__)
  f.control = e.__mxcsr;
  f.x87Control = e.__control_word;
  // The SSE operations raise their flags in MXCSR, the x87 ones in its status word.
  f.flags = (e.__status_word & 0x3f) | (e.__mxcsr & 0x3f);
#elif defined(__APPLE__) && defined(__x86_64__)
  f.control = e.__mxcsr;
  f.x87Control = e.__control;
  f.flags = (e.__status & 0x3f) | (e.__mxcsr & 0x3f);
#elif (defined(__GLIBC__) && defined(__aarch64__)) || (defined(__APPLE__) && defined(__arm64__))
  // IOC, DZC, OFC, UFC, IXC and IDC.
  f.control = e.__fpcr;
  f.flags = e.__fpsr & 0x9f;
#else
  (void)e;
#endif
  return f;
}

/// Set the hostile environment, as an embedder might.
///
/// \return whether the invalid and division-by-zero traps were unmasked.
static bool enterHostile(void) {
  fesetround(FE_TOWARDZERO);
  fenv_t e;
  fegetenv(&e);
#if defined(__GLIBC__) && defined(__x86_64__)
  e.__mxcsr |= 0x8040; // FTZ and DAZ
  e.__control_word = (unsigned short)((e.__control_word & ~0x300) | 0x200); // 53-bit precision
#elif defined(__APPLE__) && defined(__x86_64__)
  e.__mxcsr |= 0x8040;
  e.__control = (unsigned short)((e.__control & ~0x300) | 0x200);
#elif (defined(__GLIBC__) && defined(__aarch64__)) || (defined(__APPLE__) && defined(__arm64__))
  e.__fpcr |= (1u << 24) | (1u << 25); // FZ and DN
#endif
  fesetenv(&e);
  bool trapping = false;
#if defined(__GLIBC__)
  // It fails where the hardware cannot trap, as most AArch64 cores cannot.
  trapping = feenableexcept(FE_INVALID | FE_DIVBYZERO) != -1;
#endif
  feraiseexcept(FE_INEXACT);
  return trapping;
}

/// The operations folded under both environments.
typedef enum EnvOp {
  /// 0 / 0.
  ENV_ZERO_DIV_ZERO,
  /// 1 / 0.
  ENV_ONE_DIV_ZERO,
  /// 1 / 3.
  ENV_ONE_DIV_THREE,
  /// The smallest subnormal plus itself.
  ENV_SUBNORMAL_SUM,
  /// 1 + 2^-60: exact in x87's format, 1 at a precision of 53 bits.
  ENV_PRECISION_SUM,
  /// The integer 16777219 converted: 16777220 to nearest, 16777218 toward zero.
  ENV_FROM_INT,
  /// 1/3 of double converted to float.
  ENV_NARROW,
  /// 1.5 times the smallest subnormal, by `scalbn`.
  ENV_SCALBN,
  /// The imaginary part of 1 / (3 + 1i), Clang's scaled complex division: -0.1.
  ENV_COMPLEX_DIV,
  /// The real part of (x + x i) * (x + x i), x so large that its square overflows, by Clang's
  /// complex multiplication: the difference of two infinite products, a NaN.
  ENV_COMPLEX_MUL,
  /// The number of operations.
  ENV_OP_COUNT,
} EnvOp;

/// Fold the operations in each floating type of the host's own target whose format it folds.
///
/// \param f The fixture.
/// \param results Receives the results' encodings, ENV_OP_COUNT per kind from TY_FLOAT.
/// \param problems Receives the problems of the same operations.
static void foldAll(FloatFixture *f, Int128 *results, ConstProblem *problems) {
  for (TypeKind kind = TY_FLOAT; kind <= TY_LDOUBLE; ++kind) {
    QualType type = TypeTable_builtin(&f->tt, kind);
    TargetFloatFormat format = ConstValue_floatFormat(&f->tt, type);
    Int128 *r = results + (kind - TY_FLOAT) * ENV_OP_COUNT;
    ConstProblem *p = problems + (kind - TY_FLOAT) * ENV_OP_COUNT;
    if (!ConstFloat_canFold(format))
      continue;
    ConstValue zero, one, three, tmin, tiny, out;
    ConstFloat cf;
    ConstFloat_fromInt(Int128_fromU64(0), false, format, &cf);
    ConstValue_initFloat(&zero, &f->tt, type, &cf);
    ConstFloat_fromInt(Int128_fromU64(1), false, format, &cf);
    ConstValue_initFloat(&one, &f->tt, type, &cf);
    ConstFloat_fromInt(Int128_fromU64(3), false, format, &cf);
    ConstValue_initFloat(&three, &f->tt, type, &cf);
    ConstFloat_fromBits(format, Int128_fromU64(1), &cf);
    ConstValue_initFloat(&tmin, &f->tt, type, &cf);
    memset(&cf, 0, sizeof(cf));
    cf.format = format;
    cf.cls = CONST_FLOAT_FINITE;
    cf.significand = Int128_fromU64(1);
    cf.exponent = -60;
    ConstValue_initFloat(&tiny, &f->tt, type, &cf);

    ConstDetail d;
    p[ENV_ZERO_DIV_ZERO] = ConstValue_binary(&f->tt, CONST_OP_DIV, &zero, &zero, &out, &d);
    r[ENV_ZERO_DIV_ZERO] = FloatFixture_bitsOf(&out);
    p[ENV_ONE_DIV_ZERO] = ConstValue_binary(&f->tt, CONST_OP_DIV, &one, &zero, &out, &d);
    r[ENV_ONE_DIV_ZERO] = FloatFixture_bitsOf(&out);
    p[ENV_ONE_DIV_THREE] = ConstValue_binary(&f->tt, CONST_OP_DIV, &one, &three, &out, &d);
    r[ENV_ONE_DIV_THREE] = FloatFixture_bitsOf(&out);
    p[ENV_SUBNORMAL_SUM] = ConstValue_binary(&f->tt, CONST_OP_ADD, &tmin, &tmin, &out, &d);
    r[ENV_SUBNORMAL_SUM] = FloatFixture_bitsOf(&out);
    p[ENV_PRECISION_SUM] = ConstValue_binary(&f->tt, CONST_OP_ADD, &one, &tiny, &out, &d);
    r[ENV_PRECISION_SUM] = FloatFixture_bitsOf(&out);
    ConstValue big;
    ConstValue_initInt(&big, &f->tt, TypeTable_builtin(&f->tt, TY_INT), Int128_fromU64(16777219));
    p[ENV_FROM_INT] = ConstValue_convert(&f->tt, &big, type, &out, &d);
    r[ENV_FROM_INT] = FloatFixture_bitsOf(&out);
    ConstValue third;
    ConstValue_binary(&f->tt, CONST_OP_DIV, &one, &three, &third, &d);
    p[ENV_NARROW] =
        ConstValue_convert(&f->tt, &third, TypeTable_builtin(&f->tt, TY_FLOAT), &out, &d);
    r[ENV_NARROW] = FloatFixture_bitsOf(&out);
    // 3 * 2^(e + 2) * 2^-3 is 1.5 times the smallest subnormal 2^e: 2 to nearest, 1 toward zero.
    ConstFloat x = tmin.u.f;
    x.significand = Int128_fromU64(3);
    x.exponent += 2;
    ConstFloat_scalbn(&x, -3, &cf);
    p[ENV_SCALBN] = CONST_PROBLEM_NONE;
    r[ENV_SCALBN] = ConstFloat_toBits(&cf);
    ConstFloat dividend[2] = {one.u.f, zero.u.f}, divisor[2] = {three.u.f, one.u.f}, w[2];
    ConstFloat_complexDiv(dividend, divisor, w);
    p[ENV_COMPLEX_DIV] = CONST_PROBLEM_NONE;
    r[ENV_COMPLEX_DIV] = ConstFloat_toBits(&w[1]);
    // A power of two whose square overflows the format.
    unsigned precision = ConstFloat_precision(format);
    ConstFloat huge[2];
    ConstFloat_scalbn(&one.u.f, precision == 24 ? 100 : precision == 53 ? 600 : 9000, &huge[0]);
    huge[1] = huge[0];
    ConstFloat_complexMul(huge, huge, w);
    p[ENV_COMPLEX_MUL] = CONST_PROBLEM_NONE;
    r[ENV_COMPLEX_MUL] = ConstFloat_toBits(&w[0]);
  }
}

/// \return the name of the target whose `long double` has this host's format, preferring
///   the target of this host's architecture and system.
static const char *hostTarget(void) {
#if defined(__aarch64__) && defined(__APPLE__)
  return "arm64-apple-macos";
#elif defined(__aarch64__)
  return "aarch64-linux-gnu";
#elif defined(__APPLE__)
  return "x86_64-apple-macos";
#else
  return "x86_64-linux-gnu";
#endif
}

/// Under the hostile environment the folds give the default environment's values, nothing traps,
/// and the environment is the caller's afterwards; inside the folding environment the fields are
/// the IEEE defaults.
static void testHostileEnvironment(void) {
  FloatFixture f;
  FloatFixture_init(&f, hostTarget());
  Int128 expected[3 * ENV_OP_COUNT], got[3 * ENV_OP_COUNT];
  ConstProblem expectedProblems[3 * ENV_OP_COUNT], gotProblems[3 * ENV_OP_COUNT];
  memset(expected, 0, sizeof(expected));
  memset(got, 0, sizeof(got));
  memset(expectedProblems, 0, sizeof(expectedProblems));
  memset(gotProblems, 0, sizeof(gotProblems));

  fenv_t original;
  fegetenv(&original);
  fesetenv(FE_DFL_ENV);
  foldAll(&f, expected, expectedProblems);

  bool trapping = enterHostile();
  EnvFields before = envFields();
  FloatEnvSaved saved;
  FloatEnv_enter(&saved);
  EnvFields inside = envFields();
  FloatEnv_leave(&saved);
  foldAll(&f, got, gotProblems);
  EnvFields after = envFields();
  fesetenv(&original);

  for (size_t i = 0; i < COUNT_OF(expected); ++i) {
    if (Int128_ucmp(expected[i], got[i]) != 0 || expectedProblems[i] != gotProblems[i])
      printf("  type %zu, operation %zu differs\n", i / ENV_OP_COUNT, i % ENV_OP_COUNT);
    TEST_ASSERT(Int128_ucmp(expected[i], got[i]) == 0, "the value of the default environment");
    TEST_ASSERT(expectedProblems[i] == gotProblems[i], "the problem of the default environment");
  }
  // The hostile settings took, so the comparison means something.
  TEST_ASSERT(Int128_ucmp(expected[ENV_SUBNORMAL_SUM], Int128_fromU64(2)) == 0, "2 * tmin");
  if (ENV_LAYOUT_KNOWN) {
    printf(
        "  hostile: control %llx, x87 control %llx, flags %llx\n",
        before.control,
        before.x87Control,
        before.flags);
    TEST_ASSERT(before.flags != 0, "a flag was raised");
#if defined(__x86_64__)
    TEST_ASSERT((before.control & 0x8040) == 0x8040, "FTZ and DAZ were set");
    TEST_ASSERT((before.control & 0x6000) == 0x6000, "SSE rounded toward zero");
    TEST_ASSERT((before.x87Control & 0x300) == 0x200, "the x87 precision was 53 bits");
#if defined(__GLIBC__)
    // The invalid (IM) and division-by-zero (ZM) masks of MXCSR and of the x87 control word.
    TEST_ASSERT(trapping, "the traps were unmasked");
    TEST_ASSERT((before.control & 0x280) == 0, "the SSE invalid and division traps were unmasked");
    TEST_ASSERT((before.x87Control & 0x5) == 0, "the x87 invalid and division traps were unmasked");
#endif
    TEST_ASSERT(inside.control == 0x1f80, "MXCSR inside");
    TEST_ASSERT(inside.x87Control == 0x037f, "the x87 control word inside");
#else
    TEST_ASSERT(inside.control == 0, "FPCR inside");
#endif
    TEST_ASSERT(inside.flags == 0, "no flag inside");
  }
  if (memcmp(&before, &after, sizeof(before)) != 0) {
    printf(
        "  before: %llx %llx %llx; after: %llx %llx %llx\n",
        before.control,
        before.x87Control,
        before.flags,
        after.control,
        after.x87Control,
        after.flags);
  }
  TEST_ASSERT(before.control == after.control, "the controls are restored");
  TEST_ASSERT(before.x87Control == after.x87Control, "the x87 control word is restored");
  TEST_ASSERT(before.flags == after.flags, "the flags are restored");
  (void)trapping;
  FloatFixture_done(&f);
}

/// The host's `ldexp` and `scalbn` set `errno` on overflow and underflow; the caller's `errno`
/// is the same after the folds that make them overflow and underflow.
static void testErrnoKept(void) {
  ConstFloat r;
  errno = 4242;
  ConstFloat_fromInt(Int128_not(Int128_fromU64(0)), false, TARGET_FLOAT_IEEE_SINGLE, &r);
  TEST_ASSERT(r.cls == CONST_FLOAT_INF, "2^128 - 1 overflows float");
  TEST_ASSERT(errno == 4242, "errno is kept by a conversion that overflows");
  ConstFloat one = FloatFixture_decode(TARGET_FLOAT_IEEE_DOUBLE, "3ff0000000000000");
  ConstFloat_scalbn(&one, 5000, &r);
  TEST_ASSERT(r.cls == CONST_FLOAT_INF, "2^5000 overflows double");
  TEST_ASSERT(errno == 4242, "errno is kept by a scalbn that overflows");
  ConstFloat_scalbn(&one, -5000, &r);
  TEST_ASSERT(r.cls == CONST_FLOAT_ZERO, "2^-5000 underflows double");
  TEST_ASSERT(errno == 4242, "errno is kept by a scalbn that underflows");
  errno = 0;
}

int test_float_env_main(void) {
  testHostileEnvironment();
  testErrnoKept();
  TEST_PASS();
  return 0;
}
