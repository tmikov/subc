// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s 2>&1; } | %filecheck %s

// No layout assertion is written for a translation unit with an error, and the exit status is
// the compilation's.

struct S { int a; };
int y = undeclared;
// CHECK-NOT: subc-assertions
// CHECK: :[[@LINE-2]]:9: error: use of undeclared identifier 'undeclared'
// CHECK-NOT: subc-assertions
