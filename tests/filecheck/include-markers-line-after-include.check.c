// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/line-after-include/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive with a file name just after an #include: the return marker names the file
// the header was included from, and a plain marker then gives the name of the #line.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-after-include/m.c"{{$}}
// CHECK-NEXT: {{^}}int before;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-after-include/u.h" 1{{$}}
// CHECK-NEXT: {{^}}int u;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/markers/line-after-include/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 100 "gen.y"{{$}}
// CHECK-NEXT: {{^}}int f(void) { return; }{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
