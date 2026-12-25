// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=aarch64-linux-gnu -w -fsyntax-only %s
// RUN: %subc --target=x86_64-apple-macos -w -fsyntax-only %s
// RUN: %subc --target=arm64-apple-macos -w -fsyntax-only %s
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=aarch64-linux-gnu -ferror-limit=0 -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=x86_64-apple-macos -ferror-limit=0 -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only -DERRORS %s 2>&1; } | %filecheck %s

// Arrays whose elements are arrays of an `aligned` typedef, of a size that is no multiple of
// their alignment: as in Clang 18, the size of the whole array is rounded up to its alignment, and
// the elements are not spaced: whatever counts them, or finds one, uses their own size. GCC
// refuses such arrays, so subc has Clang's on Linux too. Clang accepts what is outside `ERRORS`.

#define ALIGNED(n) __attribute__((aligned(n)))
#define SAME(e, v) _Static_assert((e) == (v), #e)

typedef char T[15] ALIGNED(16);
typedef int I[5] ALIGNED(16);

#ifndef ERRORS

// Sizes: the bounds 0, 1 and 2, a multiple by chance, several dimensions, qualifiers.
SAME(sizeof(T), 15);
SAME(sizeof(T[0]), 0);
SAME(sizeof(T[1]), 16);
SAME(sizeof(T[2]), 32);
SAME(sizeof(T[16]), 240);
SAME(sizeof(T[17]), 256);
SAME(_Alignof(T[2]), 16);
SAME(sizeof(I[2]), 48);
SAME(sizeof(I[2][2]), 96);
SAME(sizeof(I[2][3][1]), 192);
SAME(sizeof(volatile I[2]), 48);
SAME(sizeof(const T[2]), 32);

// Typedefs of such arrays, and other alignments; atomic elements.
typedef I J[2];
typedef I J4[2] ALIGNED(4);
typedef I J32[2] ALIGNED(32);
typedef char L[4] ALIGNED(2);
typedef _Atomic int N[3] ALIGNED(8);
SAME(sizeof(J), 48);
SAME(sizeof(J[3]), 144);
SAME(sizeof(J4[3]), 144);
SAME(_Alignof(J4[3]), 4);
SAME(sizeof(J32), 48);
SAME(sizeof(J32[3]), 160);
SAME(sizeof(L[3]), 12);
SAME(sizeof(N[3]), 40);

// Counting the elements, and finding them.
extern T t[2];
extern I i[2], i2[2][2];
SAME(sizeof t / sizeof t[0], 2);
SAME(sizeof i2 / sizeof i2[0], 2);
SAME(&t[1] - &t[0], 1);
SAME(&t[2] - &t[0], 2);
SAME((char *)&t[1] - (char *)&t[0], 15);
SAME((char *)(&t + 1) - (char *)&t, 32);
SAME((char *)&i[1][1] - (char *)i, 24);
SAME((char *)&i2[1][1] - (char *)i2, 68);
SAME(&t[2] == &t[1] + 1, 1);
SAME((void *)&t[2] != (void *)(&t + 1), 1);
SAME((void *)&t[2] < (void *)(&t + 1), 1);
SAME((char *)&t[0] + 32 == (char *)(&t + 1), 1);

// Members.
struct S {
  char c;
  I x[2];
  char d;
  I f[];
};
SAME(sizeof(struct S), 80);
SAME(__builtin_offsetof(struct S, x), 16);
SAME(__builtin_offsetof(struct S, x[1]), 36);
SAME(__builtin_offsetof(struct S, x[1][2]), 44);
SAME(__builtin_offsetof(struct S, d), 64);
SAME(__builtin_offsetof(struct S, f), 80);
SAME(__builtin_offsetof(struct S, f[1]), 100);
struct P {
  char c;
  T x[2];
  char d;
} __attribute__((packed));
SAME(sizeof(struct P), 34);
SAME(__builtin_offsetof(struct P, x[1]), 16);
SAME(__builtin_offsetof(struct P, d), 33);
union U {
  char c;
  T x[1];
};
SAME(sizeof(union U), 16);

// Qualified: GCC refuses these as well, so that nothing is left out of the alignment on Linux.
typedef const I CI;
typedef CI CI2 ALIGNED(4);
typedef __typeof__(const I) CI3;
extern CI ci[2], folded[(int)(1.0 + 1.5)];
extern const CI cci[2];
SAME(sizeof folded, 48);
SAME(__alignof__(folded), 16);
SAME(sizeof ci, 48);
SAME(__alignof__(ci), 16);
SAME(__alignof__(cci), 16);
SAME(sizeof(CI2[3]), 60);
SAME(_Alignof(CI2[3]), 4);
SAME(sizeof(CI3[1][2]), 48);
SAME(_Alignof(CI3[1][2]), 16);
typedef const I CI4[2] ALIGNED(4);
SAME(sizeof(CI4[1]), 48);
SAME(_Alignof(CI4[1]), 4);

// Initializers: the bound they give, and the elements they go to.
I a1[] = {{1}, {2}, {3}};
I a2[] = {1, 2, 3, 4, 5, 6};
I a3[] = {[3] = {1}};
T a4[] = {"abc", "def", "ghi"};
extern I a5[];
I a5[2];
SAME(sizeof a1, 64);
SAME(sizeof a2, 48);
SAME(sizeof a3, 80);
SAME(sizeof a4, 48);
SAME(sizeof a5, 48);
const I k[2] = {1, 2, 3, 4, 5, 6, 7};
SAME(k[1][0], 6);
SAME(k[1][4], 0);
SAME((&k[2])[-1][1], 7);
struct S s = {1, {{1}, {[2] = 9}}, 3};
int *address = &s.x[1][5], *element = &i[1][4];

// Too large only from the bound on that rounds up to 2^61.
typedef char One[1] ALIGNED(16);
extern One (*large)[(1ull << 61) - 16];
SAME(sizeof *large, (1ull << 61) - 16);
SAME(sizeof(One[(1ull << 60) - 1]), 1ull << 60);

#else

extern T t[2];
T *p1 = &t[2];
T *p2 = &t[3];
// CHECK: {{.*}}.c:[[@LINE-1]]:10: warning: array index 3 is past the end of the array
char c1 = ((char *)t)[29];
// CHECK: {{.*}}.c:[[@LINE-1]]:11: error: initializer element is not a compile-time constant
char c2 = ((char *)t)[30];
// CHECK: {{.*}}.c:[[@LINE-1]]:20: warning: array index 30 is past the end of the array
I x[2] = {{1}, {2}, {3}};
// CHECK: {{.*}}.c:[[@LINE-1]]:21: warning: excess elements in array initializer
I y[2] = {[2] = {1}};
// CHECK: {{.*}}.c:[[@LINE-1]]:12: error: array designator index (2) exceeds array bounds (2)

// Clang wraps the size to 0; it is too large here.
typedef char One[1] ALIGNED(16);
extern One (*large)[(1ull << 61) - 15];
// CHECK: {{.*}}.c:[[@LINE-1]]:21: error: array is too large (2305843009213693937 elements)
extern One (*larger)[1ull << 61];
// CHECK: {{.*}}.c:[[@LINE-1]]:22: error: array is too large (2305843009213693952 elements)

#endif
