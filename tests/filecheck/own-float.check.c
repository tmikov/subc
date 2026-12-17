// RUN: { e() { echo "== $1"; %subc -E --target=$1 -nostdlibinc %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; }; echo BEGIN; e x86_64-linux-gnu; e aarch64-linux-gnu; echo '== undef'; %subc -E -undef -nostdlibinc %s 2>&1 | grep -e 'error' -e '^In file'; echo "status=${PIPESTATUS[0]}"; echo '== names'; %subc -E -undef -nostdlibinc -D__SIZE_TYPE__=x -D__FLT_RADIX__=2 %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; echo "status=${PIPESTATUS[0]}"; echo END; } | %filecheck %s

// subc's float.h: every macro of C11 5.2.4.2.2, from the floating-point macros of the target.

#include <float.h>
#include <float.h>

"FLT_ROUNDS" FLT_ROUNDS
"FLT_EVAL_METHOD" FLT_EVAL_METHOD
"FLT_RADIX" FLT_RADIX
"DECIMAL_DIG" DECIMAL_DIG
"FLT_MANT_DIG" FLT_MANT_DIG
"FLT_DIG" FLT_DIG
"FLT_DECIMAL_DIG" FLT_DECIMAL_DIG
"FLT_MIN_EXP" FLT_MIN_EXP
"FLT_MIN_10_EXP" FLT_MIN_10_EXP
"FLT_MAX_EXP" FLT_MAX_EXP
"FLT_MAX_10_EXP" FLT_MAX_10_EXP
"FLT_MAX" FLT_MAX
"FLT_EPSILON" FLT_EPSILON
"FLT_MIN" FLT_MIN
"FLT_TRUE_MIN" FLT_TRUE_MIN
"FLT_HAS_SUBNORM" FLT_HAS_SUBNORM
"DBL_MANT_DIG" DBL_MANT_DIG
"DBL_DIG" DBL_DIG
"DBL_DECIMAL_DIG" DBL_DECIMAL_DIG
"DBL_MIN_EXP" DBL_MIN_EXP
"DBL_MIN_10_EXP" DBL_MIN_10_EXP
"DBL_MAX_EXP" DBL_MAX_EXP
"DBL_MAX_10_EXP" DBL_MAX_10_EXP
"DBL_MAX" DBL_MAX
"DBL_EPSILON" DBL_EPSILON
"DBL_MIN" DBL_MIN
"DBL_TRUE_MIN" DBL_TRUE_MIN
"DBL_HAS_SUBNORM" DBL_HAS_SUBNORM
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
// CHECK-NEXT: {{^}}== x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}"FLT_ROUNDS" 1{{$}}
// CHECK-NEXT: {{^}}"FLT_EVAL_METHOD" 0{{$}}
// CHECK-NEXT: {{^}}"FLT_RADIX" 2{{$}}
// CHECK-NEXT: {{^}}"DECIMAL_DIG" 21{{$}}
// CHECK-NEXT: {{^}}"FLT_MANT_DIG" 24{{$}}
// CHECK-NEXT: {{^}}"FLT_DIG" 6{{$}}
// CHECK-NEXT: {{^}}"FLT_DECIMAL_DIG" 9{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_EXP" (-125){{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_10_EXP" (-37){{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_EXP" 128{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_10_EXP" 38{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX" 3.40282347e+38F{{$}}
// CHECK-NEXT: {{^}}"FLT_EPSILON" 1.19209290e-7F{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN" 1.17549435e-38F{{$}}
// CHECK-NEXT: {{^}}"FLT_TRUE_MIN" 1.40129846e-45F{{$}}
// CHECK-NEXT: {{^}}"FLT_HAS_SUBNORM" 1{{$}}
// CHECK-NEXT: {{^}}"DBL_MANT_DIG" 53{{$}}
// CHECK-NEXT: {{^}}"DBL_DIG" 15{{$}}
// CHECK-NEXT: {{^}}"DBL_DECIMAL_DIG" 17{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_EXP" (-1021){{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_10_EXP" (-307){{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_EXP" 1024{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_10_EXP" 308{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX" 1.7976931348623157e+308{{$}}
// CHECK-NEXT: {{^}}"DBL_EPSILON" 2.2204460492503131e-16{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN" 2.2250738585072014e-308{{$}}
// CHECK-NEXT: {{^}}"DBL_TRUE_MIN" 4.9406564584124654e-324{{$}}
// CHECK-NEXT: {{^}}"DBL_HAS_SUBNORM" 1{{$}}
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
// CHECK-NEXT: {{^}}== aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}"FLT_ROUNDS" 1{{$}}
// CHECK-NEXT: {{^}}"FLT_EVAL_METHOD" 0{{$}}
// CHECK-NEXT: {{^}}"FLT_RADIX" 2{{$}}
// CHECK-NEXT: {{^}}"DECIMAL_DIG" 36{{$}}
// CHECK-NEXT: {{^}}"FLT_MANT_DIG" 24{{$}}
// CHECK-NEXT: {{^}}"FLT_DIG" 6{{$}}
// CHECK-NEXT: {{^}}"FLT_DECIMAL_DIG" 9{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_EXP" (-125){{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_10_EXP" (-37){{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_EXP" 128{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_10_EXP" 38{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX" 3.40282347e+38F{{$}}
// CHECK-NEXT: {{^}}"FLT_EPSILON" 1.19209290e-7F{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN" 1.17549435e-38F{{$}}
// CHECK-NEXT: {{^}}"FLT_TRUE_MIN" 1.40129846e-45F{{$}}
// CHECK-NEXT: {{^}}"FLT_HAS_SUBNORM" 1{{$}}
// CHECK-NEXT: {{^}}"DBL_MANT_DIG" 53{{$}}
// CHECK-NEXT: {{^}}"DBL_DIG" 15{{$}}
// CHECK-NEXT: {{^}}"DBL_DECIMAL_DIG" 17{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_EXP" (-1021){{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_10_EXP" (-307){{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_EXP" 1024{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_10_EXP" 308{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX" 1.7976931348623157e+308{{$}}
// CHECK-NEXT: {{^}}"DBL_EPSILON" 2.2204460492503131e-16{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN" 2.2250738585072014e-308{{$}}
// CHECK-NEXT: {{^}}"DBL_TRUE_MIN" 4.9406564584124654e-324{{$}}
// CHECK-NEXT: {{^}}"DBL_HAS_SUBNORM" 1{{$}}
// CHECK-NEXT: {{^}}"LDBL_MANT_DIG" 113{{$}}
// CHECK-NEXT: {{^}}"LDBL_DIG" 33{{$}}
// CHECK-NEXT: {{^}}"LDBL_DECIMAL_DIG" 36{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_EXP" (-16381){{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_10_EXP" (-4931){{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_EXP" 16384{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_10_EXP" 4932{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX" 1.18973149535723176508575932662800702e+4932L{{$}}
// CHECK-NEXT: {{^}}"LDBL_EPSILON" 1.92592994438723585305597794258492732e-34L{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN" 3.36210314311209350626267781732175260e-4932L{{$}}
// CHECK-NEXT: {{^}}"LDBL_TRUE_MIN" 6.47517511943802511092443895822764655e-4966L{{$}}
// CHECK-NEXT: {{^}}"LDBL_HAS_SUBNORM" 1{{$}}
// Without the macros of a target (-undef) the header stops with an error, at each include.
// CHECK-NEXT: {{^}}== undef{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}own-float.check.c:5:{{$}}
// The text, whose end is checked in the line that shows the directive.
// CHECK-NEXT: {{^.*}}/subc/include/float.h:4:2: error: "float.h needs the predefined macros of a
// CHECK-NEXT: {{^}}#error "{{.*}}target: use --target=<name> and no -undef"{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}own-float.check.c:6:{{$}}
// CHECK-NEXT: {{^.*}}/subc/include/float.h:4:2: error: "float.h needs the predefined macros of a
// CHECK-NEXT: {{^}}#error "{{.*}}target: use --target=<name> and no -undef"{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// With -undef each macro prints the name of the predefined macro it is defined as; FLT_RADIX
// prints the value given to __FLT_RADIX__, which the header needs.
// CHECK-NEXT: {{^}}== names{{$}}
// CHECK-NEXT: {{^}}"FLT_ROUNDS" 1{{$}}
// CHECK-NEXT: {{^}}"FLT_EVAL_METHOD" __FLT_EVAL_METHOD__{{$}}
// CHECK-NEXT: {{^}}"FLT_RADIX" 2{{$}}
// CHECK-NEXT: {{^}}"DECIMAL_DIG" __DECIMAL_DIG__{{$}}
// CHECK-NEXT: {{^}}"FLT_MANT_DIG" __FLT_MANT_DIG__{{$}}
// CHECK-NEXT: {{^}}"FLT_DIG" __FLT_DIG__{{$}}
// CHECK-NEXT: {{^}}"FLT_DECIMAL_DIG" __FLT_DECIMAL_DIG__{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_EXP" __FLT_MIN_EXP__{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN_10_EXP" __FLT_MIN_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_EXP" __FLT_MAX_EXP__{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX_10_EXP" __FLT_MAX_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"FLT_MAX" __FLT_MAX__{{$}}
// CHECK-NEXT: {{^}}"FLT_EPSILON" __FLT_EPSILON__{{$}}
// CHECK-NEXT: {{^}}"FLT_MIN" __FLT_MIN__{{$}}
// CHECK-NEXT: {{^}}"FLT_TRUE_MIN" __FLT_DENORM_MIN__{{$}}
// CHECK-NEXT: {{^}}"FLT_HAS_SUBNORM" __FLT_HAS_DENORM__{{$}}
// CHECK-NEXT: {{^}}"DBL_MANT_DIG" __DBL_MANT_DIG__{{$}}
// CHECK-NEXT: {{^}}"DBL_DIG" __DBL_DIG__{{$}}
// CHECK-NEXT: {{^}}"DBL_DECIMAL_DIG" __DBL_DECIMAL_DIG__{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_EXP" __DBL_MIN_EXP__{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN_10_EXP" __DBL_MIN_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_EXP" __DBL_MAX_EXP__{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX_10_EXP" __DBL_MAX_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"DBL_MAX" __DBL_MAX__{{$}}
// CHECK-NEXT: {{^}}"DBL_EPSILON" __DBL_EPSILON__{{$}}
// CHECK-NEXT: {{^}}"DBL_MIN" __DBL_MIN__{{$}}
// CHECK-NEXT: {{^}}"DBL_TRUE_MIN" __DBL_DENORM_MIN__{{$}}
// CHECK-NEXT: {{^}}"DBL_HAS_SUBNORM" __DBL_HAS_DENORM__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MANT_DIG" __LDBL_MANT_DIG__{{$}}
// CHECK-NEXT: {{^}}"LDBL_DIG" __LDBL_DIG__{{$}}
// CHECK-NEXT: {{^}}"LDBL_DECIMAL_DIG" __LDBL_DECIMAL_DIG__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_EXP" __LDBL_MIN_EXP__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN_10_EXP" __LDBL_MIN_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_EXP" __LDBL_MAX_EXP__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX_10_EXP" __LDBL_MAX_10_EXP__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MAX" __LDBL_MAX__{{$}}
// CHECK-NEXT: {{^}}"LDBL_EPSILON" __LDBL_EPSILON__{{$}}
// CHECK-NEXT: {{^}}"LDBL_MIN" __LDBL_MIN__{{$}}
// CHECK-NEXT: {{^}}"LDBL_TRUE_MIN" __LDBL_DENORM_MIN__{{$}}
// CHECK-NEXT: {{^}}"LDBL_HAS_SUBNORM" __LDBL_HAS_DENORM__{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
