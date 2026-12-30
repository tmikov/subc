// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// A builtin that `__extension__`, `_Generic` or `__builtin_choose_expr` gives is called as one that
// is named: its arguments are checked as those of the builtin and its value is known.
// clang-format off

_Atomic int ai;
void f(double d, int *p, int n, float x) {
  (void)(__extension__(__builtin_isless))(x, p);
// CHECK: {{.*}}.c:[[@LINE-1]]:43: error: ordered compare requires two args of floating point type ('float' and 'int *')
  (void)(_Generic(0, int: __builtin_isless))(d, p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: ordered compare requires two args of floating point type ('double' and 'int *')
  (void)(__builtin_choose_expr(1, __builtin_isless, 0))(d, p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:57: error: ordered compare requires two args of floating point type ('double' and 'int *')
  (void)(__extension__ __builtin_isless)(d, p);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: ordered compare requires two args of floating point type ('double' and 'int *')
  (void)(__extension__ __atomic_load_n)(p, 9);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: warning: memory order argument to atomic operation is invalid
  (void)(__extension__ __c11_atomic_load)(p, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid)
  (void)(_Generic(0, int: __c11_atomic_load))(&ai, 0);
  (void)(__extension__ __builtin_assume_aligned)(p, 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: requested alignment is not a power of 2
  (void)(__extension__ __builtin_strlen)(n);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const char *'
  (void)(__extension__ __builtin_constant_p)(n, n);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: too many arguments to function call, expected 1, have 2
  (void)(_Generic(0, int: __builtin_add_overflow))(n, n, n);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:58: error: result argument to overflow builtin must be a pointer to a non-const integer type ('int' invalid)
  __typeof__((__extension__ __sync_fetch_and_add)(p, 1)) *q = p;
  int (*b)(int) = __extension__ __builtin_abs;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: builtin functions must be directly called
  int (*c)(int) = _Generic(0, int: __builtin_abs);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: builtin functions must be directly called
  (void)(__extension__ &__builtin_abs)(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: builtin functions must be directly called
  (void)(*_Generic(0, int: __builtin_abs))(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  __extension__ __builtin_abs;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: builtin functions must be directly called
}
_Static_assert((__extension__ __builtin_constant_p)(3), "");
_Static_assert((_Generic(0, int: __builtin_popcount))(7) == 3, "");
_Static_assert((__builtin_choose_expr(0, 0, __builtin_isnan))(1.0) == 0, "");
static int s = (__extension__ __builtin_ffs)(8);
char r[(__extension__ __builtin_classify_type)(1.0)];
__typeof__(&r) t = (char (*)[8])0;
// CHECK-NOT: {{error|warning|note}}:
