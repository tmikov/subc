// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/line-before-nested-include/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive with a file name just before an #include in a header: between the enter
// markers, a plain marker gives the name of the #line.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-include/m.c"{{$}}
// CHECK-NEXT: {{^}}int m1;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-include/a.h" 1{{$}}
// CHECK-NEXT: {{^}}# 50 "z.h"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-nested-include/b.h" 1{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}# 51 "z.h" 2{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/line-before-nested-include/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m2;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
