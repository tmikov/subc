// RUN: { echo BEGIN; %subc -nostdinc -isystem %S/Inputs/include/system/sys -I %S/Inputs/include/system/inc %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A macro redefined in a header found through -isystem: no warning.
#include <sw.h>
// The same in a header found through -I: a warning.
#include <uw.h>
// A warning caused in the main file by a macro of the system header: reported.
#if OVF
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}.check.c:[[@LINE-6]]:{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/system/inc/uw.h:2:9: warning: 'B' macro redefined{{$}}
// CHECK-NEXT: {{^}}#define B 2{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/system/inc/uw.h:1:9: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}#define B 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{.*}}.check.c:[[@LINE-11]]:5: warning: integer overflow in preprocessor expression
// CHECK-NEXT: {{^}}#if OVF{{$}}
// CHECK-NEXT: {{^}}    ^~~{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/system/sys/sw.h:3:33: note: expanded from macro 'OVF'{{$}}
// CHECK-NEXT: {{^}}#define OVF (0x7fffffffffffffff + 1){{$}}
// CHECK-NEXT: {{^}}                                ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
