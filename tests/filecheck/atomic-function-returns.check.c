// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: (error|warning)' | %filecheck %s

// A function that returns an atomic type of an array or a function: one error, at the `_Atomic`,
// and the function's return type is an `int`. An array of such functions is an error of its own.
// clang-format off
typedef int A[3]; typedef int U[]; typedef int F(void); struct S { int a; };
_Atomic A a1(void);
_Atomic F a2(void);
_Atomic U a3(void);
_Atomic(int[3]) a4(void)(void);
A _Atomic *a5(void)(void);
_Atomic A (a6)(void), a7, *a8;
_Atomic F (*a9)(void);
_Atomic A a10(int x) {}
_Atomic A a11(void), a12(void)[2];
struct M { _Atomic A m1(void); _Atomic F (*m2)(void); _Atomic(A) m3(void)(void); };
void p1(_Atomic A x(void), _Atomic F (*y)(void), int z);
int s1 = sizeof(_Atomic A (void)), s2 = sizeof(_Atomic F (*)(void));
typedef _Atomic A T1(void);
// Without an error before it, the return type is checked.
_Atomic A *c1(void);
_Atomic(int) c2(void)[3];
_Atomic struct S c3(void)(void);
// Arrays of functions, and of incomplete elements.
_Atomic A d1[2];
_Atomic F d2[2];
_Atomic U d3[2];
_Atomic(F) d4[2](void);
int (*d5[2](_Atomic A x))(void);
// A pointer to a function is not invalid through a parameter; a declared function is.
extern int (*e1)(_Atomic(int[3]) y); char *e2 = &e1;
extern int (*e3)(_Atomic A y); char *e4 = &e3;
extern int e5(_Atomic A y); char *e6 = &e5;

// CHECK: {{.*}}.c:8:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:9:1: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:10:1: error: _Atomic cannot be applied to incomplete type 'U' (aka 'int[]') {{$}}
// CHECK-NEXT: {{.*}}.c:11:1: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:12:3: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:13:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:14:1: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:15:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:16:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:17:12: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:17:32: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:17:55: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:18:9: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:18:28: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:19:17: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:19:48: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:20:9: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:22:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:23:16: error: function cannot return array type '_Atomic(int)[3]'
// CHECK-NEXT: {{.*}}.c:24:20: error: function cannot return function type '_Atomic(struct S) (void)'
// CHECK-NEXT: {{.*}}.c:26:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:27:1: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:27:13: error: 'd2' declared as array of functions of type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:28:1: error: _Atomic cannot be applied to incomplete type 'U' (aka 'int[]') {{$}}
// CHECK-NEXT: {{.*}}.c:28:13: error: array has incomplete element type 'U' (aka 'int[]')
// CHECK-NEXT: {{.*}}.c:29:1: error: _Atomic cannot be applied to function type 'F' (aka 'int (void)') {{$}}
// CHECK-NEXT: {{.*}}.c:29:14: error: 'd4' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:30:13: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:30:9: error: 'd5' declared as array of functions of type 'int (*(int *))(void)'
// CHECK-NEXT: {{.*}}.c:32:18: error: _Atomic cannot be applied to array type 'int[3]' {{$}}
// CHECK-NEXT: {{.*}}.c:32:44: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int)'
// CHECK-NEXT: {{.*}}.c:33:18: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:33:38: warning: incompatible pointer types initializing 'char *' with an expression of type 'int (**)(int *)'
// CHECK-NEXT: {{.*}}.c:34:15: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NOT: {{.}}
