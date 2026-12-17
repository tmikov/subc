// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/pound-only-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header whose only token is a # made by a macro gets no markers.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/pound-only-header/m.c"{{$}}
// CHECK-NEXT: {{^}}int m; #{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/pound-only-header/m.c"{{$}}
// CHECK-NEXT: {{^}}int n;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
