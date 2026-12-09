/// \file test_host_types.c
/// Unit tests for HostTypes.h and CompilerSupport.h.

#include "CompilerSupport.h"
#include "HostTypes.h"
#include "test_common.h"

#include <stdbool.h>
#include <stdint.h>

/// Make a hostmax_t from a uint64_t.
static hostmax_t U(uint64_t v) {
  return (hostmax_t){v};
}

/// Make a hostmax_t from an int64_t (two's complement).
static hostmax_t S(int64_t v) {
  return (hostmax_t){(uint64_t)v};
}

/// Return the signed interpretation of a hostmax_t.
static int64_t asS(hostmax_t a) {
  return (int64_t)a.v;
}

/// A function declared with COMPILER_ALWAYS_INLINE, whose address is taken below: it must link.
COMPILER_ALWAYS_INLINE int alwaysInlineTwice(int x) {
  return x * 2;
}

/// A function declared with COMPILER_FORMAT, checked by the compiler.
/// \param fmt the printf-style format
/// \return the length of \p fmt
static int formatChecked(const char *fmt, ...) COMPILER_FORMAT(1, 2);

static int formatChecked(const char *fmt, ...) {
  int n = 0;
  while (fmt[n])
    ++n;
  return n;
}

/// Test the integer conversions.
static void testConversions(void) {
  TEST_ASSERT(hostmax_from_int(-1).v == UINT64_MAX, "from_int sign-extends");
  TEST_ASSERT(hostmax_from_int(5).v == 5, "from_int keeps positive values");
  TEST_ASSERT(hostmax_from_unsigned(UINT32_MAX).v == UINT32_MAX, "from_unsigned zero-extends");
  TEST_ASSERT(hostmax_to_int(S(-7)) == -7, "to_int keeps small negative values");
  TEST_ASSERT(hostmax_to_int(U(0x100000005)) == 5, "to_int truncates");
  TEST_ASSERT(hostmax_to_int(U(0xFFFFFFFF)) == -1, "to_int is two's complement");
  TEST_ASSERT(hostmax_to_unsigned(U(0x1FFFFFFFF)) == UINT32_MAX, "to_unsigned truncates");
  TEST_ASSERT(hostmax_from_uintmax_t(UINTMAX_MAX).v == UINT64_MAX, "from_uintmax_t");
  TEST_ASSERT(hostmax_to_uintmax_t(U(UINT64_MAX)) == UINT64_MAX, "to_uintmax_t");
  TEST_ASSERT(hostmax_from_size_t(SIZE_MAX).v == SIZE_MAX, "from_size_t zero-extends");
  TEST_ASSERT(hostmax_to_size_t(U(1234)) == 1234, "to_size_t");

  TEST_ASSERT(hostmax_from_8s((host8_t){0x80}).v == (uint64_t)-128, "from_8s sign-extends");
  TEST_ASSERT(hostmax_from_8u((host8_t){0x80}).v == 0x80, "from_8u zero-extends");
  TEST_ASSERT(hostmax_from_16s((host16_t){0x8000}).v == (uint64_t)-32768, "from_16s");
  TEST_ASSERT(hostmax_from_16u((host16_t){0x8000}).v == 0x8000, "from_16u");
  TEST_ASSERT(hostmax_from_32s((host32_t){0x80000000}).v == 0xFFFFFFFF80000000, "from_32s");
  TEST_ASSERT(hostmax_from_32u((host32_t){0x80000000}).v == 0x80000000, "from_32u");
  TEST_ASSERT(hostmax_from_64s((host64_t){UINT64_MAX}).v == UINT64_MAX, "from_64s");
  TEST_ASSERT(hostmax_from_64u((host64_t){UINT64_MAX}).v == UINT64_MAX, "from_64u");

  TEST_ASSERT(host8_from_max(U(0x1234)).v == 0x34, "host8_from_max truncates");
  TEST_ASSERT(host16_from_max(U(0x123456)).v == 0x3456, "host16_from_max truncates");
  TEST_ASSERT(host32_from_max(U(0x123456789)).v == 0x23456789, "host32_from_max truncates");
  TEST_ASSERT(host64_from_max(U(UINT64_MAX)).v == UINT64_MAX, "host64_from_max");

  TEST_ASSERT(host_float_to_float(host_float_from_float(1.5f)) == 1.5f, "float round trip");
  TEST_ASSERT(host_double_to_double(host_double_from_double(2.5)) == 2.5, "double round trip");
  TEST_ASSERT(
      host_ldouble_to_ldouble(host_ldouble_from_ldouble(3.5L)) == 3.5L, "ldouble round trip");
}

/// Test the comparisons, signed and unsigned.
static void testComparisons(void) {
  hostmax_t m1 = S(-1);
  hostmax_t one = U(1);

  TEST_ASSERT(hostmax_eq(one, U(1)) && !hostmax_ne(one, U(1)), "eq/ne");
  TEST_ASSERT(hostmax_ne(one, m1), "ne");

  // -1 is the largest unsigned value and less than 1 as signed.
  TEST_ASSERT(hostmax_ltu(one, m1) && !hostmax_ltu(m1, one), "ltu");
  TEST_ASSERT(hostmax_lts(m1, one) && !hostmax_lts(one, m1), "lts");
  TEST_ASSERT(hostmax_gtu(m1, one) && hostmax_gts(one, m1), "gtu/gts");
  TEST_ASSERT(hostmax_leu(one, m1) && hostmax_leu(one, one) && !hostmax_leu(m1, one), "leu");
  TEST_ASSERT(hostmax_geu(m1, one) && hostmax_geu(one, one) && !hostmax_geu(one, m1), "geu");
  TEST_ASSERT(hostmax_les(m1, one) && hostmax_les(one, one) && !hostmax_les(one, m1), "les");
  TEST_ASSERT(hostmax_ges(one, m1) && hostmax_ges(m1, m1) && !hostmax_ges(m1, one), "ges");
  TEST_ASSERT(hostmax_lts(S(INT64_MIN), S(INT64_MAX)), "INT64_MIN < INT64_MAX signed");
  TEST_ASSERT(hostmax_ltu(S(INT64_MAX), S(INT64_MIN)), "INT64_MAX < INT64_MIN unsigned");
}

/// Test the wrapping arithmetic.
static void testArithmetic(void) {
  TEST_ASSERT(hostmax_add(U(2), U(3)).v == 5, "add");
  TEST_ASSERT(hostmax_add(HOSTMAX_MAX, U(1)).v == 0, "add wraps");
  TEST_ASSERT(asS(hostmax_add(S(INT64_MAX), S(1))) == INT64_MIN, "signed add wraps");
  TEST_ASSERT(hostmax_sub(U(0), U(1)).v == UINT64_MAX, "sub wraps");
  TEST_ASSERT(asS(hostmax_sub(S(-3), S(4))) == -7, "signed sub");
  TEST_ASSERT(hostmax_mul(U(6), U(7)).v == 42, "mul");
  TEST_ASSERT(hostmax_mul(U(1ull << 32), U(1ull << 32)).v == 0, "mul wraps");
  TEST_ASSERT(asS(hostmax_mul(S(-6), S(7))) == -42, "signed mul");
  TEST_ASSERT(asS(hostmax_neg(S(5))) == -5, "neg");
  TEST_ASSERT(asS(hostmax_neg(S(INT64_MIN))) == INT64_MIN, "neg of INT64_MIN wraps");
}

/// Test division and remainder, including their error reporting.
static void testDivision(void) {
  hostmax_div_error_t err = HOSTMAX_DIV_OVERFLOW;

  TEST_ASSERT(asS(hostmax_divs(S(-7), S(2), &err)) == -3, "divs truncates toward zero");
  TEST_ASSERT(err == HOSTMAX_DIV_OK, "divs ok");
  err = HOSTMAX_DIV_OVERFLOW;
  TEST_ASSERT(asS(hostmax_mods(S(-7), S(2), &err)) == -1, "mods has the dividend's sign");
  TEST_ASSERT(err == HOSTMAX_DIV_OK, "mods ok");
  TEST_ASSERT(asS(hostmax_divs(S(INT64_MIN), S(1), &err)) == INT64_MIN, "INT64_MIN / 1");
  TEST_ASSERT(asS(hostmax_divs(S(INT64_MIN), S(2), &err)) == INT64_MIN / 2, "INT64_MIN / 2");
  TEST_ASSERT(hostmax_mods(S(INT64_MIN), S(3), &err).v == (uint64_t)(INT64_MIN % 3), "mod");

  // -7 is a huge unsigned value.
  err = HOSTMAX_DIV_OVERFLOW;
  TEST_ASSERT(hostmax_divu(S(-7), U(2), &err).v == (UINT64_MAX - 6) / 2, "divu is unsigned");
  TEST_ASSERT(err == HOSTMAX_DIV_OK, "divu ok");
  err = HOSTMAX_DIV_OVERFLOW;
  TEST_ASSERT(hostmax_modu(S(-7), U(2), &err).v == 1, "modu is unsigned");
  TEST_ASSERT(err == HOSTMAX_DIV_OK, "modu ok");

  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_divs(U(1), U(0), &err).v == 0, "divs by 0 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_ZERO_ERROR, "divs by 0 reports the error");
  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_divu(U(1), U(0), &err).v == 0, "divu by 0 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_ZERO_ERROR, "divu by 0 reports the error");
  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_mods(U(1), U(0), &err).v == 0, "mods by 0 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_ZERO_ERROR, "mods by 0 reports the error");
  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_modu(U(1), U(0), &err).v == 0, "modu by 0 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_ZERO_ERROR, "modu by 0 reports the error");

  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_divs(S(INT64_MIN), S(-1), &err).v == 0, "INT64_MIN / -1 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_OVERFLOW, "INT64_MIN / -1 reports overflow");
  err = HOSTMAX_DIV_OK;
  TEST_ASSERT(hostmax_mods(S(INT64_MIN), S(-1), &err).v == 0, "INT64_MIN % -1 returns 0");
  TEST_ASSERT(err == HOSTMAX_DIV_OVERFLOW, "INT64_MIN % -1 reports overflow");

  // The unsigned operations have no overflow: INT64_MIN / -1 is just a small unsigned quotient.
  TEST_ASSERT(hostmax_divu(S(INT64_MIN), S(-1), &err).v == 0, "divu of INT64_MIN by UINT64_MAX");
  TEST_ASSERT(err == HOSTMAX_DIV_OK, "unsigned division does not overflow");

  // The error pointer is optional.
  TEST_ASSERT(hostmax_divs(U(1), U(0), NULL).v == 0, "divs without error pointer");
  TEST_ASSERT(hostmax_divu(U(9), U(3), NULL).v == 3, "divu without error pointer");
  TEST_ASSERT(hostmax_mods(S(INT64_MIN), S(-1), NULL).v == 0, "mods without error pointer");
  TEST_ASSERT(hostmax_modu(U(9), U(4), NULL).v == 1, "modu without error pointer");
}

/// Test the bitwise operations and the masking of shift amounts.
static void testBitwise(void) {
  TEST_ASSERT(hostmax_and(U(0xF0F0), U(0xFF00)).v == 0xF000, "and");
  TEST_ASSERT(hostmax_or(U(0xF0F0), U(0xFF00)).v == 0xFFF0, "or");
  TEST_ASSERT(hostmax_xor(U(0xF0F0), U(0xFF00)).v == 0x0FF0, "xor");
  TEST_ASSERT(hostmax_not(U(0)).v == UINT64_MAX, "not");

  TEST_ASSERT(hostmax_shl(U(1), U(63)).v == 1ull << 63, "shl by 63");
  TEST_ASSERT(hostmax_shru(S(-1), U(63)).v == 1, "shru zero-fills");
  TEST_ASSERT(asS(hostmax_shrs(S(-8), U(2))) == -2, "shrs sign-fills");
  TEST_ASSERT(asS(hostmax_shrs(S(INT64_MIN), U(63))) == -1, "shrs by 63");
  TEST_ASSERT(hostmax_shrs(S(8), U(2)).v == 2, "shrs of a positive value");

  // The shift amount is taken modulo 64.
  TEST_ASSERT(hostmax_shl(U(5), U(64)).v == 5, "shl by 64 shifts by 0");
  TEST_ASSERT(hostmax_shl(U(5), U(65)).v == 10, "shl by 65 shifts by 1");
  TEST_ASSERT(hostmax_shru(U(8), U(64 + 3)).v == 1, "shru by 67 shifts by 3");
  TEST_ASSERT(asS(hostmax_shrs(S(-8), U(128 + 1))) == -4, "shrs by 129 shifts by 1");
  TEST_ASSERT(hostmax_shl(U(1), S(-1)).v == 1ull << 63, "shl by -1 shifts by 63");
  TEST_ASSERT(hostmax_shru(HOSTMAX_MAX, U(4)).v == UINT64_MAX >> 4, "shru of HOSTMAX_MAX");
}

/// Test the constants and the language helpers of CompilerSupport.h.
static void testConstantsAndCompilerSupport(void) {
  TEST_ASSERT(HOSTMAX_WIDTH == 64, "HOSTMAX_WIDTH");
  TEST_ASSERT(HOSTMAX_MAX.v == UINT64_MAX, "HOSTMAX_MAX");
  TEST_ASSERT(sizeof(hostmax_t) * 8 == HOSTMAX_WIDTH, "HOSTMAX_WIDTH is the width of hostmax_t");

  int arr[7];
  (void)arr;
  TEST_ASSERT(COUNT_OF(arr) == 7, "COUNT_OF");

  // volatile, so that optimization can't drop the reference to the function's address.
  int (*volatile fn)(int) = alwaysInlineTwice;
  TEST_ASSERT(alwaysInlineTwice(4) == 8 && fn(5) == 10, "COMPILER_ALWAYS_INLINE links");
  TEST_ASSERT(formatChecked("%d", 1) == 2, "COMPILER_FORMAT");
  TEST_ASSERT(LIKELY(fn != NULL) && !UNLIKELY(fn == NULL), "LIKELY/UNLIKELY keep the value");
  volatile int two = 2;
  TEST_ASSERT(LIKELY(two) == 1 && UNLIKELY(two) == 1, "LIKELY/UNLIKELY of nonzero is 1");
  TEST_ASSERT(LIKELY(two - 2) == 0 && UNLIKELY(two - 2) == 0, "LIKELY/UNLIKELY of zero is 0");
  TEST_ASSERT(
      _Generic(LIKELY(two), int: 1, default: 0) && _Generic(UNLIKELY(two), int: 1, default: 0),
      "LIKELY/UNLIKELY yield an int");
}

int test_host_types_main(void) {
  testConversions();
  testComparisons();
  testArithmetic();
  testDivision();
  testBitwise();
  testConstantsAndCompilerSupport();

  TEST_PASS();
  return 0;
}
