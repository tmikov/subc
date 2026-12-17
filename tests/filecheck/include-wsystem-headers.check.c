// RUN: { echo BEGIN; %subc -nostdinc -Wsystem-headers -isystem %S/Inputs/include/system/sys %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// With -Wsystem-headers, a macro redefined in a header found through -isystem is reported.
#include <sw.h>

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}.check.c:[[@LINE-3]]:{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/system/sys/sw.h:2:9: warning: 'A' macro redefined{{$}}
// CHECK-NEXT: {{^}}#define A 2{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/system/sys/sw.h:1:9: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}#define A 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
