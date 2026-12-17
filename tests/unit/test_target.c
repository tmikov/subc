/// \file test_target.c
/// Tests for the Target module: the lookup of a target by name, the host target, the sizes of
/// the integer types and the predefined macros.

#include "CompilerSupport.h"
#include "PPFixture.h"
#include "Target.h"
#include "test_common.h"
#include "xmalloc.h"

#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

// clang-format off
/// The predefined macros of x86_64-linux-gnu, sorted.
static const char *const s_x86_64Lines[] = {
    "#define _LP64 1",
    "#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__",
    "#define __CHAR16_TYPE__ unsigned short",
    "#define __CHAR32_TYPE__ unsigned int",
    "#define __CHAR_BIT__ 8",
    "#define __DBL_DECIMAL_DIG__ 17",
    "#define __DBL_DENORM_MIN__ 4.9406564584124654e-324",
    "#define __DBL_DIG__ 15",
    "#define __DBL_EPSILON__ 2.2204460492503131e-16",
    "#define __DBL_HAS_DENORM__ 1",
    "#define __DBL_MANT_DIG__ 53",
    "#define __DBL_MAX_10_EXP__ 308",
    "#define __DBL_MAX_EXP__ 1024",
    "#define __DBL_MAX__ 1.7976931348623157e+308",
    "#define __DBL_MIN_10_EXP__ (-307)",
    "#define __DBL_MIN_EXP__ (-1021)",
    "#define __DBL_MIN__ 2.2250738585072014e-308",
    "#define __DECIMAL_DIG__ __LDBL_DECIMAL_DIG__",
    "#define __ELF__ 1",
    "#define __FLT_DECIMAL_DIG__ 9",
    "#define __FLT_DENORM_MIN__ 1.40129846e-45F",
    "#define __FLT_DIG__ 6",
    "#define __FLT_EPSILON__ 1.19209290e-7F",
    "#define __FLT_EVAL_METHOD__ 0",
    "#define __FLT_HAS_DENORM__ 1",
    "#define __FLT_MANT_DIG__ 24",
    "#define __FLT_MAX_10_EXP__ 38",
    "#define __FLT_MAX_EXP__ 128",
    "#define __FLT_MAX__ 3.40282347e+38F",
    "#define __FLT_MIN_10_EXP__ (-37)",
    "#define __FLT_MIN_EXP__ (-125)",
    "#define __FLT_MIN__ 1.17549435e-38F",
    "#define __FLT_RADIX__ 2",
    "#define __INT16_MAX__ 32767",
    "#define __INT16_TYPE__ short",
    "#define __INT32_MAX__ 2147483647",
    "#define __INT32_TYPE__ int",
    "#define __INT64_MAX__ 9223372036854775807L",
    "#define __INT64_TYPE__ long int",
    "#define __INT8_MAX__ 127",
    "#define __INT8_TYPE__ signed char",
    "#define __INTMAX_MAX__ 9223372036854775807L",
    "#define __INTMAX_TYPE__ long int",
    "#define __INTPTR_MAX__ 9223372036854775807L",
    "#define __INTPTR_TYPE__ long int",
    "#define __INT_MAX__ 2147483647",
    "#define __LDBL_DECIMAL_DIG__ 21",
    "#define __LDBL_DENORM_MIN__ 3.64519953188247460253e-4951L",
    "#define __LDBL_DIG__ 18",
    "#define __LDBL_EPSILON__ 1.08420217248550443401e-19L",
    "#define __LDBL_HAS_DENORM__ 1",
    "#define __LDBL_MANT_DIG__ 64",
    "#define __LDBL_MAX_10_EXP__ 4932",
    "#define __LDBL_MAX_EXP__ 16384",
    "#define __LDBL_MAX__ 1.18973149535723176502e+4932L",
    "#define __LDBL_MIN_10_EXP__ (-4931)",
    "#define __LDBL_MIN_EXP__ (-16381)",
    "#define __LDBL_MIN__ 3.36210314311209350626e-4932L",
    "#define __LONG_LONG_MAX__ 9223372036854775807LL",
    "#define __LONG_MAX__ 9223372036854775807L",
    "#define __LP64__ 1",
    "#define __ORDER_BIG_ENDIAN__ 4321",
    "#define __ORDER_LITTLE_ENDIAN__ 1234",
    "#define __ORDER_PDP_ENDIAN__ 3412",
    "#define __PTRDIFF_MAX__ 9223372036854775807L",
    "#define __PTRDIFF_TYPE__ long int",
    "#define __SCHAR_MAX__ 127",
    "#define __SHRT_MAX__ 32767",
    "#define __SIZEOF_DOUBLE__ 8",
    "#define __SIZEOF_FLOAT__ 4",
    "#define __SIZEOF_INT__ 4",
    "#define __SIZEOF_LONG_DOUBLE__ 16",
    "#define __SIZEOF_LONG_LONG__ 8",
    "#define __SIZEOF_LONG__ 8",
    "#define __SIZEOF_POINTER__ 8",
    "#define __SIZEOF_PTRDIFF_T__ 8",
    "#define __SIZEOF_SHORT__ 2",
    "#define __SIZEOF_SIZE_T__ 8",
    "#define __SIZEOF_WCHAR_T__ 4",
    "#define __SIZEOF_WINT_T__ 4",
    "#define __SIZE_MAX__ 18446744073709551615UL",
    "#define __SIZE_TYPE__ long unsigned int",
    "#define __UINT16_MAX__ 65535",
    "#define __UINT16_TYPE__ unsigned short",
    "#define __UINT32_MAX__ 4294967295U",
    "#define __UINT32_TYPE__ unsigned int",
    "#define __UINT64_MAX__ 18446744073709551615UL",
    "#define __UINT64_TYPE__ long unsigned int",
    "#define __UINT8_MAX__ 255",
    "#define __UINT8_TYPE__ unsigned char",
    "#define __UINTMAX_MAX__ 18446744073709551615UL",
    "#define __UINTMAX_TYPE__ long unsigned int",
    "#define __UINTPTR_MAX__ 18446744073709551615UL",
    "#define __UINTPTR_TYPE__ long unsigned int",
    "#define __WCHAR_MAX__ 2147483647",
    "#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)",
    "#define __WCHAR_TYPE__ int",
    "#define __WINT_TYPE__ unsigned int",
    "#define __amd64 1",
    "#define __amd64__ 1",
    "#define __gnu_linux__ 1",
    "#define __linux 1",
    "#define __linux__ 1",
    "#define __subc__ 1",
    "#define __unix 1",
    "#define __unix__ 1",
    "#define __x86_64 1",
    "#define __x86_64__ 1",
};

/// The predefined macros of aarch64-linux-gnu, sorted.
static const char *const s_aarch64Lines[] = {
    "#define _LP64 1",
    "#define __AARCH64EL__ 1",
    "#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__",
    "#define __CHAR16_TYPE__ unsigned short",
    "#define __CHAR32_TYPE__ unsigned int",
    "#define __CHAR_BIT__ 8",
    "#define __CHAR_UNSIGNED__ 1",
    "#define __DBL_DECIMAL_DIG__ 17",
    "#define __DBL_DENORM_MIN__ 4.9406564584124654e-324",
    "#define __DBL_DIG__ 15",
    "#define __DBL_EPSILON__ 2.2204460492503131e-16",
    "#define __DBL_HAS_DENORM__ 1",
    "#define __DBL_MANT_DIG__ 53",
    "#define __DBL_MAX_10_EXP__ 308",
    "#define __DBL_MAX_EXP__ 1024",
    "#define __DBL_MAX__ 1.7976931348623157e+308",
    "#define __DBL_MIN_10_EXP__ (-307)",
    "#define __DBL_MIN_EXP__ (-1021)",
    "#define __DBL_MIN__ 2.2250738585072014e-308",
    "#define __DECIMAL_DIG__ __LDBL_DECIMAL_DIG__",
    "#define __ELF__ 1",
    "#define __FLT_DECIMAL_DIG__ 9",
    "#define __FLT_DENORM_MIN__ 1.40129846e-45F",
    "#define __FLT_DIG__ 6",
    "#define __FLT_EPSILON__ 1.19209290e-7F",
    "#define __FLT_EVAL_METHOD__ 0",
    "#define __FLT_HAS_DENORM__ 1",
    "#define __FLT_MANT_DIG__ 24",
    "#define __FLT_MAX_10_EXP__ 38",
    "#define __FLT_MAX_EXP__ 128",
    "#define __FLT_MAX__ 3.40282347e+38F",
    "#define __FLT_MIN_10_EXP__ (-37)",
    "#define __FLT_MIN_EXP__ (-125)",
    "#define __FLT_MIN__ 1.17549435e-38F",
    "#define __FLT_RADIX__ 2",
    "#define __INT16_MAX__ 32767",
    "#define __INT16_TYPE__ short",
    "#define __INT32_MAX__ 2147483647",
    "#define __INT32_TYPE__ int",
    "#define __INT64_MAX__ 9223372036854775807L",
    "#define __INT64_TYPE__ long int",
    "#define __INT8_MAX__ 127",
    "#define __INT8_TYPE__ signed char",
    "#define __INTMAX_MAX__ 9223372036854775807L",
    "#define __INTMAX_TYPE__ long int",
    "#define __INTPTR_MAX__ 9223372036854775807L",
    "#define __INTPTR_TYPE__ long int",
    "#define __INT_MAX__ 2147483647",
    "#define __LDBL_DECIMAL_DIG__ 36",
    "#define __LDBL_DENORM_MIN__ 6.47517511943802511092443895822764655e-4966L",
    "#define __LDBL_DIG__ 33",
    "#define __LDBL_EPSILON__ 1.92592994438723585305597794258492732e-34L",
    "#define __LDBL_HAS_DENORM__ 1",
    "#define __LDBL_MANT_DIG__ 113",
    "#define __LDBL_MAX_10_EXP__ 4932",
    "#define __LDBL_MAX_EXP__ 16384",
    "#define __LDBL_MAX__ 1.18973149535723176508575932662800702e+4932L",
    "#define __LDBL_MIN_10_EXP__ (-4931)",
    "#define __LDBL_MIN_EXP__ (-16381)",
    "#define __LDBL_MIN__ 3.36210314311209350626267781732175260e-4932L",
    "#define __LONG_LONG_MAX__ 9223372036854775807LL",
    "#define __LONG_MAX__ 9223372036854775807L",
    "#define __LP64__ 1",
    "#define __ORDER_BIG_ENDIAN__ 4321",
    "#define __ORDER_LITTLE_ENDIAN__ 1234",
    "#define __ORDER_PDP_ENDIAN__ 3412",
    "#define __PTRDIFF_MAX__ 9223372036854775807L",
    "#define __PTRDIFF_TYPE__ long int",
    "#define __SCHAR_MAX__ 127",
    "#define __SHRT_MAX__ 32767",
    "#define __SIZEOF_DOUBLE__ 8",
    "#define __SIZEOF_FLOAT__ 4",
    "#define __SIZEOF_INT__ 4",
    "#define __SIZEOF_LONG_DOUBLE__ 16",
    "#define __SIZEOF_LONG_LONG__ 8",
    "#define __SIZEOF_LONG__ 8",
    "#define __SIZEOF_POINTER__ 8",
    "#define __SIZEOF_PTRDIFF_T__ 8",
    "#define __SIZEOF_SHORT__ 2",
    "#define __SIZEOF_SIZE_T__ 8",
    "#define __SIZEOF_WCHAR_T__ 4",
    "#define __SIZEOF_WINT_T__ 4",
    "#define __SIZE_MAX__ 18446744073709551615UL",
    "#define __SIZE_TYPE__ long unsigned int",
    "#define __UINT16_MAX__ 65535",
    "#define __UINT16_TYPE__ unsigned short",
    "#define __UINT32_MAX__ 4294967295U",
    "#define __UINT32_TYPE__ unsigned int",
    "#define __UINT64_MAX__ 18446744073709551615UL",
    "#define __UINT64_TYPE__ long unsigned int",
    "#define __UINT8_MAX__ 255",
    "#define __UINT8_TYPE__ unsigned char",
    "#define __UINTMAX_MAX__ 18446744073709551615UL",
    "#define __UINTMAX_TYPE__ long unsigned int",
    "#define __UINTPTR_MAX__ 18446744073709551615UL",
    "#define __UINTPTR_TYPE__ long unsigned int",
    "#define __WCHAR_MAX__ 4294967295U",
    "#define __WCHAR_MIN__ 0U",
    "#define __WCHAR_TYPE__ unsigned int",
    "#define __WINT_TYPE__ unsigned int",
    "#define __aarch64__ 1",
    "#define __gnu_linux__ 1",
    "#define __linux 1",
    "#define __linux__ 1",
    "#define __subc__ 1",
    "#define __unix 1",
    "#define __unix__ 1",
};
// clang-format on

/// Check that \p name, of \p len characters, is not a known target.
///
/// \param name The name.
/// \param len The number of its characters.
static void expectUnknown(const char *name, size_t len) {
  if (Target_find(StringRef_fromData(name, len)) == NULL)
    return;
  printf("FAIL: \"");
  for (size_t i = 0; i < len; ++i)
    printf(name[i] ? "%c" : "\\0", name[i]);
  printf("\" is a known target\n");
  TEST_FAIL("Target_find() should not know the name");
}

/// Check that \p name is known and gives the target named \p canonical.
///
/// \param name The NUL-terminated name.
/// \param canonical The canonical name.
static void expectKnown(const char *name, const char *canonical) {
  const Target *t = Target_find(StringRef_fromCString(name));
  if (t != NULL && strcmp(t->name, canonical) == 0)
    return;
  printf("FAIL: \"%s\" gives %s, expected %s\n", name, t ? t->name : "NULL", canonical);
  TEST_FAIL("Target_find() should know the name");
}

/// Test Target_find() with the accepted and the rejected names.
static void testFind(void) {
  static const char *const x86[] = {
      "x86_64-linux-gnu",
      "amd64-linux-gnu",
      "x86_64-pc-linux-gnu",
      "x86_64-unknown-linux-gnu",
      "amd64-pc-linux-gnu",
      "amd64-unknown-linux-gnu",
  };
  static const char *const a64[] = {
      "aarch64-linux-gnu",
      "arm64-linux-gnu",
      "aarch64-unknown-linux-gnu",
      "arm64-unknown-linux-gnu",
      "aarch64-pc-linux-gnu",
      "arm64-x-linux-gnu",
  };
  for (size_t i = 0; i < COUNT_OF(x86); ++i)
    expectKnown(x86[i], "x86_64-linux-gnu");
  for (size_t i = 0; i < COUNT_OF(a64); ++i)
    expectKnown(a64[i], "aarch64-linux-gnu");

  TEST_ASSERT(
      Target_find(StringRef_fromCString("x86_64-linux-gnu")) ==
          Target_find(StringRef_fromCString("amd64-pc-linux-gnu")),
      "every name of a target gives the same description");

  static const char *const unknown[] = {
      "x86_64-linux",
      "x86_64-linux-musl",
      "x86_64-apple-darwin",
      "riscv64-linux-gnu",
      "x86_64--linux-gnu",
      "X86_64-linux-gnu",
      "x86_64-linux-gnu-",
      "-linux-gnu",
      "",
      "x86_64-pc-unknown-linux-gnu",
      "aarch64-linux-gnu-",
      "AARCH64-linux-gnu",
      "linux-gnu",
      "x86_64-linux-GNU",
      "aarch64_be-linux-gnu",
  };
  for (size_t i = 0; i < COUNT_OF(unknown); ++i)
    expectUnknown(unknown[i], strlen(unknown[i]));
  expectUnknown("x86_64-linux-gnu\0", 17);
  expectUnknown("x86_64\0-linux-gnu", 17);
  expectUnknown("aarch64-linux-g\0u", 17);
  expectUnknown("x86_64-p\0c-linux-gnu", 20);
  expectUnknown("\0x86_64-linux-gnu", 17);
  TEST_ASSERT(Target_find(StringRef_empty()) == NULL, "the empty name is not known");
}

/// Compare two C strings through pointers to them, for qsort().
///
/// \param a Pointer to the first string.
/// \param b Pointer to the second string.
/// \return their order by strcmp().
static int compareLines(const void *a, const void *b) {
  return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/// Check that \p line has the form "#define NAME VALUE": NAME an identifier, VALUE not empty.
///
/// \param line The NUL-terminated line.
/// \return true if it does.
static bool isDefineLine(const char *line) {
  static const char prefix[] = "#define ";
  if (strncmp(line, prefix, sizeof(prefix) - 1) != 0)
    return false;
  const char *p = line + sizeof(prefix) - 1;
  const char *name = p;
  while (*p == '_' || (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
         (*p >= '0' && *p <= '9'))
    ++p;
  if (p == name || (*name >= '0' && *name <= '9') || *p != ' ')
    return false;
  return p[1] != '\0' && p[1] != ' ';
}

/// Check that the predefined macros of \p target, split into lines and sorted, are \p expected.
///
/// \param target The target, or NULL.
/// \param expected The expected lines, sorted.
/// \param count Their number.
static void checkPredefines(const Target *target, const char *const *expected, size_t count) {
  StringBuffer out;
  StringBuffer_init(&out);
  Target_writePredefines(target, &out);
  TEST_ASSERT(out.length > 0 && out.data[out.length - 1] == '\n', "the output ends in a new-line");

  TEST_ASSERT(
      memchr(out.data, '\0', out.length) == NULL, "the output has no NUL character in a line");
  char *text = xstrdup(out.data);
  size_t lineCount = 0;
  for (size_t i = 0; i < out.length; ++i)
    lineCount += out.data[i] == '\n';
  const char **lines = xmalloc(lineCount * sizeof(*lines));
  size_t n = 0;
  for (char *p = text; *p; ++n) {
    char *nl = strchr(p, '\n');
    *nl = '\0';
    lines[n] = p;
    p = nl + 1;
  }
  qsort(lines, n, sizeof(*lines), compareLines);

  bool ok = n == count;
  for (size_t i = 0; i < n; ++i) {
    if (!isDefineLine(lines[i])) {
      printf("  not a #define line: \"%s\"\n", lines[i]);
      ok = false;
    }
  }
  // Report the differences of the two sorted lists.
  size_t i = 0, j = 0;
  while (i < n || j < count) {
    int c = i == n ? 1 : j == count ? -1 : strcmp(lines[i], expected[j]);
    if (c == 0) {
      ++i;
      ++j;
      continue;
    }
    ok = false;
    if (c < 0)
      printf("  unexpected: %s\n", lines[i++]);
    else
      printf("  missing:    %s\n", expected[j++]);
  }
  if (!ok) {
    printf("FAIL: the predefined macros of %s\n", target ? target->name : "no target");
    TEST_FAIL("Target_writePredefines() should write the expected lines");
  }

  free(lines);
  free(text);
  StringBuffer_done(&out);
}

/// Test Target_writePredefines() for both targets and for no target.
static void testPredefines(void) {
  checkPredefines(
      Target_find(StringRef_fromCString("x86_64-linux-gnu")),
      s_x86_64Lines,
      COUNT_OF(s_x86_64Lines));
  checkPredefines(
      Target_find(StringRef_fromCString("aarch64-linux-gnu")),
      s_aarch64Lines,
      COUNT_OF(s_aarch64Lines));
  static const char *const none[] = {"#define __subc__ 1"};
  checkPredefines(NULL, none, COUNT_OF(none));

  StringBuffer out;
  StringBuffer_initFromCString(&out, "x\n");
  Target_writePredefines(NULL, &out);
  TEST_ASSERT(strcmp(out.data, "x\n#define __subc__ 1\n") == 0, "the lines are appended");
  StringBuffer_done(&out);
}

/// Check that the predefined macros of the target named \p name preprocess without a
/// diagnostic and satisfy a few relations in #if.
///
/// \param name The name of the target.
/// \param wcharSigned Whether wchar_t is signed on the target.
static void checkPreprocessed(const char *name, bool wcharSigned) {
  StringBuffer src;
  StringBuffer_init(&src);
  Target_writePredefines(Target_find(StringRef_fromCString(name)), &src);
  StringBuffer_append(
      &src,
      "#if __SIZEOF_LONG__ * __CHAR_BIT__ == 64\na\n#endif\n"
      "#if __INT_MAX__ == 2147483647\nb\n#endif\n"
      "#if __LONG_MAX__ == 9223372036854775807\nc\n#endif\n"
      "#if __SIZE_MAX__ == 18446744073709551615u\nd\n#endif\n"
      "#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__\ne\n#endif\n"
      "#if __WCHAR_MIN__ < 0\nneg\n#elif __WCHAR_MIN__ == 0\nzero\n#endif\n");
  checkPP(src.data, wcharSigned ? "a $ b $ c $ d $ e $ neg $" : "a $ b $ c $ d $ e $ zero $");
  StringBuffer_done(&src);
}

/// Test that the predefined macros preprocess without a diagnostic and agree with themselves.
static void testPreprocessed(void) {
  checkPreprocessed("x86_64-linux-gnu", true);
  checkPreprocessed("aarch64-linux-gnu", false);
}

/// \param format A floating-point format.
/// \return the number of base-2 digits of its significand.
static int mantDig(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return 24;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return 53;
  case TARGET_FLOAT_X87_EXTENDED:
    return 64;
  case TARGET_FLOAT_IEEE_QUAD:
    return 113;
  }
  TEST_FAIL("invalid TargetFloatFormat");
}

/// Test Target_getHost() against the facts of the compiler that built the test.
static void testHost(void) {
  const Target *host = Target_getHost();
#if defined(__ANDROID__)
  TEST_ASSERT(host == NULL, "a build for Android has no host target");
#elif defined(__linux__) && defined(__LP64__) &&                                             \
    (defined(__x86_64__) ||                                                                  \
     (defined(__aarch64__) && defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && \
      __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__))
  TEST_ASSERT(host != NULL, "a build for x86-64 or AArch64 Linux has a host target");
#endif
  if (host == NULL)
    return;
  TEST_ASSERT(Target_find(StringRef_fromCString(host->name)) == host, "the host has a name");
  TEST_ASSERT(host->longSize == sizeof(long), "the size of long");
  TEST_ASSERT(host->pointerSize == sizeof(void *), "the size of a pointer");
  TEST_ASSERT(host->longDoubleSize == sizeof(long double), "the size of long double");
  TEST_ASSERT(Target_getIntSize(host, host->wcharType) == sizeof(wchar_t), "the size of wchar_t");
  TEST_ASSERT(host->charSigned == (CHAR_MIN < 0), "the signedness of char");
  TEST_ASSERT(
      Target_isIntTypeSigned(host->wcharType) == ((wchar_t)-1 < 0), "the signedness of wchar_t");
  TEST_ASSERT(mantDig(host->longDoubleFormat) == LDBL_MANT_DIG, "the format of long double");
  volatile uint32_t word = 1;
  bool little = *(volatile unsigned char *)&word == 1;
  TEST_ASSERT(host->littleEndian == little, "the byte order");
}

/// Check Target_getIntSize() for every type of the target named \p name.
///
/// \param name The name of the target.
static void checkIntSizes(const char *name) {
  const Target *t = Target_find(StringRef_fromCString(name));
  TEST_ASSERT(t != NULL, "the target is known");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_SCHAR) == 1, "signed char");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_UCHAR) == 1, "unsigned char");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_SHORT) == 2, "short");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_USHORT) == 2, "unsigned short");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_INT) == 4, "int");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_UINT) == 4, "unsigned int");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_LONG) == 8, "long");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_ULONG) == 8, "unsigned long");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_LLONG) == 8, "long long");
  TEST_ASSERT(Target_getIntSize(t, TARGET_INT_ULLONG) == 8, "unsigned long long");
}

/// Test Target_isIntTypeSigned() for every type.
static void testIntSigned(void) {
  TEST_ASSERT(Target_isIntTypeSigned(TARGET_INT_SCHAR), "signed char");
  TEST_ASSERT(!Target_isIntTypeSigned(TARGET_INT_UCHAR), "unsigned char");
  TEST_ASSERT(Target_isIntTypeSigned(TARGET_INT_SHORT), "short");
  TEST_ASSERT(!Target_isIntTypeSigned(TARGET_INT_USHORT), "unsigned short");
  TEST_ASSERT(Target_isIntTypeSigned(TARGET_INT_INT), "int");
  TEST_ASSERT(!Target_isIntTypeSigned(TARGET_INT_UINT), "unsigned int");
  TEST_ASSERT(Target_isIntTypeSigned(TARGET_INT_LONG), "long");
  TEST_ASSERT(!Target_isIntTypeSigned(TARGET_INT_ULONG), "unsigned long");
  TEST_ASSERT(Target_isIntTypeSigned(TARGET_INT_LLONG), "long long");
  TEST_ASSERT(!Target_isIntTypeSigned(TARGET_INT_ULLONG), "unsigned long long");
}

/// Test Target_getIntSize() for both targets.
static void testIntSizes(void) {
  checkIntSizes("x86_64-linux-gnu");
  checkIntSizes("aarch64-linux-gnu");
}

int test_target_main(void) {
  testFind();
  testPredefines();
  testPreprocessed();
  testHost();
  testIntSizes();
  testIntSigned();

  TEST_PASS();
  return 0;
}
