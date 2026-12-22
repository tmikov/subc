// RUN: { o() { echo "== $*"; out=$(%subc -fsyntax-only -w "$@" %s 2>&1); status=$?; echo "$out" | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo "status=$status"; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; echo END; } | %filecheck %s

// The size of an enumeration with a constant whose implicit increment Clang wraps past the
// largest type: on the Linux targets GCC's, which goes on to 2^64 (16 bytes), as long as only
// implicit increments follow; an enumerator written after the wrapped one may be computed from it
// (Clang's value), and the enumeration keeps the size Clang's values give, which is GCC's too
// here. GCC 13 and Clang 18 give the sizes asserted on the Linux targets, but for `enum I`, which
// Clang makes 8 bytes; on macOS, Clang's.
enum I { I0 = 0xffffffffffffffffUL, I1, I2 };
enum J { J0 = 0x7fffffffffffffffL, J1, J2 = 1 };
enum K { K0 = 0x7fffffffffffffffL, K1, K2 = K1 };
enum Q { Q0 = 0x7fffffffffffffffL, Q1, Q2 = Q1 + 1 };
#ifdef __APPLE__
_Static_assert(sizeof(enum I) == 8, "enum I");
#else
_Static_assert(sizeof(enum I) == 16, "enum I");
#endif
_Static_assert(sizeof(enum J) == 8, "enum J");
_Static_assert(sizeof(enum K) == 8, "enum K");
_Static_assert(sizeof(enum Q) == 8, "enum Q");

// CHECK: BEGIN
// CHECK-NEXT: == --target=x86_64-linux-gnu
// CHECK-NEXT: status=0
// CHECK-NEXT: == --target=aarch64-linux-gnu
// CHECK-NEXT: status=0
// CHECK-NEXT: == --target=arm64-apple-macos
// CHECK-NEXT: status=0
// CHECK-NEXT: END
