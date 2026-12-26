// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -w -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -w -fsyntax-only %s
// RUN: { ! %subc --target=x86_64-linux-gnu -w -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -w -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s

// On Linux, as in GCC, an array leaves out the alignment an `aligned` typedef gave its elements if
// the typedef or `__typeof__` that names them includes a qualifier; on macOS, as in Clang, it
// never does. GCC 13 on Linux, and Clang 18 on every target, accept this file with `-w`.

#define ALIGNED(n) __attribute__((aligned(n)))
#define SAME(e, v) _Static_assert((e) == (v), #e)

#if defined(__APPLE__) || defined(__clang__)
#define V(gcc, clang) clang
#else
#define V(gcc, clang) gcc
#endif

typedef int A ALIGNED(2);
typedef const int CA ALIGNED(2);
typedef const A CB;
struct P {
  int a[4];
};
typedef const struct P CP8 ALIGNED(8);

#ifndef ERRORS

// Type names, and `__typeof__`.
SAME(_Alignof(CA), 2);
SAME(_Alignof(volatile CA), 2);
SAME(_Alignof(CA[2]), V(4, 2));
SAME(_Alignof(CB[2]), V(4, 2));
SAME(_Alignof(CA[2][3]), V(4, 2));
SAME(_Alignof(const CA[2]), V(4, 2));
SAME(_Alignof(volatile CB[2]), V(4, 2));
SAME(_Alignof(const A[2]), 2);
SAME(_Alignof(A[2]), 2);
SAME(_Alignof(CP8[2]), V(4, 8));
SAME(_Alignof(const __typeof__(A)[2]), 2);
SAME(_Alignof(__typeof__(const A)[2]), V(4, 2));
SAME(_Alignof(__typeof__(CA)[2]), V(4, 2));

// The elements, their addresses and the arrays themselves named again.
extern CA ca[2], ca2[2][3];
extern const A ac[2];
CA (*pointer)[2] = &ca;
SAME(__alignof__(ca), V(4, 2));
SAME(__alignof__(ca[1]), 2);
SAME(_Alignof(__typeof__(ca)), V(4, 2));
SAME(_Alignof(__typeof__(ca[0])), 2);
SAME(_Alignof(__typeof__(*ca)), 2);
SAME(_Alignof(__typeof__(ca[0])[2]), V(4, 2));
SAME(_Alignof(__typeof__(ac[0])[2]), V(4, 2));
SAME(_Alignof(__typeof__(ca2[0])), V(4, 2));
SAME(_Alignof(__typeof__(*pointer)), V(4, 2));

// Where the declaration adds a qualifier that the typedef does not have, the element loses the
// alignment as well.
extern volatile CA vca[2], one;
extern const CA cca[2];
SAME(_Alignof(__typeof__(vca[0])), V(4, 2));
SAME(_Alignof(__typeof__(cca[0])), 2);
SAME(__alignof__(one), 2);

// The member of a qualified structure.
struct M {
  A a;
  A two[2];
  CA c[2];
};
extern const struct M m;
extern volatile struct M vm;
SAME(_Alignof(__typeof__(m.a)[2]), V(4, 2));
SAME(_Alignof(__typeof__(m.two)), 2);
SAME(_Alignof(__typeof__(m.two)[2]), 2);
SAME(_Alignof(__typeof__(vm.c)), V(4, 2));

// An array whose bound comes from an initializer list has the alignment of its elements, but one
// declared with its bound too, or given that of a compound literal, and the elements that are
// arrays themselves.
CA i1[] = {1, 2};
CB i2[] = {1, 2};
const A i3[] = {1, 2};
CA i4[] = {[5] = 1};
CA i5[2] = {1, 2};
CA i6[][2] = {{1, 2}, {3}};
CA i7[] = (CA[2]){1, 2};
CA i11[2] = (CA[2]){1, 2};
CP8 i8[] = {{{1}}, {{2}}};
extern CA i9[];
CA i9[] = {1};
volatile CA i10[] = {1, 2};
SAME(__alignof__(i1), 2);
SAME(__alignof__(i2), 2);
SAME(__alignof__(i3), 2);
SAME(__alignof__(i4), 2);
SAME(__alignof__(i5), V(4, 2));
SAME(__alignof__(i6), V(4, 2));
SAME(__alignof__(i7), V(4, 2));
SAME(__alignof__(i11), V(4, 2));
SAME(__alignof__(i8), 8);
SAME(__alignof__(i9), 2);
SAME(__alignof__(i10), V(4, 2));
SAME(_Alignof(__typeof__((CA[]){1, 2})), 2);
SAME(_Alignof(__typeof__((CA[2]){1, 2})), V(4, 2));

// An array type is the same whether it leaves the alignment out or not: the initializers, the
// addresses and the redeclarations below have no warning, nor an error.
CA s1[2] = (CA[]){1, 2};
CA s2[2] = (const A[2]){1, 2};
const A s3[2] = (CA[2]){1, 2};
CA (*s4)[2] = &i1, (*const *s5)[2] = &s4;
const A (*s6)[2] = &i5;
extern const A i5[2];
extern CA i1[2];
extern CA (*s6)[2];
SAME(_Generic(&i1, __typeof__(&i5): 1), 1);
SAME(sizeof(1 ? &i1 : &i5), sizeof(void *));
SAME(sizeof(&i1 == &i5), sizeof(int));

// Typedefs of arrays.
typedef const int T[2] ALIGNED(8);
typedef __typeof__(T) TT;
extern T t, t2[2];
extern volatile T vt;
extern volatile TT vtt;
extern const TT ctt;
SAME(__alignof__(t), 8);
SAME(__alignof__(t2), V(4, 8));
SAME(__alignof__(vt), V(4, 8));
SAME(__alignof__(vtt), V(4, 8));
SAME(__alignof__(ctt), 8);
SAME(_Alignof(volatile __typeof__(t)), V(4, 8));

// Qualifiers added to a typedef of an array whose size is no multiple of its alignment: GCC accepts
// arrays of it only because a typedef names the `int`, or only `__typeof__` the qualified type.
typedef int Int;
typedef Int T3[3] ALIGNED(8);
typedef const T3 CT3;
extern CT3 ct3[2];
SAME(sizeof ct3, 24);
SAME(sizeof(CT3[1]), V(12, 16));
SAME(__alignof__(ct3), V(4, 8));
typedef int U3[3] ALIGNED(8);
extern const U3 cu3;
SAME(_Alignof(__typeof__(const U3)[2]), V(4, 8));
SAME(sizeof(__typeof__(cu3)[1]), V(12, 16));

#else

// Clang's error about elements that an array cannot hold stays on Linux, where GCC accepts the
// array, leaving out the alignment: the elements would not have that of their type.
typedef const int R ALIGNED(8);
R r[2];
// CHECK: {{.*}}.c:[[@LINE-1]]:4: error: size of array element of type 'R' (aka 'const int') (4 bytes) isn't a multiple of its alignment (8 bytes)
extern volatile CA (*q)[2];
extern CA (*q)[2];
// CHECK: {{.*}}.c:[[@LINE-1]]:13: error: redeclaration of 'q' with a different type: 'CA (*)[2]' (aka 'const int (*)[2]') vs 'volatile CA (*)[2]' (aka 'const volatile int (*)[2]')
typedef const int U[2] ALIGNED(8);
extern volatile U u;
extern U u;
// CHECK: {{.*}}.c:[[@LINE-1]]:10: error: redeclaration of 'u' with a different type: 'U' (aka 'const int[2]') vs 'volatile U' (aka '{{.*}} int[2]')

#endif
