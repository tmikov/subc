// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// The alignment builtins on addresses fold as Clang's evaluator folds them: known when the
// alignment of the object at the offset is enough, or when the object's alignment is and the
// offset decides; the alignment of an object is its `_Alignas` or its type's, raised to 16 for
// an array of 16 bytes or more on x86-64. Otherwise Clang's note at the address.
// clang-format off
int big[4]; int small[3]; char cbig[16]; char c15[15]; long double ld; int g;
_Alignas(32) int al; struct S { char c; int i; } s; double d;
enum { A1 = __builtin_is_aligned(big, 16) };
enum { A2 = __builtin_is_aligned(small, 16) };
enum { A3 = __builtin_is_aligned(cbig, 16) };
enum { A4 = __builtin_is_aligned(c15, 2) };
enum { A5 = __builtin_is_aligned(&ld, 16) };
enum { A6 = __builtin_is_aligned(&al, 32) };
enum { A7 = __builtin_is_aligned(&s.i, 4) };
enum { A8 = __builtin_is_aligned(&g + 1, 4) };
enum { A9 = __builtin_is_aligned((char *)&g + 2, 4) };
enum { A10 = __builtin_is_aligned((char *)&g + 2, 2) };
enum { A11 = __builtin_is_aligned("abc", 2) };
enum { A12 = __builtin_is_aligned(&d, 8) };
enum { A13 = __builtin_is_aligned(&big[1], 8) };
enum { A14 = __builtin_is_aligned(&g, 64) };
int *p1 = __builtin_align_up(&big[1], 8);
int *p2 = __builtin_align_down(&big[1], 8);
int *p3 = __builtin_align_up(&big[1], 4);
int p4 = __builtin_is_aligned(&g, 4);
int p5 = __builtin_is_aligned(&g, 8);
_Static_assert(__builtin_align_up(&big[1], 8) == &big[2], "");
_Static_assert(__builtin_align_down((char *)&big[1] + 1, 4) == (char *)&big[1], "");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:11:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:13:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:34: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:20:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:35: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:23:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:35: note: cannot constant evaluate whether run-time alignment is at least 64
// CHECK-NEXT: {{.*}}.c:28:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:10:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:11:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:11:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:12:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:12:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:13:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:34: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:20:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:35: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:22:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:22:35: note: cannot constant evaluate whether run-time alignment is at least 8
// CHECK-NEXT: {{.*}}.c:23:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:35: note: cannot constant evaluate whether run-time alignment is at least 64
// CHECK-NEXT: {{.*}}.c:24:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:28:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:29:35: note: cannot constant evaluate the result of adjusting alignment to 8
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:10:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:10:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:11:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:11:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:12:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:12:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:13:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:34: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:14:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:14:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:20:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:35: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:22:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:22:35: note: cannot constant evaluate whether run-time alignment is at least 8
// CHECK-NEXT: {{.*}}.c:23:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:35: note: cannot constant evaluate whether run-time alignment is at least 64
// CHECK-NEXT: {{.*}}.c:24:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:28:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:29:35: note: cannot constant evaluate the result of adjusting alignment to 8
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:11:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:13:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:34: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:20:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:35: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:23:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:35: note: cannot constant evaluate whether run-time alignment is at least 64
// CHECK-NEXT: {{.*}}.c:28:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:11:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:11:34: note: cannot constant evaluate whether run-time alignment is at least 16
// CHECK-NEXT: {{.*}}.c:13:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:34: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:20:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:35: note: cannot constant evaluate whether run-time alignment is at least 2
// CHECK-NEXT: {{.*}}.c:23:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:35: note: cannot constant evaluate whether run-time alignment is at least 64
// CHECK-NEXT: {{.*}}.c:28:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:37: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{^}}END{{$}}
