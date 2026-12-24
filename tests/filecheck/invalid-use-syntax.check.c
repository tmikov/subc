// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+: (error|warning|note): ' | %filecheck %s

// A use of an invalid declaration gives no expression and no message: the parser goes on as after a
// valid one, so that the syntax errors after it are reported and nothing is skipped. After an
// error that is reported, the rest is skipped.
// clang-format off
typedef int A[3]; struct S { int a, b; int c[4]; }; int ok; int fn(int);
int x[-1];
_Atomic A y;
int f(int q[-1]);
// Initializers.
int a1 = x 5;
int a2 = x);
int a3 = y 5, a4 = 1;
int a5 = f(1)
int a6 = 5;
int a7 = sizeof a6;
static int a8 = x + 1 5;
// Parentheses, the conditional operator, prefixes.
int b1 = (x;
int b2 = (x 5) 6;
int b3 = ((y 5) 6;
int b4 = x ? 1 2 : 3;
int b5 = (ok ? x 5 : 3;
int b6 = (x ? 1 2) 5;
int b7 = -x 5;
int b8 = (int)x 5;
int b9 = sizeof x 5;
int b10 = sizeof(int[x]) 5;
int b11 = sizeof(int[x 5]) 5;
int b12 = sizeof(int[x])[1 2];
int b13 = sizeof(x)[1 2] 5;
int b14 = x + sizeof int 5;
int b15 = (__typeof__(x)){1} 5;
int b16 = sizeof(__typeof__(x)){1} 5;
// Calls, subscripts and members.
int c1 = x(1 2);
int c2 = f(x 5, 1 2);
int c3 = fn(x, 1 2);
int c4 = fn(x;
int c6 = (x 5)(1 2);
int c7 = ok[x 5];
int c8 = x[1 2];
int c9 = x.a 5;
int c10 = x.5;
int c11 = x++ 5;
// Lists and designators.
int d1[] = {x x};
int d2[] = {x;
int d3[] = {y 5, 1 2};
int d4[] = {{y 5}, 1 2};
int d5[] = {(x 5), 2 3};
int d6[] = {[x] = 1 2};
int d7[] = {[x 5] = 1 2};
int d8[] = {[1 ... x 5] = 1 2};
int d9[] = {[x ... 2] = 1 2};
struct S d10 = {.a = x 5};
int d11 = (struct S){x 5}.a;
int d12 = (struct S){x}.a 5;
int d13 = (struct S){x}[1 2];
int d14[2] = {x} 5;
// The builtins that are keywords.
int e1 = _Generic(x 5, int: 1);
int e2 = _Generic(x, int 1);
int e3 = _Generic(1, int: x 5, float: 2);
int e4 = _Generic(1, int: x, 5: 2);
int e5 = _Generic(sizeof(int[x]), int[x]: 1, int[x] 2);
int e6 = __builtin_offsetof(struct S, c[x 5]);
int e7 = __builtin_offsetof(struct S, c[x].5);
int e8 = __builtin_offsetof(struct S, c[x] 5);
int e9 = __builtin_choose_expr(x 5, 1, 2);
int e10 = __builtin_choose_expr(1, y, 3;
int e14 = _Generic(1, __typeof__(struct { int a int b; }): x, int: 1 2);
int e12 = _Generic(int[x], int 1);
int e13 = __builtin_offsetof(struct S, c[x 5]) 6;
int e11 = __builtin_choose_expr(1, x, 2) 5;
// Type names.
int k1 = sizeof(int[x] 5) 6;
int k2 = sizeof(int[x][1 5]) 6;
int k3 = sizeof(_Atomic(int[x] 5)) 6;
_Atomic(int[x] 5) k4;
_Atomic(int[x]) k5; int k6 = k5 5;
__typeof__(int[x]) k7; int k8 = k7 5;
// Bounds, bit-fields, enumerators.
int g1[x 5];
int g2[2][y 5];
int g3(int p[x 5], int q 5);
struct G1 { int a : x 5; int b; };
struct G2 { int a : y, b 5; };
enum { G3 = x 5, G4 = 1 };
enum { G5 = y G6 };
// Declarations.
_Static_assert(x);
_Static_assert(y, 5);
_Static_assert(x 5, "m");
_Alignas(x 5) int h1;
int h6 __attribute__((aligned(x)));
int h2 __attribute__((aligned(x 5)));
int h3 __attribute__((aligned(y, 1)));
int h4 __attribute__((aligned(x), packed 5));
__typeof__(x 5) h5;
// Errors that are reported, but leave an expression or the one around them as it is.
int i1 = okk + x 5;
int i2 = nofn(x) 5;
int i3 = x + sizeof(struct { int a int b; }) 5;
// Reported errors: the rest is skipped.
int j2 = (kiwifruit 5) 6;
int j4 = fn(x, watermelon 5, 1 2);
int j5[] = {x, blackberry 5, 1 2};
int j6[grapefruit 5];
int j3 = (kumquat)(1 2) 3;
int j7 = sizeof(int[-1])[1 2];
int j15 = sizeof(struct J15)(1);
// A type specifier with such a use is an error in Clang, also where nothing is reported.
int j8 = sizeof(__typeof__(x)) 5;
int j9 = sizeof(__typeof__(int[x])) 5;
int j10 = sizeof(_Atomic(int[x])) 5;
int j14 = sizeof(__typeof__(struct S){x}) 5;
// Other places.
int j18 = (struct { int a; int a; }){1} 5;
struct J19 { int a; int a; }; int j19 = (struct J19){1} 5;
int j16[] = {[(kiwano 5) 7] = 1, 2 3};
int j17 __attribute__((aligned((papaya 5) 6)));
_Static_assert(strawberry 5, 6);
enum { J1 = pineapple 5 };
struct J2 { int a : apricot 5; };
int j11 = _Generic(mandarin 5, int 1);
int j12 = (1.0e + x 5) 6;
int j13[] = {1.0e + x 5};

// CHECK: {{.*}}.c:9:7: error: 'x' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:10:1: error: _Atomic cannot be applied to array type 'A' (aka 'int[3]') {{$}}
// CHECK-NEXT: {{.*}}.c:11:13: error: 'q' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:13:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:14:11: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:15:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:16:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:19:22: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:21:12: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:10: note: to match this '('
// CHECK-NEXT: {{.*}}.c:22:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:22:10: note: to match this '('
// CHECK-NEXT: {{.*}}.c:22:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:23:14: error: expected ')'
// CHECK-NEXT: {{.*}}.c:23:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:23:17: error: expected ')'
// CHECK-NEXT: {{.*}}.c:23:10: note: to match this '('
// CHECK-NEXT: {{.*}}.c:24:16: error: expected ':'
// CHECK-NEXT: {{.*}}.c:24:12: note: to match this '?'
// CHECK-NEXT: {{.*}}.c:24:18: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:24:20: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:25:18: error: expected ':'
// CHECK-NEXT: {{.*}}.c:25:14: note: to match this '?'
// CHECK-NEXT: {{.*}}.c:25:20: error: expected ')'
// CHECK-NEXT: {{.*}}.c:25:10: note: to match this '('
// CHECK-NEXT: {{.*}}.c:26:17: error: expected ':'
// CHECK-NEXT: {{.*}}.c:26:13: note: to match this '?'
// CHECK-NEXT: {{.*}}.c:26:19: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:27:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:28:16: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:29:18: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:30:25: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:24: error: expected ']'
// CHECK-NEXT: {{.*}}.c:31:21: note: to match this '['
// CHECK-NEXT: {{.*}}.c:31:27: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:32:25: error: expression cannot be followed by a postfix '[' operator; add parentheses
// CHECK-NEXT: {{.*}}.c:32:28: error: expected ']'
// CHECK-NEXT: {{.*}}.c:32:25: note: to match this '['
// CHECK-NEXT: {{.*}}.c:33:23: error: expected ']'
// CHECK-NEXT: {{.*}}.c:33:20: note: to match this '['
// CHECK-NEXT: {{.*}}.c:34:21: error: expected parentheses around type name in sizeof expression
// CHECK-NEXT: {{.*}}.c:35:29: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:36:35: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:38:14: error: expected ')'
// CHECK-NEXT: {{.*}}.c:38:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:39:14: error: expected ')'
// CHECK-NEXT: {{.*}}.c:39:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:40:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:12: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:14: error: expected ')'
// CHECK-NEXT: {{.*}}.c:41:12: note: to match this '('
// CHECK-NEXT: {{.*}}.c:42:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:42:10: note: to match this '('
// CHECK-NEXT: {{.*}}.c:42:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:42:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:43:15: error: expected ']'
// CHECK-NEXT: {{.*}}.c:43:12: note: to match this '['
// CHECK-NEXT: {{.*}}.c:44:14: error: expected ']'
// CHECK-NEXT: {{.*}}.c:44:11: note: to match this '['
// CHECK-NEXT: {{.*}}.c:45:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:46:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:47:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:49:15: error: expected '}'
// CHECK-NEXT: {{.*}}.c:49:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:50:14: error: expected '}'
// CHECK-NEXT: {{.*}}.c:50:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:51:15: error: expected '}'
// CHECK-NEXT: {{.*}}.c:51:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:52:16: error: expected '}'
// CHECK-NEXT: {{.*}}.c:52:13: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:52:22: error: expected '}'
// CHECK-NEXT: {{.*}}.c:52:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:53:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:53:13: note: to match this '('
// CHECK-NEXT: {{.*}}.c:53:22: error: expected '}'
// CHECK-NEXT: {{.*}}.c:53:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:54:21: error: expected '}'
// CHECK-NEXT: {{.*}}.c:54:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:55:16: error: expected ']'
// CHECK-NEXT: {{.*}}.c:55:13: note: to match this '['
// CHECK-NEXT: {{.*}}.c:55:23: error: expected '}'
// CHECK-NEXT: {{.*}}.c:55:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:56:22: error: expected ']'
// CHECK-NEXT: {{.*}}.c:56:13: note: to match this '['
// CHECK-NEXT: {{.*}}.c:56:29: error: expected '}'
// CHECK-NEXT: {{.*}}.c:56:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:57:27: error: expected '}'
// CHECK-NEXT: {{.*}}.c:57:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:58:24: error: expected '}'
// CHECK-NEXT: {{.*}}.c:58:16: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:59:24: error: expected '}'
// CHECK-NEXT: {{.*}}.c:59:21: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:60:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:61:27: error: expected ']'
// CHECK-NEXT: {{.*}}.c:61:24: note: to match this '['
// CHECK-NEXT: {{.*}}.c:62:17: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:64:20: error: expected ','
// CHECK-NEXT: {{.*}}.c:65:25: error: expected ':'
// CHECK-NEXT: {{.*}}.c:66:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:66:18: note: to match this '('
// CHECK-NEXT: {{.*}}.c:67:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:68:52: error: expected ':'
// CHECK-NEXT: {{.*}}.c:69:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:69:40: note: to match this '['
// CHECK-NEXT: {{.*}}.c:70:43: error: expected ')'
// CHECK-NEXT: {{.*}}.c:70:28: note: to match this '('
// CHECK-NEXT: {{.*}}.c:71:44: error: expected ')'
// CHECK-NEXT: {{.*}}.c:71:28: note: to match this '('
// CHECK-NEXT: {{.*}}.c:72:33: error: expected ','
// CHECK-NEXT: {{.*}}.c:73:40: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:48: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:74:70: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:75:31: error: expected ':'
// CHECK-NEXT: {{.*}}.c:76:44: error: expected ']'
// CHECK-NEXT: {{.*}}.c:76:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:76:47: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:77:41: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:79:24: error: expected ')'
// CHECK-NEXT: {{.*}}.c:79:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:79:26: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:80:26: error: expected ']'
// CHECK-NEXT: {{.*}}.c:80:23: note: to match this '['
// CHECK-NEXT: {{.*}}.c:80:29: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:81:32: error: expected ')'
// CHECK-NEXT: {{.*}}.c:81:24: note: to match this '('
// CHECK-NEXT: {{.*}}.c:82:16: error: expected ')'
// CHECK-NEXT: {{.*}}.c:82:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:83:32: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:84:35: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:86:10: error: expected ']'
// CHECK-NEXT: {{.*}}.c:86:7: note: to match this '['
// CHECK-NEXT: {{.*}}.c:87:13: error: expected ']'
// CHECK-NEXT: {{.*}}.c:87:10: note: to match this '['
// CHECK-NEXT: {{.*}}.c:88:16: error: expected ']'
// CHECK-NEXT: {{.*}}.c:88:13: note: to match this '['
// CHECK-NEXT: {{.*}}.c:88:26: error: expected ')'
// CHECK-NEXT: {{.*}}.c:88:7: note: to match this '('
// CHECK-NEXT: {{.*}}.c:89:22: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:90:25: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:91:15: error: expected '}' or ','
// CHECK-NEXT: {{.*}}.c:92:14: error: missing ',' between enumerators
// CHECK-NEXT: {{.*}}.c:94:17: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:96:17: error: expected ','
// CHECK-NEXT: {{.*}}.c:96:24: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:97:12: error: expected ')'
// CHECK-NEXT: {{.*}}.c:97:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:99:32: error: expected ')'
// CHECK-NEXT: {{.*}}.c:99:32: error: expected ')'
// CHECK-NEXT: {{.*}}.c:99:36: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:100:23: error: 'aligned' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:101:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:101:35: warning: 'packed' attribute ignored
// CHECK-NEXT: {{.*}}.c:102:14: error: expected ')'
// CHECK-NEXT: {{.*}}.c:102:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:104:10: error: use of undeclared identifier 'okk'; did you mean 'ok'?
// CHECK-NEXT: {{.*}}.c:8:57: note: 'ok' declared here
// CHECK-NEXT: {{.*}}.c:104:17: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:105:10: error: call to undeclared function 'nofn'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:105:17: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:106:35: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:106:45: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:108:11: error: use of undeclared identifier 'kiwifruit'
// CHECK-NEXT: {{.*}}.c:109:16: error: use of undeclared identifier 'watermelon'
// CHECK-NEXT: {{.*}}.c:110:16: error: use of undeclared identifier 'blackberry'
// CHECK-NEXT: {{.*}}.c:111:8: error: use of undeclared identifier 'grapefruit'
// CHECK-NEXT: {{.*}}.c:112:11: error: use of undeclared identifier 'kumquat'
// CHECK-NEXT: {{.*}}.c:113:21: error: array size is negative
// CHECK-NEXT: {{.*}}.c:114:11: error: invalid application of 'sizeof' to an incomplete type 'struct J15'
// CHECK-NEXT: {{.*}}.c:114:25: note: forward declaration of 'struct J15'
// CHECK-NEXT: {{.*}}.c:121:32: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:121:25: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:122:25: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:122:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:123:16: error: use of undeclared identifier 'kiwano'
// CHECK-NEXT: {{.*}}.c:124:33: error: use of undeclared identifier 'papaya'
// CHECK-NEXT: {{.*}}.c:125:16: error: use of undeclared identifier 'strawberry'
// CHECK-NEXT: {{.*}}.c:126:13: error: use of undeclared identifier 'pineapple'
// CHECK-NEXT: {{.*}}.c:127:21: error: use of undeclared identifier 'apricot'
// CHECK-NEXT: {{.*}}.c:128:20: error: use of undeclared identifier 'mandarin'
// CHECK-NEXT: {{.*}}.c:129:{{[0-9]+}}: error: invalid floating-point constant
// CHECK-NEXT: {{.*}}.c:130:{{[0-9]+}}: error: invalid floating-point constant
// CHECK-NOT: {{.}}
