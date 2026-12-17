// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/ends-in-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The output ends in a header: the return marker is printed at the end.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/ends-in-header/m.c"{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/ends-in-header/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/ends-in-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
