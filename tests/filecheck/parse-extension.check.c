// RUN: %subc -fsyntax-only -pedantic %s 2>&1 | %filecheck %s

// `__extension__` silences the extensions of its declaration under -pedantic, and only of its
// declaration: those of the tokens the parser reads for it included.
// clang-format off
__extension__ _Complex int a;
_Complex int b;      // CHECK: {{.*}}.c:[[@LINE]]:10: warning: complex integer types are a GNU extension
__extension__ __extension__ _Complex int c; _Complex int d; // CHECK: {{.*}}.c:[[@LINE]]:54: warning: complex integer types are a GNU extension
// CHECK-NOT: {{^[^ ]+\.c:[0-9]+:[0-9]+: warning}}
