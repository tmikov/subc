// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/fatal-in-header/m.c 2>/dev/null; echo "status=$?"; echo STDERR; %subc -nostdinc -E %S/Inputs/include/markers/fatal-in-header/m.c 2>&1 >/dev/null; echo END; } | %filecheck %s

// A fatal error in a header: the output still returns to the main file.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/fatal-in-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/fatal-in-header/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/fatal-in-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}STDERR{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}/markers/fatal-in-header/m.c:1:{{$}}
// CHECK-NEXT: {{.*}}/markers/fatal-in-header/a.h:2:10: fatal error: 'nope.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include "nope.h"{{$}}
// CHECK-NEXT: {{^}}         ^~~~~~~~{{$}}
// CHECK-NEXT: {{^}}END{{$}}
