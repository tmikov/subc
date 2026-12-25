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
  /// macOS.
  TARGET_SYS_MACOS,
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
  /// IEEE 754 binary16, the format of `_Float16` on every target.
  TARGET_FLOAT_IEEE_HALF,
} TargetFloatFormat;

/// The shape of __builtin_va_list on a target. Its layout follows from the kind.
typedef enum TargetVaListKind {
  /// The x86-64 System V ABI: an array of one struct __va_list_tag of 24 bytes, aligned to 8
  /// (unsigned int gp_offset at 0, unsigned int fp_offset at 4, void *overflow_arg_area at 8,
  /// void *reg_save_area at 16).
  TARGET_VA_LIST_X86_64_SYSV,
  /// The AAPCS64 ABI of AArch64: a struct __va_list of 32 bytes, aligned to 8 (void *__stack at
  /// 0, void *__gr_top at 8, void *__vr_top at 16, int __gr_offs at 24, int __vr_offs at 28).
  TARGET_VA_LIST_AAPCS64,
  /// char *, as on Apple's arm64.
  TARGET_VA_LIST_CHAR_PTR,
} TargetVaListKind;

/// The description of a target machine.
///
/// The alignment of every scalar type but long double equals its size on all the targets
/// (_Bool, the character types, short, int, long, long long, __int128, float, double and
/// pointers), so there is no field for those alignments, except int128Align, which goes with
/// int128Size; longDoubleAlign gives that of long double. A complex type has twice the size of
/// its real type and the same alignment.
typedef struct Target {
  /// The canonical name: "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos" or
  /// "x86_64-apple-macos".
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
  /// The type of int_fast16_t in the C library; uint_fast16_t is its unsigned counterpart. The
  /// other fast types but int_fast32_t, and all the least ones, are the exact-width types.
  TargetIntType intFast16Type;
  /// The type of int_fast32_t in the C library; uint_fast32_t is its unsigned counterpart.
  TargetIntType intFast32Type;
  /// The alignment of long double in bytes: 16 on x86_64-linux-gnu, aarch64-linux-gnu and
  /// x86_64-apple-macos, 8 on arm64-apple-macos (where long double is double).
  unsigned char longDoubleAlign;
  /// The size of __int128 and unsigned __int128 in bytes: 16 on all four targets.
  unsigned char int128Size;
  /// The alignment of __int128 and unsigned __int128 in bytes: 16 on all four targets.
  unsigned char int128Align;
  /// The shape of __builtin_va_list: TARGET_VA_LIST_X86_64_SYSV on x86_64-linux-gnu and
  /// x86_64-apple-macos, TARGET_VA_LIST_AAPCS64 on aarch64-linux-gnu, TARGET_VA_LIST_CHAR_PTR
  /// on arm64-apple-macos.
  TargetVaListKind vaListKind;
  /// The size in bytes of the widest object whose atomic operations are instructions, on any
  /// processor of the target (Clang's MaxAtomicInlineWidth): 8 on x86_64-linux-gnu, whose oldest
  /// processors have no `cmpxchg16b`, and 16 elsewhere.
  unsigned char maxAtomicInlineSize;
  /// Whether an unnamed bit-field, zero-width or not, contributes the alignment of its declared
  /// type to the alignment of its record (a zero-width one even in a packed record or under
  /// #pragma pack): true on aarch64-linux-gnu, false on the other three targets. On all four a
  /// zero-width bit-field moves the next member to a boundary of its type.
  bool unnamedBitFieldAffectsAlign;
  /// The alignment in bytes that __attribute__((aligned)) without an argument gives: 16 on all
  /// four targets (also on arm64-apple-macos, where __BIGGEST_ALIGNMENT__ is 8).
  unsigned char defaultAttributeAligned;
  /// Whether Apple's Blocks are enabled, as Clang's `-fblocks` is by default: block pointer
  /// declarators (`R (^name)(P)`) are accepted. True on arm64-apple-macos and
  /// x86_64-apple-macos, false on the Linux targets, where each `^` of a declarator is Clang's
  /// `blocks support disabled` error. subc does not define `__BLOCKS__` on any target.
  bool blocks;
} Target;

/// A version of an operating system: one to three numbers (14, 12.3, 12.3.1). A part that is
/// not written is 0.
typedef struct TargetVersion {
  /// The first number.
  unsigned major;
  /// The second number.
  unsigned minor;
  /// The third number.
  unsigned patch;
} TargetVersion;

/// The deployment target of a macOS target when nothing gives one: 11.0.0, the first version
/// of macOS that runs on both architectures.
#define TARGET_MACOS_DEFAULT_VERSION ((TargetVersion){.major = 11, .minor = 0, .patch = 0})

/// Parse a version of macOS: one to three decimal numbers separated by '.', the first at least
/// 10, the second and third at most 99, and nothing else.
///
/// \param text The text.
/// \param version Receives the version if the function returns true; a number that is not
///   written is 0.
/// \return false if \p text is not such a version; \p version is then unchanged.
bool TargetVersion_parse(StringRef text, TargetVersion *version);

/// Look up a target by name, where ARCH is x86_64 or amd64 (x86-64), or aarch64 or arm64
/// (AArch64):
/// - Linux: ARCH-linux-gnu or ARCH-VENDOR-linux-gnu, where VENDOR is any non-empty run of
///   characters without '-' (pc, unknown);
/// - macOS: ARCH-apple-macos and ARCH-apple-macosx, each optionally followed by a version that
///   TargetVersion_parse() accepts (arm64-apple-macos14.2), and ARCH-apple-darwin, without one.
///   The version is dropped (see Target_findWithVersion()).
///
/// The letters are lower case. A name that contains a NUL character is not known.
///
/// \param name The name.
/// \return the target with that name, or NULL if the name is not known.
const Target *Target_find(StringRef name);

/// Like Target_find(), and also report the version written in the name
/// (arm64-apple-macos14.2).
///
/// \param name The name.
/// \param version Receives the version if the name is known and has one; otherwise unchanged.
/// \param hasVersion Receives whether the name has a version if the name is known; otherwise
///   unchanged.
/// \return the target with that name, or NULL if the name is not known.
const Target *Target_findWithVersion(StringRef name, TargetVersion *version, bool *hasVersion);

/// \return the target for the machine this program was compiled for, or NULL if it is not one
///   of the known ones (Android is not one: its x86-64 long double is binary128). It is decided
///   at compile time, from the macros of the compiler that builds subc. Those do not tell the C
///   libraries of Linux apart, so a Linux host with another C library than glibc (musl) gets the
///   -linux-gnu description. A build for macOS is recognized by
///   __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__, which only a macOS target defines.
const Target *Target_getHost(void);

/// Append the predefined macros of \p target as #define lines (one per line, each ending in a
/// new-line) to \p out. With a NULL target only the macro that names subc is written.
///
/// The values are spelled as Clang 18 spells them (`2147483647`, `long unsigned int`,
/// `1.7976931348623157e+308`). __WCHAR_MIN__ and __FLT_EVAL_METHOD__, which Clang does not
/// define as ordinary macros, have GCC's values. __SIZEOF_INT128__ and the names `linux` and
/// `unix` (which are not reserved) are deliberately not defined; so are __GNUC__ and its family
/// on Linux. __INT_FAST16_TYPE__ and __INT_FAST32_TYPE__ are the types of the target's C library:
/// on Linux GCC's, not Clang's. Of the macros about atomic operations only those that subc's
/// <stdatomic.h> uses are defined. On macOS subc stands for GCC 4.2.1, as Apple's compilers do
/// (__GNUC__ 4 and __APPLE_CC__), and the deployment target is TARGET_MACOS_DEFAULT_VERSION; no
/// name of Clang is defined. A macOS target also defines __STDC_NO_THREADS__, which the
/// preprocessor accepts only in a system header: the text must be run as one.
///
/// \param target The target, or NULL.
/// \param out Receives the lines (initialized, must not be NULL).
void Target_writePredefines(const Target *target, StringBuffer *out);

/// Like Target_writePredefines(), with the deployment target of a macOS target: the oldest
/// version of the system the code is for.
///
/// \param target The target, or NULL.
/// \param deploymentTarget The deployment target of a macOS target, or NULL for
///   TARGET_MACOS_DEFAULT_VERSION. Ignored for a target that is not macOS.
/// \param out Receives the lines (initialized, must not be NULL).
void Target_writePredefinesFor(
    const Target *target,
    const TargetVersion *deploymentTarget,
    StringBuffer *out);

/// \param target The target (must not be NULL).
/// \param type The integer type.
/// \return the size in bytes of an integer type on \p target.
unsigned Target_getIntSize(const Target *target, TargetIntType type);

/// \param type An integer type.
/// \return true if \p type is a signed type.
bool Target_isIntTypeSigned(TargetIntType type);

#endif // TARGET_H
