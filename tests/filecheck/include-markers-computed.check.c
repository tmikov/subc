// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/computed/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header named by a macro, included on the way through another header: the return to the
// including header comes back on the line after the #include.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/computed/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/computed/x.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/computed/d.h" 1{{$}}
// CHECK-NEXT: {{^}}int d;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/computed/x.h" 2{{$}}
// CHECK-NEXT: {{^}}int x;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/computed/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
