/// \file test_float_format.c
/// Unit tests for the texts of floating constants: values printed as Clang 18 prints them (the
/// texts were taken from Clang's `APFloat::toString`), with the default digits, the limits of
/// the formats in the literal-range warnings among them, and with the digits of Clang's notes;
/// and the notes of the floating problems.

#include "ConstValue.h"

#include "FloatFixture.h"
#include "test_common.h"

#include <string.h>

/// A floating value and Clang 18's text for it, `APFloat::toString` with its default digits.
typedef struct FormatRow {
  /// The format.
  TargetFloatFormat format;
  /// The value as C writes it, for failure messages.
  const char *expr;
  /// Its encoding.
  const char *bits;
  /// The text.
  const char *text;
} FormatRow;

// clang-format off
static const FormatRow kFormatRows[] = {
    {TARGET_FLOAT_IEEE_SINGLE, "__FLT_MAX__", "7f7fffff", "3.40282347E+38"},
    {TARGET_FLOAT_IEEE_SINGLE, "__FLT_DENORM_MIN__", "00000001", "1.40129846E-45"},
    {TARGET_FLOAT_IEEE_SINGLE, "__FLT_MIN__", "00800000", "1.17549435E-38"},
    {TARGET_FLOAT_IEEE_SINGLE, "3e9f", "4f32d05e", "3.0E+9"},
    {TARGET_FLOAT_IEEE_SINGLE, "1.5f", "3fc00000", "1.5"},
    {TARGET_FLOAT_IEEE_SINGLE, "-0.1f", "bdcccccd", "-0.100000001"},
    {TARGET_FLOAT_IEEE_SINGLE, "1e-5f", "3727c5ac", "9.99999974E-6"},
    {TARGET_FLOAT_IEEE_SINGLE, "0.0f", "00000000", "0"},
    {TARGET_FLOAT_IEEE_SINGLE, "-0.0f", "80000000", "-0"},
    {TARGET_FLOAT_IEEE_SINGLE, "__builtin_inff()", "7f800000", "+Inf"},
    {TARGET_FLOAT_IEEE_SINGLE, "-__builtin_inff()", "ff800000", "-Inf"},
    {TARGET_FLOAT_IEEE_SINGLE, "__builtin_nanf(\"\")", "7fc00000", "NaN"},
    {TARGET_FLOAT_IEEE_SINGLE, "16777216.0f", "4b800000", "16777216"},
    {TARGET_FLOAT_IEEE_SINGLE, "0x1.fffffep-127f", "00800000", "1.17549435E-38"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e10", "4202a05f20000000", "1.0E+10"},
    {TARGET_FLOAT_IEEE_DOUBLE, "-1e10", "c202a05f20000000", "-1.0E+10"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1.5", "3ff8000000000000", "1.5"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e39", "48078287f49c4a1d", "9.9999999999999994E+38"},
    {TARGET_FLOAT_IEEE_DOUBLE, "__DBL_MAX__", "7fefffffffffffff", "1.7976931348623157E+308"},
    {TARGET_FLOAT_IEEE_DOUBLE, "__DBL_DENORM_MIN__", "0000000000000001", "4.9406564584124654E-324"},
    {TARGET_FLOAT_IEEE_DOUBLE, "__DBL_MIN__", "0010000000000000", "2.2250738585072014E-308"},
    {TARGET_FLOAT_IEEE_DOUBLE, "123456789012.0", "423cbe991a140000", "123456789012"},
    {TARGET_FLOAT_IEEE_DOUBLE, "2147483648.0", "41e0000000000000", "2147483648"},
    {TARGET_FLOAT_IEEE_DOUBLE, "256.5", "4070080000000000", "256.5"},
    {TARGET_FLOAT_IEEE_DOUBLE, "-1.5", "bff8000000000000", "-1.5"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e300", "7e37e43c8800759c", "1.0000000000000001E+300"},
    {TARGET_FLOAT_IEEE_DOUBLE, "0.001", "3f50624dd2f1a9fc", "0.001"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e-4", "3f1a36e2eb1c432d", "1.0E-4"},
    {TARGET_FLOAT_IEEE_DOUBLE, "0.1", "3fb999999999999a", "0.10000000000000001"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1234.5678", "40934a456d5cfaad", "1234.5678"},
    {TARGET_FLOAT_IEEE_DOUBLE, "9999.5", "40c387c000000000", "9999.5"},
    {TARGET_FLOAT_IEEE_DOUBLE, "99999.5", "40f869f800000000", "99999.5"},
    {TARGET_FLOAT_IEEE_DOUBLE, "0.000123", "3f201f31f46ed246", "1.2300000000000001E-4"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e16", "4341c37937e08000", "1.0E+16"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1e17", "4376345785d8a000", "1.0E+17"},
    {TARGET_FLOAT_IEEE_DOUBLE, "-0.0", "8000000000000000", "-0"},
    {TARGET_FLOAT_IEEE_DOUBLE, "1.0/3", "3fd5555555555555", "0.33333333333333331"},
    {TARGET_FLOAT_IEEE_DOUBLE, "2.5e-310", "00002e055c9a3f6c", "2.5000000000000171E-310"},
    {TARGET_FLOAT_IEEE_DOUBLE, "-__builtin_inf()", "fff0000000000000", "-Inf"},
    {TARGET_FLOAT_IEEE_DOUBLE, "-__builtin_nan(\"0x5\")", "fff8000000000005", "NaN"},
    {TARGET_FLOAT_X87_EXTENDED, "__LDBL_MAX__", "7ffeffffffffffffffff",
     "1.18973149535723176502E+4932"},
    {TARGET_FLOAT_X87_EXTENDED, "__LDBL_DENORM_MIN__", "00000000000000000001",
     "3.64519953188247460253E-4951"},
    {TARGET_FLOAT_X87_EXTENDED, "__LDBL_MIN__", "00018000000000000000",
     "3.36210314311209350626E-4932"},
    {TARGET_FLOAT_X87_EXTENDED, "1e100L", "414b924d692ca61be758", "9.99999999999999999966E+99"},
    {TARGET_FLOAT_X87_EXTENDED, "1.0L/3", "3ffdaaaaaaaaaaaaaaab", "0.333333333333333333342"},
    {TARGET_FLOAT_X87_EXTENDED, "0.1L", "3ffbcccccccccccccccd", "0.100000000000000000001"},
    {TARGET_FLOAT_X87_EXTENDED, "-1e-4000L", "8c179c3d73864f3805c0",
     "-9.99999999999999999987E-4001"},
    {TARGET_FLOAT_X87_EXTENDED, "18446744073709551615.0L", "403effffffffffffffff",
     "18446744073709551615"},
    {TARGET_FLOAT_IEEE_QUAD, "__LDBL_MAX__", "7ffeffffffffffffffffffffffffffff",
     "1.18973149535723176508575932662800702E+4932"},
    {TARGET_FLOAT_IEEE_QUAD, "__LDBL_DENORM_MIN__", "00000000000000000000000000000001",
     "6.47517511943802511092443895822764655E-4966"},
    {TARGET_FLOAT_IEEE_QUAD, "__LDBL_MIN__", "00010000000000000000000000000000",
     "3.3621031431120935062626778173217526E-4932"},
    {TARGET_FLOAT_IEEE_QUAD, "1e100L", "414b249ad2594c37ceb0b2784c4ce0bf",
     "9.99999999999999999999999999999999962E+99"},
    {TARGET_FLOAT_IEEE_QUAD, "1.0L/3", "3ffd5555555555555555555555555555",
     "0.333333333333333333333333333333333317"},
    {TARGET_FLOAT_IEEE_QUAD, "0.1L", "3ffb999999999999999999999999999a",
     "0.100000000000000000000000000000000005"},
    {TARGET_FLOAT_IEEE_QUAD, "-1e-4000L", "8c17387ae70c9e700b8049732d11a23d",
     "-1.00000000000000000000000000000000008E-4000"},
    {TARGET_FLOAT_IEEE_QUAD, "1e4000L", "73e6a3750647fcab18c21ab905450cc3",
     "1.00000000000000000000000000000000004E+4000"},
};
// clang-format on

/// \param f A value.
/// \param digits The digits, 0 for the default.
/// \return its text, in a static buffer.
static const char *fmtFloat(const ConstFloat *f, unsigned digits) {
  static char buf[128];
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstFloat_format(f, digits, &sb);
  snprintf(buf, sizeof(buf), "%s", sb.data);
  StringBuffer_done(&sb);
  return buf;
}

/// Floating values print as Clang prints them, on every host: with the default digits (the
/// limits of the formats in the literal-range warnings among them), and with the digits of
/// Clang's notes.
static void testFormat(void) {
  for (size_t i = 0; i < COUNT_OF(kFormatRows); ++i) {
    const FormatRow *r = &kFormatRows[i];
    ConstFloat f = FloatFixture_decode(r->format, r->bits);
    const char *text = fmtFloat(&f, 0);
    if (strcmp(text, r->text) != 0)
      printf("  %s: got %s, expected %s\n", r->expr, text, r->text);
    TEST_ASSERT(strcmp(text, r->text) == 0, "Clang's text");
  }
  // The values of Clang's notes `value V is outside the range of representable values`.
  static const struct {
    TargetFloatFormat format;
    const char *bits;
    const char *text;
  } kNoteRows[] = {
      {TARGET_FLOAT_IEEE_DOUBLE, "48078287f49c4a1d", "9.999999999999999E+38"},
      {TARGET_FLOAT_IEEE_DOUBLE, "7e37e43c8800759c", "1.0E+300"},
      {TARGET_FLOAT_IEEE_DOUBLE, "4202a05f20000000", "1.0E+10"},
      {TARGET_FLOAT_IEEE_DOUBLE, "423cbe991a140000", "123456789012"},
      {TARGET_FLOAT_IEEE_DOUBLE, "4070080000000000", "256.5"},
      {TARGET_FLOAT_IEEE_SINGLE, "4f32d05e", "3.0E+9"},
      {TARGET_FLOAT_X87_EXTENDED, "414b924d692ca61be758", "9.9999999999999999996E+99"},
  };
  for (size_t i = 0; i < COUNT_OF(kNoteRows); ++i) {
    ConstFloat f = FloatFixture_decode(kNoteRows[i].format, kNoteRows[i].bits);
    const char *text = fmtFloat(&f, ConstFloat_noteDigits(kNoteRows[i].format));
    if (strcmp(text, kNoteRows[i].text) != 0)
      printf("  got %s, expected %s\n", text, kNoteRows[i].text);
    TEST_ASSERT(strcmp(text, kNoteRows[i].text) == 0, "Clang's text in a note");
  }
  TEST_ASSERT(ConstFloat_noteDigits(TARGET_FLOAT_IEEE_DOUBLE) == 16, "16 digits for a double");
  TEST_ASSERT(ConstFloat_noteDigits(TARGET_FLOAT_IEEE_QUAD) == 35, "35 for binary128");

  FloatFixture fx;
  FloatFixture_init(&fx, "x86_64-linux-gnu");
  ConstValue v = FloatFixture_float(&fx, TY_DOUBLE, "48078287f49c4a1d");
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstValue_format(&fx.tt, &v, &sb);
  TEST_ASSERT(strcmp(sb.data, "9.999999999999999E+38") == 0, "a value prints as in a note");
  StringBuffer_done(&sb);
  FloatFixture_done(&fx);
}

/// The notes of the floating problems.
static void testNotes(void) {
  FloatFixture f;
  FloatFixture_init(&f, "x86_64-linux-gnu");
  static const struct {
    const char *value;
    TypeKind to;
    const char *note;
  } kRange[] = {
      {"4202a05f20000000",
       TY_INT,
       "value 1.0E+10 is outside the range of representable values of type 'int'"},
      {"48078287f49c4a1d",
       TY_INT,
       "value 9.999999999999999E+38 is outside the range of representable values of type 'int'"},
      {"4070080000000000",
       TY_UCHAR,
       "value 256.5 is outside the range of representable values of type 'unsigned char'"},
      {"bff8000000000000",
       TY_UINT,
       "value -1.5 is outside the range of representable values of type 'unsigned int'"},
      {"fff0000000000000",
       TY_INT,
       "value -Inf is outside the range of representable values of type 'int'"},
      {"7ff8000000000000",
       TY_INT,
       "value NaN is outside the range of representable values of type 'int'"},
  };
  for (size_t i = 0; i < COUNT_OF(kRange); ++i) {
    ConstValue v = FloatFixture_float(&f, TY_DOUBLE, kRange[i].value), out;
    ConstDetail d;
    ConstProblem p =
        ConstValue_convert(&f.tt, &v, TypeTable_builtin(&f.tt, kRange[i].to), &out, &d);
    TEST_ASSERT(p == CONST_PROBLEM_FLOAT_RANGE, "out of range");
    const char *note = FloatFixture_note(&f, p, &d);
    if (strcmp(note, kRange[i].note) != 0)
      printf("  got: %s\n", note);
    TEST_ASSERT(strcmp(note, kRange[i].note) == 0, "Clang's note");
  }
  ConstValue one = FloatFixture_float(&f, TY_DOUBLE, "3ff0000000000000");
  ConstValue zero = FloatFixture_float(&f, TY_DOUBLE, "0000000000000000");
  ConstValue nan = FloatFixture_float(&f, TY_DOUBLE, "7ff8000000000000");
  ConstValue out;
  ConstDetail d;
  ConstProblem p = ConstValue_binary(&f.tt, CONST_OP_DIV, &one, &zero, &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_FLOAT_DIV_BY_ZERO && !d.undefined, "1/0 is not undefined");
  TEST_ASSERT(strcmp(FloatFixture_note(&f, p, &d), "division by zero") == 0, "the note");
  p = ConstValue_binary(&f.tt, CONST_OP_ADD, &nan, &one, &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_FLOAT_NAN && d.undefined, "NaN + 1 is undefined");
  TEST_ASSERT(
      strcmp(FloatFixture_note(&f, p, &d), "floating point arithmetic produces a NaN") == 0,
      "the note");
  // A conversion carries a NaN without a problem.
  p = ConstValue_convert(&f.tt, &nan, TypeTable_builtin(&f.tt, TY_FLOAT), &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_NONE && !d.undefined, "(float)NaN has no problem");
  FloatFixture_done(&f);
}

int test_float_format_main(void) {
  testFormat();
  testNotes();
  TEST_PASS();
  return 0;
}
