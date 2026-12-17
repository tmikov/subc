// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/leading-space/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// White space before the first token of a header is printed after the enter marker.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/leading-space/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/leading-space/a.h" 1{{$}}
// CHECK-NEXT: {{^}}    int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/leading-space/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
