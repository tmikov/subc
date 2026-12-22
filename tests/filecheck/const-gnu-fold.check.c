// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// GNU folding in the contexts that need an integer constant expression: the offsetof idiom
// `(unsigned long)&((struct S *)0)->m` folds, with the default-on warning of an array bound
// folded at file scope or in a member, silently in a prototype, and with the extension's warning
// (off by default) and `this conversion is not allowed in a constant expression` in an
// enumerator, a bit-field width or `_Static_assert`; it equals `__builtin_offsetof` on every
// target. `__builtin_offsetof` is an integer constant expression when its indexes are (negative
// and out-of-range ones too), not otherwise. A read of a `const` object, a character of a string
// literal and `&g != 0` fold without a note; `(long)&g` does not fold.
// clang-format off
struct S {
  int a; int m[4]; char c; long double ld; short sh[3]; struct { char x; long double y; } in;
};
int a1[(unsigned long)&((struct S *)0)->m[2]];
int a2[__builtin_offsetof(struct S, m[2])];
enum { E1 = (unsigned long)&((struct S *)0)->m[2], E2 = __builtin_offsetof(struct S, m[2]) };
enum { E3 = (char *)&((struct S *)0)->m[2] - (char *)0 };
enum { E4 = (unsigned long)&((struct S *)0)->m[2] - (unsigned long)&((struct S *)0)->m[0] };
int a3[(int)(long)&((struct S *)0)->m];
int a4[1 + (unsigned long)&((struct S *)0)->m];
unsigned long a5 = (unsigned long)&((struct S *)0)->m[2];
int a6 = (int)(unsigned long)&((struct S *)0)->m[2];
char a7 = (char)(unsigned long)&((struct S *)0)->m[2];
_Static_assert((unsigned long)&((struct S *)0)->ld == __builtin_offsetof(struct S, ld), "");
_Static_assert((unsigned long)&((struct S *)0)->sh[2] == __builtin_offsetof(struct S, sh[2]), "");
_Static_assert((unsigned long)&((struct S *)0)->in.y == __builtin_offsetof(struct S, in.y), "");
_Static_assert((unsigned long)&((struct S *)0)->c == __builtin_offsetof(struct S, c), "");
_Static_assert((unsigned long)&((struct S *)0)->a == 0, "");
_Static_assert(__builtin_offsetof(struct S, in.y) == 80, "");
struct U {
  int b1 : (unsigned long)&((struct S *)0)->m[1]; int arr[(unsigned long)&((struct S *)0)->m[1]];
};
typedef int TA[(unsigned long)&((struct S *)0)->m[1]];
void g1(int a[(unsigned long)&((struct S *)0)->m[1]]);
int (*pa)[(unsigned long)&((struct S *)0)->m[1]];
int i;
int f(int j, int a[__builtin_offsetof(struct S, m[j])]);
enum { F1 = __builtin_offsetof(struct S, m[i]) };
enum { F2 = __builtin_offsetof(struct S, m[-1]) };
enum { F3 = __builtin_offsetof(struct S, m[10]) };
enum { F4 = __builtin_offsetof(struct S, m[2]) };
_Static_assert(F2 == 0 && F3 == 44 && F4 == 12, "");
_Static_assert(__builtin_offsetof(struct S, m[i]) == 0, "");
int b0[__builtin_offsetof(struct S, m[i])];
struct V { int x[__builtin_offsetof(struct S, m[i])]; int w : __builtin_offsetof(struct S, m[i]); };
int s1 = sizeof(__builtin_offsetof(struct S, m[i]));
typedef __typeof__(__builtin_offsetof(struct S, m[i])) TT;
typedef unsigned long TT;
const int ci = 3; int g; int fn(void); int fa(int); struct R { char c[5]; } r(void);
int b1[ci];
enum { G1 = ci };
int b2["abc"[1] - 'a' + 1];
enum { G2 = "abc"[1] };
int b4[__builtin_strlen("abc")];
enum { G3 = __builtin_strlen("abc") };
int b5[sizeof(fn())];
int b6[sizeof(r().c)];
int b7[sizeof(fa(1, 2))];
int b8[(long)&g];
enum { G4 = (long)&g };
int b9[&g != 0];
enum { G5 = &g != 0 };
int b10[__builtin_constant_p(g) ? 1 : 2];
int b11[(int)1.5 + (int)2.5];
_Static_assert((int)(1.0 + 1.0) == 2, "");
_Static_assert(ci == 3, "");
int b12[0 && g];
int b13[1 || g];
int b14[__builtin_types_compatible_p(int, const int) + 1];
int c1 = __builtin_choose_expr(2147483647 + 1, 1, 2);
int c2[__builtin_choose_expr(2147483647 + 1, 1, 2)];
int c3 = __builtin_choose_expr(g, 1, 2);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:15:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:20:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:32:55: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:36:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:39:44: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:45:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:46:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:46:94: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:53:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:59:21: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:50:44: note: 'fa' declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:61:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:62:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:62:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:63:14: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:69:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:71:43: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:15:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:17:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:17:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:18:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:18:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:19:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:19:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:20:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:25:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:25:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:26:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:26:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:27:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:27:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:28:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:28:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:29:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:32:12: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:32:12: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:32:55: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:36:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:39:44: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:45:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:46:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:46:94: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:52:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:53:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:54:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:59:21: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:50:44: note: 'fa' declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:61:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:62:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:62:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:63:14: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:63:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:66:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:67:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:69:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:71:43: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:15:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:20:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:32:55: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:36:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:39:44: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:45:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:46:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:46:94: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:53:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:59:21: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:50:44: note: 'fa' declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:61:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:62:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:62:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:63:14: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:69:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:71:43: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:15:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:20:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:30:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, in.y) == 80': 
// CHECK-NEXT: {{.*}}.c:30:51: note: expression evaluates to '48 == 80'
// CHECK-NEXT: {{.*}}.c:32:55: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:36:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:39:44: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:45:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:46:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:46:94: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:53:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:59:21: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:50:44: note: 'fa' declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:61:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:62:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:62:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:63:14: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:69:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:71:43: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:15:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:20:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:21:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:32:55: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:34:13: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:36:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:39:44: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:45:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:46:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:46:94: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:53:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:59:21: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:50:44: note: 'fa' declared here
// CHECK-NEXT: {{.*}}.c:60:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:61:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:13: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:62:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:62:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:63:14: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:69:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:71:43: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{^}}END{{$}}
