// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/root-line3/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The output starts in a header included on line 3 of the main file: the first marker names
// that line.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/root-line3/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/root-line3/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/markers/root-line3/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
