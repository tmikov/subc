/// \file test_float_literal.c
/// Unit tests for floating literals in the target's format: the token stream checks each one
/// with a parse into the target's format of its type, reporting Clang's range warnings, and
/// ConstValue_fromFloatLiteral() gives its value from the same parse, reporting nothing more;
/// where this host has no type of the format, a decimal literal is not range-checked, and the
/// value of every literal is unknown.

#include "ConstValue.h"

#include "ConstCases.h"
#include "FloatFixture.h"
#include "PPFixture.h"
#include "ParseHostFloat.h"
#include "TokenStream.h"
#include "test_common.h"

#include <string.h>

/// The literal just above the binary64 halfway point 1 + 2^-53, which a parse as an x87 long
/// double then a rounding to double would round down to 1 (see test_parsehostfloat.c).
#define ABOVE_HALFWAY "1.00000000000000011102230246251565404236316680908203125000001"

/// A token stream and a type table over one target.
typedef struct LiteralFixture {
  /// The preprocessor, started on "test.c".
  PPFixture pp;
  /// The identifier table over the preprocessor's identifiers.
  IdentTable idents;
  /// The stream.
  TokenStream ts;
  /// The types of the literals.
  FloatFixture types;
} LiteralFixture;

/// Start a stream on \p src for the target \p targetName.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
/// \param src The NUL-terminated source.
static void LiteralFixture_init(LiteralFixture *f, const char *targetName, const char *src) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  PPFixture_initUnstarted(&f->pp);
  PP_setTarget(&f->pp.pp, target);
  PPFixture_startBuffer(&f->pp, src, strlen(src), "test.c");
  IdentTable_init(&f->idents, &f->pp.idents, &f->pp.alloc);
  TokenStream_init(&f->ts, &f->pp.pp, &f->idents, target);
  FloatFixture_init(&f->types, targetName);
}

/// Release everything in \p f.
///
/// \param f The fixture.
static void LiteralFixture_done(LiteralFixture *f) {
  FloatFixture_done(&f->types);
  TokenStream_done(&f->ts);
  IdentTable_done(&f->idents);
  PPFixture_done(&f->pp);
}

/// Consume the next token, a well-formed floating constant, and convert it.
///
/// \param f The fixture.
/// \return the value of the literal, of the type of its suffix.
static ConstValue nextLiteral(LiteralFixture *f) {
  const CToken *tok = TokenStream_next(&f->ts);
  TEST_ASSERT(tok->kind == CTOK_FLOAT_CONST, "a floating constant");
  TEST_ASSERT(!(tok->flags & CTOKEN_FLAG_ERROR), "a well-formed one");
  char suffix = tok->u.floatConst.suffix;
  TypeKind kind = suffix == 'f' ? TY_FLOAT
      : suffix == 'L'           ? TY_LDOUBLE
      : suffix == 'h'           ? TY_FLOAT16
                                : TY_DOUBLE;
  ConstValue v;
  ConstValue_fromFloatLiteral(&f->types.tt, tok->range, TypeTable_builtin(&f->types.tt, kind), &v);
  TEST_ASSERT(QualType_kind(ConstValue_type(&v)) == kind, "the value has the literal's type");
  return v;
}

/// Check the diagnostics reported so far.
///
/// \param f The fixture.
/// \param message The message of the one warning expected, or NULL for none.
static void expectWarning(LiteralFixture *f, const char *message) {
  unsigned count = TestSourceMgr_getDiagnosticCount(&f->pp.tsm);
  CapturedDiagnostic *d = count == 1 ? TestSourceMgr_getDiagnostic(&f->pp.tsm, 0) : NULL;
  bool ok = message ? d && d->kind == DIAG_KIND_WARNING && d->warningId == WARN_LITERAL_RANGE &&
          strcmp(d->message, message) == 0
                    : count == 0;
  if (!ok) {
    printf("  Expected: %s\n", message ? message : "nothing");
    TestSourceMgr_dumpDiagnostics(&f->pp.tsm);
  }
  TEST_ASSERT(ok, "the diagnostics expected");
}

/// \param v A known floating value.
/// \param hex The encoding expected, in hexadecimal.
/// \return whether \p v has it.
static bool hasBits(const ConstValue *v, const char *hex) {
  return Int128_ucmp(FloatFixture_bitsOf(v), FloatFixture_hex(hex)) == 0;
}

/// A long double literal of arm64 macOS, whose long double is binary64, rounds once, to
/// binary64, on every host; its range warnings name `long double` with the limits of binary64.
static void test_binary64_long_double(void) {
  LiteralFixture f;
  LiteralFixture_init(&f, "arm64-apple-macos", ABOVE_HALFWAY "L 1e-310L");
  ConstValue v = nextLiteral(&f);
  TEST_ASSERT(ConstValue_isKnown(&v), "binary64 is computed on every host");
  TEST_ASSERT(hasBits(&v, "3ff0000000000001"), "rounded up, once");
  v = nextLiteral(&f);
  TEST_ASSERT(hasBits(&v, "000012688b70e62b"), "a subnormal long double");
  expectWarning(&f, NULL);
  LiteralFixture_done(&f);

  LiteralFixture_init(&f, "arm64-apple-macos", "1e999L");
  v = nextLiteral(&f);
  TEST_ASSERT(hasBits(&v, "7ff0000000000000"), "the infinity of binary64");
  expectWarning(
      &f,
      "magnitude of floating-point constant too large for type 'long double'; maximum is "
      "1.7976931348623157E+308");
  LiteralFixture_done(&f);
}

/// AArch64 Linux's long double is binary128: on a host without it, a literal of it is not
/// range-checked and its value is unknown; on a host with it, it is computed and checked.
static void test_binary128_long_double(void) {
  bool hasQuad = ConstFloat_canFold(TARGET_FLOAT_IEEE_QUAD);
  LiteralFixture f;
  LiteralFixture_init(&f, "aarch64-linux-gnu", "1e99999L 1.5L");
  ConstValue big = nextLiteral(&f);
  ConstValue v = nextLiteral(&f);
  if (!hasQuad) {
    expectWarning(&f, NULL);
    TEST_ASSERT(!ConstValue_isKnown(&big) && !ConstValue_isKnown(&v), "the values are unknown");
    TEST_ASSERT(
        QualType_kind(v.unknownCause) == TY_LDOUBLE, "unknown because of long double's format");
  } else {
    expectWarning(
        &f,
        "magnitude of floating-point constant too large for type 'long double'; maximum is "
        "1.18973149535723176508575932662800702E+4932");
    TEST_ASSERT(hasBits(&big, "7fff0000000000000000000000000000"), "the infinity of binary128");
    TEST_ASSERT(hasBits(&v, "3fff8000000000000000000000000000"), "1.5 in binary128");
  }
  LiteralFixture_done(&f);
}

/// A literal out of range is reported once: by the token stream, not by the conversion.
static void test_one_warning(void) {
  LiteralFixture f;
  LiteralFixture_init(&f, "x86_64-linux-gnu", "1e999 1e-400f");
  ConstValue v = nextLiteral(&f);
  TEST_ASSERT(hasBits(&v, "7ff0000000000000"), "the infinity of double");
  expectWarning(
      &f,
      "magnitude of floating-point constant too large for type 'double'; maximum is "
      "1.7976931348623157E+308");
  ConstValue z = nextLiteral(&f);
  TEST_ASSERT(hasBits(&z, "00000000"), "zero");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == 2, "one warning per literal");
  LiteralFixture_done(&f);
}

/// In a caller's environment that flushes subnormals to zero, a subnormal literal is silent in
/// the token stream and keeps its value in the conversion.
static void test_flushing_environment(void) {
  LiteralFixture f;
  LiteralFixture_init(&f, "x86_64-linux-gnu", "1e-310 1e-40f");
  fenv_t original;
  bool flushing = FloatFixture_enterFlushing(&original);
  fenv_t before;
  fegetenv(&before);
  ConstValue d = nextLiteral(&f);
  ConstValue s = nextLiteral(&f);
  fenv_t after;
  fegetenv(&after);
  fesetenv(&original);
  if (!flushing)
    printf("  This host's environment cannot be set to flush subnormals\n");
  expectWarning(&f, NULL);
  TEST_ASSERT(hasBits(&d, "000012688b70e62b"), "1e-310 keeps its subnormal value");
  TEST_ASSERT(hasBits(&s, "000116c2"), "1e-40f keeps its subnormal value");
  TEST_ASSERT(FloatFixture_sameEnv(&before, &after), "the environment is restored");
  LiteralFixture_done(&f);
}

/// A hexadecimal literal just above half the smallest subnormal value of a format, which the C
/// library rounds to zero, and the encoding of the smallest subnormal value Clang gives it.
typedef struct HalfMinRow {
  /// The target.
  const char *target;
  /// The literals of `float`, `double` and `long double`.
  const char *source;
  /// The encodings of their values.
  const char *bits[3];
} HalfMinRow;

/// Hexadecimal literals are rounded exactly into the target's formats, on every target, and the
/// token stream checks their range with the same parse, so it says nothing of them; where this
/// host lacks the format, the value of the parse is known all the same, though the constant is
/// not (see ConstValue::known).
static void test_hex_half_min(void) {
  static const HalfMinRow rows[] = {
      {"x86_64-linux-gnu",
       "0x1.000001p-150f 0x1.00000000000008p-1075 0x1.0000000000000001p-16446L",
       {"00000001", "0000000000000001", "00000000000000000001"}},
      {"x86_64-apple-macos",
       "0x1.000001p-150f 0x1.00000000000008p-1075 0x1.0000000000000001p-16446L",
       {"00000001", "0000000000000001", "00000000000000000001"}},
      {"arm64-apple-macos",
       "0x1.000001p-150f 0x1.00000000000008p-1075 0x1.00000000000008p-1075L",
       {"00000001", "0000000000000001", "0000000000000001"}},
      {"aarch64-linux-gnu",
       "0x1.000001p-150f 0x1.00000000000008p-1075 0x1.0000000000000000000000000001p-16495L",
       {"00000001", "0000000000000001", "00000000000000000000000000000001"}},
  };
  for (unsigned i = 0; i != COUNT_OF(rows); ++i) {
    LiteralFixture f;
    LiteralFixture_init(&f, rows[i].target, rows[i].source);
    for (unsigned k = 0; k != 3; ++k) {
      const CToken *tok = TokenStream_peek(&f.ts, 0);
      ConstFloat parsed;
      TargetFloatFormat format = k == 0 ? TypeTable_target(&f.types.tt)->floatFormat
          : k == 1                      ? TypeTable_target(&f.types.tt)->doubleFormat
                                        : TypeTable_target(&f.types.tt)->longDoubleFormat;
      bool ok = ParseHostFloat_parseAs(NULL, tok->range, format, NULL, false, &parsed);
      TEST_ASSERT(ok && parsed.cls == CONST_FLOAT_FINITE, "the parse knows the value");
      TEST_ASSERT(
          Int128_ucmp(ConstFloat_toBits(&parsed), FloatFixture_hex(rows[i].bits[k])) == 0,
          "the parse gives the smallest subnormal value");
      ConstValue v = nextLiteral(&f);
      TEST_ASSERT(
          ConstValue_isKnown(&v) == ConstFloat_canFold(format), "known where this host folds");
      if (ConstValue_isKnown(&v))
        TEST_ASSERT(hasBits(&v, rows[i].bits[k]), "the smallest subnormal value");
    }
    expectWarning(&f, NULL);
    LiteralFixture_done(&f);
  }
}

/// A hexadecimal literal out of the range of AArch64 Linux's binary128 long double is reported,
/// with the limit of binary128, whether this host has that format or not; a decimal one only
/// where it has.
static void test_hex_range_any_host(void) {
  LiteralFixture f;
  LiteralFixture_init(&f, "aarch64-linux-gnu", "0x1.ffffffffffffffffffffffffffff8p16383L");
  ConstValue v = nextLiteral(&f);
  TEST_ASSERT(
      ConstValue_isKnown(&v) == ConstFloat_canFold(TARGET_FLOAT_IEEE_QUAD),
      "known where this host folds");
  expectWarning(
      &f,
      "magnitude of floating-point constant too large for type 'long double'; maximum is "
      "1.18973149535723176508575932662800702E+4932");
  LiteralFixture_done(&f);
}

/// A `_Float16` literal (f16, F16) on each target: binary16, its decimal value rounded once,
/// checked against the limits of binary16 by the stream, once.
static void test_float16(void) {
  for (unsigned t = 0; t < CONST_CASE_TARGET_COUNT; ++t) {
    LiteralFixture f;
    LiteralFixture_init(&f, kConstCaseTargets[t], "1.00048828125000001f16 0x1.8p-25F16 1e5f16");
    ConstValue a = nextLiteral(&f), b = nextLiteral(&f);
    expectWarning(&f, NULL);
    ConstValue c = nextLiteral(&f);
    expectWarning(
        &f, "magnitude of floating-point constant too large for type '_Float16'; maximum is 65504");
    TEST_ASSERT(ConstValue_isKnown(&b), "a hexadecimal literal is known");
    if (ConstFloat_canFold(TARGET_FLOAT_IEEE_HALF)) {
      TEST_ASSERT(hasBits(&a, "3c01"), "above the midpoint 1 + 2^-11, rounded once");
      TEST_ASSERT(hasBits(&c, "7c00"), "infinity");
    }
    TEST_ASSERT(hasBits(&b, "0001"), "the smallest subnormal");
    LiteralFixture_done(&f);
  }
}

int test_float_literal_main(void) {
  test_binary64_long_double();
  test_binary128_long_double();
  test_one_warning();
  test_flushing_environment();
  test_hex_half_min();
  test_hex_range_any_host();
  test_float16();
  TEST_PASS();
  return 0;
}
