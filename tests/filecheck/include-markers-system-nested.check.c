// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/markers/system-nested/s %S/Inputs/include/markers/system-nested/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// Nested system headers: every marker while the output is in one ends with 3.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/system-nested/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/system-nested/s/e2.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/system-nested/s/e2b.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int e2b;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/system-nested/s/e2.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/system-nested/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
