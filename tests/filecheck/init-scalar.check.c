// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// Brace-enclosed initializers of scalars, structures and unions taken as scalars, and
// initializers on what cannot be initialized: the excess elements, the extra braces, the C23 empty
// initializer, the complex parts (an extension), designators on a scalar, incomplete types; an
// object declared extern, tentative definitions and definitions with braces.
// clang-format off
struct S { int m; } s0;
struct S s = 1;
int x = s0;
int y = {1};
int y2 = {1, 2};
int y3 = {{1}};
int y4 = {};
int *p9 = {0};
char *cp = {"x"};
_Complex double cd = {1, 2};
_Complex double cd2 = 1;
double d3 = {1.5, 2};
int y5 = {(1)};
int y6 = {1,};
int y7 = {{{1}}};
int y8 = {.m = 1};
int y9 = {[0] = 1};
typedef int T = 1;
int fn(void) = 1;
struct I iv = {1};
struct I iw = 1;
int ia[] = 1;
int n;
extern int ea[];
int ib[] = {};
void v = 1;
int fa(void) = {1};
int t5; int t5 = {1}; int t5;
extern int e5 = {1};
static int st5; static int st5 = {2};
int u5 = {1}; int u5;
extern int v5; int v5 = {3};
int w5 = {1}; int w5 = {2};
int a5[] = {1, 2}; int a5[];
int b5[]; int b5[3] = {1};
int z5[0] = {};
_Complex double cx1 = {1.5, 2.5, 3.5};
_Complex int cx2 = {1, 2};
_Complex double cx3 = {{1}};
_Complex double cx4 = {.re = 1};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:10: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:10:5: error: initializing 'int' with an expression of incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:12:14: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:13:11: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:19:19: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:22:11: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:22:12: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:23:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:24:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:25:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:26:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:27:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:28:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:33:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:34:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:36:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:40:19: error: redefinition of 'w5'
// CHECK-NEXT: {{.*}}.c:40:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:34: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:46:24: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:47:17: error: initialization of non-aggregate type '_Complex double' with a designated initializer list
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:9:10: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:10:5: error: initializing 'int' with an expression of incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:12:14: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:13:11: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:14:10: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:17:22: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:19:19: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:22:11: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:22:12: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:23:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:24:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:25:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:26:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:27:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:28:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:32:12: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:32:12: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:33:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:34:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:36:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:40:19: error: redefinition of 'w5'
// CHECK-NEXT: {{.*}}.c:40:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:8: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:43:13: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:44:23: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:44:34: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:45:10: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:45:20: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:46:24: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:47:17: error: initialization of non-aggregate type '_Complex double' with a designated initializer list
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:9:10: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:10:5: error: initializing 'int' with an expression of incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:12:14: error: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:13:11: error: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:14:10: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:17:22: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:19:19: error: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:22:11: error: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:22:12: error: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:23:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:24:5: error: initialization of non-aggregate type 'int' with a designated initializer list
// CHECK-NEXT: {{.*}}.c:25:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:26:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:27:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:28:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:27:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:32:12: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:32:12: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:33:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:34:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:36:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:40:19: error: redefinition of 'w5'
// CHECK-NEXT: {{.*}}.c:40:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:8: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:43:13: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:44:23: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:44:34: error: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:45:10: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:45:20: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:46:24: error: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:47:17: error: initialization of non-aggregate type '_Complex double' with a designated initializer list
// CHECK-NEXT: {{^}}END{{$}}
