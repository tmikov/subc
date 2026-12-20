// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -E; echo END; } | %filecheck %s

// An integer constant too large for every type, in each radix: Clang's `integer literal is too
// large to be represented in any integer type`, after which the constant is the low 64 bits of
// its value, of type `unsigned long long` (spelled `0ULL` in a failed static assertion), also in
// `#if` (where an operand not evaluated is silent) and in `#pragma pack`.
// clang-format off
_Static_assert(0x10000000000000000, "");
_Static_assert(0x10000000000000001 == 1 && 0xFFFFFFFFFFFFFFFF0 == 0xFFFFFFFFFFFFFFF0, "");
_Static_assert(18446744073709551626 == 10, "");
_Static_assert(02000000000000000000001 == 1, "");
_Static_assert(0b10000000000000000000000000000000000000000000000000000000000000001 == 1, "");
_Static_assert(-0x10000000000000000, "");
_Static_assert(sizeof(0x10000000000000000) == 8 && (0x10000000000000000 - 1 > 0), "");
int a1 __attribute__((aligned(0x10000000000000010)));
#if 0x10000000000000001 == 1
int ok;
#endif
#if 0 && 0x10000000000000000
#endif
#pragma pack(0x10000000000000000)
int a2;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:8:16: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:8:16: error: static assertion failed: 
// CHECK-NEXT: {{.*}}.c:9:16: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:9:44: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:10:16: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:11:16: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:12:16: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:13:17: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:13:16: error: static assertion failed due to requirement '-0ULL': 
// CHECK-NEXT: {{.*}}.c:14:23: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:14:53: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:15:31: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:16:5: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:21:14: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{^}}== -E{{$}}
// CHECK-NEXT: {{.*}}.c:16:5: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{^}}END{{$}}
