// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/ends-nested/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The output ends two headers deep: a return marker for each at the end.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/ends-nested/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/ends-nested/a.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/ends-nested/b.h" 1{{$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/ends-nested/a.h" 2{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/ends-nested/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
