// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu -isystem %S/Inputs/expr-system "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic-errors; echo END; } | %filecheck %s

// The diagnostics of expressions in a system header: every warning is dropped, the errors by
// default included (a call to an undeclared function, an unknown builtin), with and without
// -pedantic-errors; errors remain. The same expressions in the main file are reported.
// clang-format off
#include <expr-system.h>
int m1 = sizeof(main_undeclared(1));
int m2 = sizeof(__builtin_main_unknown(1));
const char *m3 = __func__;
int m4 = sizeof((union SysU)1);
int m5 = sizeof(1 = 2);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}expr-system.h:8:21: error: expression is not assignable
// CHECK-NEXT: {{.*}}expr-system-header.check.c:8:17: error: call to undeclared function 'main_undeclared'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}expr-system-header.check.c:9:17: error: use of unknown builtin '__builtin_main_unknown'
// CHECK-NEXT: {{.*}}expr-system-header.check.c:10:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}expr-system-header.check.c:12:19: error: expression is not assignable
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}expr-system.h:8:21: error: expression is not assignable
// CHECK-NEXT: {{.*}}expr-system-header.check.c:8:17: error: call to undeclared function 'main_undeclared'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}expr-system-header.check.c:9:17: error: use of unknown builtin '__builtin_main_unknown'
// CHECK-NEXT: {{.*}}expr-system-header.check.c:10:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}expr-system-header.check.c:11:17: error: cast to union type is a GNU extension
// CHECK-NEXT: {{.*}}expr-system-header.check.c:12:19: error: expression is not assignable
// CHECK-NEXT: {{^}}END{{$}}
