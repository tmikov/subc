// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// A typedef name declared again keeps the larger `aligned` of its declarations, as in Clang 18
// and GCC 13 on every target, and a structure with a member of its type is laid out with it.
// clang-format off
typedef int T __attribute__((aligned(16)));
typedef int T;
_Static_assert(_Alignof(T) == 16, "T");
struct S { char c; T t; };
_Static_assert(sizeof(struct S) == 32 && _Alignof(struct S) == 16, "S");
typedef int U;
typedef int U __attribute__((aligned(16)));
_Static_assert(_Alignof(U) == 16, "U");
typedef int V __attribute__((aligned(16)));
typedef int V __attribute__((aligned(8)));
_Static_assert(_Alignof(V) == 16, "V");
typedef int W __attribute__((aligned(8)));
typedef int W __attribute__((aligned(16)));
_Static_assert(_Alignof(W) == 16, "W");
typedef int X __attribute__((aligned(16)));
typedef int X;
typedef int X;
_Static_assert(_Alignof(X) == 16, "X");
typedef int Z __attribute__((aligned(2)));
typedef int Z;
_Static_assert(_Alignof(Z) == 2, "Z");
struct R { char c; Z z; };
_Static_assert(sizeof(struct R) == 6 && _Alignof(struct R) == 2, "R");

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
