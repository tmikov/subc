// RUN: { ! %subc -c %s 2>&1; } | %filecheck %s

// A pasted token passed to another macro.
#define NUM(s) 12 ## s
#define WRAP(x) x
int n = WRAP(NUM(zz));
// CHECK: {{.*}}.c:[[@LINE-1]]:14: error: invalid integer constant
// CHECK-NEXT: {{^}}int n = WRAP(NUM(zz));{{$}}
// CHECK-NEXT: {{^}}             ^~~{{$}}
// CHECK-NEXT: <scratch space>:2:1: note: expanded from macro 'NUM'
// CHECK-NEXT: {{^}}12zz{{$}}
// CHECK-NEXT: {{^}}^~~{{$}}
// CHECK-NOT: expanded from macro
