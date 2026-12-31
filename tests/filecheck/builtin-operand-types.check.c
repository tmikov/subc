// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | grep -v 'result unused'; echo END; } | %filecheck %s

// The arguments of the comparisons of floating values (`__builtin_isless`), which are converted to
// their common type, and of the arithmetic with a check for overflow (`__builtin_add_overflow`),
// two integers and the address of one: their numbers and their types, with Clang's errors. None of
// the calls is a constant.
// clang-format off
enum E { A }; struct S { int a; } s; struct I; extern struct I inc; float fa[3]; void g(void);
// CHECK: BEGIN
void compared(float x, double d, int i, _Complex float cf, void *p, _Atomic float af, enum E e, char c) {
  __builtin_isgreater();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: too few arguments to function call, expected 2, have 0{{$}}
  __builtin_isgreater(x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: error: too few arguments to function call, expected 2, have 1{{$}}
  __builtin_isgreaterequal(x, x, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: error: too many arguments to function call, expected 2, have 3{{$}}
  __builtin_isless(i, c);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: ordered compare requires two args of floating point type ('int' and 'int'){{$}}
  __builtin_isless(e, A);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: ordered compare requires two args of floating point type ('unsigned int' and 'unsigned int'){{$}}
  __builtin_islessequal(p, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('void *' and 'float'){{$}}
  __builtin_islessgreater(x, s);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: ordered compare requires two args of floating point type ('float' and 'struct S'){{$}}
  __builtin_isunordered(cf, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('_Complex float' and 'float'){{$}}
  __builtin_isunordered(x, g());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('float' and 'void'){{$}}
  __builtin_isunordered(fa, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('float *' and 'float'){{$}}
  __builtin_isunordered(g, x);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('void (*)(void)' and 'float'){{$}}
  __builtin_isunordered(x, inc);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('float' and 'struct I'){{$}}
  __builtin_isunordered("a", 1.0f);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: ordered compare requires two args of floating point type ('char *' and 'float'){{$}}
  __builtin_isunordered(x, d);
  __builtin_isunordered(af, i);
  __builtin_isunordered(c, 1.0L);
}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:3: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:3: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:3: warning: ignoring return value of function declared with const attribute{{$}}
void rounded(void) {
  __builtin_isless(2147483647, 1.0f);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: warning: ignoring return value of function declared with const attribute{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:20: warning: implicit conversion from 'int' to 'float' changes value from 2147483647 to 2147483648{{$}}
}
void overflowed(float x, void *p, char c, _Bool b, _Atomic int ai, enum E e, const int *cp, double *dp,
                _Atomic int *ap, volatile int *vp) {
  int k, m[2];
  __builtin_add_overflow();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: too few arguments to function call, expected 3, have 0{{$}}
  __builtin_sub_overflow(1, 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: error: too few arguments to function call, expected 3, have 2{{$}}
  __builtin_mul_overflow(1, 2, &k, 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: error: too many arguments to function call, expected 3, have 4{{$}}
  __builtin_add_overflow(x, 1, &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: operand argument to overflow builtin must be an integer type ('float' invalid){{$}}
  __builtin_sub_overflow(1, p, &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: operand argument to overflow builtin must be an integer type ('void *' invalid){{$}}
  __builtin_mul_overflow(s, 1, &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: operand argument to overflow builtin must be an integer type ('struct S' invalid){{$}}
  __builtin_add_overflow(1, g(), &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: operand argument to overflow builtin must be an integer type ('void' invalid){{$}}
  __builtin_add_overflow(g, 1, &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: operand argument to overflow builtin must be an integer type ('void (*)(void)' invalid){{$}}
  __builtin_add_overflow(inc, 1, &k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: operand argument to overflow builtin must be an integer type ('struct I' invalid){{$}}
  __builtin_add_overflow(1, 2, k);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('int' invalid){{$}}
  __builtin_add_overflow(1, 2, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('int' invalid){{$}}
  __builtin_add_overflow(1, 2, cp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('const int *' invalid){{$}}
  __builtin_add_overflow(1, 2, dp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('double *' invalid){{$}}
  __builtin_add_overflow(1, 2, ap);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('_Atomic(int) *' invalid){{$}}
  __builtin_add_overflow(1, 2, p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('void *' invalid){{$}}
  __builtin_add_overflow(1, 2, g);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: result argument to overflow builtin must be a pointer to a non-const integer type ('void (*)(void)' invalid){{$}}
  __builtin_add_overflow(c, b, &k);
  __builtin_sub_overflow(e, ai, &e);
  __builtin_mul_overflow(1, 2ULL, &b);
  __builtin_mul_overflow(1, 2, vp);
  __builtin_mul_overflow(1, 2, m);
}
_Static_assert(__builtin_isless(1.0f, 2.0f), "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(__builtin_add_overflow(1, 2, (int *)0) == 0, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(sizeof(__builtin_isless(1, 2.0f)) == sizeof(int) && sizeof(__builtin_add_overflow(1, 2, (char *)0)) == 1, "");
int e1 = __builtin_isgreater(1.0, 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: END
