// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/markers/line-before-system-include/s %S/Inputs/include/markers/line-before-system-include/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #line directive with a file name just before an #include of a system header: the output
// takes the name before the header is entered, so the return marker names the same file.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-system-include/m.c"{{$}}
// CHECK-NEXT: {{^}}int before;{{$}}
// CHECK-NEXT: {{^}}# 100 "gen.y"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/line-before-system-include/s/s.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int s;{{$}}
// CHECK-NEXT: {{^}}# 101 "gen.y" 2{{$}}
// CHECK-NEXT: {{^}}int f(void) { return; }{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
