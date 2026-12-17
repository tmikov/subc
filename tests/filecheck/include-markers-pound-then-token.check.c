// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/pound-then-token/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A # made by a macro first in a header: the header is entered at its next line.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/pound-then-token/m.c"{{$}}
// CHECK-NEXT: {{^}}int m; #{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/pound-then-token/a.h" 1{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/pound-then-token/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
