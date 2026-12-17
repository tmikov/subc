// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/line-jump-in-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The first token of a header far from its first line: a line marker without a name.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-jump-in-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-jump-in-header/a.h" 1{{$}}
// CHECK-NEXT: {{^}}# 20{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/line-jump-in-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
