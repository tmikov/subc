// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/same-header-twice/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The same header included twice: each inclusion is entered and left.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/same-header-twice/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/same-header-twice/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/same-header-twice/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/same-header-twice/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/same-header-twice/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
