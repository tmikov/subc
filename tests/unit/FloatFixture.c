/// \file FloatFixture.c
/// What the tests of floating constants share.

#include "FloatFixture.h"

#include "ConstCases.h"
#include "test_common.h"

#include <string.h>

void FloatFixture_init(FloatFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
}

void FloatFixture_done(FloatFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

Int128 FloatFixture_hex(const char *hex) {
  Int128 v = {0, 0};
  TEST_ASSERT(strlen(hex) <= 32, "at most 128 bits");
  for (const char *p = hex; *p; ++p) {
    char c = (char)(*p | 0x20);
    unsigned d = c >= '0' && c <= '9' ? (unsigned)(c - '0') : (unsigned)(c - 'a' + 10);
    TEST_ASSERT(d < 16, "a hexadecimal digit");
    v = Int128_or(Int128_shl(v, 4), Int128_fromU64(d));
  }
  return v;
}

ConstFloat FloatFixture_decode(TargetFloatFormat format, const char *hex) {
  ConstFloat f;
  ConstFloat_fromBits(format, FloatFixture_hex(hex), &f);
  return f;
}

ConstValue FloatFixture_float(FloatFixture *f, TypeKind kind, const char *hex) {
  QualType type = TypeTable_builtin(&f->tt, kind);
  ConstFloat cf = FloatFixture_decode(ConstValue_floatFormat(&f->tt, type), hex);
  ConstValue v;
  ConstValue_initFloat(&v, &f->tt, type, &cf);
  return v;
}

Int128 FloatFixture_bitsOf(const ConstValue *v) {
  return ConstFloat_toBits(ConstValue_float(v));
}

const char *FloatFixture_note(FloatFixture *f, ConstProblem p, const ConstDetail *d) {
  static char buf[256];
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstProblem_formatNote(&f->tt, p, d, &sb);
  snprintf(buf, sizeof(buf), "%s", sb.data);
  StringBuffer_done(&sb);
  return buf;
}

Int128 FloatFixture_dec(const char *text) {
  Int128 v;
  TEST_ASSERT(ConstCase_parseInteger(text, text + strlen(text), &v), "a decimal integer");
  return v;
}

ConstValue FloatFixture_value(FloatFixture *f, TypeKind kind, const char *text) {
  if (strncmp(text, "f:", 2) == 0)
    return FloatFixture_float(f, kind, text + 2);
  ConstValue v;
  ConstValue_initInt(&v, &f->tt, TypeTable_builtin(&f->tt, kind), FloatFixture_dec(text));
  return v;
}

void FloatFixture_writeHex(Int128 v, char buf[40]) {
  snprintf(buf, 40, "%016llx%016llx", (unsigned long long)v.hi, (unsigned long long)v.lo);
}

void FloatFixture_expectUnknown(
    ConstProblem p,
    const ConstDetail *d,
    const ConstValue *out,
    TypeKind resultKind,
    TypeKind causeKind,
    const char *what) {
  if (p != CONST_PROBLEM_NOT_EVALUABLE || d->problem != p || !d->hasValue || d->undefined ||
      ConstValue_isKnown(out) || QualType_kind(ConstValue_type(out)) != resultKind ||
      QualType_kind(d->floatType) != causeKind)
    printf("  %s: not the unknown result expected\n", what);
  TEST_ASSERT(p == CONST_PROBLEM_NOT_EVALUABLE && d->problem == p, "not evaluable");
  TEST_ASSERT(d->hasValue && !d->undefined, "a value, not undefined");
  TEST_ASSERT(!ConstValue_isKnown(out), "the value is unknown");
  TEST_ASSERT(QualType_kind(ConstValue_type(out)) == resultKind, "the result type");
  TEST_ASSERT(QualType_kind(d->floatType) == causeKind, "the floating type named");
  if (QualType_isRealFloatingType(ConstValue_type(out)))
    TEST_ASSERT(out->u.f.cls == CONST_FLOAT_UNKNOWN, "an unknown floating value");
}
