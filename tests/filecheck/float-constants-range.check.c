// RUN: { echo BEGIN; %subc -Xsubc-token-stream -nostdinc -c %s 2>&1; echo "status=$?"; echo SYSTEM; %subc -Xsubc-token-stream -nostdinc -c -DSYSTEM -isystem %S/Inputs/float-range %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A floating constant out of the range of its type is a warning: glibc's <math.h> defines
// HUGE_VAL as 1e10000 and INFINITY as 1e10000f when the compiler is not GCC. A constant rounded
// to zero is a warning too; a subnormal one is not. In a system header they are silent.
// clang-format off
#ifdef SYSTEM
#include <range.h>
#else
double a = 1e10000;
float b = 1e10000f;
double c = 1e-400;
double d = 1e-310;
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-7]]:12: warning: {{.*}} too large {{.*}} type 'double'; maximum is 1.7976931348623157E+308{{$}}
// CHECK-NEXT: {{^}}double a = 1e10000;{{$}}
// CHECK-NEXT: {{^}}           ^~~~~~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-9]]:11: warning: {{.*}} too large {{.*}} type 'float'; maximum is 3.40282347E+38{{$}}
// CHECK-NEXT: {{^}}float b = 1e10000f;{{$}}
// CHECK-NEXT: {{^}}          ^~~~~~~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-11]]:12: warning: {{.*}} too small {{.*}} type 'double'; minimum is 4.9406564584124654E-324{{$}}
// CHECK-NEXT: {{^}}double c = 1e-400;{{$}}
// CHECK-NEXT: {{^}}           ^~~~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}SYSTEM{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
