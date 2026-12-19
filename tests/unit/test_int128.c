/// \file test_int128.c
/// Unit tests for Int128 and Int256: each operation at 0, 1, -1, the 64-bit extremes, across the
/// boundary between the halves and at the 128-bit extremes; the exact 256-bit products; division
/// by a divisor above 2^64 and the four sign combinations of signed division; truncation and
/// range checks at the widths of the integer types; the decimal and hexadecimal text.

#include "Int128.h"

#include "test_common.h"

#include <string.h>

/// All bits of a 64-bit half set.
#define ONES UINT64_C(0xFFFFFFFFFFFFFFFF)
/// Bit 63 of a 64-bit half.
#define TOP UINT64_C(0x8000000000000000)

/// \param hi The high 64 bits.
/// \param lo The low 64 bits.
/// \return the value with those halves.
static Int128 mk(uint64_t hi, uint64_t lo) {
  Int128 v = {lo, hi};
  return v;
}

/// The smallest signed 128-bit value, -2^127.
static const Int128 kMin = {0, TOP};
/// The largest signed 128-bit value, 2^127 - 1.
static const Int128 kMax = {ONES, ~TOP};
/// All 128 bits set: -1, or the largest unsigned 128-bit value.
static const Int128 kOnes = {ONES, ONES};

/// Check that \p got has the halves \p hi and \p lo.
///
/// \param got The value.
/// \param hi The expected high 64 bits.
/// \param lo The expected low 64 bits.
/// \param line The line of the check.
static void expectIs(Int128 got, uint64_t hi, uint64_t lo, int line) {
  if (got.hi == hi && got.lo == lo)
    return;
  printf(
      "FAIL: line %d: got 0x%016llx_%016llx, expected 0x%016llx_%016llx\n",
      line,
      (unsigned long long)got.hi,
      (unsigned long long)got.lo,
      (unsigned long long)hi,
      (unsigned long long)lo);
  exit(1);
}

/// Check an Int128 against its expected halves.
#define EXPECT(got, hi, lo) expectIs((got), (hi), (lo), __LINE__)

/// Check that \p got has the words \p w0 (least significant) to \p w3.
///
/// \param got The value.
/// \param w0 The expected bits 0..63.
/// \param w1 The expected bits 64..127.
/// \param w2 The expected bits 128..191.
/// \param w3 The expected bits 192..255.
/// \param line The line of the check.
static void expectWide(Int256 got, uint64_t w0, uint64_t w1, uint64_t w2, uint64_t w3, int line) {
  if (got.w[0] == w0 && got.w[1] == w1 && got.w[2] == w2 && got.w[3] == w3)
    return;
  printf(
      "FAIL: line %d: got %016llx_%016llx_%016llx_%016llx\n",
      line,
      (unsigned long long)got.w[3],
      (unsigned long long)got.w[2],
      (unsigned long long)got.w[1],
      (unsigned long long)got.w[0]);
  exit(1);
}

/// Check an Int256 against its expected words, least significant first.
#define EXPECT_WIDE(got, w0, w1, w2, w3) expectWide((got), (w0), (w1), (w2), (w3), __LINE__)

/// Check that \p got is \p expected.
///
/// \param got The text produced.
/// \param expected The text expected.
/// \param line The line of the check.
static void expectText(const char *got, const char *expected, int line) {
  if (strcmp(got, expected) == 0)
    return;
  printf("FAIL: line %d: got \"%s\", expected \"%s\"\n", line, got, expected);
  exit(1);
}

/// Check a text against the one expected.
#define EXPECT_TEXT(got, expected) expectText((got), (expected), __LINE__)

/// Int128_fromU64() and Int128_fromS64().
static void testFrom(void) {
  EXPECT(Int128_fromU64(0), 0, 0);
  EXPECT(Int128_fromU64(1), 0, 1);
  EXPECT(Int128_fromU64(ONES), 0, ONES);
  EXPECT(Int128_fromS64(0), 0, 0);
  EXPECT(Int128_fromS64(-1), ONES, ONES);
  EXPECT(Int128_fromS64(INT64_MIN), ONES, TOP);
  EXPECT(Int128_fromS64(INT64_MAX), 0, ~TOP);
}

/// Int128_add(), Int128_sub() and Int128_neg(), with the carries and borrows between the halves.
static void testAddSub(void) {
  EXPECT(Int128_add(mk(0, 0), mk(0, 0)), 0, 0);
  EXPECT(Int128_add(mk(0, 1), kOnes), 0, 0);
  EXPECT(Int128_add(mk(0, ONES), mk(0, 1)), 1, 0);
  EXPECT(Int128_add(Int128_fromS64(INT64_MAX), mk(0, 1)), 0, TOP);
  EXPECT(Int128_add(kMax, mk(0, 1)), TOP, 0);
  EXPECT(Int128_add(kOnes, kOnes), ONES, ONES - 1);
  EXPECT(Int128_add(kOnes, mk(0, 1)), 0, 0);

  EXPECT(Int128_sub(mk(0, 0), mk(0, 1)), ONES, ONES);
  EXPECT(Int128_sub(mk(1, 0), mk(0, 1)), 0, ONES);
  EXPECT(Int128_sub(kMin, mk(0, 1)), ~TOP, ONES);
  EXPECT(Int128_sub(Int128_fromS64(INT64_MIN), mk(0, 1)), ONES, ~TOP);
  EXPECT(Int128_sub(kMax, kMax), 0, 0);

  EXPECT(Int128_neg(mk(0, 0)), 0, 0);
  EXPECT(Int128_neg(mk(0, 1)), ONES, ONES);
  EXPECT(Int128_neg(kOnes), 0, 1);
  EXPECT(Int128_neg(kMin), TOP, 0);
  EXPECT(Int128_neg(mk(1, 0)), ONES, 0);
  EXPECT(Int128_neg(Int128_fromS64(INT64_MIN)), 0, TOP);
}

/// Int128_mul() and Int128_mulWide().
static void testMul(void) {
  EXPECT(Int128_mul(mk(0, 0), kOnes), 0, 0);
  EXPECT(Int128_mul(kOnes, kOnes), 0, 1);
  EXPECT(Int128_mul(mk(0, ONES), mk(0, ONES)), ONES - 1, 1);
  EXPECT(Int128_mul(Int128_fromS64(INT64_MIN), Int128_fromS64(INT64_MIN)), TOP >> 1, 0);
  EXPECT(Int128_mul(kMax, mk(0, 2)), ONES, ONES - 1);
  EXPECT(Int128_mul(kMin, kOnes), TOP, 0);
  Int128 a = mk(UINT64_C(0x123456789ABCDEF0), UINT64_C(0xFEDCBA9876543210));
  Int128 b = mk(1, 12345);
  EXPECT(Int128_mul(a, b), UINT64_C(0xDCBA9876542F0582), UINT64_C(0x2222222222222590));

  EXPECT_WIDE(Int128_mulWide(kMin, kMin, true), 0, 0, 0, TOP >> 1);
  EXPECT_WIDE(Int128_mulWide(kOnes, kOnes, false), 1, 0, ONES - 1, ONES);
  EXPECT_WIDE(Int128_mulWide(kOnes, kOnes, true), 1, 0, 0, 0);
  EXPECT_WIDE(Int128_mulWide(kMax, kMin, true), 0, TOP, 0, UINT64_C(0xC000000000000000));
  EXPECT_WIDE(Int128_mulWide(kMin, mk(0, 1), true), 0, TOP, ONES, ONES);
  EXPECT_WIDE(Int128_mulWide(kMin, mk(0, 1), false), 0, TOP, 0, 0);
  EXPECT_WIDE(Int128_mulWide(mk(0, 0), kMin, true), 0, 0, 0, 0);
  EXPECT_WIDE(
      Int128_mulWide(a, b, false),
      UINT64_C(0x2222222222222590),
      UINT64_C(0xDCBA9876542F0582),
      UINT64_C(0x123456789ABCE25E),
      0);
  EXPECT_WIDE(
      Int128_mulWide(Int128_neg(a), b, true),
      UINT64_C(0xDDDDDDDDDDDDDA70),
      UINT64_C(0x23456789ABD0FA7D),
      UINT64_C(0xEDCBA98765431DA1),
      ONES);
}

/// Int128_udivmod() and Int128_sdivmod().
static void testDiv(void) {
  Int128 q, r;
  Int128_udivmod(mk(0, 7), mk(0, 2), &q, &r);
  EXPECT(q, 0, 3);
  EXPECT(r, 0, 1);
  Int128_udivmod(mk(0, 0), mk(0, 5), &q, &r);
  EXPECT(q, 0, 0);
  EXPECT(r, 0, 0);
  // (2^128 - 1) = (2^64 - 1)(2^64 + 1).
  Int128_udivmod(kOnes, mk(1, 1), &q, &r);
  EXPECT(q, 0, ONES);
  EXPECT(r, 0, 0);
  Int128_udivmod(kOnes, mk(1, 0), &q, &r);
  EXPECT(q, 0, ONES);
  EXPECT(r, 0, ONES);
  Int128_udivmod(mk(0, ONES), mk(1, 0), &q, &r);
  EXPECT(q, 0, 0);
  EXPECT(r, 0, ONES);
  Int128_udivmod(kMin, mk(0, 3), &q, &r);
  EXPECT(q, UINT64_C(0x2AAAAAAAAAAAAAAA), UINT64_C(0xAAAAAAAAAAAAAAAA));
  EXPECT(r, 0, 2);
  Int128_udivmod(kOnes, kOnes, &q, &r);
  EXPECT(q, 0, 1);
  EXPECT(r, 0, 0);
  Int128 a = mk(UINT64_C(0x123456789ABCDEF0), UINT64_C(0xFEDCBA9876543210));
  Int128 b = mk(1, 12345);
  Int128_udivmod(a, b, &q, &r);
  EXPECT(q, 0, UINT64_C(0x123456789ABCDB83));
  EXPECT(r, 0, UINT64_C(0x20FEDCBA991EC1E5));

  // The four sign combinations: the quotient truncates toward zero, the remainder has the sign
  // of the dividend.
  Int128_sdivmod(Int128_fromS64(7), Int128_fromS64(2), &q, &r);
  EXPECT(q, 0, 3);
  EXPECT(r, 0, 1);
  Int128_sdivmod(Int128_fromS64(-7), Int128_fromS64(2), &q, &r);
  EXPECT(q, ONES, (uint64_t)-3);
  EXPECT(r, ONES, ONES);
  Int128_sdivmod(Int128_fromS64(7), Int128_fromS64(-2), &q, &r);
  EXPECT(q, ONES, (uint64_t)-3);
  EXPECT(r, 0, 1);
  Int128_sdivmod(Int128_fromS64(-7), Int128_fromS64(-2), &q, &r);
  EXPECT(q, 0, 3);
  EXPECT(r, ONES, ONES);
  Int128_sdivmod(Int128_neg(a), b, &q, &r);
  EXPECT(q, ONES, UINT64_C(0xEDCBA9876543247D));
  EXPECT(r, ONES, UINT64_C(0xDF01234566E13E1B));
  Int128_sdivmod(kMin, mk(0, 1), &q, &r);
  EXPECT(q, TOP, 0);
  EXPECT(r, 0, 0);
  Int128_sdivmod(kMin, kMin, &q, &r);
  EXPECT(q, 0, 1);
  EXPECT(r, 0, 0);
  Int128_sdivmod(kMin, Int128_fromS64(-2), &q, &r);
  EXPECT(q, TOP >> 1, 0);
  EXPECT(r, 0, 0);
  Int128_sdivmod(kMax, kMin, &q, &r);
  EXPECT(q, 0, 0);
  EXPECT(r, ~TOP, ONES);
  Int128_sdivmod(kMin, kMax, &q, &r);
  EXPECT(q, ONES, ONES);
  EXPECT(r, ONES, ONES);
}

/// Int128_shl(), Int128_lshr() and Int128_ashr().
static void testShifts(void) {
  EXPECT(Int128_shl(mk(0, 1), 0), 0, 1);
  EXPECT(Int128_shl(mk(0, 1), 63), 0, TOP);
  EXPECT(Int128_shl(mk(0, 1), 64), 1, 0);
  EXPECT(Int128_shl(mk(0, 1), 127), TOP, 0);
  EXPECT(Int128_shl(mk(0, ONES), 1), 1, ONES - 1);
  EXPECT(Int128_shl(kOnes, 100), UINT64_C(0xFFFFFFF000000000), 0);

  EXPECT(Int128_lshr(kMin, 0), TOP, 0);
  EXPECT(Int128_lshr(kMin, 127), 0, 1);
  EXPECT(Int128_lshr(kMin, 64), 0, TOP);
  EXPECT(Int128_lshr(kMin, 63), 1, 0);
  EXPECT(Int128_lshr(mk(1, 0), 1), 0, TOP);
  EXPECT(Int128_lshr(kOnes, 100), 0, UINT64_C(0xFFFFFFF));

  EXPECT(Int128_ashr(kMin, 0), TOP, 0);
  EXPECT(Int128_ashr(kMin, 127), ONES, ONES);
  EXPECT(Int128_ashr(kMin, 64), ONES, TOP);
  EXPECT(Int128_ashr(kMin, 63), ONES, 0);
  EXPECT(Int128_ashr(kMax, 127), 0, 0);
  EXPECT(Int128_ashr(kMax, 64), 0, ~TOP);
  EXPECT(Int128_ashr(mk(1, 0), 1), 0, TOP);
}

/// Int256_fromInt128(), Int256_low128(), Int256_add(), Int256_sub(), Int256_neg(), Int256_shl(),
/// Int256_equals() and Int256_significantBits(): the exact sums, differences and shifted values
/// of 128-bit operands, with the carries across all four words.
static void testWide(void) {
  EXPECT_WIDE(Int256_fromInt128(kOnes, true), ONES, ONES, ONES, ONES);
  EXPECT_WIDE(Int256_fromInt128(kOnes, false), ONES, ONES, 0, 0);
  EXPECT_WIDE(Int256_fromInt128(kMin, true), 0, TOP, ONES, ONES);
  EXPECT_WIDE(Int256_fromInt128(kMax, true), ONES, ~TOP, 0, 0);
  EXPECT(Int256_low128(Int256_fromInt128(kMin, true)), TOP, 0);

  // 2^127 - 1 + 1 = 2^127 needs 129 bits as a signed value.
  Int256 maxPlus1 = Int256_add(Int256_fromInt128(kMax, true), Int256_fromInt128(mk(0, 1), true));
  EXPECT_WIDE(maxPlus1, 0, TOP, 0, 0);
  // -2^127 - 1.
  Int256 minMinus1 = Int256_sub(Int256_fromInt128(kMin, true), Int256_fromInt128(mk(0, 1), true));
  EXPECT_WIDE(minMinus1, ONES, ~TOP, ONES, ONES);
  // (2^128 - 1) + (2^128 - 1), unsigned: a carry into word 2.
  EXPECT_WIDE(
      Int256_add(Int256_fromInt128(kOnes, false), Int256_fromInt128(kOnes, false)),
      ONES - 1,
      ONES,
      1,
      0);
  // A carry through every word, and a borrow through every word.
  Int256 ones256 = {{ONES, ONES, ONES, ONES}};
  Int256 one256 = {{1, 0, 0, 0}};
  Int256 zero256 = {{0, 0, 0, 0}};
  EXPECT_WIDE(Int256_add(ones256, one256), 0, 0, 0, 0);
  EXPECT_WIDE(Int256_sub(zero256, one256), ONES, ONES, ONES, ONES);
  EXPECT_WIDE(Int256_neg(one256), ONES, ONES, ONES, ONES);
  EXPECT_WIDE(Int256_neg(zero256), 0, 0, 0, 0);
  EXPECT_WIDE(Int256_neg(Int256_fromInt128(kMin, true)), 0, TOP, 0, 0);

  EXPECT_WIDE(Int256_shl(one256, 0), 1, 0, 0, 0);
  EXPECT_WIDE(Int256_shl(one256, 255), 0, 0, 0, TOP);
  EXPECT_WIDE(Int256_shl(one256, 130), 0, 0, 4, 0);
  // 2 << 31: the exact result of Clang's `signed shift result (0x100000000)`.
  EXPECT_WIDE(Int256_shl(Int256_fromInt128(mk(0, 2), true), 31), UINT64_C(0x100000000), 0, 0, 0);
  // (2^127 - 1) << 127 straddles words 1 to 3.
  EXPECT_WIDE(
      Int256_shl(Int256_fromInt128(kMax, true), 127), 0, TOP, ONES, UINT64_C(0x3FFFFFFFFFFFFFFF));
  EXPECT_WIDE(Int256_shl(ones256, 64), 0, ONES, ONES, ONES);

  TEST_ASSERT(Int256_equals(maxPlus1, maxPlus1), "a value equals itself");
  TEST_ASSERT(!Int256_equals(maxPlus1, Int256_fromInt128(kMin, true)), "2^127 is not -2^127");
  TEST_ASSERT(!Int256_equals(zero256, Int256_shl(one256, 255)), "the top word counts");

  TEST_ASSERT_INT_EQ(1u, Int256_significantBits(zero256), "0 needs one bit");
  TEST_ASSERT_INT_EQ(1u, Int256_significantBits(ones256), "-1 needs one bit");
  TEST_ASSERT_INT_EQ(2u, Int256_significantBits(one256), "1 needs two bits");
  TEST_ASSERT_INT_EQ(
      34u,
      Int256_significantBits(Int256_shl(Int256_fromInt128(mk(0, 2), true), 31)),
      "0x100000000");
  TEST_ASSERT_INT_EQ(129u, Int256_significantBits(maxPlus1), "2^127 needs 129 bits");
  TEST_ASSERT_INT_EQ(128u, Int256_significantBits(Int256_fromInt128(kMin, true)), "-2^127");
  TEST_ASSERT_INT_EQ(129u, Int256_significantBits(minMinus1), "-2^127 - 1 needs 129 bits");
  TEST_ASSERT_INT_EQ(256u, Int256_significantBits(Int256_shl(one256, 255)), "-2^255");
  TEST_ASSERT_INT_EQ(
      256u, Int256_significantBits(Int256_shl(one256, 254)), "2^254 needs all 256 bits");
}

/// The bitwise operations, the comparisons and the tests of a value.
static void testBitsAndCompare(void) {
  Int128 a = mk(UINT64_C(0xFF00FF00FF00FF00), UINT64_C(0x0F0F0F0F0F0F0F0F));
  Int128 b = mk(UINT64_C(0xF0F0F0F0F0F0F0F0), UINT64_C(0x00FF00FF00FF00FF));
  EXPECT(Int128_and(a, b), UINT64_C(0xF000F000F000F000), UINT64_C(0x000F000F000F000F));
  EXPECT(Int128_or(a, b), UINT64_C(0xFFF0FFF0FFF0FFF0), UINT64_C(0x0FFF0FFF0FFF0FFF));
  EXPECT(Int128_xor(a, b), UINT64_C(0x0FF00FF00FF00FF0), UINT64_C(0x0FF00FF00FF00FF0));
  EXPECT(Int128_not(a), UINT64_C(0x00FF00FF00FF00FF), UINT64_C(0xF0F0F0F0F0F0F0F0));
  EXPECT(Int128_not(mk(0, 0)), ONES, ONES);

  TEST_ASSERT(Int128_ucmp(kOnes, mk(0, 1)) > 0, "unsigned: 2^128-1 > 1");
  TEST_ASSERT(Int128_scmp(kOnes, mk(0, 1)) < 0, "signed: -1 < 1");
  TEST_ASSERT(Int128_ucmp(mk(1, 0), mk(0, ONES)) > 0, "the high half decides");
  TEST_ASSERT(Int128_scmp(mk(1, 0), mk(0, ONES)) > 0, "signed: the high half decides");
  TEST_ASSERT(Int128_ucmp(mk(0, ONES), mk(1, 0)) < 0, "unsigned: 2^64-1 < 2^64");
  TEST_ASSERT(Int128_ucmp(kMin, kMax) > 0, "unsigned: 2^127 > 2^127-1");
  TEST_ASSERT(Int128_scmp(kMin, kMax) < 0, "signed: -2^127 < 2^127-1");
  TEST_ASSERT(Int128_scmp(kMin, kOnes) < 0, "signed: -2^127 < -1");
  TEST_ASSERT(Int128_scmp(mk(ONES, 0), mk(ONES, 1)) < 0, "signed: -2^64 < -2^64+1");
  TEST_ASSERT(Int128_ucmp(kMax, kMax) == 0, "equal: 0");
  TEST_ASSERT(Int128_scmp(kMin, kMin) == 0, "equal: 0");

  TEST_ASSERT(Int128_isZero(mk(0, 0)), "0 is zero");
  TEST_ASSERT(!Int128_isZero(mk(1, 0)), "2^64 is not zero");
  TEST_ASSERT(!Int128_isZero(mk(0, 1)), "1 is not zero");
  TEST_ASSERT(Int128_isNegative(kMin), "-2^127 is negative");
  TEST_ASSERT(Int128_isNegative(kOnes), "-1 is negative");
  TEST_ASSERT(!Int128_isNegative(kMax), "2^127-1 is not negative");
  TEST_ASSERT(!Int128_isNegative(mk(0, TOP)), "2^63 is not negative");

  TEST_ASSERT_INT_EQ(0u, Int128_bitLength(mk(0, 0)), "0 has no significant bit");
  TEST_ASSERT_INT_EQ(1u, Int128_bitLength(mk(0, 1)), "1 has one");
  TEST_ASSERT_INT_EQ(64u, Int128_bitLength(mk(0, TOP)), "2^63 has 64");
  TEST_ASSERT_INT_EQ(64u, Int128_bitLength(mk(0, ONES)), "2^64-1 has 64");
  TEST_ASSERT_INT_EQ(65u, Int128_bitLength(mk(1, 0)), "2^64 has 65");
  TEST_ASSERT_INT_EQ(66u, Int128_bitLength(mk(2, ONES)), "2^66-1 has 66");
  TEST_ASSERT_INT_EQ(128u, Int128_bitLength(kMin), "2^127 has 128");
  TEST_ASSERT_INT_EQ(128u, Int128_bitLength(kOnes), "2^128-1 has 128");
}

/// Int128_truncate() at the widths of the integer types, 127 and 128.
static void testTruncate(void) {
  EXPECT(Int128_truncate(mk(0, 3), 1, false), 0, 1);
  EXPECT(Int128_truncate(mk(0, 3), 1, true), ONES, ONES);
  EXPECT(Int128_truncate(mk(0, 2), 1, true), 0, 0);
  EXPECT(Int128_truncate(mk(0, 0x1FF), 8, false), 0, 0xFF);
  EXPECT(Int128_truncate(mk(0, 0x1FF), 8, true), ONES, ONES);
  EXPECT(Int128_truncate(mk(0, 0x17F), 8, true), 0, 0x7F);
  EXPECT(Int128_truncate(kOnes, 8, false), 0, 0xFF);
  EXPECT(Int128_truncate(mk(0, 0x18000), 16, false), 0, 0x8000);
  EXPECT(Int128_truncate(mk(0, 0x18000), 16, true), ONES, (uint64_t)-32768);
  EXPECT(Int128_truncate(mk(0, UINT64_C(0x180000000)), 32, false), 0, UINT64_C(0x80000000));
  EXPECT(Int128_truncate(mk(0, UINT64_C(0x180000000)), 32, true), ONES, (uint64_t)INT32_MIN);
  EXPECT(Int128_truncate(mk(5, UINT64_C(0x7FFFFFFF)), 32, true), 0, UINT64_C(0x7FFFFFFF));
  EXPECT(Int128_truncate(mk(1, TOP), 64, false), 0, TOP);
  EXPECT(Int128_truncate(mk(1, TOP), 64, true), ONES, TOP);
  EXPECT(Int128_truncate(mk(ONES, 5), 64, true), 0, 5);
  EXPECT(Int128_truncate(kMin, 127, false), 0, 0);
  EXPECT(Int128_truncate(kMin, 127, true), 0, 0);
  EXPECT(Int128_truncate(mk(TOP >> 1, 0), 127, false), TOP >> 1, 0);
  EXPECT(Int128_truncate(mk(TOP >> 1, 0), 127, true), UINT64_C(0xC000000000000000), 0);
  EXPECT(Int128_truncate(kOnes, 127, false), ~TOP, ONES);
  EXPECT(Int128_truncate(kMin, 128, false), TOP, 0);
  EXPECT(Int128_truncate(kMin, 128, true), TOP, 0);
  EXPECT(Int128_truncate(kOnes, 128, false), ONES, ONES);
}

/// Int128_fitsWidth() at the widths of the integer types, 127 and 128.
static void testFitsWidth(void) {
  Int128 minus1 = Int128_fromS64(-1);
  TEST_ASSERT(Int128_fitsWidth(mk(0, 1), true, 1, false), "1 fits unsigned:1");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 1), true, 1, true), "1 does not fit signed:1");
  TEST_ASSERT(Int128_fitsWidth(minus1, true, 1, true), "-1 fits signed:1");
  TEST_ASSERT(!Int128_fitsWidth(minus1, true, 1, false), "-1 does not fit unsigned:1");
  TEST_ASSERT(Int128_fitsWidth(mk(0, 0), true, 1, true), "0 fits signed:1");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 2), false, 1, false), "2 does not fit unsigned:1");

  TEST_ASSERT(Int128_fitsWidth(mk(0, 255), true, 8, false), "255 fits unsigned char");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 255), true, 8, true), "255 does not fit signed char");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 256), true, 8, false), "256 does not fit unsigned char");
  TEST_ASSERT(Int128_fitsWidth(Int128_fromS64(-128), true, 8, true), "-128 fits signed char");
  TEST_ASSERT(!Int128_fitsWidth(Int128_fromS64(-129), true, 8, true), "-129 does not");
  TEST_ASSERT(Int128_fitsWidth(mk(0, 127), false, 8, true), "unsigned 127 fits signed char");

  TEST_ASSERT(Int128_fitsWidth(mk(0, 32767), true, 16, true), "32767 fits short");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 32768), true, 16, true), "32768 does not fit short");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, 65536), true, 16, false), "65536 does not fit ushort");
  TEST_ASSERT(Int128_fitsWidth(mk(0, 65535), true, 16, false), "65535 fits ushort");

  TEST_ASSERT(Int128_fitsWidth(Int128_fromS64(INT32_MIN), true, 32, true), "INT_MIN fits int");
  TEST_ASSERT(
      !Int128_fitsWidth(Int128_fromS64((int64_t)INT32_MIN - 1), true, 32, true),
      "INT_MIN-1 does not fit int");
  TEST_ASSERT(Int128_fitsWidth(mk(0, UINT32_MAX), true, 32, false), "UINT_MAX fits unsigned");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, UINT32_MAX), true, 32, true), "UINT_MAX does not fit int");

  TEST_ASSERT(Int128_fitsWidth(Int128_fromS64(INT64_MIN), true, 64, true), "INT64_MIN fits");
  TEST_ASSERT(Int128_fitsWidth(mk(0, ONES), true, 64, false), "UINT64_MAX fits unsigned:64");
  TEST_ASSERT(!Int128_fitsWidth(mk(0, ONES), true, 64, true), "UINT64_MAX does not fit long");
  TEST_ASSERT(!Int128_fitsWidth(minus1, true, 64, false), "-1 does not fit unsigned long");
  TEST_ASSERT(!Int128_fitsWidth(mk(1, 0), true, 64, false), "2^64 does not fit unsigned long");
  TEST_ASSERT(!Int128_fitsWidth(mk(ONES, ~TOP), true, 64, true), "-2^63-1 does not fit long");

  TEST_ASSERT(!Int128_fitsWidth(mk(TOP >> 1, 0), true, 127, true), "2^126 does not fit s127");
  TEST_ASSERT(Int128_fitsWidth(mk(~TOP >> 1, ONES), true, 127, true), "2^126-1 fits s127");
  TEST_ASSERT(
      Int128_fitsWidth(mk(UINT64_C(0xC000000000000000), 0), true, 127, true), "-2^126 fits s127");
  TEST_ASSERT(!Int128_fitsWidth(kMin, true, 127, true), "-2^127 does not fit s127");
  TEST_ASSERT(Int128_fitsWidth(kMax, false, 127, false), "2^127-1 fits u127");
  TEST_ASSERT(!Int128_fitsWidth(kMin, false, 127, false), "2^127 does not fit u127");

  TEST_ASSERT(Int128_fitsWidth(kOnes, false, 128, false), "2^128-1 fits unsigned __int128");
  TEST_ASSERT(!Int128_fitsWidth(kOnes, false, 128, true), "2^128-1 does not fit __int128");
  TEST_ASSERT(Int128_fitsWidth(kMin, true, 128, true), "-2^127 fits __int128");
  TEST_ASSERT(!Int128_fitsWidth(kMin, true, 128, false), "-2^127 does not fit unsigned");
  TEST_ASSERT(!Int128_fitsWidth(kMin, false, 128, true), "2^127 does not fit __int128");
  TEST_ASSERT(Int128_fitsWidth(kMax, true, 128, false), "2^127-1 fits unsigned __int128");
}

/// The decimal text of Int128 and Int256 values, and the hexadecimal text of Int256 values.
static void testText(void) {
  char buf[INT128_DECIMAL_SIZE];
  Int128_toDecimal(mk(0, 0), true, buf);
  EXPECT_TEXT(buf, "0");
  Int128_toDecimal(mk(0, 0), false, buf);
  EXPECT_TEXT(buf, "0");
  Int128_toDecimal(kOnes, true, buf);
  EXPECT_TEXT(buf, "-1");
  Int128_toDecimal(kOnes, false, buf);
  EXPECT_TEXT(buf, "340282366920938463463374607431768211455");
  Int128_toDecimal(kMin, true, buf);
  EXPECT_TEXT(buf, "-170141183460469231731687303715884105728");
  Int128_toDecimal(kMin, false, buf);
  EXPECT_TEXT(buf, "170141183460469231731687303715884105728");
  Int128_toDecimal(kMax, true, buf);
  EXPECT_TEXT(buf, "170141183460469231731687303715884105727");
  Int128_toDecimal(Int128_fromS64(INT64_MIN), true, buf);
  EXPECT_TEXT(buf, "-9223372036854775808");
  Int128_toDecimal(mk(0, ONES), true, buf);
  EXPECT_TEXT(buf, "18446744073709551615");
  Int128_toDecimal(mk(1, 0), true, buf);
  EXPECT_TEXT(buf, "18446744073709551616");

  char wide[INT256_DECIMAL_SIZE];
  Int256 zero = {{0, 0, 0, 0}};
  Int256_toDecimal(zero, true, wide);
  EXPECT_TEXT(wide, "0");
  Int256_toDecimal(Int128_mulWide(kOnes, kOnes, false), false, wide);
  EXPECT_TEXT(
      wide, "115792089237316195423570985008687907852589419931798687112530834793049593217025");
  Int256_toDecimal(Int128_mulWide(kMin, kMin, true), true, wide);
  EXPECT_TEXT(
      wide, "28948022309329048855892746252171976963317496166410141009864396001978282409984");
  Int256_toDecimal(Int128_mulWide(kMax, kMin, true), true, wide);
  EXPECT_TEXT(
      wide, "-28948022309329048855892746252171976963147354982949671778132708698262398304256");
  Int256 min256 = {{0, 0, 0, TOP}};
  Int256_toDecimal(min256, true, wide);
  EXPECT_TEXT(
      wide, "-57896044618658097711785492504343953926634992332820282019728792003956564819968");
  Int256 ones256 = {{ONES, ONES, ONES, ONES}};
  Int256_toDecimal(ones256, true, wide);
  EXPECT_TEXT(wide, "-1");
  Int256_toDecimal(ones256, false, wide);
  EXPECT_TEXT(
      wide, "115792089237316195423570985008687907853269984665640564039457584007913129639935");

  char hex[INT256_HEX_SIZE];
  Int256_toHex(zero, hex);
  EXPECT_TEXT(hex, "0");
  Int256 shifted = {{UINT64_C(0x100000000), 0, 0, 0}};
  Int256_toHex(shifted, hex);
  EXPECT_TEXT(hex, "100000000");
  // Clang's text for `0xab << 30`: upper case digits.
  Int256 letters = {{UINT64_C(0x2AC0000000), 0, 0, 0}};
  Int256_toHex(letters, hex);
  EXPECT_TEXT(hex, "2AC0000000");
  // Clang's texts for `(__int128)0xab << 125` and `(__int128)0x7fffffffffffffffLL << 127`.
  Int256 big = {{0, UINT64_C(0x6000000000000000), UINT64_C(0x15), 0}};
  Int256_toHex(big, hex);
  EXPECT_TEXT(hex, "1560000000000000000000000000000000");
  Int256 mixed = {{0, TOP, UINT64_C(0x3FFFFFFFFFFFFFFF), 0}};
  Int256_toHex(mixed, hex);
  EXPECT_TEXT(hex, "3FFFFFFFFFFFFFFF80000000000000000000000000000000");
  Int256_toHex(ones256, hex);
  EXPECT_TEXT(hex, "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF");
}

int test_int128_main(void) {
  testFrom();
  testAddSub();
  testMul();
  testDiv();
  testShifts();
  testWide();
  testBitsAndCompare();
  testTruncate();
  testFitsWidth();
  testText();
  TEST_PASS();
  return 0;
}
