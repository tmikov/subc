// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/sibling-headers/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// Two headers in a row: the return marker between them is one for a file passed through.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/sibling-headers/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/sibling-headers/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/sibling-headers/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/sibling-headers/b.h" 1{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/sibling-headers/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
