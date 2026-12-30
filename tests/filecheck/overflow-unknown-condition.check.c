// RUN: %subc -ferror-limit=0 -fsyntax-only --target=aarch64-linux-gnu %s 2>&1 | grep "overflow in expression" | %filecheck %s
//
// A condition whose value only this compiler does not know (`long double` of AArch64): nothing is
// said of an overflow in the operand that Clang, which knows it, does not evaluate. So through the
// operators that Clang finds a value for, whatever the operand that is no constant is.
// clang-format off

void f(void) {
  int first = 1 + (1.0 ? 2147483647 + 1 : 0);
// CHECK: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483648 with type 'int'
  int a1 = 1 + (1.0L ? 0 : 2147483647 + 1);
  int a2 = 1 + (1.0L || 2147483647 + 1);
  int a3 = 1 + (0.0L && 2147483647 + 1);
  int a4 = 1 + (0.1L + 0.2L ? 0 : 2147483647 + 1);
  int a5 = 1 + ((1.0L > 0.5L) ? 0 : 2147483647 + 1);
  int a6 = 1 + ((1.0L > 0.5L) || 2147483647 + 1);
  int a7 = 1 + ((int)1.5L ? 0 : 2147483647 + 1);
  int a8 = 1 + (__builtin_fabsl(0.1L) ? 0 : 2147483647 + 1);
}
void operators(int n, int *p) {
  int a1 = 1 + ((1.0L || n) ? 0 : 2147483647 + 1);
  int a2 = 1 + ((0.0L && n) ? 2147483647 + 1 : 0);
  int a3 = 1 + ((n || 1.0L) ? 0 : 2147483647 + 1);
  int a4 = 1 + ((n && 0.0L) ? 2147483647 + 1 : 0);
  int a5 = 1 + (!(1.0L || n) ? 2147483647 + 1 : 0);
  int a6 = 1 + (-(1.0L || n) ? 0 : 2147483647 + 1);
  int a7 = 1 + ((1.0L ? 1 : n) ? 0 : 2147483647 + 1);
  int a8 = 1 + ((1.0L ?: n) ? 0 : 2147483647 + 1);
  int a9 = 1 + ((n, 1.0L || n) ? 0 : 2147483647 + 1);
  int b1 = 1 + ((_Bool)(1.0L || n) ? 0 : 2147483647 + 1);
  int b2 = 1 + ((1.0L || n) + 1 ? 0 : 2147483647 + 1);
  int b3 = 1 + ((1.0L || n) == 1 ? 0 : 2147483647 + 1);
  int b4 = 1 + ((1.0L || n) || 2147483647 + 1);
  int b5 = 1 + (((1.0L || n) || (0.0L && n)) ? 0 : 2147483647 + 1);
  int b6 = 1 + ((int){1.0L || n} ? 0 : 2147483647 + 1);
  int b7 = 1 + (((1.0L || n), 1) ? 0 : 2147483647 + 1);
  // Nothing was skipped: a `__builtin_constant_p` is still 1.
  int c1 = 1 + ((1.0L || n) + (2147483647 + __builtin_constant_p(3)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: overflow in expression; result is -2147483648 with type 'int'
  int c2 = 1 + ((1.0L ? 1 : n) + (2147483647 + __builtin_constant_p(3)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: overflow in expression; result is -2147483648 with type 'int'
  // One that has a value for sure, and one that has none.
  int c3 = 1 + ((1.0L || 1) ? 2147483647 + 1 : 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: overflow in expression; result is -2147483648 with type 'int'
  int c4 = 1 + ((n || n) ? 2147483647 + 1 : 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: overflow in expression; result is -2147483648 with type 'int'
}
// CHECK-NOT: overflow in
