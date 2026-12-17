// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/backslash-at-end/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A header ending in a backslash without a new-line: the lexer takes the backslash for a
// line splice, as in a single file, and it is not printed.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/backslash-at-end/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/markers/backslash-at-end/a.h" 1{{$}}
// CHECK-NEXT: {{^}}int a; {{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/backslash-at-end/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
