// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/pound-before-include/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A # made by a macro after a #line directive with a file name stays on the previous output
// line, which keeps the name it had: the name of the #line is given before the header is
// entered.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/pound-before-include/m.c"{{$}}
// CHECK-NEXT: {{^}}int x; #{{$}}
// CHECK-NEXT: {{^}}# 101 "gen.y"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/pound-before-include/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 102 "gen.y" 2{{$}}
// CHECK-NEXT: {{^}}int y;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
