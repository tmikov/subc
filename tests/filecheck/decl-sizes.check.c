// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu -DLD=16 -DLDA=16; o --target=aarch64-linux-gnu -DLD=16 -DLDA=16; o --target=arm64-apple-macos -DLD=8 -DLDA=8; o --target=x86_64-apple-macos -DLD=16 -DLDA=16; echo END; } | %filecheck %s

// The types declarations build, measured with _Static_assert on the four targets: arrays of
// typedefs, pointers to functions and to arrays, typeof, the qualifiers of parameters (which are
// not part of a function type), long double. Nothing is reported.
// clang-format off
typedef int A3[3];
typedef A3 A3x2[2];
_Static_assert(sizeof(A3) == 12 && sizeof(A3x2) == 24 && sizeof(A3[4]) == 48, "arrays");
_Static_assert(sizeof(int (*)(void)) == sizeof(void *), "pointer to function");
_Static_assert(sizeof(int (*[4])(int)) == 4 * sizeof(void *), "array of pointers to functions");
_Static_assert(sizeof(char (*(*)[3])[4]) == sizeof(void *), "pointer to array of pointers");
_Static_assert(sizeof(int (*(*)(void))[5]) == sizeof(char *), "pointer to function returning");
_Static_assert(sizeof(__typeof__(int[5])) == 20, "typeof");
_Static_assert(sizeof(__typeof__(A3) [2]) == 24, "typeof of a typedef");
_Static_assert(sizeof(long double) == LD && _Alignof(long double) == LDA, "long double");
_Static_assert(sizeof(_Complex long double) == 2 * LD, "complex long double");
_Static_assert(sizeof(long double [3]) == 3 * LD, "array of long double");
typedef void F1(int *const, const int);
typedef void F1(int *, int);
typedef void F2(int a[const 3]);
typedef void F2(int *);
typedef char T61[(1ULL << 61) - 1];
_Static_assert(sizeof(T61) == (1ULL << 61) - 1, "the largest array");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DLD=16 -DLDA=16{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu -DLD=16 -DLDA=16{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DLD=8 -DLDA=8{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos -DLD=16 -DLDA=16{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
