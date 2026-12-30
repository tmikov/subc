// RUN: %subc -ferror-limit=0 -fsyntax-only --target=aarch64-linux-gnu %s 2>&1 | grep "overflow in expression" | %filecheck %s
//
// A condition whose value only this compiler does not know (`long double` of AArch64): nothing is
// said of an overflow in the operand that Clang, which knows it, does not evaluate.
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
// CHECK-NOT: overflow in
