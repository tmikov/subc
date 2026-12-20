/// \file test_type_size_limit.c
/// Unit tests for the limit of the size of a type: arrays and multidimensional arrays at
/// Clang 18's limit (`array is too large`), and structures, unions and bit-fields whose size or
/// offsets in bits would not fit 64 bits, at the largest size accepted and the smallest
/// rejected.

#include "RecordLayout.h"

#include "test_common.h"

#include <string.h>

/// 2^61 - 1, the largest size in bytes of a type.
#define MAX_SIZE (TYPE_SIZE_LIMIT - 1)

/// A type table over one target, with a string table for names.
typedef struct LimitTest {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
} LimitTest;

/// Start a test on the target named \p targetName.
///
/// \param f The test to initialize.
/// \param targetName The name of a known target.
static void LimitTest_init(LimitTest *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
}

/// Free a test.
///
/// \param f The test.
static void LimitTest_done(LimitTest *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The test.
/// \param elem The element type.
/// \param size The number of elements.
/// \return the array type `elem[size]`.
static QualType arrayOf(LimitTest *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The test.
/// \param size The number of elements.
/// \return the array type `char[size]`.
static QualType chars(LimitTest *f, uint64_t size) {
  return arrayOf(f, TypeTable_builtin(&f->tt, TY_CHAR), size);
}

/// \param f The test.
/// \param text A NUL-terminated name.
/// \return \p text interned.
static const UniqString *name(LimitTest *f, const char *text) {
  return StringTable_getString(&f->strings, StringRef_fromCString(text));
}

/// \param memberName The name.
/// \param type The type.
/// \param width The width of a bit-field, or -1 for an ordinary member.
/// \return a member without attributes.
static RecordMember member(const UniqString *memberName, QualType type, int width) {
  RecordMember m;
  memset(&m, 0, sizeof(m));
  m.name = memberName;
  m.type = type;
  m.bitWidth = width;
  return m;
}

/// Make and complete a record of two members under `#pragma pack`.
///
/// \param f The test.
/// \param isUnion Whether it is a union.
/// \param a The first member.
/// \param b The second member.
/// \param pack The value of `#pragma pack` at both braces; 0 for none.
/// \return the record.
static QualType
record2Packed(LimitTest *f, bool isUnion, RecordMember a, RecordMember b, unsigned pack) {
  const RecordMember members[2] = {a, b};
  RecordAttrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  attrs.pragmaPackAtOpen = pack;
  attrs.pragmaPackAtClose = pack;
  QualType rec = TypeTable_newRecord(&f->tt, isUnion, NULL);
  TypeTable_completeRecord(&f->tt, rec, members, 2, &attrs);
  return rec;
}

/// Make and complete a record of two members.
///
/// \param f The test.
/// \param isUnion Whether it is a union.
/// \param a The first member.
/// \param b The second member.
/// \return the record.
static QualType record2(LimitTest *f, bool isUnion, RecordMember a, RecordMember b) {
  return record2Packed(f, isUnion, a, b, 0);
}

/// Check that \p t is not too large and has the size \p size.
///
/// \param t The type.
/// \param size The size expected.
/// \param what What the row is.
static void expectSize(QualType t, uint64_t size, const char *what) {
  if (QualType_isTooLarge(t) || QualType_sizeOf(t) != size) {
    printf("  %s\n", what);
    TEST_FAIL("the type has its size");
  }
}

/// Check that \p t is too large.
///
/// \param t The type.
/// \param what What the row is.
static void expectTooLarge(QualType t, const char *what) {
  if (!QualType_isTooLarge(t)) {
    printf("  %s\n", what);
    TEST_FAIL("the type is too large");
  }
}

/// Arrays, as Clang 18 rejects them on the four targets: too large when the size in bytes
/// reaches 2^61, whatever the shape (`array is too large (N elements)`).
///
/// \param targetName The target.
static void testArrays(const char *targetName) {
  LimitTest f;
  LimitTest_init(&f, targetName);
  QualType charT = TypeTable_builtin(&f.tt, TY_CHAR);
  QualType int128 = TypeTable_builtin(&f.tt, TY_INT128);

  expectSize(chars(&f, MAX_SIZE), MAX_SIZE, "char[(1ULL << 61) - 1]");
  expectTooLarge(chars(&f, TYPE_SIZE_LIMIT), "char[1ULL << 61]");
  expectTooLarge(chars(&f, UINT64_MAX), "char[UINT64_MAX]");
  expectSize(
      arrayOf(&f, int128, (UINT64_C(1) << 57) - 1),
      TYPE_SIZE_LIMIT - 16,
      "__int128[(1ULL << 57) - 1]");
  // 16 << 60 wraps to 0 in 64 bits.
  expectTooLarge(arrayOf(&f, int128, UINT64_C(1) << 57), "__int128[1ULL << 57]");
  expectTooLarge(arrayOf(&f, int128, UINT64_C(1) << 60), "__int128[1ULL << 60]");

  // An element of 3 bytes: 768614336404564650 * 3 = 2^61 - 2.
  QualType c3 = chars(&f, 3);
  expectSize(arrayOf(&f, c3, MAX_SIZE / 3), MAX_SIZE - 1, "char[(2^61 - 1) / 3][3]");
  expectTooLarge(arrayOf(&f, c3, MAX_SIZE / 3 + 1), "char[(2^61 - 1) / 3 + 1][3]");

  // Multidimensional: the outer array reaches the limit, or the element is already too large.
  QualType row = chars(&f, (UINT64_C(1) << 31) - 1);
  expectSize(
      arrayOf(&f, row, UINT64_C(1) << 30),
      (UINT64_C(1) << 61) - (UINT64_C(1) << 30),
      "char[1 << 30][(1 << 31) - 1]");
  expectTooLarge(arrayOf(&f, chars(&f, UINT64_C(1) << 31), UINT64_C(1) << 30), "char[2^30][2^31]");
  QualType tooLarge = chars(&f, TYPE_SIZE_LIMIT);
  expectTooLarge(arrayOf(&f, tooLarge, 1), "char[1][1ULL << 61]");
  expectTooLarge(
      TypeTable_array(&f.tt, tooLarge, ARRAY_BOUND_UNKNOWN, 0, NULL), "char[][1ULL << 61]");
  int e = 0;
  expectTooLarge(
      TypeTable_array(&f.tt, tooLarge, ARRAY_BOUND_VARIABLE, 0, &e), "char[n][1ULL << 61]");

  // Elements of size 0 never reach it (Clang accepts `struct E {} e[1ULL << 63]`).
  QualType empty = TypeTable_newRecord(&f.tt, false, NULL);
  RecordAttrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  TypeTable_completeRecord(&f.tt, empty, NULL, 0, &attrs);
  expectSize(arrayOf(&f, empty, UINT64_C(1) << 63), 0, "struct E {} [1ULL << 63]");
  expectSize(arrayOf(&f, chars(&f, 0), UINT64_MAX), 0, "char[UINT64_MAX][0]");

  // Through typedefs, aligned typedefs and qualifiers.
  QualType td = TypeTable_typedef(&f.tt, name(&f, "T"), tooLarge, 0);
  expectTooLarge(td, "a typedef of char[1ULL << 61]");
  expectTooLarge(TypeTable_typedef(&f.tt, name(&f, "A"), tooLarge, 64), "an aligned typedef");
  expectTooLarge(QualType_withQuals(td, QUAL_CONST), "const T");
  // An incomplete type and a function type are not.
  TEST_ASSERT(!QualType_isTooLarge(TypeTable_newRecord(&f.tt, true, NULL)), "an incomplete union");
  TEST_ASSERT(
      !QualType_isTooLarge(TypeTable_function(&f.tt, charT, NULL, 0, false, false)),
      "a function type");
  LimitTest_done(&f);
}

/// Structures and unions: the size, rounded up to the alignment, must stay below 2^61 bytes,
/// and a member of a too large type makes the record too large.
///
/// \param targetName The target.
static void testRecords(const char *targetName) {
  LimitTest f;
  LimitTest_init(&f, targetName);
  QualType charT = TypeTable_builtin(&f.tt, TY_CHAR);
  QualType shortT = TypeTable_builtin(&f.tt, TY_SHORT);
  QualType intT = TypeTable_builtin(&f.tt, TY_INT);
  const UniqString *a = name(&f, "a");
  const UniqString *b = name(&f, "b");

  QualType s = record2(&f, false, member(a, chars(&f, MAX_SIZE - 1), -1), member(b, charT, -1));
  expectSize(s, MAX_SIZE, "struct { char a[2^61 - 2]; char b; }");
  TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 8 * (MAX_SIZE - 1), "b at 2^61 - 2");
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), member(b, charT, -1)),
      "struct { char a[2^61 - 1]; char b; }");
  // The offsets in bits would wrap: 2^64 - 8 + 2^64 - 8.
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), member(b, chars(&f, MAX_SIZE), -1)),
      "struct { char a[2^61 - 1]; char b[2^61 - 1]; }");
  // The alignment of the next member moves it past the limit.
  expectSize(
      record2(&f, false, member(a, chars(&f, MAX_SIZE - 7), -1), member(b, intT, -1)),
      MAX_SIZE - 3,
      "struct { char a[2^61 - 8]; int b; }");
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE - 4), -1), member(b, intT, -1)),
      "struct { char a[2^61 - 5]; int b; }");
  // Rounding 2^64 - 8 bits up to a multiple of 32 would wrap to 0.
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), member(b, intT, -1)),
      "struct { char a[2^61 - 1]; int b; }");
  // The rounding of the size to the alignment reaches the limit.
  expectSize(
      record2(&f, false, member(a, intT, -1), member(b, chars(&f, MAX_SIZE - 7), -1)),
      MAX_SIZE - 3,
      "struct { int a; char b[2^61 - 8]; }");
  expectTooLarge(
      record2(&f, false, member(a, intT, -1), member(b, chars(&f, MAX_SIZE - 4), -1)),
      "struct { int a; char b[2^61 - 5]; }");
  // A member of a too large type, directly or in a record.
  QualType big =
      record2(&f, false, member(a, chars(&f, TYPE_SIZE_LIMIT), -1), member(b, charT, -1));
  expectTooLarge(big, "struct { char a[1ULL << 61]; char b; }");
  expectTooLarge(
      record2(&f, true, member(a, charT, -1), member(b, big, -1)), "union { char a; S b; }");

  // Unions: the largest member, rounded up to the alignment.
  expectSize(
      record2(&f, true, member(a, chars(&f, MAX_SIZE), -1), member(b, charT, -1)),
      MAX_SIZE,
      "union { char a[2^61 - 1]; char b; }");
  expectSize(
      record2(&f, true, member(a, chars(&f, MAX_SIZE - 1), -1), member(b, shortT, -1)),
      MAX_SIZE - 1,
      "union { char a[2^61 - 2]; short b; }");
  expectTooLarge(
      record2(&f, true, member(a, chars(&f, MAX_SIZE), -1), member(b, shortT, -1)),
      "union { char a[2^61 - 1]; short b; }");
  LimitTest_done(&f);
}

/// Bit-fields, placed by GCC's rules on Linux and Clang's on macOS: the end of the last one,
/// rounded up to the byte, must stay below 2^61 bytes.
///
/// \param targetName The target.
static void testBitFields(const char *targetName) {
  LimitTest f;
  LimitTest_init(&f, targetName);
  QualType uchar = TypeTable_builtin(&f.tt, TY_UCHAR);
  QualType intT = TypeTable_builtin(&f.tt, TY_INT);
  const UniqString *a = name(&f, "a");
  const UniqString *b = name(&f, "b");

  QualType s = record2(&f, false, member(a, chars(&f, MAX_SIZE - 1), -1), member(b, uchar, 8));
  expectSize(s, MAX_SIZE, "struct { char a[2^61 - 2]; unsigned char b:8; }");
  TEST_ASSERT(RecordType_memberBitOffset(s, 1) == 8 * (MAX_SIZE - 1), "b at bit 2^64 - 16");
  // One bit in the byte at 2^61 - 1: the offset fits, the size does not.
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), member(b, uchar, 1)),
      "struct { char a[2^61 - 1]; unsigned char b:1; }");
  // A zero-width field moves to bit 2^64.
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), member(NULL, intT, 0)),
      "struct { char a[2^61 - 1]; int :0; }");
  // A field that would straddle its unit moves to the next one, past the limit.
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE - 1), -1), member(b, intT, 31)),
      "struct { char a[2^61 - 2]; int b:31; }");
  // A packed field stays at the next free bit, and its end would wrap: 2^64 - 16 + 64.
  RecordMember packedField = member(b, TypeTable_builtin(&f.tt, TY_LLONG), 64);
  packedField.packed = true;
  expectTooLarge(
      record2(&f, false, member(a, chars(&f, MAX_SIZE - 1), -1), packedField),
      "struct { char a[2^61 - 2]; long long b:64 __attribute__((packed)); }");
  // `aligned(N)` moves a field to 2^64 (GCC: below its unit of 16 bytes, and at the unit).
  for (unsigned n = 8; n <= 16; n *= 2) {
    RecordMember alignedField = member(b, intT, 3);
    alignedField.alignedAttr = n;
    expectTooLarge(
        record2(&f, false, member(a, chars(&f, MAX_SIZE), -1), alignedField),
        "struct { char a[2^61 - 1]; int b:3 __attribute__((aligned(N))); }");
    // Under `#pragma pack` a field does not straddle; Clang still moves it to its N.
    expectTooLarge(
        record2Packed(&f, false, member(a, chars(&f, MAX_SIZE), -1), alignedField, 16),
        "#pragma pack(16) struct { char a[2^61 - 1]; int b:3 __attribute__((aligned(N))); }");
  }
  // In a union, every bit-field is at 0.
  expectSize(
      record2(&f, true, member(a, chars(&f, MAX_SIZE), -1), member(b, uchar, 1)),
      MAX_SIZE,
      "union { char a[2^61 - 1]; unsigned char b:1; }");
  LimitTest_done(&f);
}

int test_type_size_limit_main(void) {
  static const char *const kTargets[4] = {
      "x86_64-linux-gnu",
      "aarch64-linux-gnu",
      "arm64-apple-macos",
      "x86_64-apple-macos",
  };
  for (unsigned i = 0; i < 4; ++i) {
    testArrays(kTargets[i]);
    testRecords(kTargets[i]);
    testBitFields(kTargets[i]);
  }
  return 0;
}
