// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/markers/line-directive-in-system-header/s %S/Inputs/include/markers/line-directive-in-system-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive in a system header: its marker ends with 3.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-directive-in-system-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-directive-in-system-header/s/a.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 50 "z.h" 3{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/line-directive-in-system-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
