// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu -isystem %S/Inputs/expr-constraints-system "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic-errors; echo END; } | %filecheck %s

// In a system header every warning about the constraints of operators and the conversions is
// dropped, the errors by default included; the errors remain, typo correction too.
// clang-format off
#include <constraints-system.h>
int user = sizeof(sys_p = sys_lp);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:19:27: error: assigning to 'struct sys_S' from incompatible type 'int'
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:20:21: error: use of undeclared identifier 'sys_undecl'
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:21:27: error: no member named 'mm' in 'struct sys_S'
// CHECK-NEXT: {{.*}}.c:7:25: warning: incompatible pointer types assigning to 'int *' from 'long *'
// CHECK-NEXT: {{.*}}.c:7:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:19:27: error: assigning to 'struct sys_S' from incompatible type 'int'
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:20:21: error: use of undeclared identifier 'sys_undecl'
// CHECK-NEXT: {{.*}}/Inputs/expr-constraints-system/constraints-system.h:21:27: error: no member named 'mm' in 'struct sys_S'
// CHECK-NEXT: {{.*}}.c:7:25: error: incompatible pointer types assigning to 'int *' from 'long *'
// CHECK-NEXT: {{.*}}.c:7:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}END{{$}}
