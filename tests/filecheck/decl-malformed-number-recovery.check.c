// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// A malformed number where a declaration needs a constant is reported once, as in Clang 18, and
// its expression dropped: alone in an array bound it leaves the array without a bound (the
// tentative definition then has one element), in a larger bound it makes the declarator invalid;
// a `_Static_assert` is not checked; a bit-field width is dropped (a member, not a bit-field); an
// enumerator takes the next value. (The texts of the malformed numbers are subc's own.)
// clang-format off
_Static_assert(08, "");
int a[0x1g];
enum { E = 08, F };
_Static_assert(E == 0 && F == 1, "the next values");
struct S { int b : 08; };
_Static_assert(sizeof(struct S) == 4, "b is a member");
struct S2 { char c; int d : 1 + 08; };
_Static_assert(sizeof(struct S2) == 8, "d is a member");
_Alignas(0x1g) int z;
int c[1 + 09];
_Static_assert(1 + 0x1g, "m");
int e[(0x1g)];
int f[-0x1g];
int g[sizeof(int[0x1g])];
int h[1.5e];
enum { A = (08), B, G = 2 + 08, H };
_Static_assert(A == 0 && B == 1 && G == 2 && H == 3, "values dropped");
enum { K = 5, L = 08 + 3, M, N = 7, O = 08 };
_Static_assert(L == 6 && M == 7 && O == 8, "the next values");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:16: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:10:7: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:11:12: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:13:20: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:15:33: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:17:10: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:18:11: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:19:20: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:20:8: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:21:8: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:22:18: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:22:7: error: invalid application of 'sizeof' to an incomplete type 'int[]'
// CHECK-NEXT: {{.*}}.c:23:7: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:24:13: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:24:29: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:26:19: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:26:41: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:10:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:23:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:9:16: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:10:7: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:11:12: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:13:20: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:15:33: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:17:10: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:18:11: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:19:20: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:20:8: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:21:8: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:22:18: error: invalid hex constant
// CHECK-NEXT: {{.*}}.c:22:7: error: invalid application of 'sizeof' to an incomplete type 'int[]'
// CHECK-NEXT: {{.*}}.c:23:7: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:24:13: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:24:29: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:26:19: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:26:41: error: invalid octal constant
// CHECK-NEXT: {{.*}}.c:10:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:23:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}END{{$}}
