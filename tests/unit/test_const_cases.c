/// \file test_const_cases.c
/// The constant cases measured with Clang 18 (`tests/consteval/expected.txt`) on the four
/// targets: every case, integer, real floating and complex, evaluated and compared with its
/// value (the bits of a floating one, both parts of a complex one), problem and undefined
/// behaviour, where this host can fold the formats of the case's types on the target; where it
/// cannot, the case must give an unknown value, never a value. The counts of each kind are
/// checked against counts made from the raw lines, so that every case of the file is accounted
/// for. Also the reader's own checks.

#include "ConstValue.h"

#include "ConstCases.h"
#include "test_common.h"

#include <inttypes.h>
#include <string.h>

#ifndef CONSTEVAL_EXPECTED_PATH
#error "CONSTEVAL_EXPECTED_PATH must name tests/consteval/expected.txt"
#endif

/// The most mismatches printed per target.
#define MAX_SHOWN 20

/// \param p A problem.
/// \return its name in the case format, NULL for none.
static const char *problemName(ConstProblem p) {
  switch (p) {
  case CONST_PROBLEM_NONE:
    return NULL;
  case CONST_PROBLEM_OVERFLOW:
    return "overflow";
  case CONST_PROBLEM_DIV_OVERFLOW:
    return "div-overflow";
  case CONST_PROBLEM_DIV_BY_ZERO:
    return "div-by-zero";
  case CONST_PROBLEM_SHIFT_NEGATIVE_COUNT:
    return "shift-negative-count";
  case CONST_PROBLEM_SHIFT_COUNT_TOO_LARGE:
    return "shift-count-too-large";
  case CONST_PROBLEM_SHIFT_NEGATIVE_VALUE:
    return "shift-negative-value";
  case CONST_PROBLEM_SHIFT_DISCARDS_BITS:
    return "shift-discards-bits";
  case CONST_PROBLEM_FLOAT_RANGE:
    return "float-range";
  case CONST_PROBLEM_FLOAT_DIV_BY_ZERO:
    return "float-div-by-zero";
  case CONST_PROBLEM_FLOAT_NAN:
    return "float-nan";
  case CONST_PROBLEM_NOT_EVALUABLE:
    return "not-evaluable";
  default:
    // The problems of addresses, which no case has.
    break;
  }
  return "?";
}

/// \param a A problem name or NULL.
/// \param b A problem name or NULL.
/// \return whether they are the same.
static bool sameProblem(const char *a, const char *b) {
  return a == b || (a && b && strcmp(a, b) == 0);
}

/// How a case is evaluated.
typedef enum CaseKind {
  /// Operands and result of integer types.
  CASE_INTEGER,
  /// Operands and result of integer or real floating types, at least one floating.
  CASE_FLOAT,
  /// A complex operand or result.
  CASE_COMPLEX,
} CaseKind;

/// \param c A case.
/// \return how it is evaluated.
static CaseKind caseKind(const ConstCase *c) {
  if (c->type.complex || c->result.complex)
    return CASE_COMPLEX;
  if (ConstCaseType_isInteger(c->type) && ConstCaseType_isInteger(c->result))
    return CASE_INTEGER;
  return CASE_FLOAT;
}

/// \param tt The table of a target.
/// \param t A type of the case format.
/// \return whether this host folds it on the target: an integer type or a complex integer type,
///   or a floating or complex floating type whose format the host can fold.
static bool canFoldType(TypeTable *tt, ConstCaseType t) {
  return t.kind < TY_FLOAT16 ||
      ConstFloat_canFold(ConstValue_floatFormat(tt, TypeTable_builtin(tt, t.kind)));
}

/// \param tt The table of a target.
/// \param c A case.
/// \return whether this host folds every type of the case on the target.
static bool canFoldCase(TypeTable *tt, const ConstCase *c) {
  return canFoldType(tt, c->type) && canFoldType(tt, c->result) &&
      canFoldType(tt, c->operands[0].type) &&
      (c->operandCount < 2 || canFoldType(tt, c->operands[1].type));
}

/// \param t A type.
/// \param ct A type of the case format.
/// \return whether \p t is the type \p ct names.
static bool isCaseType(QualType t, ConstCaseType ct) {
  if (ct.complex)
    return QualType_kind(t) == TY_COMPLEX && QualType_kind(ComplexType_element(t)) == ct.kind;
  return QualType_kind(t) == ct.kind;
}

/// The type tokens of the case format that name real integer types.
static const char *const kIntegerTokens[] = {
    "_Bool",
    "char",
    "signed_char",
    "unsigned_char",
    "short",
    "unsigned_short",
    "int",
    "unsigned",
    "long",
    "unsigned_long",
    "long_long",
    "unsigned_long_long",
    "__int128",
    "unsigned___int128",
};

/// \param begin The first character of a token.
/// \param end Past its last character.
/// \param token A NUL-terminated string.
/// \return whether the token is \p token.
static bool tokenIs(const char *begin, const char *end, const char *token) {
  size_t len = strlen(token);
  return (size_t)(end - begin) == len && strncmp(begin, token, len) == 0;
}

/// \param begin The first character of a type token of the case format.
/// \param end Past its last character.
/// \return whether it names a real integer type.
static bool isIntegerToken(const char *begin, const char *end) {
  for (size_t i = 0; i < sizeof(kIntegerTokens) / sizeof(kIntegerTokens[0]); ++i) {
    if (tokenIs(begin, end, kIntegerTokens[i]))
      return true;
  }
  return false;
}

/// \param target A target.
/// \param begin The first character of a type token of the case format.
/// \param end Past its last character.
/// \return whether it names a real or complex floating type whose format this host cannot fold
///   on the target.
static bool isUnfoldableToken(const Target *target, const char *begin, const char *end) {
  if (strncmp(begin, "_Complex_", 9) == 0 && end - begin > 9)
    begin += 9;
  return (tokenIs(begin, end, "float") && !ConstFloat_canFold(target->floatFormat)) ||
      (tokenIs(begin, end, "double") && !ConstFloat_canFold(target->doubleFormat)) ||
      (tokenIs(begin, end, "long_double") && !ConstFloat_canFold(target->longDoubleFormat));
}

/// The cases of a text counted from the raw `case` lines, without the reader.
typedef struct RawCounts {
  /// The integer cases: the type token names an integer type, and the operator is not a
  /// conversion to another type.
  size_t integer;
  /// The real floating cases: not integer, and no complex type token.
  size_t floating;
  /// The real floating cases with a type token whose format this host cannot fold on the target.
  size_t unfoldable;
  /// The complex cases: a complex type token.
  size_t complex;
  /// The complex cases with a type token whose format this host cannot fold on the target.
  size_t complexUnfoldable;
} RawCounts;

/// Count the cases of \p text from the raw `case` lines.
///
/// \param text The text of the case file.
/// \param target The target whose formats decide RawCounts::unfoldable.
/// \return the counts.
static RawCounts countCaseLines(const char *text, const Target *target) {
  RawCounts counts = {0, 0, 0, 0, 0};
  for (const char *line = text; line && *line;
       line = strchr(line, '\n'), line = line ? line + 1 : NULL) {
    if (strncmp(line, "case ", 5) != 0)
      continue;
    // case NAME TYPE OP ...
    const char *tok[4];
    const char *tokEnd[4];
    const char *p = line;
    unsigned n = 0;
    while (n < 4 && *p && *p != '\n') {
      while (*p == ' ')
        ++p;
      tok[n] = p;
      while (*p && *p != ' ' && *p != '\n')
        ++p;
      tokEnd[n++] = p;
    }
    if (n < 4)
      continue;
    bool conv = strncmp(tok[3], "conv:", 5) == 0;
    const char *to = conv ? tok[3] + 5 : tok[2];
    const char *toEnd = conv ? tokEnd[3] : tokEnd[2];
    if (isIntegerToken(tok[2], tokEnd[2]) && isIntegerToken(to, toEnd)) {
      ++counts.integer;
      continue;
    }
    bool unfoldable =
        isUnfoldableToken(target, tok[2], tokEnd[2]) || isUnfoldableToken(target, to, toEnd);
    if (strncmp(tok[2], "_Complex", 8) == 0 || strncmp(to, "_Complex", 8) == 0) {
      // A real operand of a complex operator has the element type: the case's type decides.
      ++counts.complex;
      counts.complexUnfoldable += unfoldable;
      continue;
    }
    ++counts.floating;
    counts.unfoldable += unfoldable;
  }
  return counts;
}

/// Make the value of an operand.
///
/// \param tt The table of the target.
/// \param o The operand.
/// \param v Receives the value.
static void makeOperand(TypeTable *tt, const ConstCaseOperand *o, ConstValue *v) {
  QualType type = ConstCaseType_get(tt, o->type);
  bool isInt = o->type.kind < TY_FLOAT16;
  if (o->complex && isInt) {
    ConstValue_initComplexInt(v, tt, type, o->part[0].i, o->part[1].i);
    return;
  }
  if (isInt) {
    ConstValue_initInt(v, tt, type, o->part[0].i);
    return;
  }
  QualType elem = o->complex ? ComplexType_element(type) : type;
  ConstFloat f[2];
  ConstCaseScalar_toFloat(&o->part[0], ConstValue_floatFormat(tt, elem), &f[0]);
  if (!o->complex) {
    ConstValue_initFloat(v, tt, type, &f[0]);
    return;
  }
  ConstCaseScalar_toFloat(&o->part[1], ConstValue_floatFormat(tt, elem), &f[1]);
  ConstValue_initComplexFloat(v, tt, type, &f[0], &f[1]);
}

/// The value of a result as the case format writes it.
typedef struct CaseValue {
  /// Whether it is complex.
  bool complex;
  /// Whether its parts are floating.
  bool isFloat;
  /// The integer or the floating bits of each part; the imaginary part only if complex.
  Int128 part[2];
} CaseValue;

/// \param v A known value.
/// \return it as the case format writes it.
static CaseValue caseValue(const ConstValue *v) {
  CaseValue r;
  memset(&r, 0, sizeof(r));
  switch (v->kind) {
  case CONST_VALUE_INT:
    r.part[0] = ConstValue_int(v);
    break;
  case CONST_VALUE_FLOAT:
    r.isFloat = true;
    r.part[0] = ConstFloat_toBits(ConstValue_float(v));
    break;
  case CONST_VALUE_COMPLEX_INT:
    r.complex = true;
    r.part[0] = ConstValue_complexInt(v, 0);
    r.part[1] = ConstValue_complexInt(v, 1);
    break;
  case CONST_VALUE_COMPLEX_FLOAT:
    r.complex = r.isFloat = true;
    r.part[0] = ConstFloat_toBits(ConstValue_complexFloat(v, 0));
    r.part[1] = ConstFloat_toBits(ConstValue_complexFloat(v, 1));
    break;
  case CONST_VALUE_ADDRESS:
    // No case has an address.
    break;
  }
  return r;
}

/// \param got A value.
/// \param e An expectation with a value.
/// \return whether the value is the expected one.
static bool sameValue(const CaseValue *got, const ConstCaseExpect *e) {
  if (got->complex != e->complex)
    return false;
  for (unsigned i = 0; i < (got->complex ? 2u : 1u); ++i) {
    if (got->isFloat != e->part[i].isFloat || Int128_ucmp(got->part[i], e->part[i].bits) != 0)
      return false;
  }
  return true;
}

/// Write a real value or a part as the case format does: an integer in decimal, a floating value
/// as `f:` and the bits of its format in hexadecimal.
///
/// \param isFloat Whether the value is floating.
/// \param bits The integer, or the floating value's bits.
/// \param buf Receives the text.
/// \param size The size of \p buf.
static void writeScalar(bool isFloat, Int128 bits, char *buf, size_t size) {
  if (isFloat) {
    snprintf(buf, size, "f:%016" PRIx64 "%016" PRIx64, bits.hi, bits.lo);
    return;
  }
  char dec[INT128_DECIMAL_SIZE];
  Int128_toDecimal(bits, true, dec);
  snprintf(buf, size, "%s", dec);
}

/// Write a value as the case format does, a complex one as `(RE,IM)`.
///
/// \param complex Whether the value is complex.
/// \param isFloat Whether its parts are floating.
/// \param part Its parts; the imaginary part only if complex.
/// \param buf Receives the text.
/// \param size The size of \p buf.
static void writeValue(bool complex, bool isFloat, const Int128 *part, char *buf, size_t size) {
  char re[48], im[48];
  writeScalar(isFloat, part[0], re, sizeof(re));
  if (!complex) {
    snprintf(buf, size, "%s", re);
    return;
  }
  writeScalar(isFloat, part[1], im, sizeof(im));
  snprintf(buf, size, "(%s,%s)", re, im);
}

/// Evaluate a case on a table, with operands of the case's types on the target.
///
/// \param tt The table of the target.
/// \param c The case.
/// \param out Receives the result.
/// \param d Receives the detail.
/// \return the problem.
static ConstProblem evaluate(TypeTable *tt, const ConstCase *c, ConstValue *out, ConstDetail *d) {
  ConstValue a;
  makeOperand(tt, &c->operands[0], &a);
  if (c->isConv)
    return ConstValue_convert(tt, &a, ConstCaseType_get(tt, c->convTo), out, d);
  if (c->operandCount == 1)
    return ConstValue_unary(tt, c->op, &a, out, d);
  ConstValue b;
  makeOperand(tt, &c->operands[1], &b);
  return ConstValue_binary(tt, c->op, &a, &b, out, d);
}

/// Evaluate a case on a table and compare the outcome with its expectation.
///
/// \param tt The table of the target.
/// \param c The case, whose types this host folds on the target.
/// \param target The index of the target.
/// \param shown The number of mismatches printed so far; incremented for each printed.
/// \return whether the outcome matched.
static bool runCase(TypeTable *tt, const ConstCase *c, unsigned target, unsigned *shown) {
  ConstValue out;
  ConstDetail d;
  ConstProblem p = evaluate(tt, c, &out, &d);
  const ConstCaseExpect *e = &c->expect[target];
  bool ok = p == d.problem && d.hasValue == e->hasValue &&
      sameProblem(problemName(d.problem), e->problem) && d.undefined == e->undefined &&
      ConstValue_isKnown(&out);
  CaseValue got;
  memset(&got, 0, sizeof(got));
  if (ConstValue_isKnown(&out))
    got = caseValue(&out);
  if (ok && e->hasValue)
    ok = sameValue(&got, e) && isCaseType(ConstValue_type(&out), c->result);
  if (!ok && (*shown)++ < MAX_SHOWN) {
    char gotText[100], expected[100];
    Int128 expectedParts[2] = {e->part[0].bits, e->part[1].bits};
    writeValue(got.complex, got.isFloat, got.part, gotText, sizeof(gotText));
    writeValue(e->complex, e->part[0].isFloat, expectedParts, expected, sizeof(expected));
    const char *gotProblem = problemName(d.problem);
    printf(
        "  %s: line %u, %s: %s %s problem=%s%s; expected %s %s problem=%s%s\n",
        kConstCaseTargets[target],
        c->line,
        c->name,
        d.hasValue ? "value" : "novalue",
        d.hasValue ? gotText : "",
        gotProblem ? gotProblem : "-",
        d.undefined ? " ub" : "",
        e->hasValue ? "value" : "novalue",
        e->hasValue ? expected : "",
        e->problem ? e->problem : "-",
        e->undefined ? " ub" : "");
  }
  return ok;
}

/// Evaluate a floating or complex case whose types this host cannot fold on the target: the
/// result must be unknown, with CONST_PROBLEM_NOT_EVALUABLE and no undefined behaviour.
///
/// \param tt The table of the target.
/// \param c The case.
/// \param target The index of the target.
/// \param shown The number of mismatches printed so far; incremented for each printed.
/// \return whether the outcome is unknown.
static bool runUnfoldableCase(TypeTable *tt, const ConstCase *c, unsigned target, unsigned *shown) {
  ConstValue out;
  ConstDetail d;
  ConstProblem p = evaluate(tt, c, &out, &d);
  bool ok = p == CONST_PROBLEM_NOT_EVALUABLE && d.problem == p && d.hasValue && !d.undefined &&
      !ConstValue_isKnown(&out) && isCaseType(ConstValue_type(&out), c->result) &&
      QualType_isRealFloatingType(d.floatType);
  if (!ok && (*shown)++ < MAX_SHOWN)
    printf("  %s: line %u, %s: not unknown\n", kConstCaseTargets[target], c->line, c->name);
  return ok;
}

/// Every case of the file on each of the four targets has its measured outcome where this host
/// folds the case's types on the target, and an unknown one elsewhere; the counts of each kind add
/// up to the cases of the file, checked against counts made from the raw lines.
static void testMeasuredCases(void) {
  StringBuffer text;
  StringBuffer_init(&text);
  TEST_ASSERT(ConstCaseFile_readFile(CONSTEVAL_EXPECTED_PATH, &text), "the case file is read");
  ConstCaseFile f;
  ConstCaseFile_init(&f);
  bool parsed = ConstCaseFile_parse(&f, text.data);
  if (!parsed)
    printf("%s", f.errors.data);
  TEST_ASSERT(parsed, "the case file is well-formed");
  TEST_ASSERT(f.count == f.caseLines && f.count > 0, "every case line is a case");

  bool failed = false;
  for (unsigned t = 0; t < CONST_CASE_TARGET_COUNT; ++t) {
    const Target *target = Target_find(StringRef_fromCString(kConstCaseTargets[t]));
    TEST_ASSERT(target, "the target is known");
    RawCounts raw = countCaseLines(text.data, target);
    BumpAlloc alloc;
    StringTable strings;
    TypeTable tt;
    BumpAlloc_init(&alloc, 4096, 65536, 1024);
    StringTable_init(&strings, &alloc);
    TypeTable_init(&tt, target, &alloc, &strings);
    size_t integer = 0, floating = 0, unfoldable = 0, complex = 0, complexUnfoldable = 0;
    unsigned shown = 0, mismatches = 0;
    for (size_t i = 0; i < f.count; ++i) {
      const ConstCase *c = &f.cases[i];
      CaseKind kind = caseKind(c);
      if (kind != CASE_INTEGER && !canFoldCase(&tt, c)) {
        if (kind == CASE_COMPLEX)
          ++complexUnfoldable;
        else
          ++unfoldable;
        if (!runUnfoldableCase(&tt, c, t, &shown))
          ++mismatches;
        continue;
      }
      if (kind == CASE_INTEGER)
        ++integer;
      else if (kind == CASE_FLOAT)
        ++floating;
      else
        ++complex;
      if (!runCase(&tt, c, t, &shown))
        ++mismatches;
    }
    printf(
        "  %s: %zu integer, %zu floating and %zu complex cases evaluated, %zu floating and %zu "
        "complex cases not foldable on this host\n",
        kConstCaseTargets[t],
        integer,
        floating,
        complex,
        unfoldable,
        complexUnfoldable);
    if (mismatches) {
      printf("  %s: %u cases differ\n", kConstCaseTargets[t], mismatches);
      failed = true;
    }
    TEST_ASSERT(
        integer + floating + unfoldable + complex + complexUnfoldable == f.caseLines,
        "every case is accounted for");
    TEST_ASSERT(integer > 0 && floating > 0 && complex > 0, "there are cases of each kind");
    TEST_ASSERT(integer == raw.integer, "every integer case of the file is evaluated");
    TEST_ASSERT(
        floating + unfoldable == raw.floating, "every floating case of the file is accounted for");
    TEST_ASSERT(unfoldable == raw.unfoldable, "the cases not foldable are those of this host");
    TEST_ASSERT(
        complex + complexUnfoldable == raw.complex, "every complex case of the file is evaluated");
    TEST_ASSERT(
        complexUnfoldable == raw.complexUnfoldable,
        "the complex cases not foldable are those of this host");
    TypeTable_done(&tt);
    StringTable_done(&strings);
    BumpAlloc_done(&alloc);
  }
  ConstCaseFile_done(&f);
  StringBuffer_done(&text);
  TEST_ASSERT(!failed, "every case has its measured outcome");
}

/// The reader parses a floating, a complex, a shift and a mixed real and complex case with every
/// field, and a value of each kind.
static void testReaderFields(void) {
  static const char kText[] =
      "## header\n"
      "# comment\n"
      "case f1 long_double add -0x1.8p+1 nan:0x123 # trailing comment\n"
      "expect x86_64-linux-gnu,x86_64-apple-macos value=f:c000c000000000000000 problem=float-nan "
      "ub\n"
      "expect aarch64-linux-gnu,arm64-apple-macos novalue problem=div-by-zero\n"
      "case c1 _Complex_int mul (1,-2) (3,4)\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos "
      "value=(11,-2)\n"
      "case s1 __int128 shl -170141183460469231731687303715884105728 unsigned___int128:200\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=0\n"
      "case k1 float conv:unsigned_char -max\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=0\n"
      "case m1 _Complex_double sub double:-nan:0x5 (0x1p+0,-0x0p+0)\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos "
      "value=(f:fff8000000000005,f:0000000000000000)\n";
  ConstCaseFile f;
  ConstCaseFile_init(&f);
  bool parsed = ConstCaseFile_parse(&f, kText);
  if (!parsed)
    printf("%s", f.errors.data);
  TEST_ASSERT(parsed, "the text is well-formed");
  TEST_ASSERT(f.count == 5 && f.caseLines == 5 && f.expectLines == 6, "five cases");

  const ConstCase *c = &f.cases[0];
  TEST_ASSERT(strcmp(c->name, "f1") == 0 && c->line == 3, "the name and line");
  TEST_ASSERT(c->type.kind == TY_LDOUBLE && !c->type.complex, "long double");
  TEST_ASSERT(!c->isConv && c->op == CONST_OP_ADD && c->operandCount == 2, "add");
  TEST_ASSERT(c->result.kind == TY_LDOUBLE, "the result type");
  const ConstCaseScalar *s = &c->operands[0].part[0];
  TEST_ASSERT(s->isFloat && s->floatKind == CONST_CASE_FLOAT_NUMBER && s->negative, "-0x1.8p+1");
  TEST_ASSERT(Int128_ucmp(s->significand, Int128_fromU64(3)) == 0 && s->exponent == 0, "3 * 2^0");
  s = &c->operands[1].part[0];
  TEST_ASSERT(s->floatKind == CONST_CASE_FLOAT_NAN && s->payload == 0x123, "nan:0x123");
  const ConstCaseExpect *e = &c->expect[0];
  TEST_ASSERT(e->present && e->hasValue && e->part[0].isFloat, "a floating value");
  TEST_ASSERT(
      e->part[0].bits.hi == 0xc000 && e->part[0].bits.lo == UINT64_C(0xc000000000000000),
      "the bits");
  TEST_ASSERT(strcmp(e->problem, "float-nan") == 0 && e->undefined, "the problem and ub");
  TEST_ASSERT(c->expect[3].present && c->expect[3].hasValue, "the second target of the line");
  e = &c->expect[1];
  TEST_ASSERT(e->present && !e->hasValue && strcmp(e->problem, "div-by-zero") == 0, "novalue");
  TEST_ASSERT(!e->undefined && c->expect[2].present, "the second expect line");

  c = &f.cases[1];
  TEST_ASSERT(c->type.kind == TY_INT && c->type.complex, "_Complex int");
  TEST_ASSERT(c->operands[0].complex, "a complex operand");
  TEST_ASSERT(
      Int128_ucmp(c->operands[0].part[1].i, Int128_fromS64(-2)) == 0 &&
          Int128_ucmp(c->operands[1].part[0].i, Int128_fromU64(3)) == 0,
      "the parts");
  e = &c->expect[2];
  TEST_ASSERT(e->complex && !e->part[0].isFloat, "a complex value");
  TEST_ASSERT(Int128_ucmp(e->part[1].bits, Int128_fromS64(-2)) == 0, "its imaginary part");

  c = &f.cases[2];
  TEST_ASSERT(c->operands[1].type.kind == TY_UINT128, "the count's own type");
  TEST_ASSERT(Int128_ucmp(c->operands[1].part[0].i, Int128_fromU64(200)) == 0, "the count");
  TEST_ASSERT(Int128_isNegative(c->operands[0].part[0].i), "the smallest __int128");

  c = &f.cases[3];
  TEST_ASSERT(c->isConv && c->convTo.kind == TY_UCHAR && c->result.kind == TY_UCHAR, "conv");
  s = &c->operands[0].part[0];
  TEST_ASSERT(s->floatKind == CONST_CASE_FLOAT_MAX && s->negative, "-max");

  c = &f.cases[4];
  TEST_ASSERT(c->type.kind == TY_DOUBLE && c->type.complex && c->op == CONST_OP_SUB, "mixed");
  TEST_ASSERT(c->result.kind == TY_DOUBLE && c->result.complex, "a complex result");
  TEST_ASSERT(
      c->operands[0].type.kind == TY_DOUBLE && !c->operands[0].type.complex &&
          !c->operands[0].complex,
      "a real left operand");
  s = &c->operands[0].part[0];
  TEST_ASSERT(s->floatKind == CONST_CASE_FLOAT_NAN && s->negative && s->payload == 5, "-nan:0x5");
  TEST_ASSERT(c->operands[1].complex && c->operands[1].part[1].negative, "a complex right one");
  ConstCaseFile_done(&f);
}

/// The reader reports malformed lines, an unknown problem, a missing and a repeated target and
/// an operand out of its type's range, and a case it could not read shows up in the counts.
static void testReaderReports(void) {
  static const char *const kBad[] = {
      // An unknown type: the case is not read, so there are fewer cases than case lines.
      "case a1 int3 add 1 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
      // A missing target.
      "case a2 int add 1 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos value=2\n",
      // A repeated target.
      "case a3 int add 1 1\n"
      "expect x86_64-linux-gnu,x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,"
      "x86_64-apple-macos value=2\n",
      // An unknown problem.
      "case a4 int add 1 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2 "
      "problem=oops\n",
      // An operand out of range.
      "case a5 int add 2147483648 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
      // A plain char operand outside 0 to 127.
      "case a6 char conv:int 200\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
      // A missing operand.
      "case a7 int add 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
      // A malformed floating operand.
      "case a8 double neg 0x1.8q+1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
      // novalue without a problem.
      "case a9 int div 1 0\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos novalue\n",
      // An expectation before any case.
      "expect x86_64-linux-gnu value=1\n",
      // A real operand of another type than the element type.
      "case b1 _Complex_double add float:0x1p+0 (0x1p+0,0x0p+0)\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos "
      "value=(f:0,f:0)\n",
      // Two real operands.
      "case b2 _Complex_double add double:0x1p+0 double:0x1p+0\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos "
      "value=(f:0,f:0)\n",
      // A real operand of a complex integer operator.
      "case b3 _Complex_int add int:1 (1,0)\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos "
      "value=(2,0)\n",
      // Arithmetic on a type narrower than int.
      "case a10 short add 1 1\n"
      "expect x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=2\n",
  };
  for (size_t i = 0; i < sizeof(kBad) / sizeof(kBad[0]); ++i) {
    ConstCaseFile f;
    ConstCaseFile_init(&f);
    bool parsed = ConstCaseFile_parse(&f, kBad[i]);
    if (parsed)
      printf("  accepted: %s", kBad[i]);
    TEST_ASSERT(!parsed && f.errorCount > 0, "a malformed text is reported");
    ConstCaseFile_done(&f);
  }

  // The case the reader could not read is missing from the count.
  ConstCaseFile f;
  ConstCaseFile_init(&f);
  TEST_ASSERT(!ConstCaseFile_parse(&f, kBad[0]), "the unknown type is reported");
  TEST_ASSERT(f.count == 0 && f.caseLines == 1, "the case is counted but not read");
  TEST_ASSERT(
      strstr(f.errors.data, "0 cases read of 1 case lines") != NULL, "the counts are reported");
  ConstCaseFile_done(&f);
}

int test_const_cases_main(void) {
  testReaderFields();
  testReaderReports();
  testMeasuredCases();
  TEST_PASS();
  return 0;
}
