/// \file test_target.c
/// Tests for the Target module: the lookup of a target by name, the host target, the sizes of
/// the integer types, the facts that layout needs and the predefined macros.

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
    "#define __ATOMIC_ACQUIRE 2",
    "#define __ATOMIC_ACQ_REL 4",
    "#define __ATOMIC_CONSUME 1",
    "#define __ATOMIC_RELAXED 0",
    "#define __ATOMIC_RELEASE 3",
    "#define __ATOMIC_SEQ_CST 5",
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
    "#define __GCC_ATOMIC_BOOL_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR_LOCK_FREE 2",
    "#define __GCC_ATOMIC_INT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LLONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_POINTER_LOCK_FREE 2",
    "#define __GCC_ATOMIC_SHORT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 2",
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
    "#define __INT_FAST16_TYPE__ long int",
    "#define __INT_FAST32_TYPE__ long int",
    "#define __INT_FAST64_TYPE__ long int",
    "#define __INT_FAST8_TYPE__ signed char",
    "#define __INT_LEAST16_TYPE__ short",
    "#define __INT_LEAST32_TYPE__ int",
    "#define __INT_LEAST64_TYPE__ long int",
    "#define __INT_LEAST8_TYPE__ signed char",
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
    "#define __UINT_FAST16_TYPE__ long unsigned int",
    "#define __UINT_FAST32_TYPE__ long unsigned int",
    "#define __UINT_FAST64_TYPE__ long unsigned int",
    "#define __UINT_FAST8_TYPE__ unsigned char",
    "#define __UINT_LEAST16_TYPE__ unsigned short",
    "#define __UINT_LEAST32_TYPE__ unsigned int",
    "#define __UINT_LEAST64_TYPE__ long unsigned int",
    "#define __UINT_LEAST8_TYPE__ unsigned char",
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
    "#define __ATOMIC_ACQUIRE 2",
    "#define __ATOMIC_ACQ_REL 4",
    "#define __ATOMIC_CONSUME 1",
    "#define __ATOMIC_RELAXED 0",
    "#define __ATOMIC_RELEASE 3",
    "#define __ATOMIC_SEQ_CST 5",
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
    "#define __GCC_ATOMIC_BOOL_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR_LOCK_FREE 2",
    "#define __GCC_ATOMIC_INT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LLONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_POINTER_LOCK_FREE 2",
    "#define __GCC_ATOMIC_SHORT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 2",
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
    "#define __INT_FAST16_TYPE__ long int",
    "#define __INT_FAST32_TYPE__ long int",
    "#define __INT_FAST64_TYPE__ long int",
    "#define __INT_FAST8_TYPE__ signed char",
    "#define __INT_LEAST16_TYPE__ short",
    "#define __INT_LEAST32_TYPE__ int",
    "#define __INT_LEAST64_TYPE__ long int",
    "#define __INT_LEAST8_TYPE__ signed char",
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
    "#define __UINT_FAST16_TYPE__ long unsigned int",
    "#define __UINT_FAST32_TYPE__ long unsigned int",
    "#define __UINT_FAST64_TYPE__ long unsigned int",
    "#define __UINT_FAST8_TYPE__ unsigned char",
    "#define __UINT_LEAST16_TYPE__ unsigned short",
    "#define __UINT_LEAST32_TYPE__ unsigned int",
    "#define __UINT_LEAST64_TYPE__ long unsigned int",
    "#define __UINT_LEAST8_TYPE__ unsigned char",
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

/// The predefined macros of arm64-apple-macos with the default deployment target, sorted.
static const char *const s_arm64MacosLines[] = {
    "#define _LP64 1",
    "#define __AARCH64EL__ 1",
    "#define __APPLE_CC__ 6000",
    "#define __APPLE__ 1",
    "#define __ATOMIC_ACQUIRE 2",
    "#define __ATOMIC_ACQ_REL 4",
    "#define __ATOMIC_CONSUME 1",
    "#define __ATOMIC_RELAXED 0",
    "#define __ATOMIC_RELEASE 3",
    "#define __ATOMIC_SEQ_CST 5",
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
    "#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 110000",
    "#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 110000",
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
    "#define __GCC_ATOMIC_BOOL_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR_LOCK_FREE 2",
    "#define __GCC_ATOMIC_INT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LLONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_POINTER_LOCK_FREE 2",
    "#define __GCC_ATOMIC_SHORT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 2",
    "#define __GNUC_MINOR__ 2",
    "#define __GNUC_PATCHLEVEL__ 1",
    "#define __GNUC_STDC_INLINE__ 1",
    "#define __GNUC__ 4",
    "#define __INT16_MAX__ 32767",
    "#define __INT16_TYPE__ short",
    "#define __INT32_MAX__ 2147483647",
    "#define __INT32_TYPE__ int",
    "#define __INT64_MAX__ 9223372036854775807LL",
    "#define __INT64_TYPE__ long long int",
    "#define __INT8_MAX__ 127",
    "#define __INT8_TYPE__ signed char",
    "#define __INTMAX_MAX__ 9223372036854775807L",
    "#define __INTMAX_TYPE__ long int",
    "#define __INTPTR_MAX__ 9223372036854775807L",
    "#define __INTPTR_TYPE__ long int",
    "#define __INT_FAST16_TYPE__ short",
    "#define __INT_FAST32_TYPE__ int",
    "#define __INT_FAST64_TYPE__ long long int",
    "#define __INT_FAST8_TYPE__ signed char",
    "#define __INT_LEAST16_TYPE__ short",
    "#define __INT_LEAST32_TYPE__ int",
    "#define __INT_LEAST64_TYPE__ long long int",
    "#define __INT_LEAST8_TYPE__ signed char",
    "#define __INT_MAX__ 2147483647",
    "#define __LDBL_DECIMAL_DIG__ 17",
    "#define __LDBL_DENORM_MIN__ 4.9406564584124654e-324L",
    "#define __LDBL_DIG__ 15",
    "#define __LDBL_EPSILON__ 2.2204460492503131e-16L",
    "#define __LDBL_HAS_DENORM__ 1",
    "#define __LDBL_MANT_DIG__ 53",
    "#define __LDBL_MAX_10_EXP__ 308",
    "#define __LDBL_MAX_EXP__ 1024",
    "#define __LDBL_MAX__ 1.7976931348623157e+308L",
    "#define __LDBL_MIN_10_EXP__ (-307)",
    "#define __LDBL_MIN_EXP__ (-1021)",
    "#define __LDBL_MIN__ 2.2250738585072014e-308L",
    "#define __LITTLE_ENDIAN__ 1",
    "#define __LONG_LONG_MAX__ 9223372036854775807LL",
    "#define __LONG_MAX__ 9223372036854775807L",
    "#define __LP64__ 1",
    "#define __MACH__ 1",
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
    "#define __SIZEOF_LONG_DOUBLE__ 8",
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
    "#define __STDC_NO_THREADS__ 1",
    "#define __UINT16_MAX__ 65535",
    "#define __UINT16_TYPE__ unsigned short",
    "#define __UINT32_MAX__ 4294967295U",
    "#define __UINT32_TYPE__ unsigned int",
    "#define __UINT64_MAX__ 18446744073709551615ULL",
    "#define __UINT64_TYPE__ long long unsigned int",
    "#define __UINT8_MAX__ 255",
    "#define __UINT8_TYPE__ unsigned char",
    "#define __UINTMAX_MAX__ 18446744073709551615UL",
    "#define __UINTMAX_TYPE__ long unsigned int",
    "#define __UINTPTR_MAX__ 18446744073709551615UL",
    "#define __UINTPTR_TYPE__ long unsigned int",
    "#define __UINT_FAST16_TYPE__ unsigned short",
    "#define __UINT_FAST32_TYPE__ unsigned int",
    "#define __UINT_FAST64_TYPE__ long long unsigned int",
    "#define __UINT_FAST8_TYPE__ unsigned char",
    "#define __UINT_LEAST16_TYPE__ unsigned short",
    "#define __UINT_LEAST32_TYPE__ unsigned int",
    "#define __UINT_LEAST64_TYPE__ long long unsigned int",
    "#define __UINT_LEAST8_TYPE__ unsigned char",
    "#define __WCHAR_MAX__ 2147483647",
    "#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)",
    "#define __WCHAR_TYPE__ int",
    "#define __WINT_TYPE__ int",
    "#define __aarch64__ 1",
    "#define __arm64 1",
    "#define __arm64__ 1",
    "#define __subc__ 1",
};

/// The predefined macros of x86_64-apple-macos with the default deployment target, sorted.
static const char *const s_x86_64MacosLines[] = {
    "#define _LP64 1",
    "#define __APPLE_CC__ 6000",
    "#define __APPLE__ 1",
    "#define __ATOMIC_ACQUIRE 2",
    "#define __ATOMIC_ACQ_REL 4",
    "#define __ATOMIC_CONSUME 1",
    "#define __ATOMIC_RELAXED 0",
    "#define __ATOMIC_RELEASE 3",
    "#define __ATOMIC_SEQ_CST 5",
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
    "#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ 110000",
    "#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ 110000",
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
    "#define __GCC_ATOMIC_BOOL_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 2",
    "#define __GCC_ATOMIC_CHAR_LOCK_FREE 2",
    "#define __GCC_ATOMIC_INT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LLONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_LONG_LOCK_FREE 2",
    "#define __GCC_ATOMIC_POINTER_LOCK_FREE 2",
    "#define __GCC_ATOMIC_SHORT_LOCK_FREE 2",
    "#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 2",
    "#define __GNUC_MINOR__ 2",
    "#define __GNUC_PATCHLEVEL__ 1",
    "#define __GNUC_STDC_INLINE__ 1",
    "#define __GNUC__ 4",
    "#define __INT16_MAX__ 32767",
    "#define __INT16_TYPE__ short",
    "#define __INT32_MAX__ 2147483647",
    "#define __INT32_TYPE__ int",
    "#define __INT64_MAX__ 9223372036854775807LL",
    "#define __INT64_TYPE__ long long int",
    "#define __INT8_MAX__ 127",
    "#define __INT8_TYPE__ signed char",
    "#define __INTMAX_MAX__ 9223372036854775807L",
    "#define __INTMAX_TYPE__ long int",
    "#define __INTPTR_MAX__ 9223372036854775807L",
    "#define __INTPTR_TYPE__ long int",
    "#define __INT_FAST16_TYPE__ short",
    "#define __INT_FAST32_TYPE__ int",
    "#define __INT_FAST64_TYPE__ long long int",
    "#define __INT_FAST8_TYPE__ signed char",
    "#define __INT_LEAST16_TYPE__ short",
    "#define __INT_LEAST32_TYPE__ int",
    "#define __INT_LEAST64_TYPE__ long long int",
    "#define __INT_LEAST8_TYPE__ signed char",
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
    "#define __LITTLE_ENDIAN__ 1",
    "#define __LONG_LONG_MAX__ 9223372036854775807LL",
    "#define __LONG_MAX__ 9223372036854775807L",
    "#define __LP64__ 1",
    "#define __MACH__ 1",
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
    "#define __STDC_NO_THREADS__ 1",
    "#define __UINT16_MAX__ 65535",
    "#define __UINT16_TYPE__ unsigned short",
    "#define __UINT32_MAX__ 4294967295U",
    "#define __UINT32_TYPE__ unsigned int",
    "#define __UINT64_MAX__ 18446744073709551615ULL",
    "#define __UINT64_TYPE__ long long unsigned int",
    "#define __UINT8_MAX__ 255",
    "#define __UINT8_TYPE__ unsigned char",
    "#define __UINTMAX_MAX__ 18446744073709551615UL",
    "#define __UINTMAX_TYPE__ long unsigned int",
    "#define __UINTPTR_MAX__ 18446744073709551615UL",
    "#define __UINTPTR_TYPE__ long unsigned int",
    "#define __UINT_FAST16_TYPE__ unsigned short",
    "#define __UINT_FAST32_TYPE__ unsigned int",
    "#define __UINT_FAST64_TYPE__ long long unsigned int",
    "#define __UINT_FAST8_TYPE__ unsigned char",
    "#define __UINT_LEAST16_TYPE__ unsigned short",
    "#define __UINT_LEAST32_TYPE__ unsigned int",
    "#define __UINT_LEAST64_TYPE__ long long unsigned int",
    "#define __UINT_LEAST8_TYPE__ unsigned char",
    "#define __WCHAR_MAX__ 2147483647",
    "#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)",
    "#define __WCHAR_TYPE__ int",
    "#define __WINT_TYPE__ int",
    "#define __amd64 1",
    "#define __amd64__ 1",
    "#define __subc__ 1",
    "#define __x86_64 1",
    "#define __x86_64__ 1",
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

/// Check that Target_findWithVersion() knows \p name, gives the target named \p canonical and
/// reports the version \p major.\p minor.\p patch, or no version if \p hasVersion is false; and
/// that Target_find() gives the same target.
///
/// \param name The NUL-terminated name.
/// \param canonical The canonical name.
/// \param hasVersion Whether the name has a version.
/// \param major The first number of the version, if it has one.
/// \param minor The second number.
/// \param patch The third number.
static void expectKnownVersion(
    const char *name,
    const char *canonical,
    bool hasVersion,
    unsigned major,
    unsigned minor,
    unsigned patch) {
  // A version and a flag that the lookup must overwrite.
  TargetVersion v = {.major = 7, .minor = 7, .patch = 7};
  bool has = !hasVersion;
  const Target *t = Target_findWithVersion(StringRef_fromCString(name), &v, &has);
  bool ok = t != NULL && strcmp(t->name, canonical) == 0 && has == hasVersion &&
      (!hasVersion || (v.major == major && v.minor == minor && v.patch == patch));
  if (!ok) {
    printf(
        "FAIL: \"%s\" gives %s, version %s %u.%u.%u; expected %s, version %s %u.%u.%u\n",
        name,
        t ? t->name : "NULL",
        has ? "yes" : "no",
        v.major,
        v.minor,
        v.patch,
        canonical,
        hasVersion ? "yes" : "no",
        major,
        minor,
        patch);
    TEST_FAIL("Target_findWithVersion() should know the name");
  }
  if (Target_find(StringRef_fromCString(name)) != t) {
    printf("FAIL: \"%s\": Target_find() gives another target\n", name);
    TEST_FAIL("Target_find() should give the target of Target_findWithVersion()");
  }
}

/// Check that Target_findWithVersion() does not know \p name, of \p len characters, and neither
/// does Target_find().
///
/// \param name The name.
/// \param len The number of its characters.
static void expectUnknownWithVersion(const char *name, size_t len) {
  TargetVersion v = {.major = 0, .minor = 0, .patch = 0};
  bool has = false;
  if (Target_findWithVersion(StringRef_fromData(name, len), &v, &has) != NULL) {
    printf("FAIL: \"");
    for (size_t i = 0; i < len; ++i)
      printf(name[i] ? "%c" : "\\0", name[i]);
    printf("\" is a known target for Target_findWithVersion()\n");
    TEST_FAIL("Target_findWithVersion() should not know the name");
  }
  expectUnknown(name, len);
}

/// Test the names of the macOS targets, with and without a version, and the version reported for
/// a Linux name.
static void testFindMacos(void) {
  static const struct {
    const char *arch;
    const char *canonical;
  } arches[] = {
      {"arm64", "arm64-apple-macos"},
      {"aarch64", "arm64-apple-macos"},
      {"x86_64", "x86_64-apple-macos"},
      {"amd64", "x86_64-apple-macos"},
  };
  static const char *const systems[] = {"macos", "macosx", "darwin"};
  static const char *const versionedSystems[] = {"macos", "macosx"};
  char name[64];
  for (size_t a = 0; a < COUNT_OF(arches); ++a) {
    for (size_t s = 0; s < COUNT_OF(systems); ++s) {
      snprintf(name, sizeof(name), "%s-apple-%s", arches[a].arch, systems[s]);
      expectKnownVersion(name, arches[a].canonical, false, 0, 0, 0);
    }
    for (size_t s = 0; s < COUNT_OF(versionedSystems); ++s) {
      snprintf(name, sizeof(name), "%s-apple-%s14.2", arches[a].arch, versionedSystems[s]);
      expectKnownVersion(name, arches[a].canonical, true, 14, 2, 0);
      snprintf(name, sizeof(name), "%s-apple-%s12.3.1", arches[a].arch, versionedSystems[s]);
      expectKnownVersion(name, arches[a].canonical, true, 12, 3, 1);
      snprintf(name, sizeof(name), "%s-apple-%s10", arches[a].arch, versionedSystems[s]);
      expectKnownVersion(name, arches[a].canonical, true, 10, 0, 0);
    }
  }
  expectKnownVersion("aarch64-apple-macos14.0", "arm64-apple-macos", true, 14, 0, 0);
  expectKnownVersion("x86_64-apple-macosx10.9.5", "x86_64-apple-macos", true, 10, 9, 5);

  TEST_ASSERT(
      Target_find(StringRef_fromCString("arm64-apple-macos")) ==
          Target_find(StringRef_fromCString("aarch64-apple-darwin")),
      "every name of a macOS target gives the same description");
  TEST_ASSERT(
      Target_find(StringRef_fromCString("arm64-apple-macos")) !=
          Target_find(StringRef_fromCString("x86_64-apple-macos")),
      "the two architectures have two descriptions");
  TEST_ASSERT(
      Target_find(StringRef_fromCString("arm64-apple-macos"))->os == TARGET_SYS_MACOS,
      "arm64-apple-macos is a macOS target");
  TEST_ASSERT(
      Target_find(StringRef_fromCString("x86_64-apple-macos"))->os == TARGET_SYS_MACOS,
      "x86_64-apple-macos is a macOS target");

  static const char *const linuxNames[] = {
      "x86_64-linux-gnu",
      "amd64-pc-linux-gnu",
      "aarch64-linux-gnu",
      "arm64-unknown-linux-gnu",
  };
  static const char *const linuxCanonical[] = {
      "x86_64-linux-gnu",
      "x86_64-linux-gnu",
      "aarch64-linux-gnu",
      "aarch64-linux-gnu",
  };
  for (size_t i = 0; i < COUNT_OF(linuxNames); ++i)
    expectKnownVersion(linuxNames[i], linuxCanonical[i], false, 0, 0, 0);

  static const char *const unknown[] = {
      "arm64-macos",
      "arm64-unknown-macos",
      "arm64--macos",
      "arm64-pc-apple-macos",
      "arm64-apple-darwin23",
      "arm64-apple-darwin23.1",
      "arm64-apple-macosfoo",
      "arm64-apple-macos9",
      "arm64-apple-macos14.100",
      "arm64-apple-macos14.2.100",
      "arm64-apple-macos1.2.3.4",
      "arm64-apple-macos14.2.1.3",
      "x86_64-apple-macosx14.2.1.3",
      "arm64-apple-macos14.",
      "arm64-apple-macos.5",
      "arm64-apple-macos14-foo",
      "arm64-apple-macos-",
      "arm64-apple-macosx-",
      "arm64-apple-darwin-",
      "arm64-apple-macos14.2-",
      "arm64-apple-macos 14",
      "arm64-apple-macos+14",
      "arm64-apple-macosxx",
      "arm64-apple-macosx.14",
      "arm64-apple-ios",
      "arm64-apple-ios14",
      "arm64-apple-linux-gnu-macos",
      "arm64-apple-",
      "arm64-apple",
      "-apple-macos",
      "apple-macos",
      "riscv64-apple-macos",
      "arm64e-apple-macos",
      "aarch64_be-apple-macos",
      "ARM64-apple-macos",
      "arm64-Apple-macos",
      "arm64-apple-MacOS",
      "arm64-apple-macOS",
      "arm64-apple-Darwin",
      "X86_64-apple-macos",
      "x86_64-apple-macosX",
      "x86_64-apple-macos4294967296",
      "x86_64-apple-macos99999999999",
  };
  for (size_t i = 0; i < COUNT_OF(unknown); ++i)
    expectUnknownWithVersion(unknown[i], strlen(unknown[i]));
  expectUnknownWithVersion("arm64-apple-macos\0", 18);
  expectUnknownWithVersion("arm64-apple-macos14\0", 20);
  expectUnknownWithVersion("arm64-apple-macos1\0004", 20);
  expectUnknownWithVersion("arm64-apple-mac\0s", 17);
  expectUnknownWithVersion("arm64-apple-darwin\0", 19);
  expectUnknownWithVersion("arm64\0-apple-macos", 18);
}

/// Test TargetVersion_parse() with the accepted and the rejected versions.
static void testVersionParse(void) {
  static const struct {
    const char *text;
    unsigned major, minor, patch;
  } accepted[] = {
      {"10", 10, 0, 0},
      {"10.4", 10, 4, 0},
      {"11", 11, 0, 0},
      {"11.0", 11, 0, 0},
      {"11.0.0", 11, 0, 0},
      {"14.2", 14, 2, 0},
      {"12.3.1", 12, 3, 1},
      {"27.2", 27, 2, 0},
      {"99.99.99", 99, 99, 99},
      {"010.04", 10, 4, 0},
      {"4294967295", 4294967295u, 0, 0},
  };
  for (size_t i = 0; i < COUNT_OF(accepted); ++i) {
    TargetVersion v = {.major = 7, .minor = 7, .patch = 7};
    bool ok = TargetVersion_parse(StringRef_fromCString(accepted[i].text), &v);
    if (!ok || v.major != accepted[i].major || v.minor != accepted[i].minor ||
        v.patch != accepted[i].patch) {
      printf(
          "FAIL: \"%s\" gives %s %u.%u.%u\n",
          accepted[i].text,
          ok ? "true" : "false",
          v.major,
          v.minor,
          v.patch);
      TEST_FAIL("TargetVersion_parse() should accept the version");
    }
  }

  static const struct {
    const char *text;
    size_t len;
  } rejected[] = {
      {"4294967296", 10},
      {"", 0},
      {"9", 1},
      {"9.0", 3},
      {"14.100", 6},
      {"14.2.100", 8},
      {"1.2.3.4", 7},
      {"14.2.1.3", 8},
      {"13.", 3},
      {".5", 2},
      {"13..1", 5},
      {"13.x", 4},
      {"+13", 3},
      {" 13", 3},
      {"13 ", 3},
      {"14.-1", 5},
      {"123456789012", 12},
      {"99999999999999999999999", 23},
      {"14.2.1.", 7},
      {"14\0", 3},
      {"1\0004", 3},
      {"\00014", 3},
  };
  for (size_t i = 0; i < COUNT_OF(rejected); ++i) {
    TargetVersion v = {.major = 7, .minor = 8, .patch = 9};
    bool ok = TargetVersion_parse(StringRef_fromData(rejected[i].text, rejected[i].len), &v);
    if (ok || v.major != 7 || v.minor != 8 || v.patch != 9) {
      printf("FAIL: \"");
      for (size_t j = 0; j < rejected[i].len; ++j)
        printf(rejected[i].text[j] ? "%c" : "\\0", rejected[i].text[j]);
      printf("\" gives %s %u.%u.%u\n", ok ? "true" : "false", v.major, v.minor, v.patch);
      TEST_FAIL("TargetVersion_parse() should reject the version and leave it unchanged");
    }
  }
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

/// Check that the predefined macros of \p target, as Target_writePredefinesFor() writes them
/// with \p version, or Target_writePredefines() if \p useVersion is false, split into lines and
/// sorted, are \p expected.
///
/// \param target The target, or NULL.
/// \param useVersion Whether to call Target_writePredefinesFor().
/// \param version The deployment target passed to it, or NULL.
/// \param expected The expected lines, sorted.
/// \param count Their number.
static void checkPredefinesWith(
    const Target *target,
    bool useVersion,
    const TargetVersion *version,
    const char *const *expected,
    size_t count) {
  StringBuffer out;
  StringBuffer_init(&out);
  if (useVersion)
    Target_writePredefinesFor(target, version, &out);
  else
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
    printf("FAIL: the predefined macros of %s", target ? target->name : "no target");
    if (useVersion && version)
      printf(" for the version %u.%u.%u", version->major, version->minor, version->patch);
    printf("\n");
    TEST_FAIL("Target_writePredefines() should write the expected lines");
  }

  free(lines);
  free(text);
  StringBuffer_done(&out);
}

/// Check that the predefined macros of \p target, split into lines and sorted, are \p expected.
///
/// \param target The target, or NULL.
/// \param expected The expected lines, sorted.
/// \param count Their number.
static void checkPredefines(const Target *target, const char *const *expected, size_t count) {
  checkPredefinesWith(target, false, NULL, expected, count);
}

/// The prefix of the lines that define the deployment target of a macOS target.
static const char s_deploymentPrefix[] = "#define __ENVIRONMENT_";

/// Check the predefined macros of a macOS target with the deployment target \p version: the
/// lines of \p defaults, where the two macros of the deployment target have \p value.
///
/// \param target The macOS target.
/// \param version The deployment target.
/// \param value The expected value of the two macros.
/// \param defaults The lines of the target with the default deployment target, sorted.
/// \param count Their number.
static void checkDeploymentTarget(
    const Target *target,
    const TargetVersion *version,
    const char *value,
    const char *const *defaults,
    size_t count) {
  const char **expected = xmalloc(count * sizeof(*expected));
  char macosLine[96], osLine[96];
  snprintf(
      macosLine,
      sizeof(macosLine),
      "#define __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ %s",
      value);
  snprintf(osLine, sizeof(osLine), "#define __ENVIRONMENT_OS_VERSION_MIN_REQUIRED__ %s", value);
  size_t replaced = 0;
  for (size_t i = 0; i < count; ++i) {
    expected[i] = defaults[i];
    if (strncmp(defaults[i], s_deploymentPrefix, sizeof(s_deploymentPrefix) - 1) == 0) {
      expected[i] = strstr(defaults[i], "_MAC_OS_X_") ? macosLine : osLine;
      ++replaced;
    }
  }
  TEST_ASSERT(replaced == 2, "the default lines have the two macros of the deployment target");
  qsort(expected, count, sizeof(*expected), compareLines);
  checkPredefinesWith(target, true, version, expected, count);
  free(expected);
}

/// A deployment target and the value of its macros.
typedef struct DeploymentRow {
  /// The version.
  TargetVersion version;
  /// The value of __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__.
  const char *value;
} DeploymentRow;

/// Test Target_writePredefinesFor() for the macOS targets with the default deployment target and
/// with others, and that a Linux target ignores the deployment target.
static void testPredefinesMacos(void) {
  const Target *arm = Target_find(StringRef_fromCString("arm64-apple-macos"));
  const Target *x86 = Target_find(StringRef_fromCString("x86_64-apple-macos"));
  TEST_ASSERT(arm != NULL && x86 != NULL, "the macOS targets are known");
  checkPredefines(arm, s_arm64MacosLines, COUNT_OF(s_arm64MacosLines));
  checkPredefines(x86, s_x86_64MacosLines, COUNT_OF(s_x86_64MacosLines));
  checkPredefinesWith(arm, true, NULL, s_arm64MacosLines, COUNT_OF(s_arm64MacosLines));
  checkPredefinesWith(x86, true, NULL, s_x86_64MacosLines, COUNT_OF(s_x86_64MacosLines));
  TargetVersion defaultVersion = TARGET_MACOS_DEFAULT_VERSION;
  TEST_ASSERT(
      defaultVersion.major == 11 && defaultVersion.minor == 0 && defaultVersion.patch == 0,
      "the default deployment target is 11.0.0");

  static const DeploymentRow rows[] = {
      {{.major = 11, .minor = 0, .patch = 0}, "110000"},
      {{.major = 27, .minor = 2, .patch = 0}, "270200"},
      {{.major = 12, .minor = 3, .patch = 1}, "120301"},
      {{.major = 10, .minor = 15, .patch = 0}, "101500"},
      {{.major = 10, .minor = 10, .patch = 0}, "101000"},
      {{.major = 10, .minor = 9, .patch = 0}, "1090"},
      {{.major = 10, .minor = 9, .patch = 5}, "1095"},
      {{.major = 10, .minor = 9, .patch = 12}, "1099"},
      {{.major = 10, .minor = 4, .patch = 0}, "1040"},
      {{.major = 429497, .minor = 0, .patch = 0}, "4294970000"},
      {{.major = 4294967295u, .minor = 99, .patch = 99}, "42949672959999"},
  };
  for (size_t i = 0; i < COUNT_OF(rows); ++i) {
    checkDeploymentTarget(
        arm, &rows[i].version, rows[i].value, s_arm64MacosLines, COUNT_OF(s_arm64MacosLines));
    checkDeploymentTarget(
        x86, &rows[i].version, rows[i].value, s_x86_64MacosLines, COUNT_OF(s_x86_64MacosLines));
  }

  // A Linux target writes the same text whatever deployment target is passed.
  static const char *const linuxNames[] = {"x86_64-linux-gnu", "aarch64-linux-gnu"};
  for (size_t i = 0; i < COUNT_OF(linuxNames); ++i) {
    const Target *t = Target_find(StringRef_fromCString(linuxNames[i]));
    StringBuffer plain;
    StringBuffer_init(&plain);
    Target_writePredefines(t, &plain);
    for (size_t j = 0; j < COUNT_OF(rows); ++j) {
      StringBuffer with;
      StringBuffer_init(&with);
      Target_writePredefinesFor(t, &rows[j].version, &with);
      TEST_ASSERT(
          with.length == plain.length && memcmp(with.data, plain.data, plain.length) == 0,
          "a Linux target ignores the deployment target");
      StringBuffer_done(&with);
    }
    StringBuffer_done(&plain);
  }
  checkPredefinesWith(
      Target_find(StringRef_fromCString("x86_64-linux-gnu")),
      true,
      &rows[1].version,
      s_x86_64Lines,
      COUNT_OF(s_x86_64Lines));
  checkPredefinesWith(
      Target_find(StringRef_fromCString("aarch64-linux-gnu")),
      true,
      &rows[1].version,
      s_aarch64Lines,
      COUNT_OF(s_aarch64Lines));
  static const char *const none[] = {"#define __subc__ 1"};
  checkPredefinesWith(NULL, true, &rows[1].version, none, COUNT_OF(none));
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
/// diagnostic, as a buffer of their own marked a system header, as the driver runs them, and
/// satisfy a few relations in #if in a second, ordinary buffer.
///
/// \param name The name of the target.
/// \param wcharSigned Whether wchar_t is signed on the target.
static void checkPreprocessed(const char *name, bool wcharSigned) {
  StringBuffer defs;
  StringBuffer_init(&defs);
  Target_writePredefines(Target_find(StringRef_fromCString(name)), &defs);

  PPFixture f;
  PPFixture_initUnstarted(&f);
  // Report the warnings of a system header too, so that only what the preprocessor itself
  // exempts a system header from is left out.
  SourceMgr_setSystemHeaderWarnings(&f.tsm.sm, true);
  PPFixture_startBuffer(&f, defs.data, defs.length, "<built-in>");
  SourceBuffer_setSystemHeader(f.sb, true);
  PPFixture_expectRest(&f, "", "", NULL);

  static const char checks[] =
      "#if __SIZEOF_LONG__ * __CHAR_BIT__ == 64\na\n#endif\n"
      "#if __INT_MAX__ == 2147483647\nb\n#endif\n"
      "#if __LONG_MAX__ == 9223372036854775807\nc\n#endif\n"
      "#if __SIZE_MAX__ == 18446744073709551615u\nd\n#endif\n"
      "#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__\ne\n#endif\n"
      "#if __WCHAR_MIN__ < 0\nneg\n#elif __WCHAR_MIN__ == 0\nzero\n#endif\n";
  PPFixture_startBuffer(&f, checks, sizeof(checks) - 1, "test.c");
  PPFixture_expectRest(
      &f, wcharSigned ? "a $ b $ c $ d $ e $ neg $" : "a $ b $ c $ d $ e $ zero $", "", NULL);

  PPFixture_done(&f);
  StringBuffer_done(&defs);
}

/// Test that the predefined macros preprocess without a diagnostic and agree with themselves.
static void testPreprocessed(void) {
  checkPreprocessed("x86_64-linux-gnu", true);
  checkPreprocessed("aarch64-linux-gnu", false);
  checkPreprocessed("arm64-apple-macos", true);
  checkPreprocessed("x86_64-apple-macos", true);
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
  case TARGET_FLOAT_IEEE_HALF:
    return 11;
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
#elif defined(__APPLE__) && defined(__LP64__) &&              \
    defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && \
    (defined(__aarch64__) || defined(__x86_64__))
  TEST_ASSERT(host != NULL, "a build for macOS on AArch64 or x86-64 has a host target");
  TEST_ASSERT(host->os == TARGET_SYS_MACOS, "a build for macOS has a macOS host target");
#if defined(__aarch64__)
  TEST_ASSERT(host->arch == TARGET_ARCH_AARCH64, "the architecture of the host");
#else
  TEST_ASSERT(host->arch == TARGET_ARCH_X86_64, "the architecture of the host");
#endif
#endif
  if (host == NULL)
    return;
  TEST_ASSERT(Target_find(StringRef_fromCString(host->name)) == host, "the host has a name");
  TEST_ASSERT(host->longSize == sizeof(long), "the size of long");
  TEST_ASSERT(host->pointerSize == sizeof(void *), "the size of a pointer");
  TEST_ASSERT(host->longDoubleSize == sizeof(long double), "the size of long double");
  TEST_ASSERT(host->longDoubleAlign == _Alignof(long double), "the alignment of long double");
  TEST_ASSERT(Target_getIntSize(host, host->wcharType) == sizeof(wchar_t), "the size of wchar_t");
  TEST_ASSERT(
      Target_getIntSize(host, host->intFast16Type) == sizeof(int_fast16_t),
      "the size of int_fast16_t");
  TEST_ASSERT(
      Target_getIntSize(host, host->intFast32Type) == sizeof(int_fast32_t),
      "the size of int_fast32_t");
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
  checkIntSizes("arm64-apple-macos");
  checkIntSizes("x86_64-apple-macos");
}

/// Test the descriptions of the macOS targets field by field.
static void testMacosDescriptions(void) {
  static const char *const names[] = {"arm64-apple-macos", "x86_64-apple-macos"};
  for (size_t i = 0; i < COUNT_OF(names); ++i) {
    const Target *t = Target_find(StringRef_fromCString(names[i]));
    TEST_ASSERT(t != NULL, "the target is known");
    TEST_ASSERT(strcmp(t->name, names[i]) == 0, "the canonical name");
    TEST_ASSERT(t->os == TARGET_SYS_MACOS, "the operating system");
    TEST_ASSERT(t->charSigned, "plain char is signed");
    TEST_ASSERT(t->littleEndian, "little-endian");
    TEST_ASSERT(t->pointerSize == 8, "the size of a pointer");
    TEST_ASSERT(t->floatSize == 4 && t->floatFormat == TARGET_FLOAT_IEEE_SINGLE, "float");
    TEST_ASSERT(t->doubleSize == 8 && t->doubleFormat == TARGET_FLOAT_IEEE_DOUBLE, "double");
    TEST_ASSERT(t->sizeType == TARGET_INT_ULONG, "size_t");
    TEST_ASSERT(t->ptrdiffType == TARGET_INT_LONG, "ptrdiff_t");
    TEST_ASSERT(t->wcharType == TARGET_INT_INT, "wchar_t");
    TEST_ASSERT(t->wintType == TARGET_INT_INT, "wint_t");
    TEST_ASSERT(t->intmaxType == TARGET_INT_LONG, "intmax_t");
    TEST_ASSERT(t->uintmaxType == TARGET_INT_ULONG, "uintmax_t");
    TEST_ASSERT(t->intptrType == TARGET_INT_LONG, "intptr_t");
    TEST_ASSERT(t->uintptrType == TARGET_INT_ULONG, "uintptr_t");
    TEST_ASSERT(t->char16Type == TARGET_INT_USHORT, "char16_t");
    TEST_ASSERT(t->char32Type == TARGET_INT_UINT, "char32_t");
    TEST_ASSERT(t->int8Type == TARGET_INT_SCHAR, "int8_t");
    TEST_ASSERT(t->int16Type == TARGET_INT_SHORT, "int16_t");
    TEST_ASSERT(t->int32Type == TARGET_INT_INT, "int32_t");
    TEST_ASSERT(t->int64Type == TARGET_INT_LLONG, "int64_t");
    TEST_ASSERT(t->intFast16Type == TARGET_INT_SHORT, "int_fast16_t");
    TEST_ASSERT(t->intFast32Type == TARGET_INT_INT, "int_fast32_t");
  }
  const Target *arm = Target_find(StringRef_fromCString("arm64-apple-macos"));
  TEST_ASSERT(arm->arch == TARGET_ARCH_AARCH64, "the architecture of arm64-apple-macos");
  TEST_ASSERT(
      arm->longDoubleSize == 8 && arm->longDoubleFormat == TARGET_FLOAT_IEEE_DOUBLE,
      "long double is double on arm64-apple-macos");
  const Target *x86 = Target_find(StringRef_fromCString("x86_64-apple-macos"));
  TEST_ASSERT(x86->arch == TARGET_ARCH_X86_64, "the architecture of x86_64-apple-macos");
  TEST_ASSERT(
      x86->longDoubleSize == 16 && x86->longDoubleFormat == TARGET_FLOAT_X87_EXTENDED,
      "long double is x87 extended on x86_64-apple-macos");
}

/// The layout facts of one target, as GCC and Clang measure them.
typedef struct LayoutFactsRow {
  /// The canonical name of the target.
  const char *name;
  /// The expected Target::longDoubleAlign.
  unsigned longDoubleAlign;
  /// The expected Target::vaListKind.
  TargetVaListKind vaListKind;
  /// The expected Target::unnamedBitFieldAffectsAlign.
  bool unnamedBitFieldAffectsAlign;
  /// The expected Target::maxAtomicInlineSize.
  unsigned maxAtomicInlineSize;
} LayoutFactsRow;

/// Test the facts of the targets that the layout of types needs beyond the sizes.
static void testLayoutFacts(void) {
  static const LayoutFactsRow rows[] = {
      {"x86_64-linux-gnu", 16, TARGET_VA_LIST_X86_64_SYSV, false, 8},
      {"aarch64-linux-gnu", 16, TARGET_VA_LIST_AAPCS64, true, 16},
      {"arm64-apple-macos", 8, TARGET_VA_LIST_CHAR_PTR, false, 16},
      {"x86_64-apple-macos", 16, TARGET_VA_LIST_X86_64_SYSV, false, 16},
  };
  for (size_t i = 0; i < COUNT_OF(rows); ++i) {
    const Target *t = Target_find(StringRef_fromCString(rows[i].name));
    TEST_ASSERT(t != NULL, "the target is known");
    TEST_ASSERT(t->longDoubleAlign == rows[i].longDoubleAlign, "the alignment of long double");
    TEST_ASSERT(t->int128Size == 16, "the size of __int128");
    TEST_ASSERT(t->int128Align == 16, "the alignment of __int128");
    TEST_ASSERT(t->vaListKind == rows[i].vaListKind, "the kind of __builtin_va_list");
    TEST_ASSERT(
        t->maxAtomicInlineSize == rows[i].maxAtomicInlineSize, "the widest atomic instruction");
    TEST_ASSERT(
        t->unnamedBitFieldAffectsAlign == rows[i].unnamedBitFieldAffectsAlign,
        "whether an unnamed bit-field affects the alignment of its record");
    TEST_ASSERT(t->defaultAttributeAligned == 16, "the alignment of aligned without an argument");
  }
}

int test_target_main(void) {
  testFind();
  testFindMacos();
  testVersionParse();
  testPredefines();
  testPredefinesMacos();
  testMacosDescriptions();
  testPreprocessed();
  testHost();
  testIntSizes();
  testIntSigned();
  testLayoutFacts();

  TEST_PASS();
  return 0;
}
