// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/whitespace-only-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header with only white space and an empty macro invocation gets no markers.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/whitespace-only-header/m.c"{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int n;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
