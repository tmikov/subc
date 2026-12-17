// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/markers/line-before-nested-system-include/s %S/Inputs/include/markers/line-before-nested-system-include/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive with a file name just before an #include in a system header: the plain
// marker between the enter markers ends with 3.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-system-include/m.c"{{$}}
// CHECK-NEXT: {{^}}int m1;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-system-include/s/a.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 50 "z.h" 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-system-include/s/b.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}# 51 "z.h" 2 3{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/line-before-nested-system-include/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m2;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
