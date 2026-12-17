// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/pound-on-return/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A # made by a macro first after the return from a header stays on the header's line.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/pound-on-return/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/pound-on-return/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a; #{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/pound-on-return/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int n;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
