// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu -DP3A=4 -DPE2A=4 -DK6S=8 -DK6A=4 -DB1S=5 -DB1A=1 -DLD=16 -DFGA_=1 -DFSS=2 -DFHA_=2 -DFS2S=6 -DFKA_=1 -DFMA_=4 -DFNA_=4; o --target=aarch64-linux-gnu -DP3A=4 -DPE2A=4 -DK6S=8 -DK6A=4 -DB1S=8 -DB1A=4 -DLD=16 -DFGA_=1 -DFSS=2 -DFHA_=2 -DFS2S=6 -DFKA_=1 -DFMA_=4 -DFNA_=4; o --target=arm64-apple-macos -DP3A=8 -DPE2A=16 -DK6S=5 -DK6A=1 -DB1S=5 -DB1A=1 -DLD=8 -DFGA_=8 -DFSS=16 -DFHA_=4 -DFS2S=8 -DFKA_=16 -DFMA_=1 -DFNA_=2; o --target=x86_64-apple-macos -DP3A=8 -DPE2A=16 -DK6S=5 -DK6A=1 -DB1S=5 -DB1A=1 -DLD=16 -DFGA_=8 -DFSS=16 -DFHA_=4 -DFS2S=8 -DFKA_=16 -DFMA_=1 -DFNA_=2; echo END; } | %filecheck %s

// The layout of structures, unions and enumerations through the parser, on the four targets:
// `packed` and `aligned` on a record (after the keyword and after the body), on members (after a
// member's declarator) and in typedefs (`__aligned_u64`), `_Alignas` on members, packed
// enumerations, `#pragma pack` between declarations and inside a record (which applies at the
// opening brace on the macOS targets, at the closing one on Linux), bit-fields, anonymous
// members, flexible array members (`__DECLARE_FLEX_ARRAY`), and `aligned` on an enumeration with
// a fixed underlying type (Clang applies it, GCC ignores it). The values are GCC's on Linux and
// Clang's on macOS; nothing is reported.
// clang-format off
struct __attribute__((packed)) P1 { char c; int i; };
_Static_assert(sizeof(struct P1) == 5 && _Alignof(struct P1) == 1, "packed after struct");
struct P2 { char c; int i; } __attribute__((packed, aligned(4)));
_Static_assert(sizeof(struct P2) == 8 && _Alignof(struct P2) == 4, "packed, aligned");
struct __attribute__((aligned(8))) P3 { char c; } __attribute__((aligned(4)));
_Static_assert(sizeof(struct P3) == P3A && _Alignof(struct P3) == P3A, "aligned twice");
struct P4 { char c; int i __attribute__((packed)); };
_Static_assert(sizeof(struct P4) == 5 && _Alignof(struct P4) == 1, "a packed member");
struct P5 { char c; int i __attribute__((aligned(8))); };
_Static_assert(sizeof(struct P5) == 16 && _Alignof(struct P5) == 8, "an aligned member");
struct __attribute__((packed)) P6 { char c; int i __attribute__((aligned(2))); };
_Static_assert(sizeof(struct P6) == 6 && _Alignof(struct P6) == 2, "aligned in packed");
typedef unsigned long long __u64;
typedef __u64 __attribute__((aligned(8))) __aligned_u64;
struct P7 { unsigned int a; __aligned_u64 b; };
_Static_assert(sizeof(struct P7) == 16 && _Alignof(struct P7) == 8, "__aligned_u64");
typedef int __attribute__((aligned(16))) I16;
struct P8 { char c; I16 i; };
_Static_assert(sizeof(struct P8) == 32 && _Alignof(struct P8) == 16, "an aligned typedef");
struct P9 { char c; _Alignas(16) char d; _Alignas(int) char e; };
_Static_assert(sizeof(struct P9) == 32 && _Alignof(struct P9) == 16, "_Alignas on members");
enum __attribute__((packed)) PE { PE1 = 1, PE2 = 2 };
struct P10 { char c; enum PE e; short s; };
_Static_assert(sizeof(enum PE) == 1 && sizeof(struct P10) == 4, "a packed enumeration");
enum PE2 { PE3 = 1 } __attribute__((aligned(16)));
_Static_assert(sizeof(enum PE2) == 4 && _Alignof(enum PE2) == PE2A, "an aligned enumeration");
#pragma pack(1)
struct K1 { char c; int i; };
#pragma pack()
struct K2 { char c; int i; };
_Static_assert(sizeof(struct K1) == 5 && sizeof(struct K2) == 8, "pack(1) and pack()");
#pragma pack(push, 2)
struct K3 { char c; int i; long l; };
#pragma pack(pop)
struct K4 { char c; int i; long l; };
_Static_assert(sizeof(struct K3) == 14 && _Alignof(struct K3) == 2, "push, 2");
_Static_assert(sizeof(struct K4) == 16 && _Alignof(struct K4) == 8, "pop");
struct K5 { char a;
#pragma pack(1)
  int b;
#pragma pack()
  char c; };
_Static_assert(sizeof(struct K5) == 12 && _Alignof(struct K5) == 4, "pack(1) inside");
#pragma pack(1)
struct K6 { char a;
#pragma pack()
  int b; };
_Static_assert(sizeof(struct K6) == K6S && _Alignof(struct K6) == K6A, "the brace that counts");
#pragma pack(1)
struct K7 { char a; struct K8 { char b; int c; } k8; };
#pragma pack()
_Static_assert(sizeof(struct K7) == 6 && sizeof(struct K8) == 5, "nested in pack(1)");
struct B1 { char a; int : 0; char b; };
_Static_assert(sizeof(struct B1) == B1S && _Alignof(struct B1) == B1A, "int : 0");
struct B2 { unsigned a : 3; unsigned b : 30; unsigned char c : 4; };
_Static_assert(sizeof(struct B2) == 12 && _Alignof(struct B2) == 4, "straddling bit-fields");
struct B3 { char a; long b : 2 * 4; char c; };
_Static_assert(sizeof(struct B3) == 8 && _Alignof(struct B3) == 8, "a long bit-field");
struct __attribute__((packed)) B4 { char a; int b : 20; char c; };
_Static_assert(sizeof(struct B4) == 5 && _Alignof(struct B4) == 1, "packed bit-fields");
union B5 { char a : 3; int b : 17; char c[3]; };
_Static_assert(sizeof(union B5) == 4 && _Alignof(union B5) == 4, "bit-fields in a union");
struct A1 { char c; union { int i; char d[6]; }; struct { short s; char e; } n; };
_Static_assert(sizeof(struct A1) == 16 && _Alignof(struct A1) == 4, "anonymous members");
struct F1 { int n; double d[]; };
_Static_assert(sizeof(struct F1) == 8 && _Alignof(struct F1) == 8, "a flexible array member");
struct F2 { int n; struct { struct { } __empty_x; long long x[]; }; };
_Static_assert(sizeof(struct F2) == 8 && _Alignof(struct F2) == 8, "__DECLARE_FLEX_ARRAY");
struct F3 { short s; char z[0]; };
_Static_assert(sizeof(struct F3) == 2, "a zero-length array");
struct E1 { };
_Static_assert(sizeof(struct E1) == 0 && _Alignof(struct E1) == 1, "an empty structure");
union U1 { char c; double d; int i[3]; };
_Static_assert(sizeof(union U1) == 16 && _Alignof(union U1) == 8, "a union");
struct L1 { long double ld; char c; };
_Static_assert(sizeof(struct L1) == 2 * LD && _Alignof(struct L1) == LD, "long double");
enum __attribute__((aligned(8))) FG : char { FGA };
struct FS { char c; enum FG g; };
_Static_assert(_Alignof(enum FG) == FGA_ && sizeof(struct FS) == FSS, "aligned after enum, fixed");
enum FH : short { FHA } __attribute__((aligned(4)));
struct FS2 { char c; enum FH h; char d; };
_Static_assert(_Alignof(enum FH) == FHA_ && sizeof(struct FS2) == FS2S, "aligned after the body");
enum __attribute__((aligned(8))) FK : char { FKA } __attribute__((aligned(16)));
enum __attribute__((aligned(1))) FM : int { FMA };
enum __attribute__((aligned(2))) FN : int;
enum __attribute__((packed)) FP : int { FPA };
_Static_assert(_Alignof(enum FK) == FKA_ && _Alignof(enum FM) == FMA_, "the largest, lowering");
_Static_assert(_Alignof(enum FN) == FNA_, "aligned on a declaration");
_Static_assert(sizeof(enum FP) == 4 && sizeof(enum FM) == 4, "packed: no effect on a fixed type");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DP3A=4 -DPE2A=4 -DK6S=8 -DK6A=4 -DB1S=5 -DB1A=1 -DLD=16 -DFGA_=1 -DFSS=2 -DFHA_=2 -DFS2S=6 -DFKA_=1 -DFMA_=4 -DFNA_=4{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu -DP3A=4 -DPE2A=4 -DK6S=8 -DK6A=4 -DB1S=8 -DB1A=4 -DLD=16 -DFGA_=1 -DFSS=2 -DFHA_=2 -DFS2S=6 -DFKA_=1 -DFMA_=4 -DFNA_=4{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DP3A=8 -DPE2A=16 -DK6S=5 -DK6A=1 -DB1S=5 -DB1A=1 -DLD=8 -DFGA_=8 -DFSS=16 -DFHA_=4 -DFS2S=8 -DFKA_=16 -DFMA_=1 -DFNA_=2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos -DP3A=8 -DPE2A=16 -DK6S=5 -DK6A=1 -DB1S=5 -DB1A=1 -DLD=16 -DFGA_=8 -DFSS=16 -DFHA_=4 -DFS2S=8 -DFKA_=16 -DFMA_=1 -DFNA_=2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
