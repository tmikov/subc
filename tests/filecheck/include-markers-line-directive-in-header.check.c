// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/line-directive-in-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive in a header.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-directive-in-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-directive-in-header/a.h" 1{{$}}
// CHECK-NEXT: {{^}}# 50 "z.h"{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/line-directive-in-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
