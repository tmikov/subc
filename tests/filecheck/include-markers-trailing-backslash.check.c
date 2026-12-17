// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/trailing-backslash/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A stray backslash printed last in a header: a space keeps it from splicing the marker.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/trailing-backslash/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/trailing-backslash/a.h" 1{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int a; \ {{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/trailing-backslash/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
