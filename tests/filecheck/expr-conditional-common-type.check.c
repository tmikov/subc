// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The type of a conditional operator, as Clang spells it: of two pointers (or structures) of the
// same type what the spellings of both have in common, of two pointers to differently qualified
// types that of the second operand with the qualifiers of both.
// clang-format off
typedef int T; typedef T U; typedef int V; typedef T *PT; typedef const int CT; typedef const T CU;
struct S { int a; } s; typedef struct S R; typedef struct S Q; typedef void W;
T t2[2], *tp; int i2[2], *ip, i; U *up; V *wp; PT pt; const int *cip; const T *ctp; CT *kp; CU *kup;
int a0[] = {(1 ? t2 : (int *)0) * s, (1 ? t2 : i2) * s, (1 ? t2 : &i) * s, (1 ? i2 : t2) * s};
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:33: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:90: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int a1[] = {(1 ? tp : &i) * s, (1 ? up : tp) * s, (1 ? tp : up) * s, (1 ? up : wp) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('T *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: invalid operands to binary expression ('T *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int a2[] = {(1 ? pt : tp) * s, (1 ? pt : ip) * s, (1 ? pt : pt) * s, (1 ? tp : t2) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid operands to binary expression ('T *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: invalid operands to binary expression ('PT' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: error: invalid operands to binary expression ('T *' (aka 'int *') and 'struct S'){{$}}
// Null pointer constants have no part in it, and `void *` has the other's qualifiers.
int a3[] = {(1 ? up : 0) * s, (1 ? (void *)0 : up) * s, (1 ? (W *)1 : ctp) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: invalid operands to binary expression ('U *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: invalid operands to binary expression ('U *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: error: invalid operands to binary expression ('const W *' (aka 'const void *') and 'struct S'){{$}}
// Qualifiers.
int b0[] = {(1 ? ip : ctp) * s, (1 ? ctp : ip) * s, (1 ? tp : cip) * s, (1 ? cip : tp) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: invalid operands to binary expression ('const int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: invalid operands to binary expression ('const T *' (aka 'const int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: invalid operands to binary expression ('const T *' (aka 'const int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:88: error: invalid operands to binary expression ('const int *' and 'struct S'){{$}}
int b1[] = {(1 ? ctp : cip) * s, (1 ? kp : cip) * s, (1 ? kup : ctp) * s, (1 ? kup : kup) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: invalid operands to binary expression ('const int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: invalid operands to binary expression ('const int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: invalid operands to binary expression ('const T *' (aka 'const int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:91: error: invalid operands to binary expression ('CU *' (aka 'const int *') and 'struct S'){{$}}
int b2[] = {(1 ? kp : tp) * s, (1 ? up : kp) * s, (1 ? (volatile U *)1 : ctp) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid operands to binary expression ('const int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('const U *' (aka 'const int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: invalid operands to binary expression ('const volatile U *' (aka 'const volatile int *') and 'struct S'){{$}}
// Under pointers, arrays, functions and atomic types.
T **tpp; int **ipp; PT *ptp; T (*ta)[2]; int (*ia)[2]; typedef T A[2]; A *aa; const A *caa;
int c0[] = {(1 ? tpp : ipp) * s, (1 ? ptp : tpp) * s, (1 ? ta : ia) * s, (1 ? aa : ta) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: invalid operands to binary expression ('int **' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: invalid operands to binary expression ('T **' (aka 'int **') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: invalid operands to binary expression ('int (*)[2]' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:88: error: invalid operands to binary expression ('T (*)[2]' (aka 'int (*)[2]') and 'struct S'){{$}}
int c1[] = {(1 ? caa : (const T (*)[2])1) * s, (1 ? aa : aa) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: invalid operands to binary expression ('const T (*)[2]' (aka 'const int (*)[2]') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: invalid operands to binary expression ('A *' (aka 'int (*)[2]') and 'struct S'){{$}}
int c3[] = {(1 ? (_Atomic(T) *)1 : (_Atomic(int) *)1) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: invalid operands to binary expression ('_Atomic(int) *' and 'struct S'){{$}}
typedef int F(T, T *const); F *f; int (*g)(int, T *); T *(*h)(T); int *(*k)(T); T (*n)();
int (*o)();
int c2[] = {(1 ? f : g) * s, (1 ? g : f) * s, (1 ? h : k) * s, (1 ? n : o) * s, (1 ? f : f) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: invalid operands to binary expression ('int (*)(int, T *)' (aka 'int (*)(int, int *)') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: invalid operands to binary expression ('int (*)(int, T *)' (aka 'int (*)(int, int *)') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: invalid operands to binary expression ('int *(*)(T)' (aka 'int *(*)(int)') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: error: invalid operands to binary expression ('int (*)()' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:93: error: invalid operands to binary expression ('F *' (aka 'int (*)(int, int *const)') and 'struct S'){{$}}
// Structures and `void`.
R r; Q q; const R cr; const W *cw;
int e0[] = {(1 ? r : s) * s, (1 ? r : q) * s, (1 ? r : cr) * s, (1 ? (R *)1 : (Q *)1) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: invalid operands to binary expression ('struct S' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: invalid operands to binary expression ('struct S' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: invalid operands to binary expression ('R' (aka 'struct S') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:87: error: invalid operands to binary expression ('struct S *' and 'struct S'){{$}}
int e1[] = {(1 ? (W)0 : (W)1) * s, (1 ? (W)0 : (void)1) * s, (1 ? (W)0 : 1) * s, (1 ? 1 : *cw) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: invalid operands to binary expression ('W' (aka 'void') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: invalid operands to binary expression ('void' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: invalid operands to binary expression ('W' (aka 'void') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:91: warning: ISO C does not allow indirection on operand of type 'const W *' (aka 'const void *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:96: error: invalid operands to binary expression ('const W' (aka 'const void') and 'struct S'){{$}}
// Without the middle operand.
int f0[] = {(tp ?: ip) * s, (up ?: tp) * s, (ctp ?: ip) * s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid operands to binary expression ('T *' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: invalid operands to binary expression ('const T *' (aka 'const int *') and 'struct S'){{$}}
// The alignment of a typedef name that only one has is lost.
typedef int A8 __attribute__((aligned(8))); typedef A8 A9;
typedef int B8 __attribute__((aligned(8)));
A8 *a8; A9 *a9; B8 *b8;
_Static_assert(__alignof__(*(1 ? a8 : a9)) == 8, "both");
_Static_assert(__alignof__(*(1 ? a8 : b8)) == 4, "two names");
_Static_assert(__alignof__(*(1 ? a8 : ip)) == 4, "one");
_Static_assert(__alignof__(*(1 ? a8 : cip)) == 8, "the second operand");
// CHECK-NEXT: {{^}}END{{$}}
