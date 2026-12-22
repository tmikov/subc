// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu -DA8V=8 -DA10V=2 -DA16V=2 -DCQI=SC; o --target=aarch64-linux-gnu -DA8V=8 -DA10V=2 -DA16V=2 -DCQI=UC; o --target=arm64-apple-macos -DA8V=16 -DA10V=16 -DA16V=16 -DCQI=SC; o --target=x86_64-apple-macos -DA8V=16 -DA10V=16 -DA16V=16 -DCQI=SC; echo END; } | %filecheck %s

// What attributes do to types, checked with _Static_assert and typedef redefinitions (which
// need the same type) on the four targets; nothing is reported. `aligned` on a typedef in each
// position the corpora have (among the specifiers after the type, before them, after the
// declarator, after a `*`, in parentheses, before a later declarator), with an expression and
// without an argument; several of them combined as GCC does on Linux (in its order: the
// derivations, after the declarator, before it, the specifiers after the type, then before it;
// the last wins) and Clang on macOS (the largest), the values of GCC 13 and Clang 18. `mode`
// gives the integer types Clang 18 gives (plain char per the target's signedness), on a
// typedef, a parameter and an object.
// clang-format off
typedef unsigned long long __u64;
typedef __u64 __attribute__((aligned(8))) __aligned_u64;
_Static_assert(_Alignof(__aligned_u64) == 8 && sizeof(__aligned_u64) == 8, "spec-after");
typedef unsigned int __attribute__((__aligned__(4 * sizeof(__u64)))) R32;
_Static_assert(_Alignof(R32) == 32 && sizeof(R32) == 4, "an expression");
typedef int __attribute__((aligned(16))) A1;
typedef __attribute__((aligned(16))) int A2;
typedef int A3 __attribute__((aligned(16)));
typedef int (__attribute__((aligned(16))) A4);
typedef char *__attribute__((aligned(1))) A5;
typedef int A6 __attribute__((aligned));
typedef int A7 __attribute__((__aligned__(2)));
_Static_assert(_Alignof(A1) == 16 && _Alignof(A2) == 16 && _Alignof(A3) == 16, "positions");
_Static_assert(_Alignof(A4) == 16 && _Alignof(A5) == 1 && sizeof(A5) == 8, "positions");
_Static_assert(_Alignof(A6) == 16 && _Alignof(A7) == 2 && sizeof(A7) == 4, "default, lowering");
typedef A7 A7x4[4];
_Static_assert(sizeof(A7x4) == 16 && _Alignof(A7x4) == 2, "array of a lowered typedef");
typedef int A8 __attribute__((aligned(16))) __attribute__((aligned(8)));
typedef int A9 __attribute__((aligned(16), aligned(8)));
typedef int __attribute__((aligned(2))) A10 __attribute__((aligned(16)));
typedef __attribute__((aligned(16))) int A11 __attribute__((aligned(2)));
typedef int *__attribute__((aligned(16))) A12 __attribute__((aligned(2)));
typedef int __attribute__((aligned(16))) *__attribute__((aligned(2))) A13;
typedef int __attribute__((aligned(4))) A14[3] __attribute__((aligned(2)));
typedef int A15, __attribute__((aligned(2))) A16 __attribute__((aligned(16)));
_Static_assert(_Alignof(A8) == A8V && _Alignof(A9) == A8V, "several lists");
_Static_assert(_Alignof(A10) == A10V && _Alignof(A11) == 16, "specifiers against declarator");
_Static_assert(_Alignof(A12) == A10V && _Alignof(A13) == 16, "derivations");
_Static_assert(_Alignof(A14) == 4 && sizeof(A14) == 12, "array");
_Static_assert(_Alignof(A15) == 4 && _Alignof(A16) == A16V, "a later declarator");
typedef signed char SC;
typedef unsigned char UC;
typedef int qi __attribute__((mode(QI)));
typedef signed char qi;
typedef unsigned uqi __attribute__((__mode__(__QI__)));
typedef unsigned char uqi;
typedef int hi __attribute__((mode(HI)));
typedef short hi;
typedef unsigned short uhi __attribute__((mode(HI)));
typedef unsigned short uhi;
typedef long si __attribute__((mode(SI)));
typedef int si;
typedef int di __attribute__((mode(DI)));
typedef long di;
typedef unsigned long long udi __attribute__((mode(DI)));
typedef unsigned long udi;
typedef int ti __attribute__((mode(TI)));
typedef __int128 ti;
typedef unsigned uti __attribute__((mode(TI)));
typedef unsigned __int128 uti;
typedef int w __attribute__((mode(word)));
typedef long w;
typedef int pm __attribute__((mode(pointer)));
typedef long pm;
typedef int by __attribute__((mode(byte)));
typedef signed char by;
typedef int uw __attribute__((mode(unwind_word)));
typedef long uw;
typedef _Bool bo __attribute__((mode(QI)));
typedef unsigned char bo;
typedef char cqi __attribute__((mode(QI)));
typedef CQI cqi;
typedef int m2 __attribute__((mode(QI), mode(HI)));
typedef short m2;
typedef int __attribute__((mode(SI))) m3;
typedef int m3;
void g(int x __attribute__((mode(QI))));
void g(signed char);
extern int v __attribute__((mode(HI)));
extern short v;
_Static_assert(sizeof(qi) == 1 && sizeof(hi) == 2 && sizeof(si) == 4 && sizeof(di) == 8, "");
_Static_assert(sizeof(ti) == 16 && sizeof(w) == 8 && sizeof(pm) == 8 && sizeof(uw) == 8, "");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DA8V=8 -DA10V=2 -DA16V=2 -DCQI=SC{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu -DA8V=8 -DA10V=2 -DA16V=2 -DCQI=UC{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DA8V=16 -DA10V=16 -DA16V=16 -DCQI=SC{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos -DA8V=16 -DA10V=16 -DA16V=16 -DCQI=SC{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
