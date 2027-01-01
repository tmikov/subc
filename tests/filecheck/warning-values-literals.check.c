// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1; } | grep -E '(warning|error):' | grep -v 'left operand of comma' | sort -s -t: -k2,2n -k3,3n | %filecheck %s

// What the warnings about a value take for the value of an expression with a compound literal in
// it, or a constant object: Clang 18 evaluates the initializer of a literal where it is read, that
// of an object once, by itself.

extern int arr[4], g(void);
struct S {
  int a, b;
};
#define P(x) __builtin_constant_p(x)
// 1 where a constant is required, 0 for a warning.
#define DIFFERS(n) P(__builtin_object_size(arr + P(n), 0))

// In a choice by `__builtin_constant_p` no side effect is passed over, in a literal neither.
int choice(int n, signed char x) {
  static char b[4];
  n = arr[P(1) ? (int){(g(), 7)} : 1];
  n = arr[P(1) ? (int){(n, -1)} : 0];
  signed char c = 1 + (P(1) ? (int){(g(), 300)} : 1);
  n = arr[P(1) ? ((struct S){(g(), -1)}).a : 0];
  n = arr[P(1) ? ((struct S){-1, g()}).a : 0];
  n = b[(long){P(n++) ? (x < 1) : (1 / 0, 'a')}];
// CHECK: :[[@LINE-1]]:38: warning: division by zero is undefined
  n = arr[(int){P(1) ? (g(), 7) : 0}];
  n = arr[(int){(int){P(1) ? (g(), 7) : 0}}];
  n = arr[P(1) ? (int){(int){(g(), 7)}} : 0];
  n = arr[P(1) ? 1 + ((0, (int){(n, 6)})) : 0];
  return c + n;
}

// What is not in a choice, or has no side effect.
int passed(int n) {
  n = arr[(int){(g(), 7)}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(int){(int){(g(), 7)}}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(g(), (int){7})];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[((struct S){(g(), -1)}).a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -1 is before the beginning of the array
  n = arr[((struct S){-1, (g(), 1)}).a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -1 is before the beginning of the array
  n = arr[((struct S){-1, g()}).a];
  n = arr[P(1) ? (int){7} : 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? ((struct S){1, 8}).b : 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[P(n++) ? 1 : (int){9}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 9 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? 7 : (int){(g(), 1)}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  signed char c = (int){(n, 300)};
// CHECK-NEXT: :[[@LINE-1]]:19: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
  return n << (int){40} << (int){(g(), 40)} << (c, (int){41});
// CHECK-NEXT: :[[@LINE-1]]:12: warning: shift count >= width of type
}

// A cast to `void` has no value to miss: what is in it is passed over there too.
int cast(int n) {
  n = arr[P(1) ? ((void)n, 7) : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? ((void)g(), 7) : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? ((void)n++, 7) : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? (((void)n), 7) : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? (n ? (void)n : (void)0, 7) : 0];
  n = arr[P(1) ? ((1 ? (void)n : (void)0), 7) : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? ((g(), (void)n), 7) : 0];
  n = arr[P(1) ? (int){((void)n, 7)} : 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? ((void)n, P(1) + 6) : 0];
  n = arr[P(((void)n, 7)) ? 1 : 7];
  n = n << (P(1) ? ((void)n, 40) : 0);
  return n;
}

// The value for a warning is not that where a constant is required.
int differs(int n) {
  n = arr[(int){P(__builtin_object_size(arr + P(n), 0)) ? n : 7}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = n << (int){DIFFERS(n) * 40};
  n = n / (int){!DIFFERS(n)};
  n = arr[(int){DIFFERS(n) + 6}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[((struct S){DIFFERS(n) + 6, DIFFERS(n) + 7}).b];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(g(), (int){P(0 && g()) ? 7 : 1})];
  n = arr[(g(), (int){P(0 && g()) ? 1 : 7})];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(int){(g(), P(0 && g()) ? 1 : 7)}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[((struct S){(g(), 1), P(1) ? 1 : 7}).b];
  n = arr[((struct S){P(1) ? 7 : 1, (g(), 1)}).a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(int){(int){DIFFERS(n) + 6}}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[(g(), (int){(int){P(1) + 7}})];
  n = arr[(0, (int){DIFFERS(n) + 6})];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[P(n++) ? 1 : (int){DIFFERS(n) + 6}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[P(1) ? (int){DIFFERS(n) + 6} : 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[((struct S){.a = 1, .b = (g(), P(1) + 7)}).b];
  n = arr[(int){P(n)}];
  n = arr[(int){P(n) + 7}];
  return n;
}

// An object of a block has the value of its initializer where no constant is required.
unsigned long mask(int h) {
  const int w = P(h) ? 8 : 64;
  return P(h) ? (1UL << w) - 1 : ~0UL;
}
int local(int n) {
  const int d = P(n) ? 1 : 7, z = P(n) ? 3 : 40, q = P(n), v = P(n) ? 3 : 300, e = DIFFERS(n) + 6;
  const struct S s = {P(n) ? 1 : 7, 7}, t = (struct S){DIFFERS(n) + 6, 7};
  const int a[2] = {DIFFERS(n) + 6, 7};
  const int one = P(1) + 6, effects = P(n++) + 7, comma = (g(), 7), choose = P(1) ? (g(), 7) : 1;
  n = arr[d];
  n = n << z;
  n = n / q;
  signed char c = v;
  n = arr[s.b];
  n = arr[e];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[t.a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[t.b];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[a[0]];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[a[1]];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[one];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[effects];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[comma];
  n = arr[choose];
  n = arr[(g(), one)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(g(), e)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  n = arr[(int){e}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  const int copy = d;
  n = arr[copy];
  for (const int i = P(n) ? 1 : 7; n; n = 0)
    n = arr[i];
  return c + n;
}

// One that is static has that of a required constant.
int stat(int n) {
  static const int d = P(n) ? 1 : 7, e = DIFFERS(n) + 6;
  static const struct S s = {DIFFERS(n) + 6, 7}, t = (struct S){DIFFERS(n) + 6, 7};
  n = arr[d];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[e];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[s.a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[t.a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(g(), t.a)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  return n;
}
const struct S file = {P(g()) ? 1 : 7, P(arr[0]) ? 2 : 8};
const struct S *const pointer = &(const struct S){P(arr[0]) ? 1 : 7, 9};
int files(int n) {
  n = arr[file.a];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[file.b];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[pointer->a];
  n = arr[pointer->b];
  return n;
}

// Clang asks for the value of an index before its conversions, which that of an atomic object needs.
int atomic(int n) {
  const _Atomic int k = 7;
  n = arr[k];
  n = arr[(k)];
  n = arr[k + 0];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(int){k}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  return n << (k + 40);
// CHECK-NEXT: :[[@LINE-1]]:12: warning: shift count >= width of type
}
// CHECK-NOT: {{.}}
