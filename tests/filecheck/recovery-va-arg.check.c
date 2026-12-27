// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `va_arg` of an invalid declaration, `bad`, where `va_list` is not an array: neither that it is
// no lvalue nor its type is reported.

int bad[nope]; // CHECK: {{.*}}.c:[[@LINE]]:9: error: use of undeclared identifier 'nope'
struct S { int a; } s;
int i, arr[3];
__builtin_va_list ap;
int a1 = __builtin_va_arg(bad, int) + __builtin_va_arg((bad, i), int);
int a2 = __builtin_va_arg((i = bad), int) + __builtin_va_arg((bad, arr), int);
int a3 = __builtin_va_arg((bad, ap), int);
int a4 = __builtin_va_arg((bad, s), int) + s;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: invalid operands to binary expression ('int' and 'struct S')
int a5 = __builtin_va_arg(i, int);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{^}}END{{$}}
