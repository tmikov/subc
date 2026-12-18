// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/pragma-mark/mark.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// #pragma mark is a comment: the rest of its line is not lexed (a quote or the start of a comment
// in it means nothing, a backslash at the end continues it), and -E prints nothing for it, nor for
// _Pragma("mark x"). Every declaration keeps the line it has in the source: `line` is on line 15,
// after the three lines of the continued directive. #pragma pack(1) is printed.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK-NOT: {{^#pragma mark}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/pragma-mark/mark.c"{{$}}
// CHECK-NEXT: {{^}}int a;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int b;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int c;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int d;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int e;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int f;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int line = 15;{{$}}
// The printer leaves two spaces where the _Pragma("mark x") between `g` and `h` was dropped.
// CHECK-NEXT: {{^}}int g  h;{{$}}
// CHECK-NEXT: {{^}}#pragma pack(1){{$}}
// CHECK-NEXT: {{^}}int i;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
