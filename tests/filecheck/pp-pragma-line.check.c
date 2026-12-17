// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A #pragma on the line right after a #line directive: the marker before the pragma line
// names the line and the file that the directive gives.
int a;
#line 100 "x.c"
#pragma after line
int y;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}pp-pragma-line.check.c"{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^}}# 100 "x.c"{{$}}
// CHECK-NEXT: {{^}}#pragma after line{{$}}
// CHECK-NEXT: {{^}}int y;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
