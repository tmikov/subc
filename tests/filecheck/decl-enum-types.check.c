// RUN: for t in x86_64-linux-gnu aarch64-linux-gnu x86_64-apple-macos arm64-apple-macos; do %subc --target=$t -isysroot / -w -fsyntax-only %s 2>&1 && echo "ok $t"; done | %filecheck %s

// The types of enumeration constants, by the rule of C23, which GCC 13 and Apple clang 21 follow in
// every mode, on every target: `int` if all of them fit it, else the enumeration's type for all.
// Clang 18 gives `int` to each constant that fits it.
// clang-format off
#define IS(e, type) _Static_assert(_Generic((e), type: 1, default: 0), #e " is " #type)
enum Small { S0 = 1, S1 = 2 };
IS(S0, int); IS(S1, int); _Static_assert(sizeof(S0) == sizeof(enum Small), "both 4");
enum Wide { W0 = 1, W1 = 0x100000000 };
IS(W0, unsigned long); IS(W1, unsigned long); _Static_assert(W0 == 1, "the same value");
_Static_assert(sizeof(W0) == sizeof(enum Wide) && sizeof(W0) == 8, "the enumeration's size");
enum Before { B0 = 0x80000000, B1 = 1 };
IS(B0, unsigned int); IS(B1, unsigned int);
enum Negative { N0 = -1, N1 = 0x80000000 };
IS(N0, long); IS(N1, long); _Static_assert(N0 < 0, "the same value");
enum Next { X0 = 0x7fffffff, X1 };
IS(X0, unsigned int); IS(X1, unsigned int);
enum __attribute__((packed)) Packed { P0 = 1, P1 = 200 };
IS(P0, int); IS(P1, int); _Static_assert(sizeof(enum Packed) == 1, "int all the same");
enum __attribute__((packed)) PackedWide { Q0 = 1, Q1 = 0x80000000 };
IS(Q0, unsigned int); IS(Q1, unsigned int);
// In the body a constant has the type of its value.
enum Body { Y0 = 1, Y1 = 0x100000000, Y2 = sizeof(Y0), Y3 = sizeof(Y1) };
_Static_assert(Y2 == 4 && Y3 == 8 && sizeof(Y0) == 8, "int, then unsigned long");
// `mode` gives the type: a signed one (GCC's is unsigned here).
enum Mode { M0 = 1, M1 = 0x100000000 } __attribute__((mode(DI)));
_Static_assert(sizeof(M0) == 8 && sizeof(M1) == 8, "the type of the mode");
enum __attribute__((mode(DI))) Head { H0 = 1, H1 = 0x100000000, H2 = 2 };
_Static_assert(sizeof(H0) == 8 && sizeof(H1) == 8 && sizeof(H2) == 8, "mode after enum");
enum __attribute__((mode(DI))) HeadSmall { I0 = 1 };
IS(I0, int); _Static_assert(sizeof(enum HeadSmall) == 8, "int, whatever the mode");

// CHECK: {{^}}ok x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}ok aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}ok x86_64-apple-macos{{$}}
// CHECK-NEXT: {{^}}ok arm64-apple-macos{{$}}
