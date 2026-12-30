// RUN: %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1 | grep "overflow in expression" | %filecheck %s
//
// Clang's evaluation for its warning about an overflow goes on after some operands without a value,
// and may have skipped a side effect then: `__builtin_constant_p` of a constant has no value any
// more, so what depends on it does not overflow. It stops after the others: nothing is said of what
// comes after them.
// clang-format off

struct O { struct { int x[4]; int y; } b[4]; };
struct S { int a, b; };
extern int ga[4];
void goesOn(int n, int *p, double x) {
  int m;
  int a0 = 1 + (n ? 2147483647 + 1 : 0);
// CHECK: {{.*}}.c:[[@LINE-1]]:32: warning: overflow in expression; result is -2147483648 with type 'int'
  m = n ? 2147483647 + __builtin_constant_p(3) : 0;
  int a1 = 1 + (n ? 2147483647 + __builtin_constant_p(3) : 0);
  int a2 = n + (2147483647 + __builtin_constant_p(3));
  int a3 = n + (2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
  int a4 = (2147483647 + __builtin_constant_p(3)) + n;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: warning: overflow in expression; result is -2147483648 with type 'int'
  int a5 = n < (2147483647 + __builtin_constant_p(3));
  int a6 = x < (double)(2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: overflow in expression; result is -2147483648 with type 'int'
  int a7 = (double)(2147483647 + __builtin_constant_p(3)) < x;
  double b1 = x + (double)(2147483647 + __builtin_constant_p(3));
  _Complex double b2 = x + (_Complex double)(2147483647 + __builtin_constant_p(3));
  int *b3 = p + (2147483647 + __builtin_constant_p(3));
  int *b4 = (2147483647 + __builtin_constant_p(3)) + p;
  int *b5 = ga + (2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: warning: overflow in expression; result is -2147483648 with type 'int'
  int *b6 = (2147483647 + __builtin_constant_p(3)) + ga;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: overflow in expression; result is -2147483648 with type 'int'
  long b7 = p - (ga + (2147483647 + __builtin_constant_p(3)));
  int c1 = -p[2147483647 + __builtin_constant_p(3)];
  int c2 = -(2147483647 + __builtin_constant_p(3))[p];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: overflow in expression; result is -2147483648 with type 'int'
  int c3 = -(n, 2147483647 + __builtin_constant_p(3));
  int c4 = !(n && (2147483647 + __builtin_constant_p(3)));
  int c5 = !(1 && (2147483647 + __builtin_constant_p(3)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
  int c6 = (n ? 1 : 2) + (2147483647 + __builtin_constant_p(3));
  int c7 = (1 ? 1 : n) + (2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
  int c8 = 1 + (1 ? 2147483647 + __builtin_constant_p(3) : 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: warning: overflow in expression; result is -2147483648 with type 'int'
  int c9 = 1 + (__builtin_constant_p(n) + (2147483647 + __builtin_constant_p(3)));
}
void stops(int n, int *p, double x) {
  int a1 = (n ?: 2147483647 + 1) + 1;
  int a2 = (n ?: 1) + (2147483647 + __builtin_constant_p(3));
  long a3 = 1 + __builtin_offsetof(struct O, b[n].x[2147483647 + 1]);
  long a4 = 1 + __builtin_offsetof(struct O, b[1].x[2147483647 + 1]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:64: warning: overflow in expression; result is -2147483648 with type 'int'
  double a5 = 1 + __builtin_fmax(x, 2147483647 + 1);
  double a6 = 1 + __builtin_fmax(2147483647 + 1, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: warning: overflow in expression; result is -2147483648 with type 'int'
  int a7 = 1 + __builtin_strcmp((char *)p, "abc" + (2147483647 + 1));
  int a8 = 1 + __builtin_expect(n, 2147483647 + 1);
}
void assignments(int n, int *p) {
  int m;
  m = 2147483647 + __builtin_constant_p(3);
  m += 2147483647 + __builtin_constant_p(3);
  m = m += 2147483647 + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: overflow in expression; result is -2147483648 with type 'int'
  (void)(m = 2147483647 + __builtin_constant_p(3));
  int a1 = (m = 2147483647 + __builtin_constant_p(3)) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
  int a2 = 1 + (m = 2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: warning: overflow in expression; result is -2147483648 with type 'int'
  int a3 = -(m = 2147483647 + __builtin_constant_p(3));
  int a4 = 1 + (m = (m = 2147483647 + __builtin_constant_p(3)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483648 with type 'int'
  int a5 = 1 + (m += 2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
  int a6 = 1 + ((m = 3) + (2147483647 + __builtin_constant_p(3)));
  int a7 = 1 + (n + (m = 2147483647 + __builtin_constant_p(3)));
  int a8 = 1 + ((m = n) ? 2147483647 + __builtin_constant_p(3) : 1);
  int a9 = 1 + (*p = 2147483647 + __builtin_constant_p(3));
  int b1 = 1 + (p[2147483647 + __builtin_constant_p(3)] = 1);
  int b2 = 1 + ((m = 2147483647 + __builtin_constant_p(3)), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
  int b3 = 1 + (long)(m = 2147483647 + __builtin_constant_p(3));
  int b4 = 1 + __extension__ (m = 2147483647 + __builtin_constant_p(3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: overflow in expression; result is -2147483648 with type 'int'
  int b5 = 1 + _Generic(0, int: (m = 2147483647 + __builtin_constant_p(3)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: warning: overflow in expression; result is -2147483648 with type 'int'
}
// The initializer of a compound literal is evaluated as what reads it is, its side effects ignored.
void inLiterals(int n) {
  int a = 1 + (((int){__builtin_constant_p(n)}) ? 1 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:66: warning: overflow in expression; result is -2147483648 with type 'int'
  int b = 1 + (((int){(int){__builtin_constant_p(n)}}) ? 1 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:73: warning: overflow in expression; result is -2147483648 with type 'int'
  int c = 1 + (((int){__builtin_constant_p(n)}) + 2147483647 + 1);
  int d = 1 + (((int){__builtin_constant_p(n++)}) ? 1 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:68: warning: overflow in expression; result is -2147483648 with type 'int'
  int e = 1 + (((int){__builtin_constant_p(3)}) ? 2147483647 + 1 : 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:62: warning: overflow in expression; result is -2147483648 with type 'int'
  int g = 1 + (((struct { int a, b; }){1, __builtin_constant_p(n)}).a ? 1 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:88: warning: overflow in expression; result is -2147483648 with type 'int'
  int h = 1 + (((int){__builtin_constant_p(n)}) ?: 2147483647 + 1);
  int i = 1 + (((int){__builtin_constant_p(n)}) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:62: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:79: warning: overflow in expression; result is -2147483647 with type 'int'
  int j = 1 + (((int){(__builtin_constant_p(n), 3)}) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:67: warning: overflow in expression; result is -2147483648 with type 'int'
  int k = 1 + (((int){(__builtin_constant_p(n) || 1)}) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:69: warning: overflow in expression; result is -2147483648 with type 'int'
}
void sideEffectsInLiterals(int n, int *p) {
  int a = 1 + (((struct S){(n || 3), 1}.a) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:57: warning: overflow in expression; result is -2147483648 with type 'int'
  int b = 1 + (((struct S){(n || 3), 1}.b) ? 2147483647 + __builtin_constant_p(3) : 1);
  int c = 1 + (((int){(int){(n, 0)}}) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:69: warning: overflow in expression; result is -2147483647 with type 'int'
  int d = (int){(n, 2147483647)} + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'
  int e = (int){(n, 2147483647)} + __builtin_constant_p(3);
  int g = 1 + (((int){n}) ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:57: warning: overflow in expression; result is -2147483647 with type 'int'
  int h = (struct S){(n, 1), 2147483647}.b + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: overflow in expression; result is -2147483648 with type 'int'
  int i = (struct S){n, 2147483647}.b + 1;
  int j = (int){(1 / 0, 2147483647)} + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
  int k = (const int[]){(n, 2147483647), 2}[0] + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: overflow in expression; result is -2147483648 with type 'int'
  int l = (int[]){(n, 2147483647), 2}[0] + 1;
  int m = 1 + (n + ((int){2147483646 + __builtin_constant_p(3)} + 1));
  int o = 1 + (n + ((int){(__builtin_constant_p(3), 2147483647)} + 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:66: warning: overflow in expression; result is -2147483648 with type 'int'
  int q = 1 + ((int){2147483646 + __builtin_constant_p(3)} + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: warning: overflow in expression; result is -2147483648 with type 'int'
  *p = 1 + (int){(int){2147483646 + __builtin_constant_p(3)}};
}
// CHECK-NOT: overflow in
