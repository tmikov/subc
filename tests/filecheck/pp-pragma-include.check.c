// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/pragma/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #pragma as the first and as the last line of a header: the first is printed after the marker
// that enters the header, the last before the marker that returns from it.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/pragma/m.c"{{$}}
// CHECK-NEXT: {{^}}int m1;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/pragma/p.h" 1{{$}}
// CHECK-NEXT: {{^}}#pragma first in header{{$}}
// CHECK-NEXT: {{^}}int h;{{$}}
// CHECK-NEXT: {{^}}#pragma last in header{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/include/pragma/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m2;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
