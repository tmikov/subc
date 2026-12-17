// RUN: { echo BEGIN; %subc -nostdinc -E -I %S/Inputs/include/next/d1 -I %S/Inputs/include/next/d2 -I %S/Inputs/include/next/d3 %s 2>&1; echo "status=$?"; %subc -nostdinc -E -I %S/Inputs/include/next/once/d1 -I %S/Inputs/include/next/once/d2 %S/Inputs/include/next/once/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// #include_next through a chain of three directories: d1/n.h asks for <n.h> after d1 and gets
// d2/n.h, which asks for "n.h" after d2 and gets d3/n.h. Then once/m.c includes <n.h> twice:
// once/d1/n.h has #pragma once and does #include_next of its own name, which enters
// once/d2/n.h, another file; the second #include of once/d1/n.h does nothing.
#include <n.h>
int m;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}include-next.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/d1/n.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/d2/n.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/d3/n.h" 1{{$}}
// CHECK-NEXT: {{^}}int d3;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/Inputs/include/next/d2/n.h" 2{{$}}
// CHECK-NEXT: {{^}}int d2;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/Inputs/include/next/d1/n.h" 2{{$}}
// CHECK-NEXT: {{^}}int d1;{{$}}
// CHECK-NEXT: {{^}}# 8 "{{.*}}include-next.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/once/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/once/d1/n.h" 1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/next/once/d2/n.h" 1{{$}}
// CHECK-NEXT: {{^}}int d2;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/Inputs/include/next/once/d1/n.h" 2{{$}}
// CHECK-NEXT: {{^}}int d1;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/Inputs/include/next/once/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
