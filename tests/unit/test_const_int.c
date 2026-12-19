/// \file test_const_int.c
/// Unit tests for integer constants: the operators of C on them with the values, problems and
/// note texts Clang 18 gives (signed overflow, division and shifts as measured, the problem
/// Clang notes when two apply to one shift, every operator on `__int128` and `unsigned
/// __int128` at their extremes), the shift overflow warning, typedef sugar in the texts, the
/// conversions between every pair of integer kinds at the edges on a target whose plain `char` is
/// signed and on one where it is unsigned, `!`, the truth of a value, the printing of values and
/// the gathering of the problems of one expression.

#include "ConstValue.h"

#include "ConstCases.h"
#include "test_common.h"

#include <string.h>

/// The four targets.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// A type table over one target, with a string table for the names of typedefs.
typedef struct IntFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs.
  StringTable strings;
  /// The table of the values' types.
  TypeTable tt;
  /// The name of the target, for failure messages.
  const char *targetName;
} IntFixture;

/// Start a fixture on the target named \p targetName.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
static void IntFixture_init(IntFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
  f->targetName = targetName;
}

/// Free a fixture.
///
/// \param f The fixture.
static void IntFixture_done(IntFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param text A decimal integer, with an optional `-`.
/// \return its value modulo 2^128.
static Int128 dec(const char *text) {
  Int128 v;
  TEST_ASSERT(ConstCase_parseInteger(text, text + strlen(text), &v), "a decimal integer");
  return v;
}

/// \param f The fixture.
/// \param kind An integer kind.
/// \param text The value in decimal.
/// \return an integer constant of the built-in type of that kind.
static ConstValue mkInt(IntFixture *f, TypeKind kind, const char *text) {
  ConstValue v;
  ConstValue_initInt(&v, &f->tt, TypeTable_builtin(&f->tt, kind), dec(text));
  return v;
}

/// \param f The fixture.
/// \param v A known integer value.
/// \return its text as ConstValue_format() writes it, in a static buffer.
static const char *fmtValue(IntFixture *f, const ConstValue *v) {
  static char buf[INT256_DECIMAL_SIZE];
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstValue_format(&f->tt, v, &sb);
  snprintf(buf, sizeof(buf), "%s", sb.data);
  StringBuffer_done(&sb);
  return buf;
}

/// \param f The fixture.
/// \param p A problem.
/// \param d Its detail.
/// \return the text of the note, in a static buffer.
static const char *fmtNote(IntFixture *f, ConstProblem p, const ConstDetail *d) {
  static char buf[256];
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstProblem_formatNote(p, d, &sb);
  snprintf(buf, sizeof(buf), "%s", sb.data);
  StringBuffer_done(&sb);
  return buf;
}

/// An operation on integer constants and what Clang 18 gives for it.
typedef struct IntRow {
  /// The C expression, for failure messages.
  const char *expr;
  /// The type of the operands (the left one of a shift).
  TypeKind type;
  /// The operator.
  ConstOp op;
  /// The left or only operand, in decimal.
  const char *a;
  /// The type of the right operand of a shift; TY_VOID for the other operators.
  TypeKind countType;
  /// The right operand, in decimal; NULL for a unary operator.
  const char *b;
  /// The value, in decimal; NULL for none.
  const char *value;
  /// The problem.
  ConstProblem problem;
  /// Whether the operation is undefined behaviour.
  bool undefined;
  /// The text of the note; NULL when there is no problem.
  const char *note;
} IntRow;

/// The smallest `__int128`, -2^127.
#define I128_MIN "-170141183460469231731687303715884105728"
/// The largest `__int128`, 2^127 - 1.
#define I128_MAX "170141183460469231731687303715884105727"
/// The largest `unsigned __int128`, 2^128 - 1.
#define U128_MAX "340282366920938463463374607431768211455"
/// 2^127.
#define P127 "170141183460469231731687303715884105728"
/// 2^64.
#define P64 "18446744073709551616"

/// The last fields of a row without a problem.
#define NO_PROBLEM CONST_PROBLEM_NONE, false, NULL
/// The last fields of a row with a signed overflow whose exact result is \p v, of type \p t.
#define OVERFLOW_NOTE(v, t)     \
  CONST_PROBLEM_OVERFLOW, true, \
      "value " v " is outside the range of representable values of type '" t "'"
/// The last fields of a row with `MIN / -1` or `MIN % -1`, -MIN being \p v, of type \p t.
#define DIV_OVERFLOW_NOTE(v, t)     \
  CONST_PROBLEM_DIV_OVERFLOW, true, \
      "value " v " is outside the range of representable values of type '" t "'"
/// The last fields of a row with an integer division by zero.
#define DIV_BY_ZERO_NOTE CONST_PROBLEM_DIV_BY_ZERO, false, "division by zero"
/// The last fields of a row with a shift by the negative count \p n.
#define NEGATIVE_COUNT_NOTE(n) CONST_PROBLEM_SHIFT_NEGATIVE_COUNT, false, "negative shift count " n
/// The last fields of a row with a shift by the count \p n, at or above the width \p w of the
/// type \p t.
#define TOO_LARGE_NOTE(n, t, w)               \
  CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE, false, \
      "shift count " n " >= width of type '" t "' (" w " bits)"
/// The last fields of a row with a left shift of the negative value \p v.
#define NEGATIVE_VALUE_NOTE(v) \
  CONST_PROBLEM_SHIFT_NEGATIVE_VALUE, false, "left shift of negative value " v
/// The last fields of a row with a left shift that discards bits.
#define DISCARDS_NOTE CONST_PROBLEM_SHIFT_DISCARDS_BITS, false, "signed left shift discards bits"

/// Signed overflow, division and shifts, single operations measured with Clang 18 on the four
/// targets (`5 + 2147483647` stands for `ci + 2147483647` with `const int ci = 5`), and shifts to
/// which two problems apply.
// clang-format off
static const IntRow kMeasuredRows[] = {
    {"2147483647 + 1", TY_INT, CONST_OP_ADD, "2147483647", TY_VOID, "1", "-2147483648",
     OVERFLOW_NOTE("2147483648", "int")},
    {"-2147483647 - 2", TY_INT, CONST_OP_SUB, "-2147483647", TY_VOID, "2", "2147483647",
     OVERFLOW_NOTE("-2147483649", "int")},
    {"-(-2147483647-1)", TY_INT, CONST_OP_NEG, "-2147483648", TY_VOID, NULL, "-2147483648",
     OVERFLOW_NOTE("2147483648", "int")},
    {"65536 * 65536", TY_INT, CONST_OP_MUL, "65536", TY_VOID, "65536", "0",
     OVERFLOW_NOTE("4294967296", "int")},
    {"2147483647 * 2", TY_INT, CONST_OP_MUL, "2147483647", TY_VOID, "2", "-2",
     OVERFLOW_NOTE("4294967294", "int")},
    {"(-2147483647-1) * -1", TY_INT, CONST_OP_MUL, "-2147483648", TY_VOID, "-1", "-2147483648",
     OVERFLOW_NOTE("2147483648", "int")},
    {"2147483647u + 1", TY_UINT, CONST_OP_ADD, "2147483647", TY_VOID, "1", "2147483648",
     NO_PROBLEM},
    {"0u - 1", TY_UINT, CONST_OP_SUB, "0", TY_VOID, "1", "4294967295", NO_PROBLEM},
    {"-1u", TY_UINT, CONST_OP_NEG, "1", TY_VOID, NULL, "4294967295", NO_PROBLEM},
    {"18446744073709551615ULL + 1", TY_ULLONG, CONST_OP_ADD, "18446744073709551615", TY_VOID, "1",
     "0", NO_PROBLEM},
    {"9223372036854775807LL + 1", TY_LLONG, CONST_OP_ADD, "9223372036854775807", TY_VOID, "1",
     "-9223372036854775808", OVERFLOW_NOTE("9223372036854775808", "long long")},
    {"9223372036854775807LL * 2", TY_LLONG, CONST_OP_MUL, "9223372036854775807", TY_VOID, "2", "-2",
     OVERFLOW_NOTE("18446744073709551614", "long long")},
    {"-(-9223372036854775807LL-1)", TY_LLONG, CONST_OP_NEG, "-9223372036854775808", TY_VOID, NULL,
     "-9223372036854775808", OVERFLOW_NOTE("9223372036854775808", "long long")},
    {"9223372036854775807L + 1", TY_LONG, CONST_OP_ADD, "9223372036854775807", TY_VOID, "1",
     "-9223372036854775808", OVERFLOW_NOTE("9223372036854775808", "long")},
    {"((__int128)1 << 126) * 2", TY_INT128, CONST_OP_MUL, "85070591730234615865843651857942052864",
     TY_VOID, "2", I128_MIN, OVERFLOW_NOTE(P127, "__int128")},
    {"((__int128)1 << 127) * 2", TY_INT128, CONST_OP_MUL, I128_MIN, TY_VOID, "2", "0",
     OVERFLOW_NOTE("-340282366920938463463374607431768211456", "__int128")},
    {"(__int128)(~(unsigned __int128)0 >> 1) + 1", TY_INT128, CONST_OP_ADD, I128_MAX, TY_VOID, "1",
     I128_MIN, OVERFLOW_NOTE(P127, "__int128")},
    {"-((__int128)1 << 127)", TY_INT128, CONST_OP_NEG, I128_MIN, TY_VOID, NULL, I128_MIN,
     OVERFLOW_NOTE(P127, "__int128")},
    {"((unsigned __int128)1 << 127) * 2", TY_UINT128, CONST_OP_MUL, P127, TY_VOID, "2", "0",
     NO_PROBLEM},
    {"(signed char)127 + 1", TY_INT, CONST_OP_ADD, "127", TY_VOID, "1", "128", NO_PROBLEM},
    {"(short)32767 * (short)32767", TY_INT, CONST_OP_MUL, "32767", TY_VOID, "32767", "1073676289",
     NO_PROBLEM},
    {"(unsigned short)65535 * (unsigned short)65535", TY_INT, CONST_OP_MUL, "65535", TY_VOID,
     "65535", "-131071", OVERFLOW_NOTE("4294836225", "int")},
    {"(unsigned char)255 << 24", TY_INT, CONST_OP_SHL, "255", TY_INT, "24", "-16777216",
     NO_PROBLEM},
    {"(1 << 30) * 2", TY_INT, CONST_OP_MUL, "1073741824", TY_VOID, "2", "-2147483648",
     OVERFLOW_NOTE("2147483648", "int")},
    {"5 + 2147483647", TY_INT, CONST_OP_ADD, "5", TY_VOID, "2147483647", "-2147483644",
     OVERFLOW_NOTE("2147483652", "int")},
    {"1 / 0", TY_INT, CONST_OP_DIV, "1", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"0 / 0", TY_INT, CONST_OP_DIV, "0", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"1u / 0u", TY_UINT, CONST_OP_DIV, "1", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"(__int128)1 / 0", TY_INT128, CONST_OP_DIV, "1", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"1 % 0", TY_INT, CONST_OP_REM, "1", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"(-2147483647-1) / -1", TY_INT, CONST_OP_DIV, "-2147483648", TY_VOID, "-1", "-2147483648",
     DIV_OVERFLOW_NOTE("2147483648", "int")},
    {"(-2147483647-1) % -1", TY_INT, CONST_OP_REM, "-2147483648", TY_VOID, "-1", "0",
     DIV_OVERFLOW_NOTE("2147483648", "int")},
    {"(-9223372036854775807LL-1) / -1", TY_LLONG, CONST_OP_DIV, "-9223372036854775808", TY_VOID,
     "-1", "-9223372036854775808", DIV_OVERFLOW_NOTE("9223372036854775808", "long long")},
    {"(-9223372036854775807LL-1) % -1", TY_LLONG, CONST_OP_REM, "-9223372036854775808", TY_VOID,
     "-1", "0", DIV_OVERFLOW_NOTE("9223372036854775808", "long long")},
    {"((__int128)1 << 127) / -1", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, "-1", I128_MIN,
     DIV_OVERFLOW_NOTE(P127, "__int128")},
    {"-7 / 2", TY_INT, CONST_OP_DIV, "-7", TY_VOID, "2", "-3", NO_PROBLEM},
    {"-7 % 2", TY_INT, CONST_OP_REM, "-7", TY_VOID, "2", "-1", NO_PROBLEM},
    {"7 % -2", TY_INT, CONST_OP_REM, "7", TY_VOID, "-2", "1", NO_PROBLEM},
    {"-7 / 2u", TY_UINT, CONST_OP_DIV, "4294967289", TY_VOID, "2", "2147483644", NO_PROBLEM},
    {"1 << -1", TY_INT, CONST_OP_SHL, "1", TY_INT, "-1", "0", NEGATIVE_COUNT_NOTE("-1")},
    {"1 >> -1", TY_INT, CONST_OP_SHR, "1", TY_INT, "-1", "2", NEGATIVE_COUNT_NOTE("-1")},
    {"1 << 32", TY_INT, CONST_OP_SHL, "1", TY_INT, "32", "-2147483648", TOO_LARGE_NOTE("32", "int",
     "32")},
    {"1 >> 32", TY_INT, CONST_OP_SHR, "1", TY_INT, "32", "0", TOO_LARGE_NOTE("32", "int", "32")},
    {"1 << 31", TY_INT, CONST_OP_SHL, "1", TY_INT, "31", "-2147483648", NO_PROBLEM},
    {"3 << 30", TY_INT, CONST_OP_SHL, "3", TY_INT, "30", "-1073741824", NO_PROBLEM},
    {"2 << 31", TY_INT, CONST_OP_SHL, "2", TY_INT, "31", "0", DISCARDS_NOTE},
    {"5 << 33", TY_INT, CONST_OP_SHL, "5", TY_INT, "33", "-2147483648", TOO_LARGE_NOTE("33", "int",
     "32")},
    {"-1 << 1", TY_INT, CONST_OP_SHL, "-1", TY_INT, "1", "-2", NEGATIVE_VALUE_NOTE("-1")},
    {"-1 << 0", TY_INT, CONST_OP_SHL, "-1", TY_INT, "0", "-1", NEGATIVE_VALUE_NOTE("-1")},
    {"-1 >> 1", TY_INT, CONST_OP_SHR, "-1", TY_INT, "1", "-1", NO_PROBLEM},
    {"-8 >> 1", TY_INT, CONST_OP_SHR, "-8", TY_INT, "1", "-4", NO_PROBLEM},
    {"-7 >> 1", TY_INT, CONST_OP_SHR, "-7", TY_INT, "1", "-4", NO_PROBLEM},
    {"1u << 32", TY_UINT, CONST_OP_SHL, "1", TY_INT, "32", "2147483648", TOO_LARGE_NOTE("32",
     "unsigned int", "32")},
    {"1u << 31", TY_UINT, CONST_OP_SHL, "1", TY_INT, "31", "2147483648", NO_PROBLEM},
    {"1LL << 63", TY_LLONG, CONST_OP_SHL, "1", TY_INT, "63", "-9223372036854775808", NO_PROBLEM},
    {"1L << 63", TY_LONG, CONST_OP_SHL, "1", TY_INT, "63", "-9223372036854775808", NO_PROBLEM},
    {"1LL << 64", TY_LLONG, CONST_OP_SHL, "1", TY_INT, "64", "-9223372036854775808",
     TOO_LARGE_NOTE("64", "long long", "64")},
    {"(1LL << 62) << 1", TY_LLONG, CONST_OP_SHL, "4611686018427387904", TY_INT, "1",
     "-9223372036854775808", NO_PROBLEM},
    {"(char)1 << 31", TY_INT, CONST_OP_SHL, "1", TY_INT, "31", "-2147483648", NO_PROBLEM},
    {"1 << (char)31", TY_INT, CONST_OP_SHL, "1", TY_INT, "31", "-2147483648", NO_PROBLEM},
    {"(char)1 << 32", TY_INT, CONST_OP_SHL, "1", TY_INT, "32", "-2147483648", TOO_LARGE_NOTE("32",
     "int", "32")},
    {"(short)-1 << 1", TY_INT, CONST_OP_SHL, "-1", TY_INT, "1", "-2", NEGATIVE_VALUE_NOTE("-1")},
    {"(unsigned char)1 << 8", TY_INT, CONST_OP_SHL, "1", TY_INT, "8", "256", NO_PROBLEM},
    {"(__int128)1 << 127", TY_INT128, CONST_OP_SHL, "1", TY_INT, "127", I128_MIN, NO_PROBLEM},
    {"(__int128)1 << 128", TY_INT128, CONST_OP_SHL, "1", TY_INT, "128", I128_MIN,
     TOO_LARGE_NOTE("128", "__int128", "128")},
    {"(unsigned __int128)1 << 128", TY_UINT128, CONST_OP_SHL, "1", TY_INT, "128", P127,
     TOO_LARGE_NOTE("128", "unsigned __int128", "128")},
    {"(__int128)1 << 64", TY_INT128, CONST_OP_SHL, "1", TY_INT, "64", P64, NO_PROBLEM},
    {"(__int128)-1 >> 127", TY_INT128, CONST_OP_SHR, "-1", TY_INT, "127", "-1", NO_PROBLEM},
    {"1 << (__int128)200", TY_INT, CONST_OP_SHL, "1", TY_INT128, "200", "-2147483648",
     TOO_LARGE_NOTE("200", "int", "32")},
    {"1 << (__int128)3", TY_INT, CONST_OP_SHL, "1", TY_INT128, "3", "8", NO_PROBLEM},
    {"1 << 1LL", TY_INT, CONST_OP_SHL, "1", TY_LLONG, "1", "2", NO_PROBLEM},
    {"(short)1 << 1L", TY_INT, CONST_OP_SHL, "1", TY_LONG, "1", "2", NO_PROBLEM},
    {"0 << 32", TY_INT, CONST_OP_SHL, "0", TY_INT, "32", "0", TOO_LARGE_NOTE("32", "int", "32")},
    {"0 << -1", TY_INT, CONST_OP_SHL, "0", TY_INT, "-1", "0", NEGATIVE_COUNT_NOTE("-1")},
    {"1 << 4294967296LL", TY_INT, CONST_OP_SHL, "1", TY_LLONG, "4294967296", "-2147483648",
     TOO_LARGE_NOTE("4294967296", "int", "32")},
    {"-1 << 32", TY_INT, CONST_OP_SHL, "-1", TY_INT, "32", "-2147483648", TOO_LARGE_NOTE("32",
     "int", "32")},
    {"-1 >> 32", TY_INT, CONST_OP_SHR, "-1", TY_INT, "32", "-1", TOO_LARGE_NOTE("32", "int", "32")},
    {"-1 << -1", TY_INT, CONST_OP_SHL, "-1", TY_INT, "-1", "-1", NEGATIVE_COUNT_NOTE("-1")},
    {"2 << -1", TY_INT, CONST_OP_SHL, "2", TY_INT, "-1", "1", NEGATIVE_COUNT_NOTE("-1")},
    {"1 >> -40", TY_INT, CONST_OP_SHR, "1", TY_INT, "-40", "-2147483648",
     NEGATIVE_COUNT_NOTE("-40")},

};
// clang-format on

/// Every operator on `__int128` and `unsigned __int128` at the extremes: the exact results of
/// up to 256 bits in the overflow notes, `MIN / -1`, the shifts by 127, by 128, by a negative
/// and by a 128-bit count, and the comparisons in the signedness of the type.
// clang-format off
static const IntRow kInt128Rows[] = {
    {"INT128_MAX + 1", TY_INT128, CONST_OP_ADD, I128_MAX, TY_VOID, "1", I128_MIN,
     OVERFLOW_NOTE(P127, "__int128")},
    {"INT128_MIN + -1", TY_INT128, CONST_OP_ADD, I128_MIN, TY_VOID, "-1", I128_MAX,
     OVERFLOW_NOTE("-170141183460469231731687303715884105729", "__int128")},
    {"INT128_MAX + INT128_MIN", TY_INT128, CONST_OP_ADD, I128_MAX, TY_VOID, I128_MIN, "-1",
     NO_PROBLEM},
    {"INT128_MAX + INT128_MAX", TY_INT128, CONST_OP_ADD, I128_MAX, TY_VOID, I128_MAX, "-2",
     OVERFLOW_NOTE("340282366920938463463374607431768211454", "__int128")},
    {"INT128_MIN + INT128_MIN", TY_INT128, CONST_OP_ADD, I128_MIN, TY_VOID, I128_MIN, "0",
     OVERFLOW_NOTE("-340282366920938463463374607431768211456", "__int128")},
    {"INT128_MIN - 1", TY_INT128, CONST_OP_SUB, I128_MIN, TY_VOID, "1", I128_MAX,
     OVERFLOW_NOTE("-170141183460469231731687303715884105729", "__int128")},
    {"INT128_MAX - -1", TY_INT128, CONST_OP_SUB, I128_MAX, TY_VOID, "-1", I128_MIN,
     OVERFLOW_NOTE(P127, "__int128")},
    {"0 - INT128_MIN", TY_INT128, CONST_OP_SUB, "0", TY_VOID, I128_MIN, I128_MIN,
     OVERFLOW_NOTE(P127, "__int128")},
    {"INT128_MIN - INT128_MAX", TY_INT128, CONST_OP_SUB, I128_MIN, TY_VOID, I128_MAX, "1",
     OVERFLOW_NOTE("-340282366920938463463374607431768211455", "__int128")},
    {"-1 - INT128_MAX", TY_INT128, CONST_OP_SUB, "-1", TY_VOID, I128_MAX, I128_MIN, NO_PROBLEM},
    {"INT128_MAX * INT128_MAX", TY_INT128, CONST_OP_MUL, I128_MAX, TY_VOID, I128_MAX, "1",
     OVERFLOW_NOTE("28948022309329048855892746252171976962977213799489202546401021394546514198529",
     "__int128")},
    {"INT128_MIN * INT128_MIN", TY_INT128, CONST_OP_MUL, I128_MIN, TY_VOID, I128_MIN, "0",
     OVERFLOW_NOTE("28948022309329048855892746252171976963317496166410141009864396001978282409984",
     "__int128")},
    {"INT128_MIN * INT128_MAX", TY_INT128, CONST_OP_MUL, I128_MIN, TY_VOID, I128_MAX, I128_MIN,
     OVERFLOW_NOTE("-28948022309329048855892746252171976963147354982949671778132708698262398304256",
     "__int128")},
    {"INT128_MIN * -1", TY_INT128, CONST_OP_MUL, I128_MIN, TY_VOID, "-1", I128_MIN,
     OVERFLOW_NOTE(P127, "__int128")},
    {"INT128_MAX * -1", TY_INT128, CONST_OP_MUL, I128_MAX, TY_VOID, "-1",
     "-170141183460469231731687303715884105727", NO_PROBLEM},
    {"2^64 * 2^64", TY_INT128, CONST_OP_MUL, P64, TY_VOID, P64, "0",
     OVERFLOW_NOTE("340282366920938463463374607431768211456", "__int128")},
    {"(2^64 - 1) * (2^64 - 1)", TY_INT128, CONST_OP_MUL, "18446744073709551615", TY_VOID,
     "18446744073709551615", "-36893488147419103231",
     OVERFLOW_NOTE("340282366920938463426481119284349108225", "__int128")},
    {"2^63 * 2^63", TY_INT128, CONST_OP_MUL, "9223372036854775808", TY_VOID, "9223372036854775808",
     "85070591730234615865843651857942052864", NO_PROBLEM},
    {"-2^63 * 2^64", TY_INT128, CONST_OP_MUL, "-9223372036854775808", TY_VOID, P64, I128_MIN,
     NO_PROBLEM},
    {"INT128_MIN / -1", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, "-1", I128_MIN,
     DIV_OVERFLOW_NOTE(P127, "__int128")},
    {"INT128_MIN / 1", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, "1", I128_MIN, NO_PROBLEM},
    {"INT128_MAX / -1", TY_INT128, CONST_OP_DIV, I128_MAX, TY_VOID, "-1",
     "-170141183460469231731687303715884105727", NO_PROBLEM},
    {"INT128_MIN / INT128_MAX", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, I128_MAX, "-1",
     NO_PROBLEM},
    {"INT128_MAX / INT128_MIN", TY_INT128, CONST_OP_DIV, I128_MAX, TY_VOID, I128_MIN, "0",
     NO_PROBLEM},
    {"INT128_MIN / 2^64", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, P64, "-9223372036854775808",
     NO_PROBLEM},
    {"-1 / 2^64", TY_INT128, CONST_OP_DIV, "-1", TY_VOID, P64, "0", NO_PROBLEM},
    {"INT128_MIN / 0", TY_INT128, CONST_OP_DIV, I128_MIN, TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"INT128_MIN % -1", TY_INT128, CONST_OP_REM, I128_MIN, TY_VOID, "-1", "0",
     DIV_OVERFLOW_NOTE(P127, "__int128")},
    {"INT128_MIN % INT128_MAX", TY_INT128, CONST_OP_REM, I128_MIN, TY_VOID, I128_MAX, "-1",
     NO_PROBLEM},
    {"INT128_MAX % INT128_MIN", TY_INT128, CONST_OP_REM, I128_MAX, TY_VOID, I128_MIN, I128_MAX,
     NO_PROBLEM},
    {"INT128_MIN % 3", TY_INT128, CONST_OP_REM, I128_MIN, TY_VOID, "3", "-2", NO_PROBLEM},
    {"INT128_MAX % 0", TY_INT128, CONST_OP_REM, I128_MAX, TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"-INT128_MIN", TY_INT128, CONST_OP_NEG, I128_MIN, TY_VOID, NULL, I128_MIN, OVERFLOW_NOTE(P127,
     "__int128")},
    {"-INT128_MAX", TY_INT128, CONST_OP_NEG, I128_MAX, TY_VOID, NULL,
     "-170141183460469231731687303715884105727", NO_PROBLEM},
    {"-0", TY_INT128, CONST_OP_NEG, "0", TY_VOID, NULL, "0", NO_PROBLEM},
    {"~INT128_MIN", TY_INT128, CONST_OP_NOT, I128_MIN, TY_VOID, NULL, I128_MAX, NO_PROBLEM},
    {"~0", TY_INT128, CONST_OP_NOT, "0", TY_VOID, NULL, "-1", NO_PROBLEM},
    {"!INT128_MIN", TY_INT128, CONST_OP_LNOT, I128_MIN, TY_VOID, NULL, "0", NO_PROBLEM},
    {"!0", TY_INT128, CONST_OP_LNOT, "0", TY_VOID, NULL, "1", NO_PROBLEM},
    {"!2^64", TY_INT128, CONST_OP_LNOT, P64, TY_VOID, NULL, "0", NO_PROBLEM},
    {"INT128_MIN & -1", TY_INT128, CONST_OP_AND, I128_MIN, TY_VOID, "-1", I128_MIN, NO_PROBLEM},
    {"INT128_MIN | INT128_MAX", TY_INT128, CONST_OP_OR, I128_MIN, TY_VOID, I128_MAX, "-1",
     NO_PROBLEM},
    {"INT128_MIN ^ -1", TY_INT128, CONST_OP_XOR, I128_MIN, TY_VOID, "-1", I128_MAX, NO_PROBLEM},
    {"1 << 127", TY_INT128, CONST_OP_SHL, "1", TY_INT, "127", I128_MIN, NO_PROBLEM},
    {"1 << 128", TY_INT128, CONST_OP_SHL, "1", TY_INT, "128", I128_MIN, TOO_LARGE_NOTE("128",
     "__int128", "128")},
    {"INT128_MAX << 1", TY_INT128, CONST_OP_SHL, I128_MAX, TY_INT, "1", "-2", NO_PROBLEM},
    {"2^126 << 1", TY_INT128, CONST_OP_SHL, "85070591730234615865843651857942052864", TY_INT, "1",
     I128_MIN, NO_PROBLEM},
    {"3 << 127", TY_INT128, CONST_OP_SHL, "3", TY_INT, "127", I128_MIN, DISCARDS_NOTE},
    {"INT128_MAX << 2", TY_INT128, CONST_OP_SHL, I128_MAX, TY_INT, "2", "-4", DISCARDS_NOTE},
    {"INT128_MIN << 0", TY_INT128, CONST_OP_SHL, I128_MIN, TY_INT, "0", I128_MIN,
     NEGATIVE_VALUE_NOTE(I128_MIN)},
    {"1 << -1", TY_INT128, CONST_OP_SHL, "1", TY_INT, "-1", "0", NEGATIVE_COUNT_NOTE("-1")},
    {"1 << (unsigned __int128)UINT128_MAX", TY_INT128, CONST_OP_SHL, "1", TY_UINT128, U128_MAX,
     I128_MIN, TOO_LARGE_NOTE(U128_MAX, "__int128", "128")},
    {"1 << INT128_MIN", TY_INT128, CONST_OP_SHL, "1", TY_INT128, I128_MIN, "0",
     NEGATIVE_COUNT_NOTE(I128_MIN)},
    {"INT128_MIN >> 127", TY_INT128, CONST_OP_SHR, I128_MIN, TY_INT, "127", "-1", NO_PROBLEM},
    {"INT128_MIN >> 128", TY_INT128, CONST_OP_SHR, I128_MIN, TY_INT, "128", "-1",
     TOO_LARGE_NOTE("128", "__int128", "128")},
    {"INT128_MAX >> 126", TY_INT128, CONST_OP_SHR, I128_MAX, TY_INT, "126", "1", NO_PROBLEM},
    {"INT128_MIN >> -1", TY_INT128, CONST_OP_SHR, I128_MIN, TY_INT, "-1", "0",
     NEGATIVE_COUNT_NOTE("-1")},
    {"INT128_MIN < INT128_MAX", TY_INT128, CONST_OP_LT, I128_MIN, TY_VOID, I128_MAX, "1",
     NO_PROBLEM},
    {"INT128_MIN > -1", TY_INT128, CONST_OP_GT, I128_MIN, TY_VOID, "-1", "0", NO_PROBLEM},
    {"-1 <= INT128_MIN", TY_INT128, CONST_OP_LE, "-1", TY_VOID, I128_MIN, "0", NO_PROBLEM},
    {"INT128_MAX >= INT128_MAX", TY_INT128, CONST_OP_GE, I128_MAX, TY_VOID, I128_MAX, "1",
     NO_PROBLEM},
    {"INT128_MIN == INT128_MIN", TY_INT128, CONST_OP_EQ, I128_MIN, TY_VOID, I128_MIN, "1",
     NO_PROBLEM},
    {"INT128_MIN != INT128_MAX", TY_INT128, CONST_OP_NE, I128_MIN, TY_VOID, I128_MAX, "1",
     NO_PROBLEM},
    {"UINT128_MAX + 1", TY_UINT128, CONST_OP_ADD, U128_MAX, TY_VOID, "1", "0", NO_PROBLEM},
    {"0 - 1", TY_UINT128, CONST_OP_SUB, "0", TY_VOID, "1", U128_MAX, NO_PROBLEM},
    {"UINT128_MAX * UINT128_MAX", TY_UINT128, CONST_OP_MUL, U128_MAX, TY_VOID, U128_MAX, "1",
     NO_PROBLEM},
    {"2^64 * 2^64", TY_UINT128, CONST_OP_MUL, P64, TY_VOID, P64, "0", NO_PROBLEM},
    {"UINT128_MAX / 2^64", TY_UINT128, CONST_OP_DIV, U128_MAX, TY_VOID, P64, "18446744073709551615",
     NO_PROBLEM},
    {"UINT128_MAX / UINT128_MAX", TY_UINT128, CONST_OP_DIV, U128_MAX, TY_VOID, U128_MAX, "1",
     NO_PROBLEM},
    {"2^127 / 3", TY_UINT128, CONST_OP_DIV, P127, TY_VOID, "3",
     "56713727820156410577229101238628035242", NO_PROBLEM},
    {"UINT128_MAX % 2^64", TY_UINT128, CONST_OP_REM, U128_MAX, TY_VOID, P64, "18446744073709551615",
     NO_PROBLEM},
    {"UINT128_MAX % 10", TY_UINT128, CONST_OP_REM, U128_MAX, TY_VOID, "10", "5", NO_PROBLEM},
    {"UINT128_MAX / 0", TY_UINT128, CONST_OP_DIV, U128_MAX, TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"1 % 0", TY_UINT128, CONST_OP_REM, "1", TY_VOID, "0", NULL, DIV_BY_ZERO_NOTE},
    {"-1", TY_UINT128, CONST_OP_NEG, "1", TY_VOID, NULL, U128_MAX, NO_PROBLEM},
    {"-2^127", TY_UINT128, CONST_OP_NEG, P127, TY_VOID, NULL, P127, NO_PROBLEM},
    {"~0", TY_UINT128, CONST_OP_NOT, "0", TY_VOID, NULL, U128_MAX, NO_PROBLEM},
    {"!UINT128_MAX", TY_UINT128, CONST_OP_LNOT, U128_MAX, TY_VOID, NULL, "0", NO_PROBLEM},
    {"UINT128_MAX & 2^64", TY_UINT128, CONST_OP_AND, U128_MAX, TY_VOID, P64, P64, NO_PROBLEM},
    {"2^127 | 1", TY_UINT128, CONST_OP_OR, P127, TY_VOID, "1",
     "170141183460469231731687303715884105729", NO_PROBLEM},
    {"UINT128_MAX ^ 2^127", TY_UINT128, CONST_OP_XOR, U128_MAX, TY_VOID, P127, I128_MAX,
     NO_PROBLEM},
    {"1 << 127", TY_UINT128, CONST_OP_SHL, "1", TY_INT, "127", P127, NO_PROBLEM},
    {"1 << 128", TY_UINT128, CONST_OP_SHL, "1", TY_INT, "128", P127, TOO_LARGE_NOTE("128",
     "unsigned __int128", "128")},
    {"UINT128_MAX << 1", TY_UINT128, CONST_OP_SHL, U128_MAX, TY_INT, "1",
     "340282366920938463463374607431768211454", NO_PROBLEM},
    {"1 << -1", TY_UINT128, CONST_OP_SHL, "1", TY_INT, "-1", "0", NEGATIVE_COUNT_NOTE("-1")},
    {"UINT128_MAX >> 127", TY_UINT128, CONST_OP_SHR, U128_MAX, TY_INT, "127", "1", NO_PROBLEM},
    {"2^127 >> 128", TY_UINT128, CONST_OP_SHR, P127, TY_INT, "128", "1", TOO_LARGE_NOTE("128",
     "unsigned __int128", "128")},
    {"UINT128_MAX >> -1", TY_UINT128, CONST_OP_SHR, U128_MAX, TY_INT, "-1",
     "340282366920938463463374607431768211454", NEGATIVE_COUNT_NOTE("-1")},
    {"UINT128_MAX > 0", TY_UINT128, CONST_OP_GT, U128_MAX, TY_VOID, "0", "1", NO_PROBLEM},
    {"2^127 > 2^127 - 1", TY_UINT128, CONST_OP_GT, P127, TY_VOID, I128_MAX, "1", NO_PROBLEM},
    {"UINT128_MAX < 1", TY_UINT128, CONST_OP_LT, U128_MAX, TY_VOID, "1", "0", NO_PROBLEM},
    {"UINT128_MAX <= UINT128_MAX", TY_UINT128, CONST_OP_LE, U128_MAX, TY_VOID, U128_MAX, "1",
     NO_PROBLEM},
    {"0 >= UINT128_MAX", TY_UINT128, CONST_OP_GE, "0", TY_VOID, U128_MAX, "0", NO_PROBLEM},
    {"UINT128_MAX == UINT128_MAX", TY_UINT128, CONST_OP_EQ, U128_MAX, TY_VOID, U128_MAX, "1",
     NO_PROBLEM},
    {"UINT128_MAX != 0", TY_UINT128, CONST_OP_NE, U128_MAX, TY_VOID, "0", "1", NO_PROBLEM},

};
// clang-format on

/// Run \p row on the fixture's target and check the value, the type of the result, the problem,
/// its detail and its note.
///
/// \param f The fixture.
/// \param row The row.
/// \return whether everything matched; mismatches are printed.
static bool runRow(IntFixture *f, const IntRow *row) {
  ConstValue a = mkInt(f, row->type, row->a);
  ConstValue out;
  ConstDetail d;
  ConstProblem p;
  if (!row->b) {
    p = ConstValue_unary(&f->tt, row->op, &a, &out, &d);
  } else {
    TypeKind bType = row->countType == TY_VOID ? row->type : row->countType;
    ConstValue b = mkInt(f, bType, row->b);
    p = ConstValue_binary(&f->tt, row->op, &a, &b, &out, &d);
  }
  bool ok = true;
  if (p != row->problem || d.problem != row->problem) {
    printf(
        "  %s: %s: problem %d (detail %d), expected %d\n",
        f->targetName,
        row->expr,
        (int)p,
        (int)d.problem,
        (int)row->problem);
    ok = false;
  }
  if (d.undefined != row->undefined) {
    printf(
        "  %s: %s: undefined %d, expected %d\n",
        f->targetName,
        row->expr,
        d.undefined,
        row->undefined);
    ok = false;
  }
  if (d.hasValue != (row->value != NULL)) {
    printf("  %s: %s: hasValue %d\n", f->targetName, row->expr, d.hasValue);
    ok = false;
  } else if (row->value) {
    const char *got = fmtValue(f, &out);
    if (strcmp(got, row->value) != 0) {
      printf("  %s: %s: value %s, expected %s\n", f->targetName, row->expr, got, row->value);
      ok = false;
    }
    TypeKind resultKind =
        row->op == CONST_OP_LNOT || (row->op >= CONST_OP_LT && row->op <= CONST_OP_NE) ? TY_INT
                                                                                       : row->type;
    if (QualType_kind(ConstValue_type(&out)) != resultKind || !ConstValue_isKnown(&out) ||
        !QualType_equals(d.type, ConstValue_type(&out))) {
      printf("  %s: %s: the result has the wrong type\n", f->targetName, row->expr);
      ok = false;
    }
  }
  if (row->note && p == row->problem) {
    const char *got = fmtNote(f, p, &d);
    if (strcmp(got, row->note) != 0) {
      printf("  %s: %s: note \"%s\", expected \"%s\"\n", f->targetName, row->expr, got, row->note);
      ok = false;
    }
  }
  return ok;
}

/// Run \p count rows on the four targets.
///
/// \param rows The rows.
/// \param count Their number.
/// \param what What the rows are, for the failure message.
static void runRows(const IntRow *rows, size_t count, const char *what) {
  bool ok = true;
  for (unsigned t = 0; t < 4; ++t) {
    IntFixture f;
    IntFixture_init(&f, kTargetNames[t]);
    for (size_t i = 0; i < count; ++i)
      ok &= runRow(&f, &rows[i]);
    IntFixture_done(&f);
  }
  TEST_ASSERT(ok, what);
}

/// Signed overflow, division and shifts.
static void testMeasuredRows(void) {
  runRows(kMeasuredRows, sizeof(kMeasuredRows) / sizeof(kMeasuredRows[0]), "the measured rows");
}

/// Every operator on `__int128` and `unsigned __int128` at the extremes.
static void testInt128Rows(void) {
  runRows(kInt128Rows, sizeof(kInt128Rows) / sizeof(kInt128Rows[0]), "the 128-bit rows");
}

/// Clang's warning for a left shift that discards bits: the exact result in upper case hex, the
/// bits it needs and the width of the type, from 32 to 255 bits.
static void testShiftOverflowWarning(void) {
  static const struct {
    TypeKind type;
    const char *a;
    const char *count;
    const char *text;
  } kRows[] = {
      {TY_INT,
       "2",
       "31",
       "signed shift result (0x100000000) requires 34 bits to represent, but 'int' only has 32 "
       "bits"},
      {TY_INT,
       "171",
       "30",
       "signed shift result (0x2AC0000000) requires 39 bits to represent, but 'int' only has 32 "
       "bits"},
      {TY_LONG,
       "3",
       "63",
       "signed shift result (0x18000000000000000) requires 66 bits to represent, but 'long' only "
       "has 64 bits"},
      {TY_INT128,
       "171",
       "125",
       "signed shift result (0x1560000000000000000000000000000000) requires 134 bits to "
       "represent, but '__int128' only has 128 bits"},
      {TY_INT128,
       "9223372036854775807",
       "127",
       "signed shift result (0x3FFFFFFFFFFFFFFF80000000000000000000000000000000) requires 191 "
       "bits to represent, but '__int128' only has 128 bits"},
      {TY_INT128,
       "170141183460469231731687303715884105727",
       "127",
       "signed shift result "
       "(0x3FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF80000000000000000000000000000000) requires 255 bits to "
       "represent, but '__int128' only has 128 bits"},
  };
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    ConstValue a = mkInt(&f, kRows[i].type, kRows[i].a);
    ConstValue b = mkInt(&f, TY_INT, kRows[i].count);
    ConstValue out;
    ConstDetail d;
    ConstProblem p = ConstValue_binary(&f.tt, CONST_OP_SHL, &a, &b, &out, &d);
    TEST_ASSERT_INT_EQ(CONST_PROBLEM_SHIFT_DISCARDS_BITS, p, "the shift discards bits");
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstProblem_formatShiftOverflowWarning(&d, &sb);
    if (strcmp(sb.data, kRows[i].text) != 0)
      printf("  got \"%s\"\n", sb.data);
    TEST_ASSERT(strcmp(sb.data, kRows[i].text) == 0, "the text of the shift overflow warning");
    StringBuffer_done(&sb);
  }
  IntFixture_done(&f);
}

/// The type of a result keeps the typedef sugar of the operands, and the note quotes it as
/// Clang does: `(I)2147483647 + (I)1`, `(I)1 << 32`.
static void testSugarInNotes(void) {
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  const UniqString *name = StringTable_getString(&f.strings, StringRef_fromCString("I"));
  QualType typeI = TypeTable_typedef(&f.tt, name, TypeTable_builtin(&f.tt, TY_INT), 0);
  ConstValue a, b, out;
  ConstDetail d;
  ConstValue_initInt(&a, &f.tt, typeI, dec("2147483647"));
  ConstValue_initInt(&b, &f.tt, typeI, dec("1"));
  ConstProblem p = ConstValue_binary(&f.tt, CONST_OP_ADD, &a, &b, &out, &d);
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_OVERFLOW, p, "I + I overflows");
  TEST_ASSERT(QualType_equals(ConstValue_type(&out), typeI), "I + I has the type I");
  TEST_ASSERT(
      strcmp(
          fmtNote(&f, p, &d),
          "value 2147483648 is outside the range of representable values of type 'I' (aka "
          "'int')") == 0,
      "the note quotes the sugar");

  ConstValue_initInt(&b, &f.tt, TypeTable_builtin(&f.tt, TY_INT), dec("32"));
  ConstValue_initInt(&a, &f.tt, typeI, dec("1"));
  p = ConstValue_binary(&f.tt, CONST_OP_SHL, &a, &b, &out, &d);
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE, p, "I << 32 is too far");
  TEST_ASSERT(QualType_equals(ConstValue_type(&out), typeI), "I << int has the type I");
  TEST_ASSERT(
      strcmp(fmtNote(&f, p, &d), "shift count 32 >= width of type 'I' (aka 'int') (32 bits)") == 0,
      "the shift note quotes the sugar");

  // The result of a comparison is a plain int.
  p = ConstValue_binary(&f.tt, CONST_OP_LT, &a, &a, &out, &d);
  TEST_ASSERT(
      QualType_equals(ConstValue_type(&out), TypeTable_builtin(&f.tt, TY_INT)), "I < I is an int");
  IntFixture_done(&f);
}

/// The integer kinds.
static const TypeKind kIntKinds[] = {
    TY_BOOL,
    TY_CHAR,
    TY_SCHAR,
    TY_UCHAR,
    TY_SHORT,
    TY_USHORT,
    TY_INT,
    TY_UINT,
    TY_LONG,
    TY_ULONG,
    TY_LLONG,
    TY_ULLONG,
    TY_INT128,
    TY_UINT128,
};

/// \param v A value.
/// \param width The width of a type, 1 to 128.
/// \param isSigned Whether the type is signed.
/// \return \p v converted to the type, computed with masks on the halves.
static Int128 wrapOracle(Int128 v, unsigned width, bool isSigned) {
  if (width == 128)
    return v;
  if (width > 64) {
    uint64_t mask = (UINT64_C(1) << (width - 64)) - 1;
    v.hi &= mask;
    if (isSigned && (v.hi >> (width - 65)) & 1)
      v.hi |= ~mask;
    return v;
  }
  uint64_t mask = width == 64 ? UINT64_MAX : (UINT64_C(1) << width) - 1;
  v.lo &= mask;
  v.hi = 0;
  if (isSigned && (v.lo >> (width - 1)) & 1) {
    v.lo |= ~mask;
    v.hi = UINT64_MAX;
  }
  return v;
}

/// Conversions between every pair of integer kinds, from the smallest and largest values of the
/// source, 0, 1 and -1, on a target whose plain `char` is signed and on one where it is not:
/// the value keeps its low bits, `_Bool` is `!= 0`, and no conversion has a problem.
static void testConversionsAtEdges(void) {
  static const char *const kTargets[2] = {"x86_64-linux-gnu", "aarch64-linux-gnu"};
  for (unsigned t = 0; t < 2; ++t) {
    IntFixture f;
    IntFixture_init(&f, kTargets[t]);
    for (size_t i = 0; i < sizeof(kIntKinds) / sizeof(kIntKinds[0]); ++i) {
      TypeKind from = kIntKinds[i];
      unsigned fw = TypeTable_intWidth(&f.tt, from);
      bool fs = !TypeTable_isUnsignedKind(&f.tt, from);
      // The edges of the source type.
      Int128 edges[5];
      unsigned n = 0;
      edges[n++] = Int128_fromU64(0);
      edges[n++] = Int128_fromU64(1);
      if (fs) {
        edges[n++] = Int128_fromS64(-1);
        edges[n++] = Int128_neg(Int128_shl(Int128_fromU64(1), fw - 1));
        edges[n++] = Int128_sub(Int128_shl(Int128_fromU64(1), fw - 1), Int128_fromU64(1));
      } else if (fw > 1) {
        edges[n++] = wrapOracle(Int128_fromS64(-1), fw, false);
      }
      for (unsigned e = 0; e < n; ++e) {
        ConstValue v;
        ConstValue_initInt(&v, &f.tt, TypeTable_builtin(&f.tt, from), edges[e]);
        TEST_ASSERT(Int128_ucmp(ConstValue_int(&v), edges[e]) == 0, "an edge is a value");
        for (size_t j = 0; j < sizeof(kIntKinds) / sizeof(kIntKinds[0]); ++j) {
          TypeKind to = kIntKinds[j];
          unsigned tw = TypeTable_intWidth(&f.tt, to);
          bool ts = !TypeTable_isUnsignedKind(&f.tt, to);
          Int128 expected = to == TY_BOOL ? Int128_fromU64(!Int128_isZero(edges[e]))
                                          : wrapOracle(edges[e], tw, ts);
          ConstValue out;
          ConstDetail d;
          ConstProblem p = ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, to), &out, &d);
          if (p != CONST_PROBLEM_NONE || !d.hasValue || d.undefined ||
              Int128_ucmp(ConstValue_int(&out), expected) != 0 ||
              QualType_kind(ConstValue_type(&out)) != to) {
            char buf[INT128_DECIMAL_SIZE];
            Int128_toDecimal(edges[e], fs, buf);
            printf("  %s: kind %d -> kind %d of %s\n", kTargets[t], (int)from, (int)to, buf);
            TEST_FAIL("an integer conversion keeps the low bits");
          }
        }
      }
    }
    IntFixture_done(&f);
  }
}

/// Conversions measured with Clang 18, with plain `char` on both kinds of target.
static void testConversionRows(void) {
  static const struct {
    const char *target;
    TypeKind from;
    const char *value;
    TypeKind to;
    const char *expected;
  } kRows[] = {
      {"x86_64-linux-gnu", TY_LLONG, "2147483648", TY_INT, "-2147483648"},
      {"x86_64-linux-gnu", TY_LLONG, "4294967296", TY_INT, "0"},
      {"x86_64-linux-gnu", TY_INT, "200", TY_SCHAR, "-56"},
      {"x86_64-linux-gnu", TY_INT, "65535", TY_SHORT, "-1"},
      {"x86_64-linux-gnu", TY_INT, "-1", TY_UINT, "4294967295"},
      {"x86_64-linux-gnu", TY_INT, "256", TY_UCHAR, "0"},
      {"x86_64-linux-gnu", TY_INT, "2", TY_BOOL, "1"},
      {"x86_64-linux-gnu", TY_INT, "256", TY_BOOL, "1"},
      {"x86_64-linux-gnu", TY_UINT128, "18446744073709551616", TY_LLONG, "0"},
      {"x86_64-linux-gnu", TY_UINT128, "18446744073709551616", TY_BOOL, "1"},
      {"x86_64-linux-gnu", TY_INT, "-2147483648", TY_LLONG, "-2147483648"},
      {"x86_64-linux-gnu", TY_INT, "200", TY_CHAR, "-56"},
      {"x86_64-linux-gnu", TY_INT, "-1", TY_CHAR, "-1"},
      {"x86_64-linux-gnu", TY_INT, "255", TY_CHAR, "-1"},
      {"arm64-apple-macos", TY_INT, "200", TY_CHAR, "-56"},
      {"x86_64-apple-macos", TY_INT, "-1", TY_CHAR, "-1"},
      {"aarch64-linux-gnu", TY_INT, "200", TY_CHAR, "200"},
      {"aarch64-linux-gnu", TY_INT, "-1", TY_CHAR, "255"},
      {"aarch64-linux-gnu", TY_INT, "255", TY_CHAR, "255"},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    IntFixture f;
    IntFixture_init(&f, kRows[i].target);
    ConstValue v = mkInt(&f, kRows[i].from, kRows[i].value);
    ConstValue out;
    ConstDetail d;
    ConstProblem p = ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, kRows[i].to), &out, &d);
    TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, p, "an integer conversion has no problem");
    const char *got = fmtValue(&f, &out);
    if (strcmp(got, kRows[i].expected) != 0)
      printf("  %s: %s -> %s\n", kRows[i].target, kRows[i].value, got);
    TEST_ASSERT(strcmp(got, kRows[i].expected) == 0, "the converted value");
    IntFixture_done(&f);
  }
}

/// `!` gives an `int` 0 or 1 whatever the operand's type, and ConstValue_isTrue() tells a value
/// that is not zero, including one whose only set bits are in the high half.
static void testLnotAndTruth(void) {
  static const struct {
    TypeKind type;
    const char *value;
    bool isTrue;
  } kRows[] = {
      {TY_INT, "0", false},
      {TY_INT, "1", true},
      {TY_INT, "-1", true},
      {TY_UINT, "4294967295", true},
      {TY_LONG, "-9223372036854775808", true},
      {TY_ULLONG, "0", false},
      {TY_INT128, "18446744073709551616", true},
      {TY_INT128, "-170141183460469231731687303715884105728", true},
      {TY_UINT128, "340282366920938463463374607431768211455", true},
      {TY_UINT128, "0", false},
  };
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    ConstValue v = mkInt(&f, kRows[i].type, kRows[i].value);
    bool truth = !kRows[i].isTrue;
    ConstDetail td;
    TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, ConstValue_isTrue(&v, &truth, &td), "no problem");
    TEST_ASSERT(truth == kRows[i].isTrue, "the truth of a value");
    ConstValue out;
    ConstDetail d;
    TEST_ASSERT_INT_EQ(
        CONST_PROBLEM_NONE, ConstValue_unary(&f.tt, CONST_OP_LNOT, &v, &out, &d), "no problem");
    TEST_ASSERT(QualType_kind(ConstValue_type(&out)) == TY_INT, "! gives an int");
    TEST_ASSERT(strcmp(fmtValue(&f, &out), kRows[i].isTrue ? "0" : "1") == 0, "the value of !");
  }
  IntFixture_done(&f);
}

/// The value of an integer constant as Clang prints it, in decimal per the signedness of its
/// type, and `__real__` and `__imag__` of a real integer.
static void testFormatAndParts(void) {
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  ConstValue v = mkInt(&f, TY_UINT128, "-1");
  TEST_ASSERT(
      strcmp(fmtValue(&f, &v), "340282366920938463463374607431768211455") == 0,
      "the largest unsigned __int128");
  v = mkInt(&f, TY_INT128, "-170141183460469231731687303715884105728");
  TEST_ASSERT(
      strcmp(fmtValue(&f, &v), "-170141183460469231731687303715884105728") == 0,
      "the smallest __int128");
  v = mkInt(&f, TY_UINT, "-1");
  TEST_ASSERT(strcmp(fmtValue(&f, &v), "4294967295") == 0, "an unsigned int wraps");
  v = mkInt(&f, TY_SCHAR, "200");
  TEST_ASSERT(strcmp(fmtValue(&f, &v), "-56") == 0, "a signed char wraps");
  v = mkInt(&f, TY_BOOL, "3");
  TEST_ASSERT(strcmp(fmtValue(&f, &v), "1") == 0, "a _Bool keeps its low bit");

  v = mkInt(&f, TY_LONG, "-7");
  ConstValue out;
  ConstDetail d;
  TEST_ASSERT_INT_EQ(
      CONST_PROBLEM_NONE, ConstValue_unary(&f.tt, CONST_OP_REAL, &v, &out, &d), "__real__");
  TEST_ASSERT(strcmp(fmtValue(&f, &out), "-7") == 0, "__real__ of a real is itself");
  TEST_ASSERT(QualType_kind(ConstValue_type(&out)) == TY_LONG, "__real__ keeps the type");
  TEST_ASSERT_INT_EQ(
      CONST_PROBLEM_NONE, ConstValue_unary(&f.tt, CONST_OP_IMAG, &v, &out, &d), "__imag__");
  TEST_ASSERT(strcmp(fmtValue(&f, &out), "0") == 0, "__imag__ of a real is 0");
  TEST_ASSERT(QualType_kind(ConstValue_type(&out)) == TY_LONG, "__imag__ keeps the type");
  IntFixture_done(&f);
}

/// \param f The fixture.
/// \param s A state.
/// \param op A binary operator.
/// \param type The type of the operands.
/// \param a The left operand, in decimal.
/// \param b The right operand, in decimal.
static void recordOp(
    IntFixture *f,
    ConstEvalState *s,
    ConstOp op,
    TypeKind type,
    const char *a,
    const char *b) {
  ConstValue x = mkInt(f, type, a), y = mkInt(f, type, b), out;
  ConstDetail d;
  ConstEvalState_record(s, ConstValue_binary(&f->tt, op, &x, &y, &out, &d), &d);
}

/// \param f The fixture.
/// \param s A state with a problem kept.
/// \return the text of its note, from the state alone.
static const char *stateNote(IntFixture *f, const ConstEvalState *s) {
  return fmtNote(f, s->problem, &s->detail);
}

/// Between problems that keep a value, ConstEvalState keeps the first, with its detail, and
/// remembers that the second operation, not the first, was undefined behaviour.
static void testEvalState(void) {
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  ConstEvalState s;
  ConstEvalState_init(&s);
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, s.problem, "nothing recorded yet");
  TEST_ASSERT(!s.undefined && !s.failed, "nothing undefined or failed yet");

  // An operation without a problem records nothing.
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "1", "1");
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, s.problem, "no problem yet");
  // 1 << -3: a problem, not undefined.
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "-3");
  TEST_ASSERT(!s.undefined, "a shift problem is not undefined");
  // INT_MAX + 1: undefined.
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "2147483647", "1");
  // 1 << 32: a third problem.
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "32");

  TEST_ASSERT_INT_EQ(CONST_PROBLEM_SHIFT_NEGATIVE_COUNT, s.problem, "the first problem is kept");
  TEST_ASSERT(s.undefined && !s.failed, "the undefined overflow is remembered");
  TEST_ASSERT(
      strcmp(stateNote(&f, &s), "negative shift count -3") == 0,
      "the detail of the first problem is kept");
  IntFixture_done(&f);
}

/// A failure takes the place of a problem that keeps a value, as in Clang 18 with -pedantic:
/// `enum { A = (1 << 32) + 1/0 };` notes `division by zero`; `int x; enum { C = (1 << 32) + x
/// };` has no note; `enum { D = ci*0 + (1 << 32) + (2147483647 + 1) };` notes the shift. The
/// first failure stays, whether it has a note or not.
static void testEvalStateFailures(void) {
  IntFixture f;
  IntFixture_init(&f, kTargetNames[0]);
  ConstEvalState s;

  // (1 << 32) + 1/0
  ConstEvalState_init(&s);
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "32");
  recordOp(&f, &s, CONST_OP_DIV, TY_INT, "1", "0");
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_DIV_BY_ZERO, s.problem, "the division by zero replaces");
  TEST_ASSERT(s.failed, "the evaluation failed");
  TEST_ASSERT(strcmp(stateNote(&f, &s), "division by zero") == 0, "the note of the failure");

  // (1 << 32) + x
  ConstEvalState_init(&s);
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "32");
  ConstEvalState_recordFailure(&s);
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, s.problem, "a non-constant leaves no note");
  TEST_ASSERT(s.failed, "a non-constant fails the evaluation");

  // ci*0 + (1 << 32) + (2147483647 + 1)
  ConstEvalState_init(&s);
  recordOp(&f, &s, CONST_OP_MUL, TY_INT, "0", "0");
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "32");
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "0", "-2147483648");
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "2147483647", "1");
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "-2147483648", "-2147483648");
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE, s.problem, "the first one is kept");
  TEST_ASSERT(s.undefined && !s.failed, "undefined, but not failed");
  TEST_ASSERT(
      strcmp(stateNote(&f, &s), "shift count 32 >= width of type 'int' (32 bits)") == 0,
      "the shift note, formatted from the state");

  // x + 1/0, then 1 << 32: the failure without a note stays.
  ConstEvalState_init(&s);
  ConstEvalState_recordFailure(&s);
  recordOp(&f, &s, CONST_OP_DIV, TY_INT, "1", "0");
  recordOp(&f, &s, CONST_OP_SHL, TY_INT, "1", "32");
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_NONE, s.problem, "the first failure stays without a note");

  // 1/0 + x, then INT_MAX + 1: the division by zero stays; undefined still accumulates.
  ConstEvalState_init(&s);
  recordOp(&f, &s, CONST_OP_DIV, TY_INT, "1", "0");
  ConstEvalState_recordFailure(&s);
  recordOp(&f, &s, CONST_OP_ADD, TY_INT, "2147483647", "1");
  TEST_ASSERT_INT_EQ(CONST_PROBLEM_DIV_BY_ZERO, s.problem, "the first failure stays");
  TEST_ASSERT(s.failed && s.undefined, "failed, and the overflow is remembered");
  IntFixture_done(&f);
}

int test_const_int_main(void) {
  testMeasuredRows();
  testInt128Rows();
  testShiftOverflowWarning();
  testSugarInNotes();
  testConversionsAtEdges();
  testConversionRows();
  testLnotAndTruth();
  testFormatAndParts();
  testEvalState();
  testEvalStateFailures();
  TEST_PASS();
  return 0;
}
