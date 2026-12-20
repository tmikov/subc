// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// A floating literal under `__extension__` cast to an integer type is an integer constant
// expression, as in Clang 18, in each context; a floating expression that is not a literal is
// not one.
// clang-format off
int n10[(int)__extension__ 1.5];
_Alignas((int)__extension__ 8.0) int y;
enum { a = (int)__extension__ 1.0 };
int n11[(int)(__extension__ (2.5))];
_Static_assert((int)__extension__ 1.0, "");
struct S { int b : (int)__extension__ 3.0; };
enum { b = (int)__extension__ (1.0 + 1.0) };
int n12[(int)__extension__ (1.0 + 1.0)];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:14:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:13:12: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:14:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:13:12: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:14:5: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{^}}END{{$}}
