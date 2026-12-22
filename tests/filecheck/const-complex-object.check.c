// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s
// A constant complex object with a braced initializer has a value later constant expressions
// read, as Clang has it: `{x, y}` the two parts, `{x}` the real part (or the whole value if x
// is complex, converted to the object's type), `{}` zero.

static const _Complex double c = {1, 2};
_Complex double d = c;
static const _Complex double c1 = {1};
_Complex double d1 = c1;
static const _Complex double c0 = {};
_Complex double d0 = c0;
static const _Complex int ci = {3, 4};
_Complex int di = ci;
static const _Complex float cf = {(_Complex double){1, 2}};
_Complex float df = cf;
_Static_assert(c == (_Complex double){1, 2}, "");
_Static_assert(c1 == 1, "");
_Static_assert(c0 == 0, "");
_Static_assert(ci == (_Complex int){3, 4}, "");
_Static_assert(cf == (_Complex float){1, 2}, "");
_Static_assert(c != (_Complex double){1, 3}, "");
_Static_assert((int)c == 2, "");
int a[(int)(c * (_Complex double){0, -1})];
_Static_assert(sizeof(a) == 2 * sizeof(int), "");

// CHECK: BEGIN
// CHECK-NEXT: ==
// CHECK-NEXT: {{.*}}const-complex-object.check.c:22:16: error: static assertion failed due to requirement '(int)c == 2':
// CHECK-NEXT: {{.*}}const-complex-object.check.c:22:23: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}const-complex-object.check.c:23:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}const-complex-object.check.c:6:34: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:10:35: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:12:23: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:12:32: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:13:10: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:14:52: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:16:38: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:16:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:17:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:18:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:19:32: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:19:36: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:19:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:20:38: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:20:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:21:38: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:21:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:22:21: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:22:16: error: static assertion failed due to requirement '(int)c == 2':
// CHECK-NEXT: {{.*}}const-complex-object.check.c:22:23: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}const-complex-object.check.c:23:34: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}const-complex-object.check.c:23:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: END
