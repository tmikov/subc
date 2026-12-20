// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos; echo END; } | %filecheck %s

// An array whose element's size is not a multiple of its alignment, which only an `aligned`
// typedef can make: an error where the array type is formed (a member, an object, a typedef, a
// type name, an array of arrays, a pointer to an array), as in Clang and GCC; a size that is a
// multiple, and pointers to the element, are fine.
// clang-format off
typedef char T __attribute__((aligned(2)));
struct S { T a[3]; };
T arr[3];
T two[2];
typedef T TA[3];
_Static_assert(sizeof(T[3]) == 4, "a type name");
struct S2 { T a[3]; } s2;
T *p; T (*pa)[3];
T aa[2][2];
typedef short U __attribute__((aligned(2)));
U ok[3];
_Static_assert(sizeof(U[3]) == 6, "a multiple");
typedef int V __attribute__((aligned(8)));
struct W { V v[2]; };

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:15: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:10:6: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:11:6: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:12:13: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:13:24: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:14:16: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:15:14: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:16:8: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:21:15: error: size of array element of type 'V' (aka 'int') (4 bytes) isn't a multiple of its alignment (8 bytes)
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:9:15: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:10:6: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:11:6: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:12:13: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:13:24: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:14:16: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:15:14: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:16:8: error: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
// CHECK-NEXT: {{.*}}.c:21:15: error: size of array element of type 'V' (aka 'int') (4 bytes) isn't a multiple of its alignment (8 bytes)
// CHECK-NEXT: {{^}}END{{$}}
