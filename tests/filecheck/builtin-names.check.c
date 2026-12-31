// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// The name of a function where a constant is needed: one of a builtin that can only be called, of a
// set of overloads, of any other function; and the name of a builtin as an argument, looked for
// before anything else of a call is.
// clang-format off

__attribute__((overloadable)) int ov(int);
__attribute__((overloadable)) int ov(long);
int fn(int);
void none(void);

_Static_assert(__builtin_abs, "");
// CHECK: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: builtin functions must be directly called{{$}}
_Static_assert((__builtin_abs), "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: builtin functions must be directly called{{$}}
_Static_assert(_Generic(0, default: __builtin_abs), "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: builtin functions must be directly called{{$}}
_Static_assert(ov, "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: value of type '<overloaded function type>' is not contextually convertible to 'bool'{{$}}
_Static_assert(&ov, "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: value of type '<overloaded function type>' is not contextually convertible to 'bool'{{$}}
_Static_assert(fn, "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: value of type 'int (int)' is not contextually convertible to 'bool'{{$}}
_Static_assert((fn), "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: value of type 'int (int)' is not contextually convertible to 'bool'{{$}}

// The type depends on an error.
int depends(int a[1 = 2]);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:21: error: expression is not assignable{{$}}
_Static_assert(depends, "");

int b1[__builtin_abs];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: builtin functions must be directly called{{$}}
int b2[(__builtin_abs)];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: builtin functions must be directly called{{$}}
int b3[ov];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-30]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-32]]:35: note: possible target for call{{$}}
int b4[(&ov)];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-34]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-36]]:35: note: possible target for call{{$}}
int b5[fn];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: size of array has non-integer type 'int (int)'{{$}}
void param(int a[static __builtin_abs]);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:25: error: builtin functions must be directly called{{$}}
int size = sizeof(int[__builtin_abs]);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:23: error: builtin functions must be directly called{{$}}

enum E { A = __builtin_abs, B = ov, C = fn, D = 1 };
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:14: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:33: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-46]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-48]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-5]]:41: error: integer constant expression must have integer type, not 'int (int)'{{$}}
struct S { int a : __builtin_abs; int b : ov; int c : &ov; int d : fn; };
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:20: error: integer constant expression must have integer type, not '<builtin fn type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:43: error: integer constant expression must have integer type, not '<overloaded function type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-3]]:55: error: integer constant expression must have integer type, not '<overloaded function type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-4]]:68: error: integer constant expression must have integer type, not 'int (int)'{{$}}
int designated[2] = {[__builtin_abs] = 1, [ov] = 1};
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:23: error: integer constant expression must have integer type, not '<builtin fn type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:44: error: integer constant expression must have integer type, not '<overloaded function type>'{{$}}

void constants(int i) {
  int local[3][__builtin_abs];
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:16: error: builtin functions must be directly called{{$}}
  _Static_assert(__builtin_abs, "");
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:18: error: builtin functions must be directly called{{$}}
  switch (i) {
  case __builtin_abs:
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: integer constant expression must have integer type, not '<builtin fn type>'{{$}}
  case ov:
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: integer constant expression must have integer type, not '<overloaded function type>'{{$}}
  case fn:;
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:8: error: integer constant expression must have integer type, not 'int (int)'{{$}}
  }
}

struct R { int m; };
void arguments(int *p, struct R r) {
  none(1, __builtin_abs, (__builtin_labs));
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:11: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:26: error: builtin functions must be directly called{{$}}
  r(__builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:5: error: builtin functions must be directly called{{$}}
  1(__builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:5: error: builtin functions must be directly called{{$}}
  ov(__builtin_abs, __builtin_abs, __builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:6: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:21: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-3]]:36: error: builtin functions must be directly called{{$}}
  __sync_synchronize(__builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:22: error: builtin functions must be directly called{{$}}
  __sync_synchronize(ov);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:22: error: too many arguments to function call, expected 0, have 1{{$}}
  __builtin_unreachable(1, __builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:28: error: builtin functions must be directly called{{$}}
  __builtin_classify_type(__builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:27: error: builtin functions must be directly called{{$}}
  __builtin_is_aligned(1, __builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:27: error: builtin functions must be directly called{{$}}
  __atomic_load(__builtin_abs, __builtin_abs, 1);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:17: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-2]]:32: error: builtin functions must be directly called{{$}}
  __builtin_launder(__builtin_abs);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:21: error: builtin functions must be directly called{{$}}
  __builtin_launder(__builtin_launder);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:21: error: builtin functions must be directly called{{$}}
  __builtin_launder(ov);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:21: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-105]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-107]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-4]]:3: error: non-pointer argument to '__builtin_launder' is not allowed{{$}}
  __builtin_launder(fn);
// CHECK-NEXT: {{^}}{{.*}}builtin-names.check.c:[[@LINE-1]]:3: error: function pointer argument to '__builtin_launder' is not allowed{{$}}
}
// CHECK-NOT: {{error|warning|note}}:
