// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/markers/line-jump-in-system-header/s %S/Inputs/include/markers/line-jump-in-system-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// As include-markers-line-jump-in-header, in a system header: a marker without a name gets no
// flag.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-jump-in-system-header/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-jump-in-system-header/s/t.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 20{{$}}
// CHECK-NEXT: {{^}}int t;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/line-jump-in-system-header/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
