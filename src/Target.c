/// \file Target.c
/// The descriptions of the known targets and their predefined macros.

#include "Target.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/// x86-64 Linux (the LP64 ABI).
static const Target s_x86_64Linux = {
    .name = "x86_64-linux-gnu",
    .arch = TARGET_ARCH_X86_64,
    .os = TARGET_SYS_LINUX,
    .charSigned = true,
    .littleEndian = true,
    .shortSize = 2,
    .intSize = 4,
    .longSize = 8,
    .longLongSize = 8,
    .pointerSize = 8,
    .floatSize = 4,
    .doubleSize = 8,
    .longDoubleSize = 16,
    .floatFormat = TARGET_FLOAT_IEEE_SINGLE,
    .doubleFormat = TARGET_FLOAT_IEEE_DOUBLE,
    .longDoubleFormat = TARGET_FLOAT_X87_EXTENDED,
    .sizeType = TARGET_INT_ULONG,
    .ptrdiffType = TARGET_INT_LONG,
    .wcharType = TARGET_INT_INT,
    .wintType = TARGET_INT_UINT,
    .intmaxType = TARGET_INT_LONG,
    .uintmaxType = TARGET_INT_ULONG,
    .intptrType = TARGET_INT_LONG,
    .uintptrType = TARGET_INT_ULONG,
    .char16Type = TARGET_INT_USHORT,
    .char32Type = TARGET_INT_UINT,
    .int8Type = TARGET_INT_SCHAR,
    .int16Type = TARGET_INT_SHORT,
    .int32Type = TARGET_INT_INT,
    .int64Type = TARGET_INT_LONG,
    .intFast16Type = TARGET_INT_LONG,
    .intFast32Type = TARGET_INT_LONG,
    .longDoubleAlign = 16,
    .int128Size = 16,
    .int128Align = 16,
    .vaListKind = TARGET_VA_LIST_X86_64_SYSV,
    .maxAtomicInlineSize = 8,
    .unnamedBitFieldAffectsAlign = false,
    .defaultAttributeAligned = 16,
    .blocks = false,
};

/// AArch64 Linux, little-endian.
static const Target s_aarch64Linux = {
    .name = "aarch64-linux-gnu",
    .arch = TARGET_ARCH_AARCH64,
    .os = TARGET_SYS_LINUX,
    .charSigned = false,
    .littleEndian = true,
    .shortSize = 2,
    .intSize = 4,
    .longSize = 8,
    .longLongSize = 8,
    .pointerSize = 8,
    .floatSize = 4,
    .doubleSize = 8,
    .longDoubleSize = 16,
    .floatFormat = TARGET_FLOAT_IEEE_SINGLE,
    .doubleFormat = TARGET_FLOAT_IEEE_DOUBLE,
    .longDoubleFormat = TARGET_FLOAT_IEEE_QUAD,
    .sizeType = TARGET_INT_ULONG,
    .ptrdiffType = TARGET_INT_LONG,
    .wcharType = TARGET_INT_UINT,
    .wintType = TARGET_INT_UINT,
    .intmaxType = TARGET_INT_LONG,
    .uintmaxType = TARGET_INT_ULONG,
    .intptrType = TARGET_INT_LONG,
    .uintptrType = TARGET_INT_ULONG,
    .char16Type = TARGET_INT_USHORT,
    .char32Type = TARGET_INT_UINT,
    .int8Type = TARGET_INT_SCHAR,
    .int16Type = TARGET_INT_SHORT,
    .int32Type = TARGET_INT_INT,
    .int64Type = TARGET_INT_LONG,
    .intFast16Type = TARGET_INT_LONG,
    .intFast32Type = TARGET_INT_LONG,
    .longDoubleAlign = 16,
    .int128Size = 16,
    .int128Align = 16,
    .vaListKind = TARGET_VA_LIST_AAPCS64,
    .maxAtomicInlineSize = 16,
    .unnamedBitFieldAffectsAlign = true,
    .defaultAttributeAligned = 16,
    .blocks = false,
};

/// AArch64 macOS.
static const Target s_arm64Macos = {
    .name = "arm64-apple-macos",
    .arch = TARGET_ARCH_AARCH64,
    .os = TARGET_SYS_MACOS,
    .charSigned = true,
    .littleEndian = true,
    .shortSize = 2,
    .intSize = 4,
    .longSize = 8,
    .longLongSize = 8,
    .pointerSize = 8,
    .floatSize = 4,
    .doubleSize = 8,
    .longDoubleSize = 8,
    .floatFormat = TARGET_FLOAT_IEEE_SINGLE,
    .doubleFormat = TARGET_FLOAT_IEEE_DOUBLE,
    .longDoubleFormat = TARGET_FLOAT_IEEE_DOUBLE,
    .sizeType = TARGET_INT_ULONG,
    .ptrdiffType = TARGET_INT_LONG,
    .wcharType = TARGET_INT_INT,
    .wintType = TARGET_INT_INT,
    .intmaxType = TARGET_INT_LONG,
    .uintmaxType = TARGET_INT_ULONG,
    .intptrType = TARGET_INT_LONG,
    .uintptrType = TARGET_INT_ULONG,
    .char16Type = TARGET_INT_USHORT,
    .char32Type = TARGET_INT_UINT,
    .int8Type = TARGET_INT_SCHAR,
    .int16Type = TARGET_INT_SHORT,
    .int32Type = TARGET_INT_INT,
    .int64Type = TARGET_INT_LLONG,
    .intFast16Type = TARGET_INT_SHORT,
    .intFast32Type = TARGET_INT_INT,
    .longDoubleAlign = 8,
    .int128Size = 16,
    .int128Align = 16,
    .vaListKind = TARGET_VA_LIST_CHAR_PTR,
    .maxAtomicInlineSize = 16,
    .unnamedBitFieldAffectsAlign = false,
    .defaultAttributeAligned = 16,
    .blocks = true,
};

/// x86-64 macOS.
static const Target s_x86_64Macos = {
    .name = "x86_64-apple-macos",
    .arch = TARGET_ARCH_X86_64,
    .os = TARGET_SYS_MACOS,
    .charSigned = true,
    .littleEndian = true,
    .shortSize = 2,
    .intSize = 4,
    .longSize = 8,
    .longLongSize = 8,
    .pointerSize = 8,
    .floatSize = 4,
    .doubleSize = 8,
    .longDoubleSize = 16,
    .floatFormat = TARGET_FLOAT_IEEE_SINGLE,
    .doubleFormat = TARGET_FLOAT_IEEE_DOUBLE,
    .longDoubleFormat = TARGET_FLOAT_X87_EXTENDED,
    .sizeType = TARGET_INT_ULONG,
    .ptrdiffType = TARGET_INT_LONG,
    .wcharType = TARGET_INT_INT,
    .wintType = TARGET_INT_INT,
    .intmaxType = TARGET_INT_LONG,
    .uintmaxType = TARGET_INT_ULONG,
    .intptrType = TARGET_INT_LONG,
    .uintptrType = TARGET_INT_ULONG,
    .char16Type = TARGET_INT_USHORT,
    .char32Type = TARGET_INT_UINT,
    .int8Type = TARGET_INT_SCHAR,
    .int16Type = TARGET_INT_SHORT,
    .int32Type = TARGET_INT_INT,
    .int64Type = TARGET_INT_LLONG,
    .intFast16Type = TARGET_INT_SHORT,
    .intFast32Type = TARGET_INT_INT,
    .longDoubleAlign = 16,
    .int128Size = 16,
    .int128Align = 16,
    .vaListKind = TARGET_VA_LIST_X86_64_SYSV,
    .maxAtomicInlineSize = 16,
    .unnamedBitFieldAffectsAlign = false,
    .defaultAttributeAligned = 16,
    .blocks = true,
};

/// What the predefined macros say about an integer type, apart from its size.
typedef struct IntTypeInfo {
  /// The spelling of the type in the *_TYPE__ macros.
  const char *spelling;
  /// The suffix of an integer constant of the type; empty for the types that promote to int.
  const char *suffix;
  /// Whether the type is signed.
  bool isSigned;
  /// The unsigned type of the same rank.
  TargetIntType unsignedType;
} IntTypeInfo;

/// The integer types, indexed by TargetIntType. The suffix of a limit is fixed per type, the same
/// on every target: the types that promote to int have none. That holds while short is narrower
/// than int (otherwise unsigned short would promote to unsigned int and need "U").
static const IntTypeInfo s_intTypes[] = {
    [TARGET_INT_SCHAR] = {"signed char", "", true, TARGET_INT_UCHAR},
    [TARGET_INT_UCHAR] = {"unsigned char", "", false, TARGET_INT_UCHAR},
    [TARGET_INT_SHORT] = {"short", "", true, TARGET_INT_USHORT},
    [TARGET_INT_USHORT] = {"unsigned short", "", false, TARGET_INT_USHORT},
    [TARGET_INT_INT] = {"int", "", true, TARGET_INT_UINT},
    [TARGET_INT_UINT] = {"unsigned int", "U", false, TARGET_INT_UINT},
    [TARGET_INT_LONG] = {"long int", "L", true, TARGET_INT_ULONG},
    [TARGET_INT_ULONG] = {"long unsigned int", "UL", false, TARGET_INT_ULONG},
    [TARGET_INT_LLONG] = {"long long int", "LL", true, TARGET_INT_ULLONG},
    [TARGET_INT_ULLONG] = {"long long unsigned int", "ULL", false, TARGET_INT_ULLONG},
};

/// The characteristics of a floating-point format, as the <float.h> macros give them.
typedef struct FloatFormatInfo {
  /// The number of base-2 digits of the significand (*_MANT_DIG__).
  int mantDig;
  /// The number of decimal digits that survive a round trip through the format (*_DIG__).
  int dig;
  /// The number of decimal digits needed to round-trip a value of the format (*_DECIMAL_DIG__).
  int decimalDig;
  /// The minimum binary exponent of a normalized value (*_MIN_EXP__).
  int minExp;
  /// The maximum binary exponent (*_MAX_EXP__).
  int maxExp;
  /// The minimum decimal exponent of a normalized value (*_MIN_10_EXP__).
  int min10Exp;
  /// The maximum decimal exponent (*_MAX_10_EXP__).
  int max10Exp;
  /// The smallest normalized value, without a suffix (*_MIN__).
  const char *min;
  /// The largest finite value, without a suffix (*_MAX__).
  const char *max;
  /// The difference between 1 and the next value, without a suffix (*_EPSILON__).
  const char *epsilon;
  /// The smallest subnormal value, without a suffix (*_DENORM_MIN__).
  const char *denormMin;
} FloatFormatInfo;

// clang-format off
/// The floating-point formats, indexed by TargetFloatFormat.
static const FloatFormatInfo s_floatFormats[] = {
    [TARGET_FLOAT_IEEE_SINGLE] = {
        24, 6, 9, -125, 128, -37, 38,
        "1.17549435e-38", "3.40282347e+38", "1.19209290e-7", "1.40129846e-45"},
    [TARGET_FLOAT_IEEE_DOUBLE] = {
        53, 15, 17, -1021, 1024, -307, 308,
        "2.2250738585072014e-308", "1.7976931348623157e+308", "2.2204460492503131e-16",
        "4.9406564584124654e-324"},
    [TARGET_FLOAT_X87_EXTENDED] = {
        64, 18, 21, -16381, 16384, -4931, 4932,
        "3.36210314311209350626e-4932", "1.18973149535723176502e+4932",
        "1.08420217248550443401e-19", "3.64519953188247460253e-4951"},
    [TARGET_FLOAT_IEEE_QUAD] = {
        113, 33, 36, -16381, 16384, -4931, 4932,
        "3.36210314311209350626267781732175260e-4932",
        "1.18973149535723176508575932662800702e+4932",
        "1.92592994438723585305597794258492732e-34",
        "6.47517511943802511092443895822764655e-4966"},
    // Clang's __FLT16_* values; subc defines no such macros.
    [TARGET_FLOAT_IEEE_HALF] = {
        11, 3, 5, -13, 16, -4, 4,
        "6.103515625e-5", "6.5504e+4", "9.765625e-4", "5.9604644775390625e-8"},
};
// clang-format on

/// Parse one number of a version: one or more decimal digits with a value that fits an
/// unsigned. The digits are tested one by one, so that no locale is involved.
///
/// \param text The text; on success, the digits are dropped from its front.
/// \param value Receives the value on success.
/// \return false if \p text does not start with such a number.
static bool parseVersionNumber(StringRef *text, unsigned *value) {
  uint64_t v = 0;
  size_t i = 0;
  for (; i < text->length && text->data[i] >= '0' && text->data[i] <= '9'; ++i) {
    v = v * 10 + (unsigned)(text->data[i] - '0');
    if (v > UINT_MAX)
      return false;
  }
  if (i == 0)
    return false;
  *text = StringRef_dropFront(*text, i);
  *value = (unsigned)v;
  return true;
}

bool TargetVersion_parse(StringRef text, TargetVersion *version) {
  unsigned parts[3] = {0, 0, 0};
  for (unsigned n = 0;; ++n) {
    if (n == 3 || !parseVersionNumber(&text, &parts[n]))
      return false;
    if (StringRef_isEmpty(text))
      break;
    if (text.data[0] != '.')
      return false;
    text = StringRef_dropFront(text, 1);
  }
  if (parts[0] < 10 || parts[1] > 99 || parts[2] > 99)
    return false;
  version->major = parts[0];
  version->minor = parts[1];
  version->patch = parts[2];
  return true;
}

/// Look up the architecture of a target name.
///
/// \param arch The architecture part of the name.
/// \param result Receives the architecture if the function returns true.
/// \return true if \p arch is x86_64 or amd64 (x86-64), or aarch64 or arm64 (AArch64).
static bool findArch(StringRef arch, TargetArch *result) {
  if (StringRef_equals(arch, StringRef_fromCString("x86_64")) ||
      StringRef_equals(arch, StringRef_fromCString("amd64"))) {
    *result = TARGET_ARCH_X86_64;
    return true;
  }
  if (StringRef_equals(arch, StringRef_fromCString("aarch64")) ||
      StringRef_equals(arch, StringRef_fromCString("arm64"))) {
    *result = TARGET_ARCH_AARCH64;
    return true;
  }
  return false;
}

/// Look up a Linux target: ARCH-linux-gnu or ARCH-VENDOR-linux-gnu.
///
/// \param name The name, without a NUL character.
/// \return the target, or NULL if \p name is not such a name.
static const Target *findLinux(StringRef name) {
  static const char osSuffix[] = "-linux-gnu";
  if (!StringRef_endsWithCString(name, osSuffix))
    return NULL;
  StringRef prefix = StringRef_dropBack(name, sizeof(osSuffix) - 1);

  // ARCH or ARCH-VENDOR, with a non-empty VENDOR without '-'.
  StringRef arch, vendor;
  if (StringRef_split(prefix, '-', &arch, &vendor)) {
    if (StringRef_isEmpty(vendor) || StringRef_contains(vendor, '-'))
      return NULL;
  }

  TargetArch a;
  if (!findArch(arch, &a))
    return NULL;
  return a == TARGET_ARCH_X86_64 ? &s_x86_64Linux : &s_aarch64Linux;
}

/// Look up a macOS target: ARCH-apple-macos, ARCH-apple-macosx, each optionally followed by a
/// version, or ARCH-apple-darwin.
///
/// \param name The name, without a NUL character.
/// \param version Receives the version written in the name, if it has one.
/// \param hasVersion Receives whether the name has a version, if the function finds a target.
/// \return the target, or NULL if \p name is not such a name.
static const Target *findMacos(StringRef name, TargetVersion *version, bool *hasVersion) {
  static const char vendor[] = "apple-";
  StringRef arch, rest;
  if (!StringRef_split(name, '-', &arch, &rest))
    return NULL;
  TargetArch a;
  if (!findArch(arch, &a) || !StringRef_startsWithCString(rest, vendor))
    return NULL;
  StringRef os = StringRef_dropFront(rest, sizeof(vendor) - 1);

  StringRef versionText;
  if (StringRef_equals(os, StringRef_fromCString("darwin")))
    versionText = StringRef_empty();
  else if (StringRef_startsWithCString(os, "macosx"))
    versionText = StringRef_dropFront(os, 6);
  else if (StringRef_startsWithCString(os, "macos"))
    versionText = StringRef_dropFront(os, 5);
  else
    return NULL;

  bool has = !StringRef_isEmpty(versionText);
  if (has && !TargetVersion_parse(versionText, version))
    return NULL;
  *hasVersion = has;
  return a == TARGET_ARCH_X86_64 ? &s_x86_64Macos : &s_arm64Macos;
}

const Target *Target_findWithVersion(StringRef name, TargetVersion *version, bool *hasVersion) {
  if (StringRef_contains(name, '\0'))
    return NULL;
  const Target *t = findLinux(name);
  if (t) {
    *hasVersion = false;
    return t;
  }
  return findMacos(name, version, hasVersion);
}

const Target *Target_find(StringRef name) {
  TargetVersion version = {.major = 0, .minor = 0, .patch = 0};
  bool hasVersion = false;
  return Target_findWithVersion(name, &version, &hasVersion);
}

const Target *Target_getHost(void) {
#if defined(__x86_64__) && defined(__linux__) && defined(__LP64__) && !defined(__ANDROID__)
  return &s_x86_64Linux;
#elif defined(__aarch64__) && defined(__linux__) && defined(__LP64__) && !defined(__ANDROID__) && \
    defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) &&                                \
    __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
  return &s_aarch64Linux;
#elif defined(__APPLE__) && defined(__LP64__) && \
    defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && defined(__aarch64__)
  return &s_arm64Macos;
#elif defined(__APPLE__) && defined(__LP64__) && \
    defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && defined(__x86_64__)
  return &s_x86_64Macos;
#else
  return NULL;
#endif
}

unsigned Target_getIntSize(const Target *target, TargetIntType type) {
  switch (type) {
  case TARGET_INT_SCHAR:
  case TARGET_INT_UCHAR:
    return 1;
  case TARGET_INT_SHORT:
  case TARGET_INT_USHORT:
    return target->shortSize;
  case TARGET_INT_INT:
  case TARGET_INT_UINT:
    return target->intSize;
  case TARGET_INT_LONG:
  case TARGET_INT_ULONG:
    return target->longSize;
  case TARGET_INT_LLONG:
  case TARGET_INT_ULLONG:
    return target->longLongSize;
  }
  assert(false && "invalid TargetIntType");
  abort();
}

bool Target_isIntTypeSigned(TargetIntType type) {
  assert((size_t)type < sizeof(s_intTypes) / sizeof(s_intTypes[0]) && "invalid TargetIntType");
  return s_intTypes[type].isSigned;
}

/// Append "#define NAME VALUE\n" to \p out, with an unsigned value.
///
/// \param out The buffer.
/// \param name The name of the macro.
/// \param value The value.
static void defineUnsigned(StringBuffer *out, const char *name, unsigned value) {
  StringBuffer_appendSprintf(out, "#define %s %u\n", name, value);
}

/// Append "#define NAME TEXT\n" to \p out.
///
/// \param out The buffer.
/// \param name The name of the macro.
/// \param text The replacement text.
static void defineText(StringBuffer *out, const char *name, const char *text) {
  StringBuffer_appendSprintf(out, "#define %s %s\n", name, text);
}

/// Append the definition of a macro that spells an integer type of \p target.
///
/// \param out The buffer.
/// \param name The name of the macro.
/// \param type The type.
static void defineType(StringBuffer *out, const char *name, TargetIntType type) {
  defineText(out, name, s_intTypes[type].spelling);
}

/// \param target The target.
/// \param type The integer type.
/// \return the largest value of \p type on \p target.
static uint64_t intMax(const Target *target, TargetIntType type) {
  unsigned bits = Target_getIntSize(target, type) * 8;
  assert(bits >= 8 && bits <= 64 && "unsupported integer size");
  if (Target_isIntTypeSigned(type))
    return ((uint64_t)1 << (bits - 1)) - 1;
  return bits == 64 ? UINT64_MAX : ((uint64_t)1 << bits) - 1;
}

/// Append the definition of a macro whose value is the largest value of \p type, as an integer
/// constant of that type (after promotion).
///
/// \param out The buffer.
/// \param target The target.
/// \param name The name of the macro.
/// \param type The type.
static void
defineMax(StringBuffer *out, const Target *target, const char *name, TargetIntType type) {
  StringBuffer_appendSprintf(
      out,
      "#define %s %llu%s\n",
      name,
      (unsigned long long)intMax(target, type),
      s_intTypes[type].suffix);
}

/// Append the definitions of the macros of an exact-width integer type and of its unsigned
/// counterpart: __INTn_TYPE__, __INTn_MAX__, __UINTn_TYPE__ and __UINTn_MAX__.
///
/// \param out The buffer.
/// \param target The target.
/// \param bits The width n.
/// \param type The signed type of that width.
static void
defineExactWidth(StringBuffer *out, const Target *target, unsigned bits, TargetIntType type) {
  assert(Target_getIntSize(target, type) * 8 == bits && "the type has the wrong width");
  TargetIntType utype = s_intTypes[type].unsignedType;
  char name[24];
  snprintf(name, sizeof(name), "__INT%u_TYPE__", bits);
  defineType(out, name, type);
  snprintf(name, sizeof(name), "__INT%u_MAX__", bits);
  defineMax(out, target, name, type);
  snprintf(name, sizeof(name), "__UINT%u_TYPE__", bits);
  defineType(out, name, utype);
  snprintf(name, sizeof(name), "__UINT%u_MAX__", bits);
  defineMax(out, target, name, utype);
}

/// Append the definitions of the macros of a least or a fast integer type and of its unsigned
/// counterpart: __INT_NAME_TYPE__ and __UINT_NAME_TYPE__.
///
/// \param out The buffer.
/// \param name The name: "LEASTn" or "FASTn", with the width n.
/// \param type The signed type.
static void defineLeastOrFast(StringBuffer *out, const char *name, TargetIntType type) {
  char macro[24];
  snprintf(macro, sizeof(macro), "__INT_%s_TYPE__", name);
  defineType(out, macro, type);
  snprintf(macro, sizeof(macro), "__UINT_%s_TYPE__", name);
  defineType(out, macro, s_intTypes[type].unsignedType);
}

/// Append the definitions of the macros about atomic operations that <stdatomic.h> uses: the
/// memory orders, as the atomic builtins number them, and for each scalar type the header has a
/// macro for, that its operations are always lock-free, true on all the targets.
///
/// \param out The buffer.
static void defineAtomics(StringBuffer *out) {
  static const char *const orders[] = {
      "RELAXED", "CONSUME", "ACQUIRE", "RELEASE", "ACQ_REL", "SEQ_CST"};
  static const char *const types[] = {
      "BOOL",
      "CHAR",
      "CHAR16_T",
      "CHAR32_T",
      "WCHAR_T",
      "SHORT",
      "INT",
      "LONG",
      "LLONG",
      "POINTER",
  };
  for (unsigned i = 0; i != sizeof(orders) / sizeof(orders[0]); ++i)
    StringBuffer_appendSprintf(out, "#define __ATOMIC_%s %u\n", orders[i], i);
  for (size_t i = 0; i != sizeof(types) / sizeof(types[0]); ++i)
    StringBuffer_appendSprintf(out, "#define __GCC_ATOMIC_%s_LOCK_FREE 2\n", types[i]);
}

/// Append the definitions of the <float.h> macros of one floating type, __P_MANT_DIG__ and so
/// on, where P is \p prefix.
///
/// \param out The buffer.
/// \param prefix The prefix: "FLT", "DBL" or "LDBL".
/// \param suffix The suffix of a floating constant of the type: "F", "" or "L".
/// \param format The format of the type.
static void
defineFloat(StringBuffer *out, const char *prefix, const char *suffix, TargetFloatFormat format) {
  assert((unsigned)format < sizeof(s_floatFormats) / sizeof(s_floatFormats[0]) && "a format");
  const FloatFormatInfo *f = &s_floatFormats[format];
  StringBuffer_appendSprintf(out, "#define __%s_MANT_DIG__ %d\n", prefix, f->mantDig);
  StringBuffer_appendSprintf(out, "#define __%s_DIG__ %d\n", prefix, f->dig);
  StringBuffer_appendSprintf(out, "#define __%s_DECIMAL_DIG__ %d\n", prefix, f->decimalDig);
  StringBuffer_appendSprintf(out, "#define __%s_MIN_EXP__ (%d)\n", prefix, f->minExp);
  StringBuffer_appendSprintf(out, "#define __%s_MAX_EXP__ %d\n", prefix, f->maxExp);
  StringBuffer_appendSprintf(out, "#define __%s_MIN_10_EXP__ (%d)\n", prefix, f->min10Exp);
  StringBuffer_appendSprintf(out, "#define __%s_MAX_10_EXP__ %d\n", prefix, f->max10Exp);
  StringBuffer_appendSprintf(out, "#define __%s_MIN__ %s%s\n", prefix, f->min, suffix);
  StringBuffer_appendSprintf(out, "#define __%s_MAX__ %s%s\n", prefix, f->max, suffix);
  StringBuffer_appendSprintf(out, "#define __%s_EPSILON__ %s%s\n", prefix, f->epsilon, suffix);
  StringBuffer_appendSprintf(out, "#define __%s_DENORM_MIN__ %s%s\n", prefix, f->denormMin, suffix);
  StringBuffer_appendSprintf(out, "#define __%s_HAS_DENORM__ 1\n", prefix);
}

/// \param version A version of macOS.
/// \return the value of the macros of the deployment target \p version:
///   MAJOR * 10000 + MINOR * 100 + PATCH, or for 10.0 to 10.9 the four digits
///   1000 + MINOR * 10 + min(PATCH, 9), as in Clang.
static uint64_t macosVersionValue(const TargetVersion *version) {
  if (version->major == 10 && version->minor <= 9)
    return 1000 + version->minor * 10 + (version->patch < 9 ? version->patch : 9);
  return (uint64_t)version->major * 10000 + (uint64_t)version->minor * 100 + version->patch;
}

void Target_writePredefines(const Target *target, StringBuffer *out) {
  Target_writePredefinesFor(target, NULL, out);
}

void Target_writePredefinesFor(
    const Target *target,
    const TargetVersion *deploymentTarget,
    StringBuffer *out) {
  defineText(out, "__subc__", "1");
  if (!target)
    return;

  switch (target->os) {
  case TARGET_SYS_LINUX:
    defineText(out, "__linux__", "1");
    defineText(out, "__linux", "1");
    defineText(out, "__gnu_linux__", "1");
    defineText(out, "__unix__", "1");
    defineText(out, "__unix", "1");
    defineText(out, "__ELF__", "1");
    break;
  case TARGET_SYS_MACOS: {
    defineText(out, "__APPLE__", "1");
    defineText(out, "__MACH__", "1");
    // macOS has no <threads.h>.
    defineText(out, "__STDC_NO_THREADS__", "1");
    if (target->littleEndian)
      defineText(out, "__LITTLE_ENDIAN__", "1");
    TargetVersion defaultVersion = TARGET_MACOS_DEFAULT_VERSION;
    unsigned long long value =
        macosVersionValue(deploymentTarget ? deploymentTarget : &defaultVersion);
    StringBuffer_appendSprintf(
        out, "#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ %llu\n", value);
    StringBuffer_appendSprintf(
        out, "#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ %llu\n", value);
    // The compiler subc stands for, as Apple's compilers do: GCC 4.2.1.
    defineText(out, "__GNUC__", "4");
    defineText(out, "__GNUC_MINOR__", "2");
    defineText(out, "__GNUC_PATCHLEVEL__", "1");
    defineText(out, "__GNUC_STDC_INLINE__", "1");
    defineText(out, "__APPLE_CC__", "6000");
    break;
  }
  }

  switch (target->arch) {
  case TARGET_ARCH_X86_64:
    defineText(out, "__x86_64__", "1");
    defineText(out, "__x86_64", "1");
    defineText(out, "__amd64__", "1");
    defineText(out, "__amd64", "1");
    break;
  case TARGET_ARCH_AARCH64:
    defineText(out, "__aarch64__", "1");
    if (target->littleEndian)
      defineText(out, "__AARCH64EL__", "1");
    if (target->os == TARGET_SYS_MACOS) {
      defineText(out, "__arm64__", "1");
      defineText(out, "__arm64", "1");
    }
    break;
  }

  // The data model.
  if (target->intSize == 4 && target->longSize == 8 && target->pointerSize == 8) {
    defineText(out, "__LP64__", "1");
    defineText(out, "_LP64", "1");
  }
  defineText(out, "__CHAR_BIT__", "8");
  if (!target->charSigned)
    defineText(out, "__CHAR_UNSIGNED__", "1");

  // The byte order.
  defineText(out, "__ORDER_LITTLE_ENDIAN__", "1234");
  defineText(out, "__ORDER_BIG_ENDIAN__", "4321");
  defineText(out, "__ORDER_PDP_ENDIAN__", "3412");
  defineText(
      out,
      "__BYTE_ORDER__",
      target->littleEndian ? "__ORDER_LITTLE_ENDIAN__" : "__ORDER_BIG_ENDIAN__");

  // The sizes.
  defineUnsigned(out, "__SIZEOF_SHORT__", target->shortSize);
  defineUnsigned(out, "__SIZEOF_INT__", target->intSize);
  defineUnsigned(out, "__SIZEOF_LONG__", target->longSize);
  defineUnsigned(out, "__SIZEOF_LONG_LONG__", target->longLongSize);
  defineUnsigned(out, "__SIZEOF_POINTER__", target->pointerSize);
  defineUnsigned(out, "__SIZEOF_FLOAT__", target->floatSize);
  defineUnsigned(out, "__SIZEOF_DOUBLE__", target->doubleSize);
  defineUnsigned(out, "__SIZEOF_LONG_DOUBLE__", target->longDoubleSize);
  defineUnsigned(out, "__SIZEOF_SIZE_T__", Target_getIntSize(target, target->sizeType));
  defineUnsigned(out, "__SIZEOF_PTRDIFF_T__", Target_getIntSize(target, target->ptrdiffType));
  defineUnsigned(out, "__SIZEOF_WCHAR_T__", Target_getIntSize(target, target->wcharType));
  defineUnsigned(out, "__SIZEOF_WINT_T__", Target_getIntSize(target, target->wintType));

  // The types.
  defineType(out, "__SIZE_TYPE__", target->sizeType);
  defineType(out, "__PTRDIFF_TYPE__", target->ptrdiffType);
  defineType(out, "__WCHAR_TYPE__", target->wcharType);
  defineType(out, "__WINT_TYPE__", target->wintType);
  defineType(out, "__INTMAX_TYPE__", target->intmaxType);
  defineType(out, "__UINTMAX_TYPE__", target->uintmaxType);
  defineType(out, "__INTPTR_TYPE__", target->intptrType);
  defineType(out, "__UINTPTR_TYPE__", target->uintptrType);
  defineType(out, "__CHAR16_TYPE__", target->char16Type);
  defineType(out, "__CHAR32_TYPE__", target->char32Type);

  // The limits.
  defineMax(out, target, "__SCHAR_MAX__", TARGET_INT_SCHAR);
  defineMax(out, target, "__SHRT_MAX__", TARGET_INT_SHORT);
  defineMax(out, target, "__INT_MAX__", TARGET_INT_INT);
  defineMax(out, target, "__LONG_MAX__", TARGET_INT_LONG);
  defineMax(out, target, "__LONG_LONG_MAX__", TARGET_INT_LLONG);
  defineMax(out, target, "__WCHAR_MAX__", target->wcharType);
  if (Target_isIntTypeSigned(target->wcharType))
    defineText(out, "__WCHAR_MIN__", "(-__WCHAR_MAX__ - 1)");
  else
    StringBuffer_appendSprintf(
        out, "#define __WCHAR_MIN__ 0%s\n", s_intTypes[target->wcharType].suffix);
  defineMax(out, target, "__SIZE_MAX__", target->sizeType);
  defineMax(out, target, "__PTRDIFF_MAX__", target->ptrdiffType);
  defineMax(out, target, "__INTMAX_MAX__", target->intmaxType);
  defineMax(out, target, "__UINTMAX_MAX__", target->uintmaxType);
  defineMax(out, target, "__INTPTR_MAX__", target->intptrType);
  defineMax(out, target, "__UINTPTR_MAX__", target->uintptrType);
  defineExactWidth(out, target, 8, target->int8Type);
  defineExactWidth(out, target, 16, target->int16Type);
  defineExactWidth(out, target, 32, target->int32Type);
  defineExactWidth(out, target, 64, target->int64Type);
  defineLeastOrFast(out, "LEAST8", target->int8Type);
  defineLeastOrFast(out, "LEAST16", target->int16Type);
  defineLeastOrFast(out, "LEAST32", target->int32Type);
  defineLeastOrFast(out, "LEAST64", target->int64Type);
  defineLeastOrFast(out, "FAST8", target->int8Type);
  defineLeastOrFast(out, "FAST16", target->intFast16Type);
  defineLeastOrFast(out, "FAST32", target->intFast32Type);
  defineLeastOrFast(out, "FAST64", target->int64Type);

  defineAtomics(out);

  // Floating point.
  defineText(out, "__FLT_RADIX__", "2");
  defineText(out, "__FLT_EVAL_METHOD__", "0");
  defineText(out, "__DECIMAL_DIG__", "__LDBL_DECIMAL_DIG__");
  defineFloat(out, "FLT", "F", target->floatFormat);
  defineFloat(out, "DBL", "", target->doubleFormat);
  defineFloat(out, "LDBL", "L", target->longDoubleFormat);
}
