// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s 2>/dev/null | %filecheck %s

// An implicit increment past the largest type: Clang wraps it (with its warning) and subc takes
// Clang's values, GCC goes on in a wider type, so the values from the wrapped one on are for
// Clang alone; on Linux the enumeration has GCC's layout, `unsigned __int128` for 2^64, where
// Clang differs:
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof enum I
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof enum I

enum I { I0 = 0xffffffffffffffffUL, I1, I2 };
enum J { J0 = 0x7fffffffffffffffL, J1, J2 = 1 };

// CHECK: {{^}}# 1 "subc-assertions"{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(enum I) == 16, "sizeof enum I");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Alignof(enum I) == 16, "_Alignof enum I");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(I0) == 0xffffffffffffffffULL && ((I0) <= 0) == 0, "clang: value I0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(I0, unsigned long: 1, default: 0), "clang: type I0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(I1) == 0x0ULL && ((I1) <= 0) == 1, "clang: value I1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(I1, int: 1, default: 0), "clang18: type I1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(I1, unsigned long: 1, default: 0), "clang23: type I1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(I2) == 0x1ULL && ((I2) <= 0) == 0, "clang: value I2");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(I2, int: 1, default: 0), "clang18: type I2");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(I2, unsigned long: 1, default: 0), "clang23: type I2");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(enum J) == 8, "sizeof enum J");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Alignof(enum J) == 8, "_Alignof enum J");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(J0) == 0x7fffffffffffffffULL && ((J0) <= 0) == 0, "value J0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(J0, long: 1, default: 0), "clang: type J0");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(J1) == 0x8000000000000000ULL && ((J1) <= 0) == 1, "clang: value J1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(J1, long: 1, default: 0), "clang: type J1");{{$}}
// CHECK-NEXT: {{^}}_Static_assert((unsigned long long)(J2) == 0x1ULL && ((J2) <= 0) == 0, "value J2");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(J2, int: 1, default: 0), "clang18: type J2");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Generic(J2, long: 1, default: 0), "clang23: type J2");{{$}}
