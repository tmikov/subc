// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// The constraints on declarators at file scope and in prototypes, with Clang's texts, carets and
// recovery: derivations C11 forbids, array bounds and their qualifiers, too large arrays, the
// parameters of prototypes and of definitions, functions without prototypes. A redeclaration
// after a row checks the type Clang gives the declaration.
// clang-format off
int f1(void)(void);
int f2(void)[3];
int a1[3](void);
typedef int F(void);
F f3(void);
typedef int A[3];
A f4(void);
F a2[2];
int (*f5(void))(void)(void);
long f1, f2, a1, a2;

void a3[3];
extern int a4[][3];
int a5[3][];
typedef void V;
V a6[2];
const void a7[1];
long a3, a5;

int a8[-1];
int a9[0];
int a10[1.5];
int a11[(int)2.0];
extern int a11[2];

int a12[*];
void f6(int p[*]);
void f7(int p[*]) {}
void f8(int (*p)[*]);
void f9(int (*p)[*]) {}
void f10(int p[3][*]) {}
int (*a13)(int p[*]);
int a14[sizeof(int[*])];

int a15[static 3];
int a16[const 3];
void f11(int p[static 3]);
void f12(int p[3][static 3]);
void f13(int (*p)[const 3]);
void f14(int p[const static 3]);
void f15(int p[static]);
void f16(int p[static *]);
int (*a17)[static 3];
int a18[const static 3][static 2];
typedef int A2[static 3];
void f17(int p[restrict]);
extern void f14(int *const p);

char a19[1ULL << 61];
char a20[1ULL << 62];
char a21[0x7fffffffffffffff];
int a22[1ULL << 61];
char a23[-1ULL];
char a24[(1ULL << 61) - 1];
int a25[1ULL << 59][4];
typedef char T60[1ULL << 60];
T60 a26[2];
typedef int A3[1ULL << 61];
void f18(int p[1ULL << 62]);
char a27[sizeof(char[1ULL << 61])];
char a28[sizeof(char[1ULL << 60][2]) + 1];
int a29[(__int128)1 << 70];
int a30[(__int128)1 << 70][0];
long a19;

void f19(int a, int a);
void f20(int a, int a) {}
void f21(int f21);
void f22(int a, int b, int a, int b);
int f23(int a, char *a);

void f24(void x);
void f25(int, void);
void f26(void, int);
void f27(const void);
void f28(V);
void f29(void, ...);
void f30(void) {}
void f31(void x) {}
void f32(volatile V);
void f33(V x, V y);
void f34(...);
void f35(int, ...,);
extern void f24(int), f25(int, int), f27(void), f29(int, ...), f31(int);

int f36(int) { return 0; }
int f37(int, float b) { return b; }
int f38(int *, int (*)(void)) { return 0; }
int f39(void) { return 0; }

int f40(a, b);
int f41(int a, b);
int f42(int a, );
int f43(, int a);
int f44(int a b);
int f45(int a,, int b);

int;
int *;
int (void) { return 0; }
int [3];

typedef int FT(void);
FT g1 { return 0; }
typedef int g2(void) { return 0; }
int (*g3(void))[3] { return 0; }
FT *g4(void) { return 0; }
int (*(*(*(*g5)[2])(int))[3])(void);
extern int (*(*(*(*g5)[2])(int))[3])(void);

int g6();
int g6(int a) { return a; }
int g7() { return 0; }
int (*g8)();
void g9(int (*)());
typedef int G10();
int g11(void), g12();
int g13()[3];

const void g14(void);
const void g15(void) {}
volatile void g16(void) {}
const int g17(void);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:8:7: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:9:7: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:10:7: error: 'a1' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:12:5: error: function cannot return function type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:14:5: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:15:5: error: 'a2' declared as array of functions of type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:16:16: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:17:6: error: redefinition of 'f1' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:8: error: array has incomplete element type 'void'
// CHECK-NEXT: {{.*}}.c:21:7: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:23:5: error: array has incomplete element type 'V' (aka 'void')
// CHECK-NEXT: {{.*}}.c:24:14: error: array has incomplete element type 'const void'
// CHECK-NEXT: {{.*}}.c:27:8: error: 'a8' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:29:9: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:33:8: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:35:13: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:37:15: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:38:14: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:40:19: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:42:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:43:8: error: type qualifier used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:45:18: error: 'static' used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:46:18: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:48:16: error: 'static' may not be used without an array size
// CHECK-NEXT: {{.*}}.c:49:16: error: 'static' may not be used with an unspecified variable length array size
// CHECK-NEXT: {{.*}}.c:50:11: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:50:11: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:24: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:51:24: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:52:15: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:56:10: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:57:10: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:58:10: error: array is too large (9223372036854775807 elements)
// CHECK-NEXT: {{.*}}.c:59:9: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:60:10: error: array is too large (18446744073709551615 elements)
// CHECK-NEXT: {{.*}}.c:62:9: error: array is too large (576460752303423488 elements)
// CHECK-NEXT: {{.*}}.c:64:9: error: array is too large (2 elements)
// CHECK-NEXT: {{.*}}.c:65:16: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:66:16: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:67:22: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:68:22: error: array is too large (1152921504606846976 elements)
// CHECK-NEXT: {{.*}}.c:69:9: error: array is too large (1180591620717411303424 elements)
// CHECK-NEXT: {{.*}}.c:73:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:73:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:74:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:76:28: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:76:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:76:35: error: redefinition of parameter 'b'
// CHECK-NEXT: {{.*}}.c:76:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:77:22: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:77:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:79:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:80:19: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:81:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:82:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:84:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:86:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:87:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:88:12: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:88:17: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:89:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:90:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:90:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:93:12: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:94:12: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:14: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:22: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:98:9: error: a parameter list without types is only allowed in a function definition
// CHECK-NEXT: {{.*}}.c:99:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:100:16: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:101:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:102:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:102:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:103:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:105:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:106:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:107:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:111:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:112:22: error: function definition declared 'typedef'
// CHECK-NEXT: {{.*}}.c:118:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition
// CHECK-NEXT: {{.*}}.c:119:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:125:8: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:128:15: warning: function cannot return qualified void type 'const void'
// CHECK-NEXT: {{.*}}.c:129:18: warning: function cannot return qualified void type 'volatile void'
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:7: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:9:7: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:10:7: error: 'a1' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:12:5: error: function cannot return function type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:14:5: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:15:5: error: 'a2' declared as array of functions of type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:16:16: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:17:6: error: redefinition of 'f1' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:8: error: array has incomplete element type 'void'
// CHECK-NEXT: {{.*}}.c:21:7: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:23:5: error: array has incomplete element type 'V' (aka 'void')
// CHECK-NEXT: {{.*}}.c:24:14: error: array has incomplete element type 'const void'
// CHECK-NEXT: {{.*}}.c:27:8: error: 'a8' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:28:8: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:29:9: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:33:8: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:35:13: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:37:15: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:38:14: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:40:19: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:42:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:43:8: error: type qualifier used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:45:18: error: 'static' used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:46:18: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:48:16: error: 'static' may not be used without an array size
// CHECK-NEXT: {{.*}}.c:49:16: error: 'static' may not be used with an unspecified variable length array size
// CHECK-NEXT: {{.*}}.c:50:11: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:50:11: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:24: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:51:24: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:52:15: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:56:10: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:57:10: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:58:10: error: array is too large (9223372036854775807 elements)
// CHECK-NEXT: {{.*}}.c:59:9: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:60:10: error: array is too large (18446744073709551615 elements)
// CHECK-NEXT: {{.*}}.c:62:9: error: array is too large (576460752303423488 elements)
// CHECK-NEXT: {{.*}}.c:64:9: error: array is too large (2 elements)
// CHECK-NEXT: {{.*}}.c:65:16: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:66:16: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:67:22: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:68:22: error: array is too large (1152921504606846976 elements)
// CHECK-NEXT: {{.*}}.c:69:9: error: array is too large (1180591620717411303424 elements)
// CHECK-NEXT: {{.*}}.c:70:28: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:73:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:73:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:74:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:76:28: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:76:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:76:35: error: redefinition of parameter 'b'
// CHECK-NEXT: {{.*}}.c:76:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:77:22: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:77:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:79:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:80:19: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:81:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:82:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:84:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:86:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:87:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:88:12: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:88:17: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:89:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:90:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:90:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:93:12: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:94:12: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:14: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:22: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:98:9: error: a parameter list without types is only allowed in a function definition
// CHECK-NEXT: {{.*}}.c:99:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:100:16: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:101:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:102:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:102:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:103:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:105:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:106:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:107:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:111:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:112:22: error: function definition declared 'typedef'
// CHECK-NEXT: {{.*}}.c:118:7: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:118:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition
// CHECK-NEXT: {{.*}}.c:119:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:120:7: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:121:10: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:122:16: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:123:16: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:124:19: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:125:8: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:125:8: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:128:15: warning: function cannot return qualified void type 'const void'
// CHECK-NEXT: {{.*}}.c:129:18: warning: function cannot return qualified void type 'volatile void'
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:8:7: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:9:7: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:10:7: error: 'a1' declared as array of functions of type 'int (void)'
// CHECK-NEXT: {{.*}}.c:12:5: error: function cannot return function type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:14:5: error: function cannot return array type 'A' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:15:5: error: 'a2' declared as array of functions of type 'F' (aka 'int (void)')
// CHECK-NEXT: {{.*}}.c:16:16: error: function cannot return function type 'int (void)'
// CHECK-NEXT: {{.*}}.c:17:6: error: redefinition of 'f1' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:8:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: redefinition of 'f2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:8: error: array has incomplete element type 'void'
// CHECK-NEXT: {{.*}}.c:21:7: error: array has incomplete element type 'int[]'
// CHECK-NEXT: {{.*}}.c:23:5: error: array has incomplete element type 'V' (aka 'void')
// CHECK-NEXT: {{.*}}.c:24:14: error: array has incomplete element type 'const void'
// CHECK-NEXT: {{.*}}.c:27:8: error: 'a8' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:28:8: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:29:9: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:33:8: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:35:13: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:37:15: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:38:14: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:40:19: error: star modifier used outside of function prototype
// CHECK-NEXT: {{.*}}.c:42:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:43:8: error: type qualifier used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:45:18: error: 'static' used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:46:18: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:48:16: error: 'static' may not be used without an array size
// CHECK-NEXT: {{.*}}.c:49:16: error: 'static' may not be used with an unspecified variable length array size
// CHECK-NEXT: {{.*}}.c:50:11: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:50:11: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:24: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:51:24: error: type qualifier used in non-outermost array type derivation
// CHECK-NEXT: {{.*}}.c:51:8: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:52:15: error: 'static' used in array declarator outside of function prototype
// CHECK-NEXT: {{.*}}.c:56:10: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:57:10: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:58:10: error: array is too large (9223372036854775807 elements)
// CHECK-NEXT: {{.*}}.c:59:9: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:60:10: error: array is too large (18446744073709551615 elements)
// CHECK-NEXT: {{.*}}.c:62:9: error: array is too large (576460752303423488 elements)
// CHECK-NEXT: {{.*}}.c:64:9: error: array is too large (2 elements)
// CHECK-NEXT: {{.*}}.c:65:16: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:66:16: error: array is too large (4611686018427387904 elements)
// CHECK-NEXT: {{.*}}.c:67:22: error: array is too large (2305843009213693952 elements)
// CHECK-NEXT: {{.*}}.c:68:22: error: array is too large (1152921504606846976 elements)
// CHECK-NEXT: {{.*}}.c:69:9: error: array is too large (1180591620717411303424 elements)
// CHECK-NEXT: {{.*}}.c:70:28: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:73:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:73:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:74:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:74:21: error: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:76:28: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:76:14: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:76:35: error: redefinition of parameter 'b'
// CHECK-NEXT: {{.*}}.c:76:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:77:22: error: redefinition of parameter 'a'
// CHECK-NEXT: {{.*}}.c:77:13: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:79:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:80:19: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:81:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:82:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:84:14: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:86:15: error: argument may not have 'void' type
// CHECK-NEXT: {{.*}}.c:87:9: error: 'void' as parameter must not have type qualifiers
// CHECK-NEXT: {{.*}}.c:88:12: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:88:17: error: 'void' must be the first and only parameter if specified
// CHECK-NEXT: {{.*}}.c:89:10: error: ISO C requires a named parameter before '...'
// CHECK-NEXT: {{.*}}.c:90:18: error: expected ')'
// CHECK-NEXT: {{.*}}.c:90:9: note: to match this '('
// CHECK-NEXT: {{.*}}.c:93:12: error: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:94:12: error: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:14: error: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:95:22: error: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:98:9: error: a parameter list without types is only allowed in a function definition
// CHECK-NEXT: {{.*}}.c:99:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:100:16: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:101:9: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:102:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:102:8: note: to match this '('
// CHECK-NEXT: {{.*}}.c:103:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:105:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:106:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:107:6: error: expected ')'
// CHECK-NEXT: {{.*}}.c:107:5: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:5: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:111:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:112:22: error: function definition declared 'typedef'
// CHECK-NEXT: {{.*}}.c:118:7: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:118:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition
// CHECK-NEXT: {{.*}}.c:119:5: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:120:7: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:121:10: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:122:16: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:123:16: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:124:19: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:125:8: error: function cannot return array type 'int[3]'
// CHECK-NEXT: {{.*}}.c:125:8: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:128:15: error: function cannot return qualified void type 'const void'
// CHECK-NEXT: {{.*}}.c:129:18: error: function cannot return qualified void type 'volatile void'
// CHECK-NEXT: {{^}}END{{$}}
