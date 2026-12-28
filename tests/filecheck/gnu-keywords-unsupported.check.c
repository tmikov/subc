// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -pedantic -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// GNU's `__auto_type`, `__thread`, `__real__` and `__imag__` are one error each, and nothing is
// said about what depends on them. Clang 18 accepts the file up to `Where they cannot be`, but for
// `__thread` in a `for`.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
int g(int);
_Complex double z;
// Declarations at file scope.
__auto_type a1 = 1, a2 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: '__auto_type' is not supported yet{{$}}
const __auto_type a3 = 1.0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: '__auto_type' is not supported yet{{$}}
static __auto_type a4 = &a1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__auto_type' is not supported yet{{$}}
int a5[sizeof a1];
__thread int t1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: '__thread' is not supported yet{{$}}
static __thread struct S { int m; } t2 = {1}, t3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__thread' is not supported yet{{$}}
extern __thread int t4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__thread' is not supported yet{{$}}
_Thread_local int t4;
int __thread t5[2] = {1, 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: '__thread' is not supported yet{{$}}
int useThread(void) { return t1 + t2.m + t3.m + t4 + t5[1]; }
double r1 = __real__ 1.0, r2[] = {__imag__ 2.0, 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: '__imag__' is not supported yet{{$}}
_Static_assert(__real__ 1 == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: '__real__' is not supported yet{{$}}
enum { E1 = __real__ 1, E2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: '__real__' is not supported yet{{$}}
int r3[E2], r4[__real__ 3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: '__real__' is not supported yet{{$}}
struct F { int bits : __real__ 2; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: '__real__' is not supported yet{{$}}
__typeof__(__real__ z) r5 = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '__real__' is not supported yet{{$}}
_Alignas(__real__ 8) int r6 __attribute__((aligned(__imag__ 1 + 8)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: '__imag__' is not supported yet{{$}}
// In blocks.
void autoTypes(int n, int (*h)(int)) {
  struct S s = {1};
  __auto_type b1 = s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  __auto_type b2 = &s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  b1.m = b2->m + (*b2).m;
  b1 = s;
  s = b1;
  __auto_type b3 = h;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  n = b3(1) + (*b3)(2);
  __auto_type b4 = "abc", b5 = "def";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  const char *p = b4;
  b4 = p + n;
  n = b4[1] + b5[0];
  static __auto_type b6 = 'a';
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__auto_type' is not supported yet{{$}}
  __auto_type b7 = (int[]){1, 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  b7[0] = b6 ? b7[1] : -b6;
  register const __auto_type __attribute__((unused)) b8 = n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: '__auto_type' is not supported yet{{$}}
  __extension__ __auto_type b9 = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: '__auto_type' is not supported yet{{$}}
  int c1[b9];
  c1[0] = sizeof b9 + _Generic(b9, int: 1, default: 2) + (int)b9;
  __typeof__(b9) c2 = b9;
  switch (b9) {
  case 1:
    if (!b9)
      return;
  }
  while (b9--)
    n += c2;
}
void threads(void) {
  static __thread int d1 = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__thread' is not supported yet{{$}}
  extern __thread int t4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__thread' is not supported yet{{$}}
  __thread extern int t1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__thread' is not supported yet{{$}}
  d1 = t1 + t4;
}
// In `for`.
void loops(int n) {
  int a[3] = {1, 2, 3};
  for (__auto_type p = a; p < a + 3; ++p)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__auto_type' is not supported yet{{$}}
    n += *p;
  for (__auto_type i = 0, j = 1; i < j; i++, --j)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__auto_type' is not supported yet{{$}}
    n += a[i];
  for (__thread int i = 0; i < 1; ++i)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__thread' is not supported yet{{$}}
    n += a[i];
  for (n = __real__ n; __imag__ n; n = __real__ n + 1)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: '__imag__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: '__real__' is not supported yet{{$}}
    ;
}
// In expressions.
double parts(_Complex double w, int n, int *p) {
  __real__ w = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__real__' is not supported yet{{$}}
  __imag__(w) += __real__ w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__imag__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: '__real__' is not supported yet{{$}}
  __real w = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__real__' is not supported yet{{$}}
  __imag w = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__imag__' is not supported yet{{$}}
  double *q = &__real__ w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: '__real__' is not supported yet{{$}}
  *q = -__imag__ w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: '__imag__' is not supported yet{{$}}
  p[__real__ n] = g(__imag__ n) + *(p + __real__ *p);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: '__imag__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: '__real__' is not supported yet{{$}}
  n = (int)__real__ w + (__real__ n ? 1 : 2) + _Generic(__real__ w, double: 1, default: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: '__real__' is not supported yet{{$}}
  n += sizeof __real__ w + sizeof(__imag__ w) + __real__ sizeof(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: '__imag__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: '__real__' is not supported yet{{$}}
  n = __extension__ __real__ n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: '__real__' is not supported yet{{$}}
  switch (__real__ n) {
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: '__real__' is not supported yet{{$}}
  case __real__ 1:
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__real__' is not supported yet{{$}}
    break;
  case __imag__ 1:
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: '__imag__' is not supported yet{{$}}
    do
      --n;
    while (__real__ n);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '__real__' is not supported yet{{$}}
  }
  if (__real__ __imag__ n)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: '__imag__' is not supported yet{{$}}
    n = !__real__ n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__real__' is not supported yet{{$}}
  return __real__ w * __imag__ w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: '__real__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: '__imag__' is not supported yet{{$}}
}
// Where they cannot be.
typedef __auto_type T;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: '__auto_type' is not supported yet{{$}}
T m1 = 1;
int m2 = m1.a;
__auto_type m3(__auto_type p, __thread int q);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: '__auto_type' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: '__auto_type' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: '__thread' is not supported yet{{$}}
struct M { __auto_type a; __thread int b; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '__auto_type' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: '__thread' is not supported yet{{$}}
void misused(int n) {
  __thread int e1 = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__thread' is not supported yet{{$}}
  e1 = m3(n, sizeof(__auto_type)) + (__auto_type)n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: '__auto_type' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: '__auto_type' is not supported yet{{$}}
  __auto_type e2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: '__auto_type' is not supported yet{{$}}
  e2.m = 1;
}
// CHECK-NEXT: {{^}}END{{$}}
