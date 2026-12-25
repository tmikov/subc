// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -w -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -w -fsyntax-only %s
// RUN: { ! %subc --target=x86_64-linux-gnu -DERRORS -fsyntax-only %s 2>&1; } | %filecheck %s

// The alignment an `aligned` typedef gives a type makes it no other type, wherever types must be
// the same. GCC 13 and Clang 18 accept what is outside `ERRORS` with `-w`.

#define ALIGNED(n) __attribute__((aligned(n)))
#define SAME(e, v) _Static_assert((e) == (v), #e)

typedef int A ALIGNED(2);
typedef int A1 ALIGNED(1);
typedef int A8 ALIGNED(8);
typedef const int CA ALIGNED(2);
typedef const A CB;
typedef unsigned U ALIGNED(2);
typedef int T[2] ALIGNED(8);
typedef const int CT[2] ALIGNED(8);
struct S {
  int a;
};
typedef struct S AS ALIGNED(16);
typedef struct S LS ALIGNED(2);
union W {
  int i;
  float f;
};
typedef union W AW ALIGNED(16);

#ifndef ERRORS

// An array initialized from a compound literal: the element types, qualified or not, the array
// types, several dimensions, records and pointers. The declared type stays.
A a1[2] = (int[2]){1, 2};
int a2[2] = (A[2]){1, 2};
T a3 = (int[2]){1, 2};
int a4[2] = (T){1, 2};
A a5[] = (int[2]){1, 2};
int a6[] = (A[2]){1, 2};
CA a7[2] = (const int[2]){1, 2};
const int a8[2] = (CA[2]){1, 2};
CB a9[2] = (CA[2]){1, 2};
CT a10 = (CA[2]){1, 2};
A a11[2][2] = (int[2][2]){{1, 2}, {3, 4}};
T a12[2] = (int[2][2]){{1, 2}, {3, 4}};
LS a13[2] = (struct S[2]){{1}, {2}};
struct S a14[2] = (LS[2]){{1}, {2}};
int i;
A *a15[2] = (int *[2]){&i};
A a16[] = (A1[1]){1};
SAME(__alignof__(a1), 2);
SAME(__alignof__(a2), 4);
SAME(__alignof__(a3), 8);
SAME(__alignof__(a5), 2);
SAME(__alignof__(a6), 4);
SAME(sizeof(a6), 8);
SAME(__alignof__(a16), 2);

// Structures and unions: casts, the conditional operator, assignments, members of a union.
extern struct S s;
extern AS as;
extern union W w;
extern AW aw;
SAME(sizeof((struct S)as), 4);
SAME(sizeof((AS)s), 4);
SAME(sizeof((union W)aw), 4);
SAME(sizeof((union W)(A)1), 4);
SAME(sizeof(1 ? as : s), 4);
SAME(sizeof(1 ? w : aw), 4);
SAME(sizeof(as = s), 4);

// The type of a conditional operator has the alignment that both operands have, no other.
extern A *pa;
extern int *pi;
extern A8 *p8;
extern CA *pca;
extern T *pt;
extern int (*pn)[2];
extern AS *pas;
extern struct S *ps;
SAME(_Alignof(__typeof__(*(1 ? pa : pi))), 4);
SAME(_Alignof(__typeof__(*(1 ? pi : pa))), 4);
SAME(_Alignof(__typeof__(*(1 ? pa : p8))), 4);
SAME(_Alignof(__typeof__(*(1 ? p8 : pa))), 4);
SAME(_Alignof(__typeof__(*(1 ? pca : pi))), 4);
SAME(_Alignof(__typeof__(*(1 ? pn : pt))), 4);
SAME(_Alignof(__typeof__(*(1 ? pas : ps))), 4);
SAME(_Alignof(__typeof__(1 ? as : s)), 4);
SAME(_Alignof(__typeof__(1 ? s : as)), 4);
SAME(_Alignof(__typeof__(*(1 ? pa : pa))), 2);

#else

// The overload whose type the target has, and one whose parameter the argument has.
__attribute__((overloadable)) char ov(int *);
__attribute__((overloadable)) short ov(double *);
char (*o1)(A *) = ov;
char (*o2)(A8 *) = &ov;
extern A *pa;
SAME(sizeof(ov(pa)), 1);

// Qualifiers under a pointer to a pointer, and the sign.
extern int *pi;
const int **q1 = &pa;
// CHECK: {{.*}}.c:[[@LINE-1]]:13: warning: initializing 'const int **' with an expression of type 'A **' (aka 'int **') discards qualifiers in nested pointer types
const A **q2 = &pi;
// CHECK: {{.*}}.c:[[@LINE-1]]:11: warning: initializing 'const A **' (aka 'const int **') with an expression of type 'int **' discards qualifiers in nested pointer types
int *q3 = &(U){1};
// CHECK: {{.*}}.c:[[@LINE-1]]:6: warning: initializing 'int *' with an expression of type 'U *' (aka 'unsigned int *') converts between pointers to integer types with different sign

// Arrays of other types.
A b1[2] = (unsigned[2]){1};
// CHECK: {{.*}}.c:[[@LINE-1]]:3: error: cannot initialize array of type 'A[2]' (aka 'int[2]') with array of type 'unsigned int[2]'
A b2[3] = (int[2]){1};
// CHECK: {{.*}}.c:[[@LINE-1]]:3: error: cannot initialize array of type 'A[3]' (aka 'int[3]') with array of type 'int[2]'
CA b3[2] = (A[2]){1};
// CHECK: {{.*}}.c:[[@LINE-1]]:4: error: cannot initialize array of type 'CA[2]' (aka 'const int[2]') with array of type 'A[2]' (aka 'int[2]')

#endif
