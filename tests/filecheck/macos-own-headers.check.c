// RUN: { e() { echo "== $1"; %subc -E --target=$1 -isysroot %S/Inputs/macos-bare-sdk -nostdlibinc %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; echo "status=${PIPESTATUS[0]}"; }; echo BEGIN; e arm64-apple-macos; e x86_64-apple-macos; echo END; } | %filecheck %s

// subc's float.h and stddef.h for the macOS targets: the macros of the floating-point types and the
// types of stddef.h, taken from the predefined macros of the target. max_align_t is long double
// there, as in Clang; own-stddef.check.c pins the structure of the Linux targets.

#include <float.h>
#include <stddef.h>

"FLT_EVAL_METHOD" FLT_EVAL_METHOD
"DECIMAL_DIG" DECIMAL_DIG
"LDBL_MANT_DIG" LDBL_MANT_DIG
"LDBL_DIG" LDBL_DIG
"LDBL_DECIMAL_DIG" LDBL_DECIMAL_DIG
"LDBL_MIN_EXP" LDBL_MIN_EXP
"LDBL_MIN_10_EXP" LDBL_MIN_10_EXP
"LDBL_MAX_EXP" LDBL_MAX_EXP
"LDBL_MAX_10_EXP" LDBL_MAX_10_EXP
"LDBL_MAX" LDBL_MAX
"LDBL_EPSILON" LDBL_EPSILON
"LDBL_MIN" LDBL_MIN
"LDBL_TRUE_MIN" LDBL_TRUE_MIN
"LDBL_HAS_SUBNORM" LDBL_HAS_SUBNORM

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef long double max_align_t;{{$}}
// CHECK-NEXT: {{^}}"FLT_EVAL_METHOD" 0{{$}}
// CHECK-NEXT: {{^}}"DECIMAL_DIG" 17{{$}}
// CHECK-NEXT: {{^}}"LDBL_MANT_DIG" 53{{$}}
// CHECK-NEXT: {{^}}"LDBL_DIG" 15{{$}}
// CHECK-NEXT: {{^}}"LDBL_DECIMAL_DIG" 17{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_EXP" (-1021){{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_10_EXP" (-307){{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_EXP" 1024{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_10_EXP" 308{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX" 1.7976931348623157e+308L{{$}}
// CHECK-NEXT: {{^}}"LDBL_EPSILON" 2.2204460492503131e-16L{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN" 2.2250738585072014e-308L{{$}}
// CHECK-NEXT: {{^}}"LDBL_TRUE_MIN" 4.9406564584124654e-324L{{$}}
// CHECK-NEXT: {{^}}"LDBL_HAS_SUBNORM" 1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== x86_64-apple-macos{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef long double max_align_t;{{$}}
// CHECK-NEXT: {{^}}"FLT_EVAL_METHOD" 0{{$}}
// CHECK-NEXT: {{^}}"DECIMAL_DIG" 21{{$}}
// CHECK-NEXT: {{^}}"LDBL_MANT_DIG" 64{{$}}
// CHECK-NEXT: {{^}}"LDBL_DIG" 18{{$}}
// CHECK-NEXT: {{^}}"LDBL_DECIMAL_DIG" 21{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_EXP" (-16381){{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_10_EXP" (-4931){{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_EXP" 16384{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_10_EXP" 4932{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX" 1.18973149535723176502e+4932L{{$}}
// CHECK-NEXT: {{^}}"LDBL_EPSILON" 1.08420217248550443401e-19L{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN" 3.36210314311209350626e-4932L{{$}}
// CHECK-NEXT: {{^}}"LDBL_TRUE_MIN" 3.64519953188247460253e-4951L{{$}}
// CHECK-NEXT: {{^}}"LDBL_HAS_SUBNORM" 1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
