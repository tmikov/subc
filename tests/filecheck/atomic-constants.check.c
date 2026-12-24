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

// Elements and members, holes among them, and whole objects copied.
const _Atomic int m1[4] = {1, 2, [3] = 4};
_Static_assert(m1[0] == 1 && m1[1] == 2 && m1[2] == 0 && m1[3] == 4, "");
const _Atomic int m2[1000] = {[10 ... 900] = 7};
_Static_assert(m2[9] == 0 && m2[10] == 7 && m2[900] == 7 && m2[901] == 0, "");
const _Atomic char m3[2] = {300, -1};
_Static_assert(m3[0] == 44 && m3[1] == (char)-1, "");
int *const _Atomic m4[2] = {&x, 0};
int *m5 = m4[0], *m6 = m4[1];
const _Atomic(_Complex double) m7[2] = {3, 1.5};
_Static_assert(m7[0] == 3 && m7[1] == 1.5, "");
const _Atomic float m8[2] = {1, 2.5};
_Static_assert(m8[1] == 2.5f, "");
const struct { char c; _Atomic int m; union { _Atomic long l; int i; } u; _Atomic short a[2]; }
    n1 = {1, 2, {-3}, {4}};
_Static_assert(n1.c == 1 && n1.m == 2 && n1.u.l == -3 && n1.a[0] == 4 && n1.a[1] == 0, "");
int n2 = n1.m + n1.a[0];
int *n3 = (int[]){1, 2} + 1;
struct P { int a, b; };
const _Atomic struct P o1 = (struct P){1, 2};
const struct P o2 = o1;
_Static_assert(o2.a == 1 && o2.b == 2, "");
const _Atomic struct P o3[3] = {(struct P){1, 2}, [2] = (struct P){3, 4}};
const struct P o4 = o3[2], o5 = o3[1], o6[1] = {o3[0]};
_Static_assert(o4.a == 3 && o4.b == 4 && o5.a == 0 && o6[0].b == 2, "");
const struct { int n; _Atomic struct P m; } o7 = {1, (struct P){5, 6}}, o8 = {2};
const struct P o9 = o7.m, o10 = o8.m, o11 = (o7).m;
_Static_assert(o9.a == 5 && o9.b == 6 && o10.b == 0 && o11.a == 5, "");
const _Atomic struct P o12 = o2;
const struct P o13 = o12;
_Static_assert(o13.b == 2, "");
_Static_assert(__builtin_offsetof(struct { char c; _Atomic long m; }, m) == 8, "");
_Atomic int o14[3];
_Static_assert(&o14[2] - &o14[0] == 2, "");
long o15 = (long)&o14[1];
_Static_assert(sizeof k == 4, "");
int o16 = 0 && i, o17 = 1 || i, o18 = 1 ? 2 : i;

// Initializers that Clang rejects (their braces): the values are those of the type held.
const _Atomic(int) q1 = {5}, q2 = {};
_Static_assert(q1 == 5 && q2 == 0, "");
const _Atomic(_Complex double) q4 = {3};
_Static_assert(q4 == 3, "");
int *const _Atomic q6 = {&x};
int *q7 = q6;
const _Atomic(struct P) r1 = {1, 2}, r2 = {}, r3 = {.b = 3};
const struct P r4 = r1, r5 = r2, r6 = r3;
_Static_assert(r4.a == 1 && r4.b == 2 && r5.a == 0 && r6.a == 0 && r6.b == 3, "");
const _Atomic(struct P) r7[4] = {{1, 2}, 3, 4, [3].b = 5};
const struct P r8 = r7[0], r9 = r7[1], r10 = r7[2], r11 = r7[3];
_Static_assert(r8.b == 2 && r9.a == 3 && r9.b == 4 && r10.a == 0 && r11.a == 0 && r11.b == 5, "");
const _Atomic(struct P) r12[3] = {[0 ... 2] = {1, 2}};
const struct P r13[2] = {r12[1], r12[2]};
_Static_assert(r13[1].b == 2, "");
const struct { char c; _Atomic(struct P) m; int n; } r14 = {1, 2, 3, 4};
const struct P r15 = r14.m;
_Static_assert(r15.a == 2 && r15.b == 3 && r14.n == 4, "");
const struct P r16 = (_Atomic(struct P)){7, 8};
_Static_assert(r16.b == 8, "");
_Static_assert((_Atomic(int)){9} == 9, "");

// So are casts to an atomic type, which Clang does not evaluate: integer constant expressions.
int s1[(_Atomic(int))3];
_Static_assert(sizeof s1 == 12, "");
enum { S2 = (_Atomic(int))3, S3 = (_Atomic(char))300 + 1 };
_Static_assert(S2 == 3 && S3 == 45, "");
struct { int f : (_Atomic(int))3; } s4;
_Static_assert((_Atomic(int))3 == 3, "");
_Alignas((_Atomic(int))8) int s5;
int s6[4] = {[(_Atomic(int))2] = 1};
int s7 = __builtin_choose_expr((_Atomic(int))1, 2, 3);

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

// Braces around the initializer of an element, whose value is read.
const _Atomic(int) f1[3] = {{1}, 2, {}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: warning: braces around scalar initializer{{$}}
_Static_assert(f1[0] == 1 && f1[1] == 2 && f1[2] == 0, "");
const _Atomic(_Complex double) f2[2] = {{}, {4}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: warning: braces around scalar initializer{{$}}
_Static_assert(f2[0] == 0 && f2[1] == 4, "");
const _Atomic(_Complex double) f3 = {1, 2}, f4[1] = {{3, 4}};
_Static_assert(f3 != 1 && f4[0] != 3, "");

// Elements and members that have no value a constant may use.
const _Atomic int g1[2] = {[0] = 1};
int g2 = g1[2];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: warning: array index 2 is past the end of the array (that has type 'const _Atomic(int)[2]'){{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:1: note: array 'g1' declared here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
_Static_assert(g1[i], "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: static assertion expression is not an integral constant expression{{$}}
_Atomic int g3[2] = {1, 2};
int g4 = g3[1];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
const union { _Atomic int i; float f; } g5 = {3};
_Static_assert(g5.f == 0, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:16: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
int *const _Atomic g6 = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: incompatible integer to pointer conversion initializing 'const _Atomic(int *)' with an expression of type 'int'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:25: error: initializer element is not a compile-time constant{{$}}
int *g7 = g6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
const _Atomic(long) g8[1] = {&x};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: error: incompatible pointer to integer conversion initializing 'const _Atomic(long)' with an expression of type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:30: error: initializer element is not a compile-time constant{{$}}
long g9 = g8[0];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
struct P { int a, b; };
const _Atomic(struct P) g10[1] = {[0] = (struct P){1, 2}, [0].b = 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:62: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:41: note: previous initialization is here{{$}}
const struct P g11 = g10[0];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: initializer element is not a compile-time constant{{$}}
struct Q { _Atomic(struct P) m; int n; };
int g14 = ((const struct Q){.m = (struct P){1, 2}, .m.a = 3, .n = 4}).n;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:71: error: initializer element is not a compile-time constant{{$}}
volatile const _Atomic int g12 = 1;
int g13 = g12;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}

#endif

// CHECK-NEXT: END
