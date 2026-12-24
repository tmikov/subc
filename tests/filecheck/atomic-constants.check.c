// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Atomic objects and values of atomic types where a constant is needed. A `const` atomic object
// whose value is known folds as one of its value type; the size of an array and an enumerator are
// of the type it holds, but the width of a bit-field and an array designator are not read, so an
// atomic object is none, as in Clang.
// clang-format off
struct S { int a[4]; }; enum E { A = 2 }; int fn(void); int x; extern int ni; extern int *np;
const _Atomic int k = 3; const _Atomic long kl = -1; const _Atomic _Bool kb = 1;
const _Atomic enum E ke = A; const _Atomic float kf = 2.5; int *const _Atomic kp = &x;
extern _Atomic int i; extern _Atomic(int *) p; extern _Atomic struct S s;
struct B { int f : 4; } bits;

#ifdef VALID

// Constants stored in atomic objects.
_Atomic int a1 = 5;
_Atomic int a2 = 1.5;
_Atomic(int *) a3 = &x;
_Atomic(int *) a4 = 0;
_Atomic(int *) a5 = (void *)&x;
void *_Atomic a6 = &x;
_Atomic long a7 = (long)&x;
_Atomic _Bool a8 = &x;
_Atomic(int (*)(void)) a9 = fn;
_Atomic float a10 = 1;
_Atomic double a11 = 1.5f;
_Atomic(char *) a12 = "abc";
_Atomic(_Complex double) a13 = 1;

// Constants read from them.
int b1 = k + 1;
int *b2 = kp;
_Static_assert(k == 3, "");
_Static_assert(kl == -1, "");
_Static_assert(kb, "");
_Static_assert(ke == A, "");
_Static_assert(kf == 2.5f, "");
enum { B1 = k, B2 = ke };
int b3[2] = {k, ke};
void b4(int n, int v[k], int w[i], int u[n]);
int b5 = __builtin_constant_p(k);

// GCC's classes of the types.
_Static_assert(__builtin_classify_type(i) == 1, "");
_Static_assert(__builtin_classify_type(kf) == 8, "");
_Static_assert(__builtin_classify_type(p) == 5, "");
_Static_assert(__builtin_classify_type(s) == 12, "");

#else

// Sizes of arrays.
int c1[k];
// CHECK: {{.*}}.c:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int c2[ke];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int c3[kb];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
int c4[i];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope{{$}}
int c5[s];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: size of array has non-integer type 'struct S'{{$}}
int c6[p];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: size of array has non-integer type 'int *'{{$}}
int c7[kf];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: size of array has non-integer type 'float'{{$}}
struct { int m[k]; } c8;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: variable length array folded to constant array as an extension{{$}}
struct { int m[i]; } c9;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
int c10 = sizeof(int[i]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int c11 = sizeof(int[p]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: size of array has non-integer type 'int *'{{$}}
int c12[kl];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope{{$}}

// Enumerators, bit-fields and designators.
enum { D1 = i };
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: expression is not an integer constant expression{{$}}
enum { D2 = s };
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: integer constant expression must have integer type, not 'struct S'{{$}}
enum { D3 = p };
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:13: error: integer constant expression must have integer type, not 'int *'{{$}}
struct { int f : k; } d4;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: integer constant expression must have integer type, not 'const _Atomic(int)'{{$}}
struct { int f : i; } d5;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: integer constant expression must have integer type, not '_Atomic(int)'{{$}}
struct { int f : s; } d6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: error: integer constant expression must have integer type, not '_Atomic(struct S)'{{$}}
int d7[4] = {[k] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: integer constant expression must have integer type, not 'const _Atomic(int)'{{$}}
int d8[4] = {[i] = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: integer constant expression must have integer type, not '_Atomic(int)'{{$}}

// Others.
_Static_assert(i, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(k == 4, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: static assertion failed due to requirement 'k == 4': {{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:18: note: expression evaluates to '3 == 4'{{$}}
int e1 = i;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
int e2 __attribute__((aligned(k)));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: error: 'aligned' attribute requires integer constant{{$}}
_Alignas(k + 1) int e3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: 'aligned' attribute requires integer constant{{$}}
int e4 = __builtin_choose_expr(k, 1, 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: '__builtin_choose_expr' requires a constant expression{{$}}
int e5 = __builtin_offsetof(struct S, a[i]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
int e6 = __builtin_offsetof(struct S, a[p]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: array subscript is not an integer{{$}}
_Atomic char e8 = &x;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: incompatible pointer to integer conversion initializing '_Atomic(char)' with an expression of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
int f(void); _Atomic(int) e9 = (f());
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: error: initializer element is not a compile-time constant{{$}}

#endif

// CHECK-NEXT: END
