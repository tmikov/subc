// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// Each _Pragma is printed as a #pragma line of its own; the tokens after it continue on a new
// line, brought to their source line. A # made by a macro starts the line after a pragma.
#define P(x) _Pragma(#x)
#define HASH #
int a; _Pragma("omp for") int b;
P(pack(1)) int c;
x _Pragma("p") HASH y

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}pp-pragma-op.check.c"{{$}}
// CHECK-NEXT: {{^}}int a; {{$}}
// CHECK-NEXT: {{^}}# 7{{$}}
// CHECK-NEXT: {{^}}#pragma omp for{{$}}
// CHECK-NEXT: {{^}}# 7{{$}}
// CHECK-NEXT: {{^}} int b;{{$}}
// CHECK-NEXT: {{^}}#pragma pack(1){{$}}
// CHECK-NEXT: {{^}}# 8{{$}}
// CHECK-NEXT: {{^}} int c;{{$}}
// CHECK-NEXT: {{^}}x {{$}}
// CHECK-NEXT: {{^}}# 9{{$}}
// CHECK-NEXT: {{^}}#pragma p{{$}}
// CHECK-NEXT: {{^}}# 9{{$}}
// CHECK-NEXT: {{^}} # y{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
