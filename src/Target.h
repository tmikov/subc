#ifndef TARGET_H
#define TARGET_H

/// \file Target.h
/// The description of a target machine: what the preprocessor, and later the compiler proper,
/// must know about the machine the code is for, and the macros it predefines.
///
/// The descriptions are constant data that live as long as the program; the functions have no
/// state.

#include "StringBuffer.h"
#include "StringRef.h"

#include <stdbool.h>

/// The architecture of a target.
typedef enum TargetArch {
  /// x86-64 (also called amd64).
  TARGET_ARCH_X86_64,
  /// AArch64 (also called arm64).
  TARGET_ARCH_AARCH64,
} TargetArch;

/// The operating system of a target. The enumerators are not named TARGET_OS_*: Apple's
/// compilers predefine macros with such names (TARGET_OS_LINUX, TARGET_OS_MAC and more).
typedef enum TargetOS {
  /// Linux with the GNU C library.
  TARGET_SYS_LINUX,
} TargetOS;

/// An integer type of C, as a target assigns it to a typedef such as size_t.
typedef enum TargetIntType {
  /// signed char.
  TARGET_INT_SCHAR,
  /// unsigned char.
  TARGET_INT_UCHAR,
  /// short.
  TARGET_INT_SHORT,
  /// unsigned short.
  TARGET_INT_USHORT,
  /// int.
  TARGET_INT_INT,
  /// unsigned int.
  TARGET_INT_UINT,
  /// long.
  TARGET_INT_LONG,
  /// unsigned long.
  TARGET_INT_ULONG,
  /// long long.
  TARGET_INT_LLONG,
  /// unsigned long long.
  TARGET_INT_ULLONG,
} TargetIntType;

/// The format of a floating type.
typedef enum TargetFloatFormat {
  /// IEEE 754 binary32.
  TARGET_FLOAT_IEEE_SINGLE,
  /// IEEE 754 binary64.
  TARGET_FLOAT_IEEE_DOUBLE,
  /// The 80-bit extended format of the x87, with a 64-bit significand.
  TARGET_FLOAT_X87_EXTENDED,
  /// IEEE 754 binary128.
  TARGET_FLOAT_IEEE_QUAD,
} TargetFloatFormat;

/// The description of a target machine.
typedef struct Target {
  /// The canonical name: "x86_64-linux-gnu" or "aarch64-linux-gnu".
  const char *name;
  /// The architecture.
  TargetArch arch;
  /// The operating system.
  TargetOS os;
  /// Whether plain char is signed.
  bool charSigned;
  /// Whether the byte order is little-endian (otherwise big-endian).
  bool littleEndian;
  /// The size of short in bytes.
  unsigned char shortSize;
  /// The size of int in bytes.
  unsigned char intSize;
  /// The size of long in bytes.
  unsigned char longSize;
  /// The size of long long in bytes.
  unsigned char longLongSize;
  /// The size of a pointer in bytes.
  unsigned char pointerSize;
  /// The size of float in bytes.
  unsigned char floatSize;
  /// The size of double in bytes.
  unsigned char doubleSize;
  /// The size of long double in bytes, including any padding.
  unsigned char longDoubleSize;
  /// The format of float.
  TargetFloatFormat floatFormat;
  /// The format of double.
  TargetFloatFormat doubleFormat;
  /// The format of long double.
  TargetFloatFormat longDoubleFormat;
  /// The type of size_t.
  TargetIntType sizeType;
  /// The type of ptrdiff_t.
  TargetIntType ptrdiffType;
  /// The type of wchar_t.
  TargetIntType wcharType;
  /// The type of wint_t.
  TargetIntType wintType;
  /// The type of intmax_t.
  TargetIntType intmaxType;
  /// The type of uintmax_t.
  TargetIntType uintmaxType;
  /// The type of intptr_t.
  TargetIntType intptrType;
  /// The type of uintptr_t.
  TargetIntType uintptrType;
  /// The type of char16_t.
  TargetIntType char16Type;
  /// The type of char32_t.
  TargetIntType char32Type;
  /// The type of int8_t; uint8_t is its unsigned counterpart.
  TargetIntType int8Type;
  /// The type of int16_t; uint16_t is its unsigned counterpart.
  TargetIntType int16Type;
  /// The type of int32_t; uint32_t is its unsigned counterpart.
  TargetIntType int32Type;
  /// The type of int64_t; uint64_t is its unsigned counterpart.
  TargetIntType int64Type;
} Target;

/// Look up a target by name: ARCH-linux-gnu or ARCH-VENDOR-linux-gnu, where ARCH is x86_64 or
/// amd64 (x86-64), or aarch64 or arm64 (AArch64), and VENDOR is any non-empty run of characters
/// without '-' (pc, unknown). A name that contains a NUL character is not known.
///
/// \param name The name.
/// \return the target with that name, or NULL if the name is not known.
const Target *Target_find(StringRef name);

/// \return the target for the machine this program was compiled for, or NULL if it is not one
///   of the known ones (Android is not one: its x86-64 long double is binary128). It is decided
///   at compile time, from the macros of the compiler that builds subc. Those do not tell the C
///   libraries of Linux apart, so a Linux host with another C library than glibc (musl) gets the
///   -linux-gnu description.
const Target *Target_getHost(void);

/// Append the predefined macros of \p target as #define lines (one per line, each ending in a
/// new-line) to \p out. With a NULL target only the macro that names subc is written.
///
/// The values are spelled as Clang 18 spells them (`2147483647`, `long unsigned int`,
/// `1.7976931348623157e+308`). __WCHAR_MIN__ and __FLT_EVAL_METHOD__, which Clang does not
/// define as ordinary macros, have GCC's values. __GNUC__ and its family, __SIZEOF_INT128__, and
/// the names `linux` and `unix` (which are not reserved) are deliberately not defined.
///
/// \param target The target, or NULL.
/// \param out Receives the lines (initialized, must not be NULL).
void Target_writePredefines(const Target *target, StringBuffer *out);

/// \param target The target (must not be NULL).
/// \param type The integer type.
/// \return the size in bytes of an integer type on \p target.
unsigned Target_getIntSize(const Target *target, TargetIntType type);

/// \param type An integer type.
/// \return true if \p type is a signed type.
bool Target_isIntTypeSigned(TargetIntType type);

#endif // TARGET_H
