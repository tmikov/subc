// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/first-token-in-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header entered from the main file, and the return to it.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/first-token-in-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/first-token-in-header/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/first-token-in-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
