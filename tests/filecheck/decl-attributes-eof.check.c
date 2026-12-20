// RUN: { ! %subc -fsyntax-only %s 2>&1; } | %filecheck %s

// GNU attributes with nothing after them at the end of the file: Clang's `expected external
// declaration` at the end of the file (its last new-line).
// CHECK: {{.*}}.c:[[@LINE+3]]:21: error: expected external declaration
// CHECK-NOT: error
int a;
__attribute__((foo))
