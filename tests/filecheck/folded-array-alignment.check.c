// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -w -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -w -fsyntax-only %s
// RUN: { ! %subc --target=x86_64-linux-gnu -DERRORS -fsyntax-only %s 2>&1; } | %filecheck %s

// An array whose bound is folded has the layout that it has with the bound written as a constant:
// on Linux, as in GCC, it leaves out the alignment an `aligned` typedef gave its elements if the
// name of the elements includes a qualifier. GCC 13 on Linux, and Clang 18 on every target, accept
// what is outside `ERRORS` with `-w`; Clang does not fold a bound under an unknown one.

#define ALIGNED(n) __attribute__((aligned(n)))
#define SAME(e, v) _Static_assert((e) == (v), #e)
#define TWO ((int)(1.0 + 1.5))
#define THREE ((int)(1.0 + 2.5))

#if defined(__APPLE__) || defined(__clang__)
#define V(gcc, clang) clang
#else
#define V(gcc, clang) gcc
#endif

typedef int A ALIGNED(2);
typedef const int CA ALIGNED(2);

#ifndef ERRORS

// Objects, of one dimension and of several.
extern CA x1[TWO];
extern CA x2[TWO][TWO];
extern CA x3[2][TWO];
extern CA x4[TWO][2];
extern const A x5[TWO];
extern volatile CA x6[TWO];
CA x7[TWO] = {1, 2};
SAME(__alignof__(x1), V(4, 2));
SAME(__alignof__(x1[0]), V(__alignof__(x1[0]), 2));
SAME(__alignof__(x2), V(4, 2));
SAME(__alignof__(x3), V(4, 2));
SAME(__alignof__(x4), V(4, 2));
SAME(__alignof__(x5), 2);
SAME(__alignof__(x6), V(4, 2));
SAME(__alignof__(x6[0]), V(4, 2));
SAME(__alignof__(x7), V(4, 2));

// Members.
struct S1 {
  char c;
  CA y[TWO];
};
struct S2 {
  char c;
  CA y[2][TWO];
};
struct S3 {
  char c;
  CA y[TWO];
} __attribute__((packed));
struct S4 {
  char c;
  CA (*p)[TWO];
  CA y[2];
};
extern struct S4 s4;
SAME(sizeof(struct S1), V(12, 10));
SAME(sizeof(struct S2), V(20, 18));
SAME(sizeof(struct S3), 9);
SAME(__alignof__(*s4.p), V(4, 2));

// Typedefs, and arrays of them.
typedef CA T[TWO];
typedef CA T2[TWO] ALIGNED(2);
extern T t1, t2[2];
extern volatile T t3;
extern T2 t4, t5[2], t6[TWO];
extern volatile T2 t7;
SAME(_Alignof(T), V(4, 2));
SAME(__alignof__(t1), V(4, 2));
SAME(__alignof__(t2), V(4, 2));
SAME(__alignof__(t3), V(4, 2));
SAME(__alignof__(t4), 2);
SAME(__alignof__(t5), V(4, 2));
SAME(__alignof__(t6), V(4, 2));
SAME(__alignof__(t7), V(4, 2));

// Elements that are arrays: what they are made of, written with a typedef, counts here too.
typedef const int E3[3] ALIGNED(8);
typedef int Int;
typedef Int F3[THREE] ALIGNED(8);
typedef const F3 CF3;
extern E3 e1[1], e2[(int)1.5];
extern CF3 f1[1], f2[(int)1.5];
SAME(__alignof__(e2), V(4, 8));
SAME(sizeof(e2), V(12, 16));
SAME(__alignof__(f1), V(4, 8));
SAME(__alignof__(f2), V(4, 8));
SAME(sizeof(f2), V(12, 16));

// Behind pointers.
extern CA (*p1)[TWO];
extern CA (*p2)[2][TWO];
extern CA (*p3[TWO])[TWO];
extern CA (**const p4)[TWO];
SAME(__alignof__(*p1), V(4, 2));
SAME(__alignof__(*p2), V(4, 2));
SAME(__alignof__(*p3[0]), V(4, 2));
SAME(__alignof__(**p4), V(4, 2));

// Type names, which are not folded.
SAME(_Alignof(CA[TWO]), V(4, 2));
SAME(_Alignof(CA[2][TWO]), V(4, 2));
typedef int R3[3] ALIGNED(8);
typedef const R3 CR3;
SAME(_Alignof(CR3[TWO]), V(4, 8));

// The same type as with the bound written.
extern CA x1[2];
extern CA (*p1)[2];
extern CA x3[2][2];

#else

// The elements keep the name they are written with, as in Clang.
extern CA x[TWO], (*p)[TWO];
struct S {
  CA m[2][TWO];
} s;
char *e1 = x;
// CHECK: {{.*}}.c:[[@LINE-1]]:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'CA[2]' (aka 'const int[2]')
char *e2 = &x;
// CHECK: {{.*}}.c:[[@LINE-1]]:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'CA (*)[2]' (aka 'const int (*)[2]')
char *e3 = s.m;
// CHECK: {{.*}}.c:[[@LINE-1]]:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'CA[2][2]' (aka 'const int[2][2]')
int e4[p];
// CHECK: {{.*}}.c:[[@LINE-1]]:8: error: size of array has non-integer type 'CA (*)[2]' (aka 'const int (*)[2]')

// Under an unknown bound, as in Clang.
CA u1[][TWO] = {{1, 2}};
// CHECK: {{.*}}.c:[[@LINE-1]]:4: error: variably modified type declaration not allowed at file scope
struct U {
  char c;
  CA y[][TWO];
  // CHECK: {{.*}}.c:[[@LINE-1]]:6: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
};

#endif
