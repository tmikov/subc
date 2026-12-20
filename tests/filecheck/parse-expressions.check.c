// RUN: { o() { echo "== $*"; %subc -fsyntax-only "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s

// Expressions in array bounds through the driver: the diagnostics of operand types and of
// `sizeof` and `_Alignof`, by default and under -pedantic (`__alignof__` of an expression is
// silent in both).
// clang-format off
int a[sizeof(int) + _Alignof(1)];
int b[__alignof__ 1];
int c[sizeof(void)];
int d[(int)(~1.0)];
int e[(int)(1.0 % 2)];
int f[sizeof(int[])];
int g[1 ? 2 : 3];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK: {{.*}}.c:7:21: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK: {{.*}}.c:10:13: error: invalid argument type 'double' to unary expression
// CHECK: {{.*}}.c:11:17: error: invalid operands to binary expression ('double' and 'int')
// CHECK: {{.*}}.c:12:7: error: invalid application of 'sizeof' to an incomplete type 'int[]'
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK: {{.*}}.c:7:21: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NOT: :8:
// CHECK: {{.*}}.c:9:7: warning: invalid application of 'sizeof' to a void type
// CHECK: {{.*}}.c:10:13: error: invalid argument type 'double' to unary expression
// CHECK: {{.*}}.c:11:17: error: invalid operands to binary expression ('double' and 'int')
// CHECK: {{.*}}.c:12:7: error: invalid application of 'sizeof' to an incomplete type 'int[]'
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
