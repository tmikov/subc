// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/root-line/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The output starts in a header included after a #line in the main file: the first marker
// names the line and the file of the #include as #line gave them.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 10 "q.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/root-line/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 11 "q.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
