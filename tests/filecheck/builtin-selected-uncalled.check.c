// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// A builtin function that `__extension__`, `_Generic` or `__builtin_choose_expr` gives is, as one
// that is named, a function to call and nothing else: no operator takes it.
// clang-format off

void f(int n) {
  (void)(&__builtin_abs)(1);
// CHECK: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  (void)(&(__extension__ __builtin_abs))(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  (void)(&_Generic(0, int: __builtin_abs))(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  (void)(&__builtin_choose_expr(1, __builtin_abs, 0))(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  (void)(*(__extension__ __builtin_abs))(1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: builtin functions must be directly called
  (void)&(__extension__ __builtin_abs);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: builtin functions must be directly called
  (void)(__extension__ __builtin_abs);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: builtin functions must be directly called
  (void)sizeof(_Generic(0, int: __builtin_abs));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: builtin functions must be directly called
  (void)sizeof __builtin_choose_expr(1, __builtin_abs, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: builtin functions must be directly called
  (void)_Alignof(__typeof__(__extension__ __builtin_abs));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: builtin functions must be directly called
  __typeof__((_Generic(0, int: __builtin_abs))) *t1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: builtin functions must be directly called
  __typeof__(__builtin_choose_expr(1, __builtin_abs, 0)) *t2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: builtin functions must be directly called
  !(__extension__ __builtin_abs);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:4: error: builtin functions must be directly called
  (void)((__extension__ __builtin_abs) == 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: builtin functions must be directly called
  (void)((__extension__ __builtin_abs) ? 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: builtin functions must be directly called
  (void)(n, _Generic(0, int: __builtin_abs));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: builtin functions must be directly called
  (void)(long)__builtin_choose_expr(1, __builtin_abs, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: builtin functions must be directly called
  (void)((__extension__ __builtin_abs) + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: builtin functions must be directly called
  if (_Generic(0, int: __builtin_abs)) n = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: builtin functions must be directly called
  // A function of the C library is one like any other.
  (void)(&(__extension__ __builtin_choose_expr(1, f, 0)))(1);
  (void)(&(_Generic(0, int: __builtin_abs(1), default: 0)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: cannot take the address of an rvalue of type 'int'
}
// CHECK-NOT: {{error|warning|note}}:
