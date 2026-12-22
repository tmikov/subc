// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The attributes of the declarations of a structure, union or enumeration before its
// definition: Clang 18 applies `packed` and the largest `aligned` at the definition (the macOS
// targets follow it), GCC 13 drops them (the Linux targets follow it). A declaration alone, a
// reference that declares the tag, a reference to a tag declared already, several declarations,
// attributes on the definition too, a fixed underlying type (which ignores `packed`).
// clang-format off
struct __attribute__((packed)) S1; struct S1 { char c; int i; };
struct __attribute__((aligned(16))) S2; struct S2 { char c; };
enum __attribute__((packed)) E3; enum E3 { A3 };
struct __attribute__((packed)) S4 *p4; struct S4 { char c; int i; };
struct __attribute__((aligned(8))) S5; struct __attribute__((aligned(4))) S5 { char c; };
struct __attribute__((aligned(4))) S6; struct __attribute__((aligned(8))) S6 { char c; };
struct __attribute__((aligned(16))) S7; struct S7 { char c; } __attribute__((aligned(4)));
struct __attribute__((packed)) S8; struct __attribute__((packed)) S8; struct S8 { char c; int i; };
union __attribute__((packed)) U9; union U9 { char c; int i; };
struct __attribute__((aligned(16))) S10;
struct __attribute__((aligned(2))) S10;
struct S10 { char c;
};
struct S11; struct __attribute__((packed)) S11; struct S11 { char c; int i; };
struct __attribute__((packed)) S12 x12; struct S12 { char c; int i; };
struct S13; struct __attribute__((packed)) S13 *p13; struct S13 { char c; int i; };
enum __attribute__((aligned(8))) E15; enum E15 { A15 };
enum __attribute__((packed)) E16 : int; enum E16 : int { A16 };
enum E17; enum __attribute__((packed)) E17; enum E17 { A17 };
#ifdef __APPLE__
#define M(a, b) a
#else
#define M(a, b) b
#endif
_Static_assert(sizeof(struct S1) == M(5, 8) && _Alignof(struct S1) == M(1, 4), "S1");
_Static_assert(sizeof(struct S2) == M(16, 1) && _Alignof(struct S2) == M(16, 1), "S2");
_Static_assert(sizeof(enum E3) == M(1, 4), "E3");
_Static_assert(sizeof(struct S4) == M(5, 8), "S4");
_Static_assert(_Alignof(struct S5) == M(8, 4), "S5");
_Static_assert(_Alignof(struct S6) == 8, "S6");
_Static_assert(_Alignof(struct S7) == M(16, 4), "S7");
_Static_assert(sizeof(struct S8) == M(5, 8), "S8");
_Static_assert(sizeof(union U9) == 4 && _Alignof(union U9) == M(1, 4), "U9");
_Static_assert(_Alignof(struct S10) == M(16, 1), "S10");
_Static_assert(sizeof(struct S11) == M(5, 8), "S11");
_Static_assert(sizeof(struct S12) == M(5, 8), "S12");
_Static_assert(sizeof(struct S13) == M(5, 8), "S13");
_Static_assert(_Alignof(enum E15) == M(8, 4), "E15");
_Static_assert(sizeof(enum E16) == 4, "E16");
_Static_assert(sizeof(enum E17) == M(1, 4), "E17");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
