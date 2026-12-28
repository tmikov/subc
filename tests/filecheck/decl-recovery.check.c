// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; echo END; } | %filecheck %s

// Clang's recovery from syntax errors at file scope and after a declarator: one diagnostic per
// mistake, and the declarations after it parse as Clang's do (a redeclaration after a row shows
// what was declared: `long x;` after `int x;` is an error, after nothing it is silent).
//
// The rows of Clang's recovery that need initializers are init-recovery.check.c's: 7.03, 7.05,
// 7.16 (`int a = 1 int b = 2;`), 7.20, 7.21, 7.33, 7.34 and 7.43. Those about structures, unions
// and enumerations are elsewhere or wait for them: 7.01, 7.02, 7.04 (`struct S { int a; int b
// };`), 7.11, 7.12, 7.14, 7.23, 7.26, 7.28, 7.30, 7.31, 7.32 (a structure after the comma) and
// 7.41.
//
// Once a declarator is invalid, Clang declares none of the declarators after it in the same
// declaration (its Declarator keeps the flag): an invalid parameter, a variably modified type
// or an object of type `void` make only the declaration invalid, and the declarators after
// them are declared.
// clang-format off
int a1
int b1;
int e1, f1
static int g1;
long a1, b1, e1, f1, g1;

void f2(void)
void g2(void);
typedef int T2
T2 t2;
long f2, g2, T2;

int a3 b3;
int c3 5;
int e3;
long a3, b3, c3, e3;

+;
int a4;
);
int b4;
5 x4;
int c4;
long a4, b4, x4, c4;

return 0;
int a5;
if (1) {}
int b5;
else;
int c5;
long a5, b5, c5;

int (a6));
int b6;
int f6(int));
int c6;
int g6(int x;
int d6;
long a6, b6, f6, c6, g6, d6;

int a7[3]];
int b7;
int c7[3;
int d7;
int e7[3 int f7;
int g7;
long a7, b7, c7, d7, e7, f7, g7;

int a8;
}
int b8;
}}
int c8;
long a8, b8, c8;

void f9(int a, );
void g9(, int a);
void h9(int a b);
void k9(int a,, int b);
void m9(...);
void n9(int, ...,);
int after9;
long f9, g9, h9, k9, m9, n9, after9;

int c10 int d10;
int (*e10)(void) int f10;
int after10;
long c10, d10, e10, f10, after10;

void f11(1);
void g11(int, 2);
void h11("x");
int after11;
long f11, g11, h11, after11;

int a12);
int f12(void));
int b12;
long a12, f12, b12;

{ int a13; }
int b13;
long a13, b13;

int a14,;
int , b14;
,int c14;
int d14;
long a14, b14, c14, d14;

foo bar15;
foo bar16 baz16;
foo *p15, q15;
unsigned foo x15;
int after15;
long bar15, bar16, baz16, p15, q15, foo, x15, after15;

void f17(int a
int b17;
void g17 int c17;
int after17;
long f17, b17, g17, c17, after17;

int f18(void) return 0;
int g18(void);
int h18(void) int a18; { return 0; }
int after18;
long f18, g18, h18, a18, after18;

+ 1 2 3; int a19;
- x19;
int b19;
long a19, x19, b19;

int a20,
int b20;
int c20, d20,
int e20;
long a20, b20, c20, d20, e20;
int f20,
*g20;
int h20,
(i20);
int j20,
k20, l20;

int a21:
int b21;
long a21, b21;

int d22 [ 1 2 ] int e22;
int f22;
long d22, e22, f22;

int (;
int g23;
int * 3 { ; } ;
int h23;
int ( { ; } ) ;
int i23;
long g23, h23, i23;

void f24(int (*p)(int);
int g24;
void h24(int a[3);
int k24;
long f24, g24, h24, k24;

int f25(int a { return a; }
int after25;
long f25, after25;

void f26(void) _Noreturn;
void g26(void) inline;
_Noreturn void h26(void) _Noreturn;
long f26, g26, h26;

typedef int T27;
T27 T27;
int T27b;
long T27b;

int static a28;
int const volatile b28;
const int static extern c28;
long a28, b28, c28;

int x29 { 1 };
int y29;
long x29, y29;

int a30[-1], b30; double b30;
register int e30, f30;
register int g30, h30, i30;
auto int y30, f30b(void);
int p30, (*q30)[-1], r30[-2], s30; double s30;
void f31(void), g31[2](void), h31;
typedef int NegativeArrayType[-1], AfterTheNegativeArray; AfterTheNegativeArray x31;
int a32[+], b32; double b32;
int a33[*], b33; double b33;
char a34[1ULL << 61], b34; double b34;
int f35(void)(void), b35; double b35;
void v36, w36;
int c36; double c36, d36;
inline int i37, i38;
_Noreturn int n37, n38;
static void s37, s38;
foo u37, u38; long u38;
typedef foo T37, T38; T38 x38;
int z39, z40[3](void), z41, z42[-1]; double z41;
int (*f43(void))[1/0], b43; double b43;
int a44[1/0], b44; double b44;
typedef int T44[1/0], T45; T45 x45;
int x46; long x46, y46; double y46;
int f47(void); int f47, y47; double y47;
void v48, w48[2]; double w48;
int p49(int a, int a), q49; double q49;
void g50(foo a), h50; double h50;
void g51(int a[-1]), h51; double h51;
int f52(void x), h52; double h52;
int f53(int (*p)[*]) , h53; double h53;
void f54(register int r, static int s), h54; double h54;
void f55(_Alignas(8) int p), h55; double h55;
int f56(a, b), h56; double h56;
// 7.36: an error in a function body does not leave it.
int f57(void) { int x = ; return 0; } int g57(void) { +; } int h57; double h57;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:18:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:20:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:22:6: error: redefinition of 'a1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:10: error: redefinition of 'b1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:14: error: redefinition of 'e1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:18: error: redefinition of 'f1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:20:9: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:22: error: redefinition of 'g1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:21:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:26:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:28:6: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:24:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:10: error: redefinition of 'g2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:25:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:14: error: redefinition of 'T2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:26:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:6: error: redefinition of 'a3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:30:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:14: error: redefinition of 'c3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:31:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:18: error: redefinition of 'e3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:32:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:37:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:39:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:41:6: error: redefinition of 'a4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:36:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:10: error: redefinition of 'b4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:38:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:18: error: redefinition of 'c4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:40:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:45:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:47:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:49:6: error: redefinition of 'a5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:44:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:10: error: redefinition of 'b5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:14: error: redefinition of 'c5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:9: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:53:12: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:55:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:55:7: note: to match this '('
// CHECK-NEXT: {{.*}}.c:57:6: error: redefinition of 'a6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:51:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:10: error: redefinition of 'b6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:18: error: redefinition of 'c6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:22: error: redefinition of 'g6' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:55:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:26: error: redefinition of 'd6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:56:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:59:10: error: extraneous ']' before ';'
// CHECK-NEXT: {{.*}}.c:61:9: error: expected ']'
// CHECK-NEXT: {{.*}}.c:61:7: note: to match this '['
// CHECK-NEXT: {{.*}}.c:63:10: error: expected ']'
// CHECK-NEXT: {{.*}}.c:63:7: note: to match this '['
// CHECK-NEXT: {{.*}}.c:65:6: error: redefinition of 'a7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:59:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:10: error: redefinition of 'b7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:60:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:14: error: redefinition of 'c7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:18: error: redefinition of 'd7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:62:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:22: error: redefinition of 'e7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:63:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:30: error: redefinition of 'g7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:64:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:68:1: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:70:1: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:70:2: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:72:6: error: redefinition of 'a8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:67:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:10: error: redefinition of 'b8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:69:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:14: error: redefinition of 'c8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:75:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:76:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:76:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:77:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:78:9: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:79:17: error: expected ')'
// CHECK-NEXT: {{.*}}.c:79:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:81:6: error: redefinition of 'f9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:74:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:10: error: redefinition of 'g9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:75:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:14: error: redefinition of 'h9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:76:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:18: error: redefinition of 'k9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:77:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:22: error: redefinition of 'm9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:78:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:26: error: redefinition of 'n9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:79:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:30: error: redefinition of 'after9' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:80:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:84:17: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:86:6: error: redefinition of 'c10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:83:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:11: error: redefinition of 'd10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:83:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:16: error: redefinition of 'e10' with a different type: 'long' vs 'int (*)(void)'
// CHECK-NEXT: {{.*}}.c:84:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:21: error: redefinition of 'f10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:84:22: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:26: error: redefinition of 'after10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:85:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:88:10: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:88:10: error: expected ')'
// CHECK-NEXT: {{.*}}.c:88:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:89:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:89:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:89:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:90:10: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:90:10: error: expected ')'
// CHECK-NEXT: {{.*}}.c:90:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:92:6: error: redefinition of 'f11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:88:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:11: error: redefinition of 'g11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:89:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:16: error: redefinition of 'h11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:90:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:21: error: redefinition of 'after11' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:91:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:94:8: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:95:14: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:97:6: error: redefinition of 'a12' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:94:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:97:16: error: redefinition of 'b12' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:99:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:101:11: error: redefinition of 'b13' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:100:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:9: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:104:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:105:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: redefinition of 'a14' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:103:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:21: error: redefinition of 'd14' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:106:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:109:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:110:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:110:10: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:111:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:112:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:114:37: error: redefinition of 'foo' with a different type: 'long' vs 'unsigned int'
// CHECK-NEXT: {{.*}}.c:112:10: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:114:47: error: redefinition of 'after15' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:117:1: error: expected ')'
// CHECK-NEXT: {{.*}}.c:116:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:118:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:118:9: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:120:6: error: redefinition of 'f17' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:120:21: error: redefinition of 'c17' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:118:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:120:26: error: redefinition of 'after17' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:119:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:15: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:124:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:124:24: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:126:11: error: redefinition of 'g18' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:123:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:16: error: redefinition of 'h18' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:124:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:21: error: redefinition of 'a18' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:124:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:26: error: redefinition of 'after18' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:125:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:128:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:128:3: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:129:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:129:3: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:131:6: error: redefinition of 'a19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:128:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:131:11: error: redefinition of 'x19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:129:3: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:131:16: error: redefinition of 'b19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:130:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:133:8: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:135:13: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:137:6: error: redefinition of 'a20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:133:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:11: error: redefinition of 'b20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:134:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:16: error: redefinition of 'c20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:135:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:21: error: redefinition of 'd20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:135:10: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:26: error: redefinition of 'e20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:136:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:145:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:147:6: error: redefinition of 'a21' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:145:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:147:11: error: redefinition of 'b21' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:146:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:149:13: error: expected ']'
// CHECK-NEXT: {{.*}}.c:149:9: note: to match this '['
// CHECK-NEXT: {{.*}}.c:149:16: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:151:6: error: redefinition of 'd22' with a different type: 'long' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:149:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:151:11: error: redefinition of 'e22' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:149:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:151:16: error: redefinition of 'f22' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:150:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:153:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:153:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:153:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:155:7: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:157:7: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:157:7: error: expected ')'
// CHECK-NEXT: {{.*}}.c:157:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:159:6: error: redefinition of 'g23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:154:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:159:11: error: redefinition of 'h23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:156:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:159:16: error: redefinition of 'i23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:158:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:161:23: error: expected ')'
// CHECK-NEXT: {{.*}}.c:161:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:163:17: error: expected ']'
// CHECK-NEXT: {{.*}}.c:163:15: note: to match this '['
// CHECK-NEXT: {{.*}}.c:165:6: error: redefinition of 'f24' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:161:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:11: error: redefinition of 'g24' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:162:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:16: error: redefinition of 'h24' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:163:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:21: error: redefinition of 'k24' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:164:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:167:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:167:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:169:6: error: redefinition of 'f25' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:167:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:171:16: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:172:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:172:16: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:172:16: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:173:26: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:174:6: error: redefinition of 'f26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:171:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:174:11: error: redefinition of 'g26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:172:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:174:16: error: redefinition of 'h26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:173:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:177:5: error: redefinition of 'T27' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:176:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:179:6: error: redefinition of 'T27b' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:178:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:183:18: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:184:6: error: redefinition of 'a28' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:181:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:184:11: error: redefinition of 'b28' with a different type: 'long' vs 'const volatile int'
// CHECK-NEXT: {{.*}}.c:182:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:184:16: error: redefinition of 'c28' with a different type: 'long' vs 'const int'
// CHECK-NEXT: {{.*}}.c:183:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:186:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:188:6: error: redefinition of 'x29' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:186:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:188:11: error: redefinition of 'y29' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:187:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:190:9: error: 'a30' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:191:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:192:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:193:10: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:194:17: error: 'q30' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:195:20: error: 'g31' declared as array of functions of type 'void (void)'
// CHECK-NEXT: {{.*}}.c:196:31: error: 'NegativeArrayType' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:196:59: error: unknown type name 'AfterTheNegativeArray'
// CHECK-NEXT: {{.*}}.c:197:10: error: expected expression
// CHECK-NEXT: {{.*}}.c:198:8: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:199:10: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:200:8: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:201:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:201:11: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:202:17: error: redefinition of 'c36' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:202:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:203:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:203:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:204:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:204:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:205:13: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:205:18: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:206:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:207:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:207:23: error: unknown type name 'T38'
// CHECK-NEXT: {{.*}}.c:208:13: error: 'z40' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:209:7: error: function declaration cannot have variably modified type
// CHECK-NEXT: {{.*}}.c:209:36: error: redefinition of 'b43' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:209:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:210:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:210:27: error: redefinition of 'b44' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:210:15: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:211:13: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:212:15: error: redefinition of 'x46' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:212:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:212:32: error: redefinition of 'y46' with a different type: 'double' vs 'long'
// CHECK-NEXT: {{.*}}.c:212:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:213:20: error: redefinition of 'f47' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:213:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:213:37: error: redefinition of 'y47' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:213:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:214:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:214:14: error: array has incomplete element type 'void'
// CHECK-NEXT: {{.*}}.c:215:20: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:215:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:215:36: error: redefinition of 'q49' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:215:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:216:10: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:216:18: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:217:16: error: 'a' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:217:22: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:218:14: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:218:30: error: redefinition of 'h52' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:218:18: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:219:36: error: redefinition of 'h53' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:219:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:220:26: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:220:41: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:221:10: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:221:30: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:222:9: error: a parameter list without types is only allowed in a function definition
// CHECK-NEXT: {{.*}}.c:224:25: error: expected expression
// CHECK-NEXT: {{.*}}.c:224:56: error: expected expression
// CHECK-NEXT: {{.*}}.c:224:76: error: redefinition of 'h57' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:224:64: note: previous definition is here
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:18:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:20:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:22:6: error: redefinition of 'a1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:10: error: redefinition of 'b1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:14: error: redefinition of 'e1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:18: error: redefinition of 'f1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:20:9: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:22: error: redefinition of 'g1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:21:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:26:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:28:6: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:24:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:10: error: redefinition of 'g2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:25:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:14: error: redefinition of 'T2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:26:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:7: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:6: error: redefinition of 'a3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:30:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:14: error: redefinition of 'c3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:31:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:18: error: redefinition of 'e3' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:32:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:35:2: warning: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:37:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:39:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:41:6: error: redefinition of 'a4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:36:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:10: error: redefinition of 'b4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:38:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:18: error: redefinition of 'c4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:40:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:45:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:47:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:49:6: error: redefinition of 'a5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:44:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:10: error: redefinition of 'b5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:14: error: redefinition of 'c5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:9: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:53:12: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:55:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:55:7: note: to match this '('
// CHECK-NEXT: {{.*}}.c:57:6: error: redefinition of 'a6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:51:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:10: error: redefinition of 'b6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:18: error: redefinition of 'c6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:22: error: redefinition of 'g6' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:55:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:26: error: redefinition of 'd6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:56:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:59:10: error: extraneous ']' before ';'
// CHECK-NEXT: {{.*}}.c:61:9: error: expected ']'
// CHECK-NEXT: {{.*}}.c:61:7: note: to match this '['
// CHECK-NEXT: {{.*}}.c:63:10: error: expected ']'
// CHECK-NEXT: {{.*}}.c:63:7: note: to match this '['
// CHECK-NEXT: {{.*}}.c:65:6: error: redefinition of 'a7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:59:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:10: error: redefinition of 'b7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:60:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:14: error: redefinition of 'c7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:18: error: redefinition of 'd7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:62:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:22: error: redefinition of 'e7' with a different type: 'long' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:63:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:30: error: redefinition of 'g7' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:64:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:68:1: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:70:1: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:70:2: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:72:6: error: redefinition of 'a8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:67:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:10: error: redefinition of 'b8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:69:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:72:14: error: redefinition of 'c8' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:75:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:76:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:76:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:77:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:78:9: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:79:17: error: expected ')'
// CHECK-NEXT: {{.*}}.c:79:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:81:6: error: redefinition of 'f9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:74:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:10: error: redefinition of 'g9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:75:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:14: error: redefinition of 'h9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:76:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:18: error: redefinition of 'k9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:77:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:22: error: redefinition of 'm9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:78:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:26: error: redefinition of 'n9' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:79:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:81:30: error: redefinition of 'after9' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:80:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:84:17: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:86:6: error: redefinition of 'c10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:83:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:11: error: redefinition of 'd10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:83:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:16: error: redefinition of 'e10' with a different type: 'long' vs 'int (*)(void)'
// CHECK-NEXT: {{.*}}.c:84:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:21: error: redefinition of 'f10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:84:22: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:86:26: error: redefinition of 'after10' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:85:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:88:10: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:88:10: error: expected ')'
// CHECK-NEXT: {{.*}}.c:88:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:88:9: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:89:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:89:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:89:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:90:10: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:90:10: error: expected ')'
// CHECK-NEXT: {{.*}}.c:90:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:90:9: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:92:6: error: redefinition of 'f11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:88:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:11: error: redefinition of 'g11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:89:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:16: error: redefinition of 'h11' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:90:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:21: error: redefinition of 'after11' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:91:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:94:8: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:95:14: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:97:6: error: redefinition of 'a12' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:94:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:97:16: error: redefinition of 'b12' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:99:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:101:11: error: redefinition of 'b13' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:100:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:9: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:104:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:105:1: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: redefinition of 'a14' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:103:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:21: error: redefinition of 'd14' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:106:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:109:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:110:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:110:10: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:111:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:112:13: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:114:37: error: redefinition of 'foo' with a different type: 'long' vs 'unsigned int'
// CHECK-NEXT: {{.*}}.c:112:10: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:114:47: error: redefinition of 'after15' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:113:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:117:1: error: expected ')'
// CHECK-NEXT: {{.*}}.c:116:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:118:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:118:9: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:120:6: error: redefinition of 'f17' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:116:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:120:21: error: redefinition of 'c17' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:118:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:120:26: error: redefinition of 'after17' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:119:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:15: error: expected function body after function declarator
// CHECK-NEXT: {{.*}}.c:124:14: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:124:24: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:126:11: error: redefinition of 'g18' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:123:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:16: error: redefinition of 'h18' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:124:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:21: error: redefinition of 'a18' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:124:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:126:26: error: redefinition of 'after18' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:125:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:128:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:128:3: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:129:1: error: expected external declaration
// CHECK-NEXT: {{.*}}.c:129:3: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:131:6: error: redefinition of 'a19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:128:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:131:11: error: redefinition of 'x19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:129:3: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:131:16: error: redefinition of 'b19' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:130:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:133:8: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:135:13: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:137:6: error: redefinition of 'a20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:133:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:11: error: redefinition of 'b20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:134:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:16: error: redefinition of 'c20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:135:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:21: error: redefinition of 'd20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:135:10: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:137:26: error: redefinition of 'e20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:136:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:145:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:147:6: error: redefinition of 'a21' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:145:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:147:11: error: redefinition of 'b21' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:146:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:149:13: error: expected ']'
// CHECK-NEXT: {{.*}}.c:149:9: note: to match this '['
// CHECK-NEXT: {{.*}}.c:149:16: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:151:6: error: redefinition of 'd22' with a different type: 'long' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:149:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:151:11: error: redefinition of 'e22' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:149:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:151:16: error: redefinition of 'f22' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:150:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:153:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:153:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:153:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:155:7: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:157:7: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:157:7: error: expected ')'
// CHECK-NEXT: {{.*}}.c:157:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:159:6: error: redefinition of 'g23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:154:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:159:11: error: redefinition of 'h23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:156:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:159:16: error: redefinition of 'i23' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:158:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:161:23: error: expected ')'
// CHECK-NEXT: {{.*}}.c:161:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:163:17: error: expected ']'
// CHECK-NEXT: {{.*}}.c:163:15: note: to match this '['
// CHECK-NEXT: {{.*}}.c:165:6: error: redefinition of 'f24' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:161:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:11: error: redefinition of 'g24' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:162:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:16: error: redefinition of 'h24' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:163:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:165:21: error: redefinition of 'k24' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:164:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:167:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:167:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:169:6: error: redefinition of 'f25' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:167:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:171:16: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:172:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:172:16: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:172:16: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:173:26: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:174:6: error: redefinition of 'f26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:171:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:174:11: error: redefinition of 'g26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:172:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:174:16: error: redefinition of 'h26' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:173:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:177:5: error: redefinition of 'T27' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:176:13: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:179:6: error: redefinition of 'T27b' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:178:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:183:18: error: cannot combine with previous 'static' declaration specifier
// CHECK-NEXT: {{.*}}.c:184:6: error: redefinition of 'a28' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:181:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:184:11: error: redefinition of 'b28' with a different type: 'long' vs 'const volatile int'
// CHECK-NEXT: {{.*}}.c:182:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:184:16: error: redefinition of 'c28' with a different type: 'long' vs 'const int'
// CHECK-NEXT: {{.*}}.c:183:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:186:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:188:6: error: redefinition of 'x29' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:186:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:188:11: error: redefinition of 'y29' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:187:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:190:9: error: 'a30' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:191:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:192:14: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:193:10: error: illegal storage class on file-scoped variable
// CHECK-NEXT: {{.*}}.c:194:17: error: 'q30' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:195:20: error: 'g31' declared as array of functions of type 'void (void)'
// CHECK-NEXT: {{.*}}.c:196:31: error: 'NegativeArrayType' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:196:59: error: unknown type name 'AfterTheNegativeArray'
// CHECK-NEXT: {{.*}}.c:197:10: error: expected expression
// CHECK-NEXT: {{.*}}.c:198:8: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:199:10: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:200:8: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:201:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:201:11: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:202:17: error: redefinition of 'c36' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:202:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:203:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:203:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:204:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:204:1: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:205:13: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:205:18: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:206:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:207:9: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:207:23: error: unknown type name 'T38'
// CHECK-NEXT: {{.*}}.c:208:13: error: 'z40' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:209:7: error: function declaration cannot have variably modified type
// CHECK-NEXT: {{.*}}.c:209:36: error: redefinition of 'b43' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:209:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:210:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:210:27: error: redefinition of 'b44' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:210:15: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:211:13: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:212:15: error: redefinition of 'x46' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:212:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:212:32: error: redefinition of 'y46' with a different type: 'double' vs 'long'
// CHECK-NEXT: {{.*}}.c:212:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:213:20: error: redefinition of 'f47' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:213:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:213:37: error: redefinition of 'y47' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:213:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:214:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:214:14: error: array has incomplete element type 'void'
// CHECK-NEXT: {{.*}}.c:215:20: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:215:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:215:36: error: redefinition of 'q49' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:215:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:216:10: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:216:18: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:217:16: error: 'a' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:217:22: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:218:14: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:218:30: error: redefinition of 'h52' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:218:18: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:219:36: error: redefinition of 'h53' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:219:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:220:26: error: invalid storage class specifier in function declarator
// CHECK-NEXT: {{.*}}.c:220:41: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:221:10: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:221:30: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:222:9: error: a parameter list without types is only allowed in a function definition
// CHECK-NEXT: {{.*}}.c:224:25: error: expected expression
// CHECK-NEXT: {{.*}}.c:224:56: error: expected expression
// CHECK-NEXT: {{.*}}.c:224:76: error: redefinition of 'h57' with a different type: 'double' vs 'int'
// CHECK-NEXT: {{.*}}.c:224:64: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
