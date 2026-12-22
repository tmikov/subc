// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// Initializers: an assignment-expression is parsed, a comma in it only inside brackets or the
// middle operand of a `?:`, so the declarators after it are declared (a redeclaration with
// another type shows it), but not one that a missing `;` hides (Clang declares `b2`); after an
// error in it, the rest is skipped to the next `,` or `;`; a brace-enclosed initializer is parsed
// as a unit. The declaration with the initializer is what Clang makes of it: a definition (a
// second one is `redefinition of 'a3'`), an object declared `extern` warned about, a typedef name
// or a function given an initializer an error; an invalid declaration ignores it (no
// redefinition for `x5`). The diagnostics are Clang's.
// clang-format off
int a1 = 1 ? 2, 3 : 4, b1;
long b1;
int a2 = 1 int b2 = 2;
long b2;
int a3 = 1; int a3 = 2;
extern int e4 = 1;
unknown_t x5 = 1; int x5 = 2;
typedef int T6 = 1;
int f7(void) = 1;
int a8[] = {1, 2}, b8;
long b8;
static int s9 = 1; static int s9;
int g10 = 2; extern int g10;
int h11; int h11 = 3; int h11 = 4;
void v12 = 1;
extern void v13 = 1;
int a14 = 1, b14 = 2, c14;
long c14;
int c15 = (1, 2), d15;
long d15;
_Alignas(16) extern int m16; int m16 = 1;
int a17 = 1 ? 2 : 3, b17;
long b17;
int a18[2] = { [1] = 1, 2 }, b18;
long b18;
int n19; _Static_assert(n19, "x");
int b19;
long b19;
int k20 = 1 }
int l20;
double l20;
int m21 = 1);
int n22 = 1 ? 2 : 3 ];
int c23 = (1;
int d23; double d23;
int e24 = {1, (2, 3)}, f24; double f24;
int g25 = 1 ? (2, 3) : 4, h25; double h25;
int a26 = 1, b26[-1], c26 = 2;


// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:12:14: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:13:6: error: redefinition of 'b1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:12:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:15:6: error: redefinition of 'b2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:14:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:17: error: redefinition of 'a3'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:18:1: error: unknown type name 'unknown_t'
// CHECK-NEXT: {{.*}}.c:19:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:20:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:22:6: error: redefinition of 'b8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:21:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:27: error: redefinition of 'h11'
// CHECK-NEXT: {{.*}}.c:25:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:27:13: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:29:6: error: redefinition of 'c14' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:28:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:31:6: error: redefinition of 'd15' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:30:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:34: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:32:1: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:34:6: error: redefinition of 'b17' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:33:22: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:25: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:36:6: error: redefinition of 'b18' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:35:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:39:6: error: redefinition of 'b19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:38:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:40:13: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:42:8: error: redefinition of 'l20' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:41:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:12: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:44:21: error: extraneous ']' before ';'
// CHECK-NEXT: {{.*}}.c:45:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:45:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:46:17: error: redefinition of 'd23' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:16: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:47:15: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:47:36: error: redefinition of 'f24' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:47:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:16: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:48:39: error: redefinition of 'h25' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:48:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:18: error: 'b26' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:49:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{^}}END{{$}}
