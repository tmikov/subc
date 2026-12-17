// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/header-without-tokens/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header without tokens gets no markers.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/header-without-tokens/m.c"{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int c;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
