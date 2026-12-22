// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Addresses in integer constant expressions: never integer constant expressions, they fold
// where Clang's evaluator folds them (the GNU extension's warning, off by default, with the
// first note of the evaluation), and are errors where it does not, with its note: the
// comparisons it cannot decide print their operands as Clang does (`&s.ins[2].x`, `&g + 1`,
// `(int *)4`, `0`, `&"abc"[1]`, anonymous members); a conversion between a pointer and an
// integer or to another pointer type is `this conversion is not allowed in a constant
// expression`, the outer one first; an address converted to an integer stays an address, which
// only `+`, `-` with an integer, conversions to integers of its width and truth tests keep.
// clang-format off
int g, h; int arr[10]; struct S { int a; int b[3]; } s; void f(void);
struct In { char c; int x; };
struct T {
  char a; struct { short p; int q; }; struct In in; int arr[3]; struct In ins[4]; int fam[];
} t;
extern int ea[]; __attribute__((weak)) int w; void *vp;
enum { E1 = &g < &h };
enum { E2 = &g == (int *)4 };
enum { E3 = "a" == "a" };
enum { E4 = &arr[10] == &g };
enum { E5 = &g - &h };
enum { E6 = &arr[2] - &arr[0] };
enum { E7 = (long)&g == 0 };
enum { E8 = (long)&g * 2 };
enum { E9 = (int)&g };
enum { E10 = (char *)&arr[4] - (char *)arr };
enum { E11 = &g == &h };
enum { E12 = &arr[1] < &arr[2] };
enum { E13 = (int *)8 - (int *)4 };
enum { E14 = &arr[12] - &arr[0] };
enum { E15 = &s.b[2] - &s.a };
enum { E16 = -(long)&g };
enum { E17 = !(long)&g };
enum { E18 = (long)&g ? 1 : 2 };
enum { E19 = (long)&g && 1 };
enum { E20 = (short)(long)&g };
enum { E21 = (_Bool)&g };
enum { E22 = (long)&g - (long)&g };
enum { E23 = *&g };
enum { E24 = arr[1] };
enum { E25 = s.a };
enum { E26 = (char *)&g - (char *)&g };
enum { E27 = &g > 0 };
enum { E28 = (long)((char *)&g + 1) - 1 };
enum { E29 = (int *)(void *)&g == &g };
enum { E30 = (int *)0 + 1 == 0 };
enum { E31 = &((struct S *)0)->a == 0 };
enum { E32 = 1 ? 2 : (int)&g };
enum { E33 = &t.q < &g };
enum { E34 = &t.ins[2].x < &g };
enum { E35 = (char *)&g + 3 < (char *)&h };
enum { E36 = &g + 1 < &h };
enum { E37 = "abc" + 1 < (char *)&h };
enum { E38 = &w == &g };
enum { E39 = ea + 1 < &g };
enum { E40 = t.fam + 1 < &g };
enum { E41 = (int *)&t.in < &g };
enum { E42 = (int *)0 < &g };
enum { E43 = &arr[10] == &h };
enum { E44 = &g + 1 == &h };
enum { E45 = (char *)&g + 4 == (char *)&h };
enum { E46 = &t.ins[1] - &t.ins[4] };
enum { E47 = &arr[2] - &arr[12] };
enum { E48 = (long)(&g + 1) - (long)&g };
enum { E49 = (int)((long)&g - (long)&g) };
enum { E50 = ((void)g, 1) };
enum { E51 = ((void)*vp, 1) };
enum { E52 = (*vp, 1) };
enum { E53 = (&*vp, 1) };
enum { E54 = __builtin_constant_p(&g) + __builtin_constant_p("abc") * 2 +
  __builtin_constant_p((int *)0) * 4 + __builtin_constant_p((long)&g) * 8 +
  __builtin_constant_p("abc" + 1) * 16 };
_Static_assert(E54 == 6, "");
int b1[(long)&g];
int b2[&g != 0];
int b3[__builtin_constant_p(g) ? 1 : 2];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:18:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:18:16: note: comparison between '&g' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:19:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:19:16: note: comparison of numeric address '(int *)4' with pointer '&g' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:20:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:17: note: comparison of addresses of literals has unspecified value
// CHECK-NEXT: {{.*}}.c:21:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:21:22: note: comparison against pointer '&arr[10]' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:22:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:24:22: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:25:22: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:13: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:33:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:37:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:37:21: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:39:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:40:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:17: note: comparison between '&g' and '0' has unspecified value
// CHECK-NEXT: {{.*}}.c:45:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:45:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:48:32: warning: comparison of address of '((struct S *)0)->a' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:49:22: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:50:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:50:19: note: comparison between '&t.struct T::(anonymous at {{.*}}.c:15:11).q' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:51:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:26: note: comparison between '&t.ins[2].x' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:52:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:52:29: note: comparison between '&g + 3' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:53:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:53:21: note: comparison between '&g + 1' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:54:20: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:54:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:54:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:54:24: note: comparison between '&"abc"[1]' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:55:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:55:17: note: comparison against address of weak declaration '&w' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:56:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:56:21: note: comparison between '&ea[1]' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:57:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:57:24: note: comparison between '&t + 17' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:58:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:58:27: note: comparison between '&t + 3' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:59:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:59:23: note: comparison between '0' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:60:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:60:23: note: comparison against pointer '&arr[10]' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:61:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:21: note: comparison against pointer '&g + 1' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:62:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:62:29: note: comparison against pointer '&g + 4' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:65:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:65:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:66:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:66:20: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:67:21: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:68:21: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:68:21: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:69:15: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:69:15: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:69:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:70:15: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:70:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:73:30: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:73:30: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:75:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:76:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:76:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:18:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:18:16: note: comparison between '&g' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:19:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:19:16: note: comparison of numeric address '(int *)4' with pointer '&g' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:20:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:20:17: note: comparison of addresses of literals has unspecified value
// CHECK-NEXT: {{.*}}.c:21:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:21:22: note: comparison against pointer '&arr[10]' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:22:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:23:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:24:22: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:25:22: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:13: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:13: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:27:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:27:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:28:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:31:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:31:15: note: cannot refer to element 12 of array of 10 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:32:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:32:22: note: subtracted pointers are not elements of the same array
// CHECK-NEXT: {{.*}}.c:33:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:34:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:34:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:35:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:35:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:36:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:36:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:37:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:37:21: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:38:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:39:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:40:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:43:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:44:17: warning: ordered comparison between pointer and zero ('int *' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:44:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:17: note: comparison between '&g' and '0' has unspecified value
// CHECK-NEXT: {{.*}}.c:45:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:45:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:46:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:46:14: note: cast from 'void *' is not allowed in a constant expression in C++ standards before C++2c
// CHECK-NEXT: {{.*}}.c:47:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:47:23: note: cannot perform pointer arithmetic on null pointer
// CHECK-NEXT: {{.*}}.c:48:32: warning: comparison of address of '((struct S *)0)->a' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:48:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:32: note: cannot access field of null pointer
// CHECK-NEXT: {{.*}}.c:49:22: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:49:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:50:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:50:19: note: comparison between '&t.struct T::(anonymous at {{.*}}.c:15:11).q' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:51:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:51:26: note: comparison between '&t.ins[2].x' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:52:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:52:29: note: comparison between '&g + 3' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:53:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:53:21: note: comparison between '&g + 1' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:54:20: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:54:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:54:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:54:24: note: comparison between '&"abc"[1]' and '&h' has unspecified value
// CHECK-NEXT: {{.*}}.c:55:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:55:17: note: comparison against address of weak declaration '&w' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:56:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:56:21: note: comparison between '&ea[1]' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:57:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:57:24: note: comparison between '&t + 17' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:58:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:58:27: note: comparison between '&t + 3' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:59:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:59:23: note: comparison between '0' and '&g' has unspecified value
// CHECK-NEXT: {{.*}}.c:60:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:60:23: note: comparison against pointer '&arr[10]' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:61:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:61:21: note: comparison against pointer '&g + 1' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:62:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:62:29: note: comparison against pointer '&g + 4' that points past the end of a complete object has unspecified value
// CHECK-NEXT: {{.*}}.c:63:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:64:14: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:64:25: note: cannot refer to element 12 of array of 10 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:65:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:65:14: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:66:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:66:20: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:67:21: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:68:21: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:68:21: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:69:15: warning: ISO C does not allow indirection on operand of type 'void *'
// CHECK-NEXT: {{.*}}.c:69:15: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:69:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:70:15: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:70:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:73:30: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:73:30: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:75:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:76:9: warning: comparison of address of 'g' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:76:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{^}}END{{$}}
