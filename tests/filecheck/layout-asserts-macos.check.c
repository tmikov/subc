// RUN: %subc --target=arm64-apple-macos -fsyntax-only -Xsubc-layout-asserts %s | %filecheck %s

// The layout assertions on a macOS target, whose layouts are Clang's: `long double` is
// `double`, a zero-width unnamed bit-field gives its record no alignment, `aligned` on an
// enumeration sets its alignment, and an enumeration is at most 64 bits wide, so every value is
// asserted for every compiler. tests/layout/check_layout_assertions.py compiles them after this
// file's preprocessed text with Clang.

struct L { char c; long double d; };
struct Zb { char c; int : 0; char d; };
struct N {
  int k;
  struct { char a; union { short s; int i; }; struct { char z; } in[2]; } named;
};
enum __attribute__((aligned(16))) EA { EA0 = 1 };
enum M { M0 = -1, M1 = 0x7fffffffffffffffL + 1UL };
enum __attribute__((packed)) PK { PK0 = -1, PK1 = 100 };
typedef __builtin_va_list VL;
typedef struct { struct { int a; } in; long double ld; } TN;

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(struct L) == 16, "sizeof struct L");
// CHECK-NEXT: _Static_assert(_Alignof(struct L) == 8, "_Alignof struct L");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct L, c) == 0, "offsetof struct L c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct L *)0)->c), char), "type struct L c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct L, d) == 8, "offsetof struct L d");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct L *)0)->d), long double), "type struct L d");
// CHECK-NEXT: _Static_assert(sizeof(struct Zb) == 5, "sizeof struct Zb");
// CHECK-NEXT: _Static_assert(_Alignof(struct Zb) == 1, "_Alignof struct Zb");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Zb, c) == 0, "offsetof struct Zb c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Zb *)0)->c), char), "type struct Zb c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Zb, d) == 4, "offsetof struct Zb d");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Zb *)0)->d), char), "type struct Zb d");
// CHECK-NEXT: _Static_assert(sizeof(struct N) == 16, "sizeof struct N");
// CHECK-NEXT: _Static_assert(_Alignof(struct N) == 4, "_Alignof struct N");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, k) == 0, "offsetof struct N k");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->k), int), "type struct N k");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named) == 4, "offsetof struct N named");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named.a) == 4, "offsetof struct N named.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->named.a), char), "type struct N named.a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named.s) == 8, "offsetof struct N named.s");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->named.s), short), "type struct N named.s");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named.i) == 8, "offsetof struct N named.i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->named.i), int), "type struct N named.i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named.in) == 12, "offsetof struct N named.in");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, named.in[0].z) == 12, "offsetof struct N named.in[0].z");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->named.in[0].z), char), "type struct N named.in[0].z");
// CHECK-NEXT: _Static_assert(sizeof(enum EA) == 4, "sizeof enum EA");
// CHECK-NEXT: _Static_assert(_Alignof(enum EA) == 16, "_Alignof enum EA");
// CHECK-NEXT: _Static_assert(((enum EA)-1 < 0) == 0, "signedness enum EA");
// CHECK-NEXT: _Static_assert((unsigned long long)(EA0) == 0x1ULL && ((EA0) <= 0) == 0, "value EA0");
// CHECK-NEXT: _Static_assert(_Generic(EA0, int: 1, default: 0), "clang: type EA0");
// CHECK-NEXT: _Static_assert(sizeof(enum M) == 8, "sizeof enum M");
// CHECK-NEXT: _Static_assert(_Alignof(enum M) == 8, "_Alignof enum M");
// CHECK-NEXT: _Static_assert(((enum M)-1 < 0) == 1, "signedness enum M");
// CHECK-NEXT: _Static_assert((unsigned long long)(M0) == 0xffffffffffffffffULL && ((M0) <= 0) == 1, "value M0");
// CHECK-NEXT: _Static_assert(_Generic(M0, int: 1, default: 0), "clang18: type M0");
// CHECK-NEXT: _Static_assert(_Generic(M0, long long: 1, default: 0), "clang23: type M0");
// CHECK-NEXT: _Static_assert((unsigned long long)(M1) == 0x8000000000000000ULL && ((M1) <= 0) == 1, "value M1");
// CHECK-NEXT: _Static_assert(_Generic(M1, long long: 1, default: 0), "clang: type M1");
// CHECK-NEXT: _Static_assert(sizeof(enum PK) == 1, "sizeof enum PK");
// CHECK-NEXT: _Static_assert(_Alignof(enum PK) == 1, "_Alignof enum PK");
// CHECK-NEXT: _Static_assert(((enum PK)-1 < 0) == 1, "signedness enum PK");
// CHECK-NEXT: _Static_assert((unsigned long long)(PK0) == 0xffffffffffffffffULL && ((PK0) <= 0) == 1, "value PK0");
// CHECK-NEXT: _Static_assert(_Generic(PK0, int: 1, default: 0), "clang: type PK0");
// CHECK-NEXT: _Static_assert((unsigned long long)(PK1) == 0x64ULL && ((PK1) <= 0) == 0, "value PK1");
// CHECK-NEXT: _Static_assert(_Generic(PK1, int: 1, default: 0), "clang: type PK1");
// CHECK-NEXT: _Static_assert(sizeof(VL) == 8, "sizeof VL");
// CHECK-NEXT: _Static_assert(_Alignof(VL) == 8, "_Alignof VL");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(VL, __builtin_va_list), "type VL");
// CHECK-NEXT: _Static_assert(sizeof(TN) == 16, "sizeof TN");
// CHECK-NEXT: _Static_assert(_Alignof(TN) == 8, "_Alignof TN");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(TN, TN), "name TN"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(TN, in) == 0, "offsetof TN in");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(TN, in.a) == 0, "offsetof TN in.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((TN *)0)->in.a), int), "type TN in.a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(TN, ld) == 8, "offsetof TN ld");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((TN *)0)->ld), long double), "type TN ld");
