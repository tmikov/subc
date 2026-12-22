// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// Brackets written before the name of a declarator that must have one, and the operand of
// `__typeof__` of an expression, which is the parenthesized expression alone: a postfix operator
// after it belongs to the declarator (a name in parentheses, the brackets of an array), as in
// Clang. Brackets before the name are taken as written after it, with Clang's error at the end
// of the declarator; without a name, the declarator's own error (at the brackets before a `;`).
// clang-format off
int x, f(int), i;
__typeof__(x) (y);
__typeof__(f) (*fp);
__typeof__(x) (*fpa)[3];
int a[3]; __typeof__(a)[0] t;
__typeof__(i)[2] t16;
__typeof__(x) (z) = 1;
__typeof__(x)(w), (v);
int y2 = sizeof(y) + sizeof(fp) + sizeof(fpa) + sizeof(z) + sizeof(w) + sizeof(v);
int [2] t17;
int [2] *p;
int *[2] q;
int [1][2] r;
int [2] (s);
int [2];
int [2] = 1;
struct S { int [2] m; int [3]; };
typedef __typeof__(y) TY; typedef struct Z TY;
typedef __typeof__(fp) TF; typedef struct Z TF;
typedef __typeof__(fpa) TA; typedef struct Z TA;
typedef __typeof__(t) TT; typedef struct Z TT;
typedef __typeof__(t16) T16; typedef struct Z T16;
typedef __typeof__(p) TP; typedef struct Z TP;
typedef __typeof__(q) TQ; typedef struct Z TQ;
typedef __typeof__(r) TR; typedef struct Z TR;
typedef __typeof__(s) TS; typedef struct Z TS;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:29: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:14:21: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:18:12: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:19:11: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:20:11: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:21:13: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:22:12: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:23:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:24:9: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:25:21: error: brackets are not allowed here; to declare an array, place the brackets after the identifier
// CHECK-NEXT: {{.*}}.c:25:27: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:26:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (y)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:26:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (fp)' (aka 'int (*)(int)'))
// CHECK-NEXT: {{.*}}.c:27:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (fpa)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:28:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (t)' (aka 'int[0][3]'))
// CHECK-NEXT: {{.*}}.c:29:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (t16)' (aka 'int[2]'))
// CHECK-NEXT: {{.*}}.c:30:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (p)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:31:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (q)' (aka 'int *[2]'))
// CHECK-NEXT: {{.*}}.c:32:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (r)' (aka 'int[1][2]'))
// CHECK-NEXT: {{.*}}.c:33:23: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:44: error: typedef redefinition with different types ('struct Z' vs 'typeof (s)' (aka 'int[2]'))
// CHECK-NEXT: {{.*}}.c:34:23: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
