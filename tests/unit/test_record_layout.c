/// \file test_record_layout.c
/// Unit tests for the completion of records and enumerations: the measured fixtures of
/// `tests/layout/expected.txt` on the four targets, the enumerations' compatible types and
/// constants (GCC 13 and Clang 18), their compatibility, member lookup through anonymous
/// members, member traversal, the identity of records and the alignment of objects.

#include "RecordLayout.h"

#include "LayoutFixture.h"
#include "test_common.h"
#include "xmalloc.h"

#include <stdint.h>

#ifndef LAYOUT_EXPECTED_PATH
#error "LAYOUT_EXPECTED_PATH must name tests/layout/expected.txt"
#endif

/// The four targets, in the order of the per-target columns below.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// The number of fixtures in the file.
#define FIXTURE_COUNT 248
/// The fixtures both compilers reject on every target, in the order of the file.
static const char kErrorFixtures[] =
    "fam_in_union alignas_member_lower typedef_aligned_array_error";

/// A type table over one target, with a string table for names.
typedef struct LayoutTest {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
} LayoutTest;

/// Start a test on the target named \p targetName.
///
/// \param f The test to initialize.
/// \param targetName The name of a known target.
static void LayoutTest_init(LayoutTest *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
}

/// Free a test.
///
/// \param f The test.
static void LayoutTest_done(LayoutTest *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The test.
/// \param text A NUL-terminated name.
/// \return \p text interned.
static const UniqString *name(LayoutTest *f, const char *text) {
  return StringTable_getString(&f->strings, StringRef_fromCString(text));
}

/// \param f The test.
/// \param kind A built-in kind.
/// \return the built-in type.
static QualType builtin(LayoutTest *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param memberName The name, or NULL.
/// \param type The type.
/// \return an ordinary member without attributes.
static RecordMember member(const UniqString *memberName, QualType type) {
  RecordMember m;
  memset(&m, 0, sizeof(m));
  m.name = memberName;
  m.type = type;
  m.bitWidth = -1;
  return m;
}

/// \param f The test.
/// \param elem The element type.
/// \param bound The kind of bound.
/// \param size The number of elements, if it is constant.
/// \return the array type.
static QualType array(LayoutTest *f, QualType elem, ArrayBound bound, uint64_t size) {
  return TypeTable_array(&f->tt, elem, bound, size, NULL);
}

/// \return the attributes of a definition without any, outside `#pragma pack`.
static RecordAttrs noAttrs(void) {
  RecordAttrs a;
  memset(&a, 0, sizeof(a));
  return a;
}

// ---------------------------------------------------------------------------------------------
// The fixtures

/// Every fixture on each target: zero mismatches, and the expected numbers of fixtures and the
/// exact list of the rejected ones.
static void testFixtures(void) {
  StringBuffer text;
  StringBuffer_init(&text);
  TEST_ASSERT(LayoutFixture_readFile(LAYOUT_EXPECTED_PATH, &text), "the fixture file is read");
  bool failed = false;
  for (unsigned t = 0; t < 4; ++t) {
    const Target *target = Target_find(StringRef_fromCString(kTargetNames[t]));
    TEST_ASSERT(target, "the target is known");
    LayoutFixtureResult r;
    LayoutFixtureResult_init(&r);
    LayoutFixture_run(text.data, target, &r);
    if (r.failureCount) {
      printf("  %s: %u mismatches:\n%s", kTargetNames[t], r.failureCount, r.failures.data);
      failed = true;
    }
    if (r.fixtureCount != FIXTURE_COUNT || r.runCount != FIXTURE_COUNT - 3 ||
        strcmp(r.errorNames.data, kErrorFixtures) != 0) {
      printf(
          "  %s: %u fixtures, %u run, errors '%s'\n",
          kTargetNames[t],
          r.fixtureCount,
          r.runCount,
          r.errorNames.data);
      failed = true;
    }
    LayoutFixtureResult_done(&r);
  }
  StringBuffer_done(&text);
  TEST_ASSERT(!failed, "every fixture has its measured layout");
}

/// The reader reports a wrong value, an unknown member, a fixture without an expectation for
/// the target, an `expect` line without a `key=value` pair and `alignas` on an enumeration.
static void testFixtureReaderReports(void) {
  static const char text[] =
      "fixture wrong\n"
      "struct S\n"
      "  char a\n"
      "  int b\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S size=8 align=2 a=0 b=4 c=1\n"
      "fixture other_target\n"
      "struct S\n"
      "  char a\n"
      "end\n"
      "expect aarch64-linux-gnu struct:S size=1 align=1 a=0\n"
      "fixture rejected\n"
      "struct S\n"
      "end\n"
      "expect x86_64-linux-gnu error\n"
      "fixture bare_expect\n"
      "struct S\n"
      "  char a\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S\n"
      "fixture enum_alignas\n"
      "enum E alignas(4) 0 1\n"
      "struct S\n"
      "  char a\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S size=1\n";
  const Target *target = Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  LayoutFixtureResult r;
  LayoutFixtureResult_init(&r);
  LayoutFixture_run(text, target, &r);
  TEST_ASSERT(r.fixtureCount == 5 && r.runCount == 3, "five fixtures, three run");
  TEST_ASSERT(strcmp(r.errorNames.data, "rejected") == 0, "one rejected");
  TEST_ASSERT(r.failureCount == 5, "five failures");
  TEST_ASSERT(
      strstr(
          r.failures.data,
          "fixture wrong, x86_64-linux-gnu, line 6: struct:S align=4, "
          "expected 2") != NULL,
      "the wrong alignment");
  TEST_ASSERT(strstr(r.failures.data, "struct:S c: no such member") != NULL, "the member");
  TEST_ASSERT(
      strstr(r.failures.data, "fixture other_target, x86_64-linux-gnu: no expectation") != NULL,
      "the missing expectation");
  TEST_ASSERT(
      strstr(
          r.failures.data,
          "fixture bare_expect, x86_64-linux-gnu, line 20: an expect line "
          "without an expectation") != NULL,
      "the expect line without key=value");
  TEST_ASSERT(
      strstr(
          r.failures.data,
          "fixture enum_alignas, x86_64-linux-gnu, line 22: bad attribute 'alignas(4)' on an "
          "enumeration") != NULL,
      "alignas on an enumeration");
  LayoutFixtureResult_done(&r);
}

/// The reader builds atomic types, also of atomic typedefs' names in arrays, and reports an atomic
/// type of an atomic type, of an unknown one, and a malformed `arrays` line.
static void testFixtureReaderAtomic(void) {
  static const char text[] =
      "fixture good\n"
      "arrays clang\n"
      "struct R\n"
      "  char a[8]\n"
      "end\n"
      "typedef A atomic:struct:R\n"
      "struct S\n"
      "  char c\n"
      "  A x[2]\n"
      "end\n"
      "expect x86_64-linux-gnu typedef:A size=8 align=8\n"
      "expect x86_64-linux-gnu struct:S size=24 align=8 x=8\n"
      "object o[3][2] A\n"
      "expect x86_64-linux-gnu object:o size=48 align=8\n"
      "fixture bad\n"
      "arrays gcc\n"
      "typedef A atomic:int\n"
      "object p atomic:A\n"
      "object q atomic:atomic:int\n"
      "object r atomic:itn\n"
      "object s[2 int\n"
      "object t[] int\n"
      "expect x86_64-linux-gnu typedef:A size=4 align=4\n";
  const Target *target = Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  LayoutFixtureResult r;
  LayoutFixtureResult_init(&r);
  LayoutFixture_run(text, target, &r);
  static const char expected[] =
      "fixture bad, x86_64-linux-gnu, line 16: malformed arrays line\n"
      "fixture bad, x86_64-linux-gnu, line 18: 'atomic:A' is atomic twice\n"
      "fixture bad, x86_64-linux-gnu, line 19: 'atomic:atomic:int' is atomic twice\n"
      "fixture bad, x86_64-linux-gnu, line 20: unknown type 'itn'\n"
      "fixture bad, x86_64-linux-gnu, line 21: malformed object 's[2'\n"
      "fixture bad, x86_64-linux-gnu, line 22: an object of an incomplete type 'int'\n";
  if (strcmp(r.failures.data, expected) != 0)
    printf("%s", r.failures.data);
  TEST_ASSERT(strcmp(r.failures.data, expected) == 0, "the failures of the bad fixture alone");
  LayoutFixtureResult_done(&r);
}

/// The reader reports, rather than aborts on, a record that could not be built (its member's
/// enumeration was malformed) and what uses it, a record too large to have a size, and a
/// member named `size` or `align`, at any depth, whose keys would read as the record's own.
static void testFixtureReaderIncomplete(void) {
  static const char text[] =
      "fixture bad_enum\n"
      "enum E alignas(8) 0 1\n"
      "struct S\n"
      "  enum:E m\n"
      "end\n"
      "struct T\n"
      "  struct:S s\n"
      "end\n"
      "object o struct:S\n"
      "expect x86_64-linux-gnu struct:S size=4 align=4 m=0\n"
      "fixture too_large\n"
      "struct S\n"
      "  char a[2305843009213693951]\n"
      "  char b\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S size=1 align=1 a=0 b=0\n"
      "fixture metadata_collision\n"
      "struct S\n"
      "  int size\n"
      "  char align\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S size=8 align=4\n"
      "fixture metadata_collision_nested\n"
      "struct S\n"
      "  struct\n"
      "    char c\n"
      "  end packed align\n"
      "end\n"
      "expect x86_64-linux-gnu struct:S size=1 align=1\n";
  const Target *target = Target_find(StringRef_fromCString("x86_64-linux-gnu"));
  LayoutFixtureResult r;
  LayoutFixtureResult_init(&r);
  LayoutFixture_run(text, target, &r);
  TEST_ASSERT(r.fixtureCount == 4 && r.runCount == 4, "four fixtures, all run");
  static const char *const kExpected[] = {
      "fixture bad_enum, x86_64-linux-gnu, line 2: bad attribute 'alignas(8)' on an enumeration",
      "fixture bad_enum, x86_64-linux-gnu, line 4: unknown type 'enum:E'",
      "fixture bad_enum, x86_64-linux-gnu, line 7: a member of an incomplete type 'struct:S'",
      "fixture bad_enum, x86_64-linux-gnu, line 9: an object of an incomplete type 'struct:S'",
      "fixture bad_enum, x86_64-linux-gnu, line 10: struct:S was not built",
      "fixture too_large, x86_64-linux-gnu, line 16: struct:S is too large",
      "fixture metadata_collision, x86_64-linux-gnu, line 19: a member may not be named 'size'",
      "metadata_collision_nested, x86_64-linux-gnu, line 27: a member may not be named 'align'",
  };
  for (size_t i = 0; i < sizeof(kExpected) / sizeof(kExpected[0]); ++i) {
    if (!strstr(r.failures.data, kExpected[i])) {
      printf("  missing '%s' in:\n%s", kExpected[i], r.failures.data);
      TEST_FAIL("the reader reports each failure");
    }
  }
  LayoutFixtureResult_done(&r);
}

// ---------------------------------------------------------------------------------------------
// Enumerations

/// A signed value.
#define SV(v) \
  { (uint64_t)(int64_t)(v), (int64_t)(v) < 0 ? UINT64_MAX : 0, false, false }
/// An unsigned value.
#define UV(v) \
  { (uint64_t)(v), 0, true, false }
/// An unsigned value Clang wrapped at 64 bits (EnumValue::wrapped).
#define WV(v) \
  { (uint64_t)(v), 0, true, true }

/// An enumeration whose compatible type and constants are the same on the four targets.
typedef struct EnumRow {
  /// The enumeration as written.
  const char *what;
  /// Whether it is packed.
  bool packed;
  /// The number of constants.
  size_t count;
  /// The values of the constants.
  EnumValue values[2];
  /// The kind of the compatible type.
  TypeKind compat;
  /// The size and alignment of the enumeration.
  unsigned size;
  /// The kinds of the constants' types.
  TypeKind consts[2];
} EnumRow;

/// The enumerations measured with `_Generic` (facts: the same on the four targets; the
/// constants' types are Clang's).
static const EnumRow kEnumRows[] = {
    {"{0, 1}", false, 2, {SV(0), SV(1)}, TY_UINT, 4, {TY_INT, TY_INT}},
    {"{-1, 1}", false, 2, {SV(-1), SV(1)}, TY_INT, 4, {TY_INT, TY_INT}},
    {"{INT_MIN, INT_MAX}", false, 2, {SV(INT32_MIN), SV(INT32_MAX)}, TY_INT, 4, {TY_INT, TY_INT}},
    // INT_MIN is an int in an enumeration of type long.
    {"{INT_MIN, 0x100000000}",
     false,
     2,
     {SV(INT32_MIN), SV(INT64_C(0x100000000))},
     TY_LONG,
     8,
     {TY_LONG, TY_LONG}},
    {"{0, 0x80000000}", false, 2, {SV(0), UV(0x80000000u)}, TY_UINT, 4, {TY_UINT, TY_UINT}},
    {"{INT_MAX, next}", false, 2, {SV(INT32_MAX), UV(0x80000000u)}, TY_UINT, 4, {TY_UINT, TY_UINT}},
    {"{0, 0xffffffff}", false, 2, {SV(0), UV(0xffffffffu)}, TY_UINT, 4, {TY_UINT, TY_UINT}},
    {"{-1, 0xffffffff}", false, 2, {SV(-1), UV(0xffffffffu)}, TY_LONG, 8, {TY_LONG, TY_LONG}},
    {"{0, 0x100000000}",
     false,
     2,
     {SV(0), SV(INT64_C(0x100000000))},
     TY_ULONG,
     8,
     {TY_ULONG, TY_ULONG}},
    {"{0, 0x100000000UL}",
     false,
     2,
     {SV(0), UV(UINT64_C(0x100000000))},
     TY_ULONG,
     8,
     {TY_ULONG, TY_ULONG}},
    {"{-1, 0x100000000}",
     false,
     2,
     {SV(-1), SV(INT64_C(0x100000000))},
     TY_LONG,
     8,
     {TY_LONG, TY_LONG}},
    {"{0, 0xffffffffffffffff}",
     false,
     2,
     {SV(0), UV(UINT64_MAX)},
     TY_ULONG,
     8,
     {TY_ULONG, TY_ULONG}},
    {"{-1, 0x7fffffffffffffff}", false, 2, {SV(-1), SV(INT64_MAX)}, TY_LONG, 8, {TY_LONG, TY_LONG}},
    {"{0xffffffffU, next}",
     false,
     2,
     {UV(0xffffffffu), UV(UINT64_C(0x100000000))},
     TY_ULONG,
     8,
     {TY_ULONG, TY_ULONG}},
    {"{(unsigned char)1, (short)2}", false, 2, {UV(1), SV(2)}, TY_UINT, 4, {TY_INT, TY_INT}},
    {"packed {0, 255}", true, 2, {SV(0), SV(255)}, TY_UCHAR, 1, {TY_INT, TY_INT}},
    {"packed {-1, 127}", true, 2, {SV(-1), SV(127)}, TY_SCHAR, 1, {TY_INT, TY_INT}},
    {"packed {0, 256}", true, 2, {SV(0), SV(256)}, TY_USHORT, 2, {TY_INT, TY_INT}},
    {"packed {-129}", true, 1, {SV(-129)}, TY_SHORT, 2, {TY_INT}},
    {"packed {0x10000}", true, 1, {SV(0x10000)}, TY_UINT, 4, {TY_INT}},
    {"packed {0x100000000}", true, 1, {SV(INT64_C(0x100000000))}, TY_ULONG, 8, {TY_ULONG}},
    {"packed {0}", true, 1, {SV(0)}, TY_UCHAR, 1, {TY_INT}},
};

/// \param k An integer kind.
/// \return whether it is unsigned.
static bool isUnsignedKind(TypeKind k) {
  switch (k) {
  case TY_BOOL:
  case TY_UCHAR:
  case TY_USHORT:
  case TY_UINT:
  case TY_ULONG:
  case TY_ULLONG:
  case TY_UINT128:
    return true;
  default:
    return false;
  }
}

/// \param a A value.
/// \param b A value.
/// \return whether they are the same value of types of the same signedness.
static bool sameValue(EnumValue a, EnumValue b) {
  return a.lo == b.lo && a.hi == b.hi && a.isUnsigned == b.isUnsigned;
}

/// Complete a new enumeration.
///
/// \param f The test.
/// \param values The values.
/// \param count Their number, at most 2.
/// \param packed Whether it is packed.
/// \param alignedAttr Its `aligned` attribute, or 0.
/// \param types Receives the constants' types.
/// \param converted Receives the constants' values.
/// \param warning Receives the warning.
/// \return the enumeration.
static QualType makeEnum(
    LayoutTest *f,
    const EnumValue *values,
    size_t count,
    bool packed,
    unsigned alignedAttr,
    QualType *types,
    EnumValue *converted,
    StringBuffer *warning) {
  QualType en = TypeTable_newEnum(&f->tt, name(f, "E"));
  TypeTable_completeEnum(&f->tt, en, values, count, packed, alignedAttr, types, converted, warning);
  return en;
}

/// The enumerations of the measured table, on each target.
static void testEnumTable(void) {
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    for (size_t i = 0; i < sizeof(kEnumRows) / sizeof(kEnumRows[0]); ++i) {
      const EnumRow *row = &kEnumRows[i];
      QualType types[2];
      EnumValue converted[2];
      StringBuffer warning;
      StringBuffer_init(&warning);
      QualType en =
          makeEnum(&f, row->values, row->count, row->packed, 0, types, converted, &warning);
      bool ok = QualType_isComplete(en) &&
          QualType_kind(EnumType_compatibleType(en)) == row->compat &&
          QualType_sizeOf(en) == row->size && QualType_alignOf(en) == row->size &&
          EnumType_align(en) == row->size && warning.length == 0;
      for (size_t c = 0; c < row->count; ++c) {
        EnumValue expected = row->values[c];
        expected.isUnsigned = isUnsignedKind(row->consts[c]);
        ok = ok && QualType_kind(types[c]) == row->consts[c] && QualType_quals(types[c]) == 0 &&
            sameValue(converted[c], expected);
      }
      if (!ok) {
        printf("  %s: enum %s\n", kTargetNames[t], row->what);
        TEST_FAIL("the compatible type and the constants' types");
      }
      StringBuffer_done(&warning);
    }
    LayoutTest_done(&f);
  }
}

/// An enumeration beyond 64 bits or at the edge, per target.
typedef struct EnumBoundaryRow {
  /// The enumeration as written.
  const char *what;
  /// Whether it is packed.
  bool packed;
  /// The number of constants.
  size_t count;
  /// The values of the constants.
  EnumValue values[2];
  /// The kind of the compatible type on each target.
  TypeKind compat[4];
  /// The size and alignment on each target.
  unsigned size[4];
  /// The kinds of the constants' types, the same on every target (Clang's).
  TypeKind consts[2];
  /// The constants' values, the same on every target (Clang's).
  EnumValue constValues[2];
  /// Clang's warning, or "".
  const char *warning;
} EnumBoundaryRow;

/// The warning about a negative value with one above LLONG_MAX.
#define TOO_LARGE "enumeration values exceed range of largest integer"

/// The boundaries, measured with GCC 13 (Linux) and Clang 18 (macOS, and the constants
/// everywhere).
static const EnumBoundaryRow kEnumBoundaryRows[] = {
    {"{-1, 0xffffffffffffffffUL}",
     false,
     2,
     {SV(-1), UV(UINT64_MAX)},
     {TY_INT128, TY_INT128, TY_LLONG, TY_LLONG},
     {16, 16, 8, 8},
     {TY_LLONG, TY_LLONG},
     {SV(-1), SV(-1)},
     TOO_LARGE},
    {"{(__int128)1 << 100}",
     false,
     1,
     {{0, UINT64_C(1) << 36, false, false}},
     {TY_UINT128, TY_UINT128, TY_ULLONG, TY_ULLONG},
     {16, 16, 8, 8},
     {TY_ULLONG},
     {UV(0)},
     ""},
    {"{0, 0xffffffffffffffffUL}",
     false,
     2,
     {SV(0), UV(UINT64_MAX)},
     {TY_ULONG, TY_ULONG, TY_ULONG, TY_ULONG},
     {8, 8, 8, 8},
     {TY_ULONG, TY_ULONG},
     {UV(0), UV(UINT64_MAX)},
     ""},
    {"{-1, (unsigned __int128)1 << 127}",
     false,
     2,
     {SV(-1), {0, UINT64_C(1) << 63, true, false}},
     {TY_INT128, TY_INT128, TY_LLONG, TY_LLONG},
     {16, 16, 8, 8},
     {TY_LLONG, TY_LLONG},
     {SV(-1), SV(0)},
     TOO_LARGE},
    {"packed {(__int128)1 << 100}",
     true,
     1,
     {{0, UINT64_C(1) << 36, false, false}},
     {TY_UINT128, TY_UINT128, TY_ULLONG, TY_ULLONG},
     {16, 16, 8, 8},
     {TY_ULLONG},
     {UV(0)},
     ""},
    {"packed {-1, (__int128)1 << 100}",
     true,
     2,
     {SV(-1), {0, UINT64_C(1) << 36, false, false}},
     {TY_INT128, TY_INT128, TY_LLONG, TY_LLONG},
     {16, 16, 8, 8},
     {TY_LLONG, TY_LLONG},
     {SV(-1), SV(0)},
     TOO_LARGE},
    {"{((__int128)1 << 100) + 5}",
     false,
     1,
     {{5, UINT64_C(1) << 36, false, false}},
     {TY_UINT128, TY_UINT128, TY_ULLONG, TY_ULLONG},
     {16, 16, 8, 8},
     {TY_ULLONG},
     {UV(5)},
     ""},
    // A negative value beyond 64 bits alone: Clang warns too.
    {"{-((__int128)1 << 100)}",
     false,
     1,
     {{0, ~((UINT64_C(1) << 36) - 1), false, false}},
     {TY_INT128, TY_INT128, TY_LLONG, TY_LLONG},
     {16, 16, 8, 8},
     {TY_LLONG},
     {SV(0)},
     TOO_LARGE},
    // Clang wraps the increment of 0xffffffffffffffff to 0; GCC goes on to 2^64.
    {"{0xffffffffffffffffUL, next}",
     false,
     2,
     {UV(UINT64_MAX), WV(0)},
     {TY_UINT128, TY_UINT128, TY_ULONG, TY_ULONG},
     {16, 16, 8, 8},
     {TY_ULONG, TY_ULONG},
     {UV(UINT64_MAX), UV(0)},
     ""},
    // Clang wraps the increment of 0x7fffffffffffffff to its negative; GCC's 2^63 fits too.
    {"{0x7fffffffffffffff, next}",
     false,
     2,
     {SV(INT64_MAX), {UINT64_C(0x8000000000000000), UINT64_MAX, false, true}},
     {TY_ULONG, TY_ULONG, TY_LONG, TY_LONG},
     {8, 8, 8, 8},
     {TY_LONG, TY_LONG},
     {SV(INT64_MAX), SV(INT64_MIN)},
     ""},
    {"{0x7fffffffffffffff, -0x8000000000000000}",
     false,
     2,
     {SV(INT64_MAX), SV(INT64_MIN)},
     {TY_LONG, TY_LONG, TY_LONG, TY_LONG},
     {8, 8, 8, 8},
     {TY_LONG, TY_LONG},
     {SV(INT64_MAX), SV(INT64_MIN)},
     ""},
};

/// The boundaries of the compatible type, per target, with the constants and the warning.
static void testEnumBoundaries(void) {
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    for (size_t i = 0; i < sizeof(kEnumBoundaryRows) / sizeof(kEnumBoundaryRows[0]); ++i) {
      const EnumBoundaryRow *row = &kEnumBoundaryRows[i];
      QualType types[2];
      EnumValue converted[2];
      StringBuffer warning;
      StringBuffer_init(&warning);
      QualType en =
          makeEnum(&f, row->values, row->count, row->packed, 0, types, converted, &warning);
      bool ok = QualType_kind(EnumType_compatibleType(en)) == row->compat[t] &&
          QualType_sizeOf(en) == row->size[t] && QualType_alignOf(en) == row->size[t] &&
          strcmp(warning.data, row->warning) == 0;
      for (size_t c = 0; c < row->count; ++c) {
        ok = ok && QualType_kind(types[c]) == row->consts[c] &&
            sameValue(converted[c], row->constValues[c]);
      }
      if (!ok) {
        printf("  %s: enum %s (warning '%s')\n", kTargetNames[t], row->what, warning.data);
        TEST_FAIL("the compatible type, the constants and the warning");
      }
      StringBuffer_done(&warning);
    }
    LayoutTest_done(&f);
  }
}

/// An enumeration with `aligned`, per target.
typedef struct EnumAlignRow {
  /// The enumeration as written.
  const char *what;
  /// Whether it is packed.
  bool packed;
  /// Its `aligned` attribute.
  unsigned alignedAttr;
  /// Its value.
  EnumValue value;
  /// Its size.
  unsigned size;
  /// Its alignment on each target.
  unsigned align[4];
} EnumAlignRow;

/// `aligned` on an enumeration: ignored by GCC, set by Clang (raising or lowering).
static const EnumAlignRow kEnumAlignRows[] = {
    {"aligned(16) {1}", false, 16, SV(1), 4, {4, 4, 16, 16}},
    {"aligned(1) {1}", false, 1, SV(1), 4, {4, 4, 1, 1}},
    {"packed aligned(4) {1}", true, 4, SV(1), 1, {1, 1, 4, 4}},
    {"aligned(2) {0x100000000}", false, 2, SV(INT64_C(0x100000000)), 8, {8, 8, 2, 2}},
};

/// The alignment of an enumeration with `aligned`, per target.
static void testEnumAlign(void) {
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    for (size_t i = 0; i < sizeof(kEnumAlignRows) / sizeof(kEnumAlignRows[0]); ++i) {
      const EnumAlignRow *row = &kEnumAlignRows[i];
      QualType type;
      EnumValue converted;
      StringBuffer warning;
      StringBuffer_init(&warning);
      QualType en =
          makeEnum(&f, &row->value, 1, row->packed, row->alignedAttr, &type, &converted, &warning);
      if (QualType_sizeOf(en) != row->size || EnumType_align(en) != row->align[t] ||
          QualType_alignOf(en) != row->align[t]) {
        printf("  %s: enum %s\n", kTargetNames[t], row->what);
        TEST_FAIL("the size and alignment of an aligned enumeration");
      }
      StringBuffer_done(&warning);
    }
    LayoutTest_done(&f);
  }
}

/// \param f The test.
/// \param values The values.
/// \param count Their number, at most 2.
/// \param packed Whether it is packed.
/// \return a new complete enumeration.
static QualType simpleEnum(LayoutTest *f, const EnumValue *values, size_t count, bool packed) {
  QualType types[2];
  EnumValue converted[2];
  StringBuffer warning;
  StringBuffer_init(&warning);
  QualType en = makeEnum(f, values, count, packed, 0, types, converted, &warning);
  StringBuffer_done(&warning);
  return en;
}

/// Check QualType_compatible() both ways.
///
/// \param a A type.
/// \param b A type.
/// \param expected Whether they are compatible.
/// \param what What the row is.
static void expectCompatible(QualType a, QualType b, bool expected, const char *what) {
  if (QualType_compatible(a, b) != expected || QualType_compatible(b, a) != expected) {
    printf("  %s\n", what);
    TEST_FAIL(expected ? "compatible" : "not compatible");
  }
}

/// An enumeration is compatible with its compatible integer type, and only with it, as Clang
/// and GCC judge it; their composite is the integer type, as Clang gives it; an enumeration
/// parameter against a function without a prototype is judged by its integer type (Clang).
static void testEnumCompatibility(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  static const EnumValue kZeroOne[2] = {SV(0), SV(1)};
  static const EnumValue kMinusOne[1] = {SV(-1)};
  QualType uintT = builtin(&f, TY_UINT);
  QualType intT = builtin(&f, TY_INT);
  QualType voidT = builtin(&f, TY_VOID);
  QualType e = simpleEnum(&f, kZeroOne, 2, false);
  QualType e2 = simpleEnum(&f, kZeroOne, 2, false);
  QualType n = simpleEnum(&f, kMinusOne, 1, false);
  QualType p = simpleEnum(&f, kZeroOne, 2, true);
  QualType incomplete = TypeTable_newEnum(&f.tt, name(&f, "I"));

  expectCompatible(e, uintT, true, "enum E {0, 1} and unsigned int");
  expectCompatible(e, intT, false, "enum E {0, 1} and int");
  expectCompatible(n, intT, true, "enum N {-1} and int");
  expectCompatible(n, uintT, false, "enum N {-1} and unsigned int");
  expectCompatible(e, e2, false, "two enumerations of one compatible type");
  expectCompatible(incomplete, uintT, false, "an incomplete enumeration and unsigned int");
  expectCompatible(incomplete, intT, false, "an incomplete enumeration and int");
  expectCompatible(
      QualType_withQuals(e, QUAL_CONST),
      QualType_withQuals(uintT, QUAL_CONST),
      true,
      "const enum E and const unsigned int");
  expectCompatible(QualType_withQuals(e, QUAL_CONST), uintT, false, "const enum E and unsigned");
  expectCompatible(
      TypeTable_pointer(&f.tt, e),
      TypeTable_pointer(&f.tt, uintT),
      true,
      "enum E * and unsigned *");
  expectCompatible(
      TypeTable_pointer(&f.tt, e), TypeTable_pointer(&f.tt, intT), false, "enum E * and int *");
  expectCompatible(
      TypeTable_typedef(&f.tt, name(&f, "TE"), e, 0), uintT, true, "a typedef of enum E");

  // The composite type is the integer type, in either order (Clang 18: `int *p = &y;` after
  // `extern enum E y; extern unsigned y;` or the other order names `unsigned int *`).
  TEST_ASSERT(QualType_equals(TypeTable_composite(&f.tt, e, uintT), uintT), "enum E, unsigned");
  TEST_ASSERT(QualType_equals(TypeTable_composite(&f.tt, uintT, e), uintT), "unsigned, enum E");
  TEST_ASSERT(
      QualType_equals(
          TypeTable_composite(&f.tt, TypeTable_pointer(&f.tt, e), TypeTable_pointer(&f.tt, uintT)),
          TypeTable_pointer(&f.tt, uintT)),
      "enum E *, unsigned *");
  TEST_ASSERT(QualType_equals(TypeTable_composite(&f.tt, e, e), e), "enum E, enum E");

  // Against a function without a prototype (Clang 18): `void f1(enum E); void f1();` is
  // accepted, and so is `void f4(enum N); void f4();`; a packed enumeration (unsigned char)
  // and an incomplete one conflict.
  QualType none = TypeTable_function(&f.tt, voidT, NULL, 0, false, false);
  expectCompatible(
      TypeTable_function(&f.tt, voidT, &e, 1, false, true), none, true, "void (enum E), void ()");
  expectCompatible(
      TypeTable_function(&f.tt, voidT, &n, 1, false, true), none, true, "void (enum N), void ()");
  expectCompatible(
      TypeTable_function(&f.tt, voidT, &p, 1, false, true),
      none,
      false,
      "void (packed enum P), void ()");
  expectCompatible(
      TypeTable_function(&f.tt, voidT, &incomplete, 1, false, true),
      none,
      false,
      "void (enum I), void () with enum I incomplete");
  expectCompatible(
      TypeTable_function(&f.tt, voidT, &e, 1, false, true),
      TypeTable_function(&f.tt, voidT, &uintT, 1, false, true),
      true,
      "void (enum E), void (unsigned)");
  LayoutTest_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Records

/// Member lookup through two levels of anonymous members, with the path:
/// `struct S { int a; struct { int b; union { char c; int d; }; }; int e; }`.
static void testFindMember(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  RecordAttrs attrs = noAttrs();
  QualType u = TypeTable_newRecord(&f.tt, true, NULL);
  RecordMember um[2] = {member(name(&f, "c"), builtin(&f, TY_CHAR)), member(name(&f, "d"), intT)};
  TypeTable_completeRecord(&f.tt, u, um, 2, &attrs);
  QualType in = TypeTable_newRecord(&f.tt, false, NULL);
  RecordMember im[2] = {member(name(&f, "b"), intT), member(NULL, u)};
  TypeTable_completeRecord(&f.tt, in, im, 2, &attrs);
  QualType s = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  RecordMember sm[3] = {member(name(&f, "a"), intT), member(NULL, in), member(name(&f, "e"), intT)};
  TypeTable_completeRecord(&f.tt, s, sm, 3, &attrs);
  TEST_ASSERT(QualType_sizeOf(s) == 16 && QualType_alignOf(s) == 4, "16/4");

  size_t path[4], depth;
  uint64_t bits;
  TEST_ASSERT(RecordType_findMember(s, name(&f, "d"), path, 4, &depth, &bits), "d is found");
  TEST_ASSERT(depth == 3 && path[0] == 1 && path[1] == 1 && path[2] == 1, "its path");
  TEST_ASSERT(bits == 64, "at byte 8 of S");
  TEST_ASSERT(RecordType_findMember(s, name(&f, "c"), path, 4, &depth, &bits), "c is found");
  TEST_ASSERT(depth == 3 && path[2] == 0 && bits == 64, "c shares d's place");
  TEST_ASSERT(RecordType_findMember(s, name(&f, "b"), path, 4, &depth, &bits), "b is found");
  TEST_ASSERT(depth == 2 && path[0] == 1 && path[1] == 0 && bits == 32, "b at byte 4");
  TEST_ASSERT(RecordType_findMember(s, name(&f, "e"), path, 4, &depth, &bits), "e is found");
  TEST_ASSERT(depth == 1 && path[0] == 2 && bits == 96, "e at byte 12");
  TEST_ASSERT(!RecordType_findMember(s, name(&f, "d"), path, 2, &depth, &bits), "too deep");
  TEST_ASSERT(!RecordType_findMember(s, name(&f, "x"), path, 4, &depth, &bits), "no x");
  // A named member of record type is not searched.
  QualType t = TypeTable_newRecord(&f.tt, false, name(&f, "T"));
  RecordMember tm[1] = {member(name(&f, "n"), in)};
  TEST_ASSERT(
      (TypeTable_completeRecord(&f.tt, t, tm, 1, &attrs),
       !RecordType_findMember(t, name(&f, "b"), path, 4, &depth, &bits)),
      "b is not a member of T");
  // An incomplete type has no members, nor has an anonymous member of one.
  QualType inc = TypeTable_newRecord(&f.tt, false, name(&f, "Inc"));
  TEST_ASSERT(RecordType_memberCount(inc) == 0, "no members");
  TEST_ASSERT(!RecordType_findMember(inc, name(&f, "b"), path, 4, &depth, &bits), "nor b");
  QualType h = TypeTable_newRecord(&f.tt, false, name(&f, "H"));
  RecordMember hm[2] = {member(NULL, inc), member(name(&f, "b"), intT)};
  TypeTable_completeInvalidRecord(&f.tt, h, hm, 2);
  TEST_ASSERT(RecordType_findMember(h, name(&f, "b"), path, 4, &depth, &bits), "b of H");
  TEST_ASSERT(depth == 1 && path[0] == 1, "its own");
  TEST_ASSERT(!RecordType_findMember(h, name(&f, "x"), path, 4, &depth, &bits), "no x in H");
  LayoutTest_done(&f);
}

/// The members in declaration order, anonymous ones included, with their attributes, after the
/// caller's array is freed.
static void testMemberTraversal(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  RecordAttrs attrs = noAttrs();
  QualType anon = TypeTable_newRecord(&f.tt, true, NULL);
  RecordMember am[1] = {member(name(&f, "u"), builtin(&f, TY_SHORT))};
  TypeTable_completeRecord(&f.tt, anon, am, 1, &attrs);

  RecordMember *ms = xmalloc(3 * sizeof(RecordMember));
  ms[0] = member(name(&f, "a"), builtin(&f, TY_CHAR));
  ms[1] = member(NULL, anon);
  ms[1].alignAs = 8;
  ms[2] = member(name(&f, "b"), intT);
  ms[2].packed = true;
  ms[2].alignedAttr = 2;
  QualType s = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  TypeTable_completeRecord(&f.tt, s, ms, 3, &attrs);
  memset(ms, 0xa5, 3 * sizeof(RecordMember));
  free(ms);

  TEST_ASSERT(RecordType_memberCount(s) == 3, "three members");
  const RecordMember *m0 = RecordType_member(s, 0);
  const RecordMember *m1 = RecordType_member(s, 1);
  const RecordMember *m2 = RecordType_member(s, 2);
  TEST_ASSERT(m0->name == name(&f, "a") && m0->bitWidth == -1, "a first");
  TEST_ASSERT(m1->name == NULL && QualType_equals(m1->type, anon), "the anonymous union second");
  TEST_ASSERT(m1->alignAs == 8 && !m1->packed && m1->alignedAttr == 0, "with its _Alignas");
  TEST_ASSERT(m2->name == name(&f, "b") && QualType_equals(m2->type, intT), "b third");
  TEST_ASSERT(m2->packed && m2->alignedAttr == 2 && m2->alignAs == 0, "with its attributes");
  TEST_ASSERT(
      RecordType_memberBitOffset(s, 0) == 0 && RecordType_memberBitOffset(s, 1) == 64 &&
          RecordType_memberBitOffset(s, 2) == 80,
      "a@0, the union@8, b@10 (packed, aligned(2))");
  TEST_ASSERT(QualType_sizeOf(s) == 16 && QualType_alignOf(s) == 8, "16/8");
  LayoutTest_done(&f);
}

/// \param memberName The name, or NULL.
/// \param type The type.
/// \param width The width.
/// \return a bit-field without attributes.
static RecordMember bitField(const UniqString *memberName, QualType type, int width) {
  RecordMember m = member(memberName, type);
  m.bitWidth = width;
  return m;
}

/// Unnamed and zero-width bit-fields are members, in declaration order, with their widths and
/// bit offsets: `struct S { char a; int :3; int b:5; int :0; char c; }` is 8/4 with the unnamed
/// field at bit 8, `b` at bit 11, the zero-width field and `c` at bit 32 (GCC and Clang).
static void testBitFieldTraversal(void) {
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    QualType intT = builtin(&f, TY_INT);
    QualType charT = builtin(&f, TY_CHAR);
    RecordMember ms[5] = {
        member(name(&f, "a"), charT),
        bitField(NULL, intT, 3),
        bitField(name(&f, "b"), intT, 5),
        bitField(NULL, intT, 0),
        member(name(&f, "c"), charT),
    };
    RecordAttrs attrs = noAttrs();
    QualType s = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
    TypeTable_completeRecord(&f.tt, s, ms, 5, &attrs);
    static const int kWidths[5] = {-1, 3, 5, 0, -1};
    static const uint64_t kOffsets[5] = {0, 8, 11, 32, 32};
    bool ok = RecordType_memberCount(s) == 5 && QualType_sizeOf(s) == 8 && QualType_alignOf(s) == 4;
    for (size_t i = 0; ok && i < 5; ++i) {
      const RecordMember *m = RecordType_member(s, i);
      ok = m->name == ms[i].name && QualType_equals(m->type, ms[i].type) &&
          m->bitWidth == kWidths[i] && RecordType_memberBitOffset(s, i) == kOffsets[i];
    }
    if (!ok) {
      printf("  %s\n", kTargetNames[t]);
      TEST_FAIL("the bit-fields are members in order, with their widths and offsets");
    }
    size_t path[2], depth;
    uint64_t bits;
    TEST_ASSERT(
        RecordType_findMember(s, name(&f, "c"), path, 2, &depth, &bits) && path[0] == 4 &&
            depth == 1 && bits == 32,
        "c is found past the unnamed bit-fields");
    LayoutTest_done(&f);
  }
}

/// The signedness of bit-fields as the type table reports it for their declared types: plain
/// `char` per the target (unsigned on aarch64-linux-gnu), an enumeration per its compatible type
/// (`{0, 3}` unsigned, `{-1, 3}` signed), `_Bool` unsigned, typedefs and aligned typedefs by
/// their types (Clang, and GCC run natively and under qemu-aarch64).
static void testBitFieldSignedness(void) {
  static const bool kCharSigned[4] = {true, false, true, true};
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    static const EnumValue kUnsignedValues[2] = {SV(0), SV(3)};
    static const EnumValue kSignedValues[2] = {SV(-1), SV(3)};
    QualType eu = simpleEnum(&f, kUnsignedValues, 2, false);
    QualType es = simpleEnum(&f, kSignedValues, 2, false);
    QualType ushort1 = TypeTable_typedef(&f.tt, name(&f, "US1"), builtin(&f, TY_USHORT), 1);
    QualType short8 = TypeTable_typedef(&f.tt, name(&f, "S8"), builtin(&f, TY_SHORT), 8);
    QualType uintT = TypeTable_typedef(&f.tt, name(&f, "U"), builtin(&f, TY_UINT), 0);
    RecordMember ms[10] = {
        bitField(name(&f, "c"), builtin(&f, TY_CHAR), 3),
        bitField(name(&f, "sc"), builtin(&f, TY_SCHAR), 3),
        bitField(name(&f, "uc"), builtin(&f, TY_UCHAR), 3),
        bitField(name(&f, "i"), builtin(&f, TY_INT), 3),
        bitField(name(&f, "b"), builtin(&f, TY_BOOL), 1),
        bitField(name(&f, "eu"), eu, 3),
        bitField(name(&f, "es"), es, 3),
        bitField(name(&f, "us1"), ushort1, 3),
        bitField(name(&f, "s8"), short8, 3),
        bitField(name(&f, "u"), uintT, 3),
    };
    bool expected[10] = {kCharSigned[t], true, false, true, false, false, true, false, true, false};
    RecordAttrs attrs = noAttrs();
    QualType s = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
    TypeTable_completeRecord(&f.tt, s, ms, 10, &attrs);
    for (size_t i = 0; i < 10; ++i) {
      const RecordMember *m = RecordType_member(s, i);
      if (TypeTable_isSignedInteger(&f.tt, m->type) != expected[i]) {
        printf("  %s: %s\n", kTargetNames[t], m->name->data);
        TEST_FAIL("the signedness of the bit-field");
      }
    }
    LayoutTest_done(&f);
  }
}

/// Two records with the same members are two types.
static void testRecordIdentity(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  RecordAttrs attrs = noAttrs();
  RecordMember m[1] = {member(name(&f, "a"), builtin(&f, TY_INT))};
  QualType s1 = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  QualType s2 = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  TypeTable_completeRecord(&f.tt, s1, m, 1, &attrs);
  TypeTable_completeRecord(&f.tt, s2, m, 1, &attrs);
  TEST_ASSERT(!QualType_isSame(s1, s2), "not the same type");
  TEST_ASSERT(!QualType_compatible(s1, s2), "not compatible");
  TEST_ASSERT(QualType_isComplete(s1) && QualType_sizeOf(s1) == 4, "complete, 4 bytes");
  LayoutTest_done(&f);
}

/// The types whose objects hold a value: empty records, unnamed bit-fields, arrays of no elements
/// and of unknown bound hold none, to any depth.
static void testHoldsValue(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  RecordAttrs attrs = noAttrs();
  QualType i = builtin(&f, TY_INT);
  QualType none = TypeTable_newRecord(&f.tt, false, name(&f, "None"));
  TEST_ASSERT(!QualType_holdsValue(none), "an incomplete structure");
  TypeTable_completeRecord(&f.tt, none, NULL, 0, &attrs);
  TEST_ASSERT(!QualType_holdsValue(none), "a structure without members");
  RecordMember m[4] = {
      member(NULL, i),
      member(name(&f, "e"), none),
      member(name(&f, "z"), array(&f, i, ARRAY_BOUND_CONSTANT, 0)),
      member(name(&f, "a"), array(&f, none, ARRAY_BOUND_CONSTANT, 3))};
  m[0].bitWidth = 5;
  QualType padding = TypeTable_newRecord(&f.tt, false, name(&f, "Padding"));
  TypeTable_completeRecord(&f.tt, padding, m, 4, &attrs);
  TEST_ASSERT(QualType_sizeOf(padding) > 0 && !QualType_holdsValue(padding), "nothing but padding");
  RecordMember n[2] = {
      member(name(&f, "p"), padding), member(NULL, TypeTable_newRecord(&f.tt, true, NULL))};
  RecordMember c = member(name(&f, "c"), i);
  TypeTable_completeRecord(&f.tt, n[1].type, &c, 1, &attrs);
  QualType outer = TypeTable_newRecord(&f.tt, false, name(&f, "Outer"));
  TypeTable_completeRecord(&f.tt, outer, n, 2, &attrs);
  TEST_ASSERT(QualType_holdsValue(outer), "a member of an anonymous union");
  TEST_ASSERT(QualType_holdsValue(array(&f, outer, ARRAY_BOUND_CONSTANT, 2)), "an array of them");
  TEST_ASSERT(!QualType_holdsValue(array(&f, outer, ARRAY_BOUND_UNKNOWN, 0)), "of unknown bound");
  TEST_ASSERT(QualType_holdsValue(i), "an integer");
  LayoutTest_done(&f);
}

/// The `#pragma pack` state that lays a record out: the closing brace's on Linux, the opening
/// brace's on macOS (`#pragma pack(1)` / `struct T { char a; #pragma pack() int b; }` is 8/4 on
/// Linux and 5/1 on macOS; `struct U { char a; #pragma pack(1) int b; }` the other way round).
static void testPackOpenClose(void) {
  static const unsigned kTSize[4] = {8, 8, 5, 5};
  for (unsigned t = 0; t < 4; ++t) {
    LayoutTest f;
    LayoutTest_init(&f, kTargetNames[t]);
    RecordMember m[2] = {
        member(name(&f, "a"), builtin(&f, TY_CHAR)), member(name(&f, "b"), builtin(&f, TY_INT))};
    RecordAttrs openOne = noAttrs();
    openOne.pragmaPackAtOpen = 1;
    QualType rt = TypeTable_newRecord(&f.tt, false, name(&f, "T"));
    TypeTable_completeRecord(&f.tt, rt, m, 2, &openOne);
    RecordAttrs closeOne = noAttrs();
    closeOne.pragmaPackAtClose = 1;
    QualType ru = TypeTable_newRecord(&f.tt, false, name(&f, "U"));
    TypeTable_completeRecord(&f.tt, ru, m, 2, &closeOne);
    unsigned uSize = kTSize[t] == 8 ? 5 : 8;
    if (QualType_sizeOf(rt) != kTSize[t] || QualType_alignOf(rt) != (kTSize[t] == 8 ? 4u : 1u) ||
        QualType_sizeOf(ru) != uSize || QualType_alignOf(ru) != (uSize == 8 ? 4u : 1u)) {
      printf("  %s\n", kTargetNames[t]);
      TEST_FAIL("the pack state of the target's rule");
    }
    LayoutTest_done(&f);
  }
}

/// TypeTable_objectAlign(): `aligned` raises and lowers, `_Alignas` raises (GCC and Clang).
static void testObjectAlign(void) {
  LayoutTest f;
  LayoutTest_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType charT = builtin(&f, TY_CHAR);
  QualType t1 = TypeTable_typedef(&f.tt, name(&f, "T1"), intT, 1);
  QualType t16 = TypeTable_typedef(&f.tt, name(&f, "T16"), intT, 16);
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, intT, 0, 0) == 4, "int o: 4");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, intT, 32, 0) == 32, "int o aligned(32): 32");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, intT, 1, 0) == 1, "int o aligned(1): 1");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, charT, 0, 16) == 16, "_Alignas(16) char o: 16");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, t1, 0, 0) == 1, "T1 o: 1");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, t1, 0, 2) == 2, "_Alignas(2) T1 o: 2");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, t16, 2, 0) == 2, "T16 o aligned(2): 2");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, intT, 2, 8) == 8, "_Alignas(8) int o aligned(2): 8");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, intT, 16, 8) == 16, "_Alignas(8) aligned(16): 16");
  TEST_ASSERT(TypeTable_objectAlign(&f.tt, charT, 1, 8) == 8, "_Alignas(8) char aligned(1): 8");
  LayoutTest_done(&f);
}

int test_record_layout_main(void) {
  testFixtures();
  testFixtureReaderReports();
  testFixtureReaderAtomic();
  testFixtureReaderIncomplete();
  testEnumTable();
  testEnumBoundaries();
  testEnumAlign();
  testEnumCompatibility();
  testFindMember();
  testMemberTraversal();
  testBitFieldTraversal();
  testBitFieldSignedness();
  testRecordIdentity();
  testHoldsValue();
  testPackOpenClose();
  testObjectAlign();
  return 0;
}
