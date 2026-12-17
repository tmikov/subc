// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/pragma-system/sys %S/Inputs/include/pragma-system/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #pragma line and a _Pragma in the middle of a line in a system header: the marker that
// enters the header has the flag 3, the pragmas are printed, and the markers that bring the
// rest of the line back have no file name, so the output stays in the system header.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/pragma-system/m.c"{{$}}
// CHECK-NEXT: {{^}}int m1;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/pragma-system/sys/s.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int s1;{{$}}
// CHECK-NEXT: {{^}}#pragma sys p{{$}}
// CHECK-NEXT: {{^}}int s2; {{$}}
// CHECK-NEXT: {{^}}# 3{{$}}
// CHECK-NEXT: {{^}}#pragma sys q{{$}}
// CHECK-NEXT: {{^}}# 3{{$}}
// CHECK-NEXT: {{^}} int s3;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/include/pragma-system/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m2;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
