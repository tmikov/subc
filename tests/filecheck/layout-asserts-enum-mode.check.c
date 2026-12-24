// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s | grep -E 'signedness|value|_Generic' | %filecheck %s

// An enumeration with a `mode` and no negative constant is unsigned in GCC and signed in Clang,
// and in subc: its signedness, and the types of its constants if one does not fit `int`, are for
// Clang alone. With a negative constant it is signed in both.
// A constant that the signed type cannot hold is negative in Clang alone; one below the least
// 64-bit value is negative in both.
// tests/layout/check_layout_assertions.py compiles the assertions with GCC and Clang, which makes
// the last enumeration 8 bytes:
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof enum Low
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof enum Low
// clang-format off

enum Wide { W0 = 1, W1 = 0x100000000 } __attribute__((mode(DI)));
// CHECK: {{^}}_Static_assert(((enum Wide)-1 < 0) == 1, "clang: signedness enum Wide");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(W0) == 0x1ULL && ((W0) <= 0) == 0, "value W0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(W0, long: 1, default: 0), "clang23: type W0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(W1) == 0x100000000ULL && ((W1) <= 0) == 0, "value W1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(W1, long: 1, default: 0), "clang: type W1");{{$}}
enum __attribute__((mode(DI))) Head { H0 = 1, H1 = 0x100000000 };
// CHECK-NEXT: {{^}}_Static_assert(((enum Head)-1 < 0) == 1, "clang: signedness enum Head");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(H0) == 0x1ULL && ((H0) <= 0) == 0, "value H0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(H0, long: 1, default: 0), "clang23: type H0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(H1) == 0x100000000ULL && ((H1) <= 0) == 0, "value H1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(H1, long: 1, default: 0), "clang: type H1");{{$}}
enum Small { S0 = 1 } __attribute__((mode(QI)));
// CHECK-NEXT: {{^}}_Static_assert(((enum Small)-1 < 0) == 1, "clang: signedness enum Small");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(S0) == 0x1ULL && ((S0) <= 0) == 0, "value S0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(S0, int: 1, default: 0), "type S0");{{$}}
enum Negative { N0 = -1, N1 = 0x100000000 } __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}_Static_assert(((enum Negative)-1 < 0) == 1, "signedness enum Negative");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(N0) == 0xffffffffffffffffULL && ((N0) <= 0) == 1, "value N0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(N0, long: 1, default: 0), "c23: type N0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(N1) == 0x100000000ULL && ((N1) <= 0) == 0, "value N1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(N1, long: 1, default: 0), "type N1");{{$}}
enum Plain { P0 = 1, P1 = 0x100000000 };
// CHECK-NEXT: {{^}}_Static_assert(((enum Plain)-1 < 0) == 0, "signedness enum Plain");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(P0) == 0x1ULL && ((P0) <= 0) == 0, "value P0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(P0, unsigned long: 1, default: 0), "c23: type P0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(P1) == 0x100000000ULL && ((P1) <= 0) == 0, "value P1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(P1, unsigned long: 1, default: 0), "type P1");{{$}}
enum Cut { C0 = 0xffffffff, C1 = 1 } __attribute__((mode(SI)));
// CHECK-NEXT: {{^}}_Static_assert(((enum Cut)-1 < 0) == 1, "clang: signedness enum Cut");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(C0) == 0xffffffffffffffffULL && ((C0) <= 0) == 1, "clang: value C0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(C0, int: 1, default: 0), "clang: type C0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(C1) == 0x1ULL && ((C1) <= 0) == 0, "value C1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(C1, int: 1, default: 0), "clang: type C1");{{$}}
enum CutWide { D0 = 0xffffffffffffffff, D1 = 1 } __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}_Static_assert(((enum CutWide)-1 < 0) == 1, "clang: signedness enum CutWide");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(D0) == 0xffffffffffffffffULL && ((D0) <= 0) == 1, "clang: value D0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(D0, long: 1, default: 0), "clang: type D0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(D1) == 0x1ULL && ((D1) <= 0) == 0, "value D1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(D1, long: 1, default: 0), "clang23: type D1");{{$}}
enum Byte { B0 = 200 } __attribute__((mode(QI)));
// CHECK-NEXT: {{^}}_Static_assert(((enum Byte)-1 < 0) == 1, "clang: signedness enum Byte");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(B0) == 0xc8ULL && ((B0) <= 0) == 0, "value B0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(B0, int: 1, default: 0), "type B0");{{$}}
enum Low { L0 = -((__int128)1 << 65), L1 = 1 };
// CHECK-NEXT: {{^}}_Static_assert(((enum Low)-1 < 0) == 1, "signedness enum Low");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(L0) == 0x0ULL && ((L0) <= 0) == 1, "clang: value L0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(L0, long long: 1, default: 0), "clang: type L0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(L1) == 0x1ULL && ((L1) <= 0) == 0, "clang: value L1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(L1, long long: 1, default: 0), "clang23: type L1");{{$}}
