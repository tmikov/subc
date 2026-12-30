// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Arrays of variable length in blocks (C11 6.7.6.2): which bounds make one, which declarations keep
// it, which fold it to an array of constant length, and which are errors; and typedef names of such
// types. The expectations are what Clang 18 says.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps;
union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC
= 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int
(*fp)(int); __attribute__((noreturn)) void die(void);
int (*parr)[4]; enum { K = 2 };
void b01(int n) { int x[n]; }
void b02(void) { const int cn = 3; int x[cn]; }
void b03(void) { static const int sn = 4; int x[sn]; }
void b04(void) { enum { K = 3 }; int x[K]; }
void b05(void) { int x[ci]; }
void b06(int n) { const int cr = n; int x[cr]; }
void b07(int n) { static int x[n]; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b08(void) { const int cn = 3; static int x[cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b09(void) { static const int sn = 4; static int x[sn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: variable length array folded to constant array as an extension{{$}}
void b10(void) { static int x[ci]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: variable length array folded to constant array as an extension{{$}}
void b11(int n) { const int cr = n; static int x[cr]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b12(int n) { extern int x12[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration cannot have 'extern' linkage{{$}}
void b13(void) { const int cn = 3; extern int x13[cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b14(void) { extern int x14[ci]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: variable length array folded to constant array as an extension{{$}}
void b15(int n) { register int x[n]; }
void b16(void) { const int cn = 3; register int x[cn]; }
void b17(int n) { _Thread_local static int x[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b18(void) { const int cn = 3; _Thread_local static int x[cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: variable length array folded to constant array as an extension{{$}}
void b19(int n) { int x[n] = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: variable-sized object may not be initialized{{$}}
void b20(int n) { int x[n] = { }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: use of an empty initializer is a C23 extension{{$}}
void b21(int n) { int x[n] = "a"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: variable-sized object may not be initialized{{$}}
void b22(int n) { char x[n] = "a"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: variable-sized object may not be initialized{{$}}
void b23(void) { const int cn = 3; int x[cn] = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: variable length array folded to constant array as an extension{{$}}
void b24(void) { const int cn = 3; int x[cn] = { 1, 2, 3, 4 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: warning: excess elements in array initializer{{$}}
void b25(void) { const int cn = 3; int x[cn] = { }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: use of an empty initializer is a C23 extension{{$}}
void b26(void) { const int cn = 3; char x[cn] = "a"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: variable length array folded to constant array as an extension{{$}}
void b27(void) { const int cn = 3; char x[cn] = "abcdef"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: initializer-string for char array is too long{{$}}
void b28(void) { const int cn = 3; static int x[cn] = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b29(int n) { static int x[n] = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b30(void) { const int cn = 3; extern int x30[cn] = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
void b31(int n) { struct { int x[n]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void b32(void) { const int cn = 3; struct { int x[cn]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: variable length array folded to constant array as an extension{{$}}
void b33(void) { struct { int x[ci]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: variable length array folded to constant array as an extension{{$}}
void b34(int n) { struct { int (*x)[n]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void b35(void) { const int cn = 3; struct { int (*x)[cn]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: variable length array folded to constant array as an extension{{$}}
void b36(void) { const int cn = 3; union { int x[cn]; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: variable length array folded to constant array as an extension{{$}}
void b37(int n) { typedef int T[n]; T x; }
void b38(void) { const int cn = 3; typedef int T[cn]; T x; }
void b39(int n) { typedef int T[n]; static T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b40(void) { const int cn = 3; typedef int T[cn]; static T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b41(void) { const int cn = 3; typedef int T[cn]; extern T x41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: error: variable length array declaration cannot have 'extern' linkage{{$}}
void b42(void) { const int cn = 3; typedef int T[cn]; T x = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: variable-sized object may not be initialized{{$}}
void b43(void) { const int cn = 3; typedef int T[cn]; struct { T x; } y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void b44(int n) { typedef int T[n]; static T *x; }
void b45(void) { const int cn = 3; typedef int T[cn]; static T *x; }
void b46(void) { const int cn = 3; typedef int T[cn]; extern T *x46; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: variably modified type declaration cannot have 'extern' linkage{{$}}
void b47(int n) { static int (*x)[n]; }
void b48(void) { const int cn = 3; static int (*x)[cn]; }
void b49(int n) { static int (*x)[n] = 0; }
void b50(int n) { extern int (*x50)[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: variably modified type declaration cannot have 'extern' linkage{{$}}
void b51(void) { const int cn = 3; extern int (*x51)[cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: variable length array folded to constant array as an extension{{$}}
void b52(int n) { int (*x)[n]; }
void b53(void) { const int cn = 3; int (*x)[cn] = 0; }
void b54(int n) { static int (*x[2])[n]; }
void b55(int n) { static int *x[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b56(int n, int m) { int x[n][m]; }
void b57(int n) { int x[2][n]; }
void b58(int n) { int x[n][2]; }
void b59(int n) { const int cn = 3; int x[n][cn]; }
void b60(int n) { const int cn = 3; static int x[cn][n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b61(int n) { const int cn = 3; static int x[n][cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b62(void) { const int cn = 3; static int x[cn][cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b63(void) { const int cn = 3; static int x[2][cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b64(void) { const int cn = 3; int x[cn][2] = { { 1 } }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: variable length array folded to constant array as an extension{{$}}
void b65(int n) { int x[n][]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: array has incomplete element type 'int[]'{{$}}
void b66(void) { int x[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: definition of variable with array type needs an explicit size or an initializer{{$}}
void b67(int n) { int x[][n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: definition of variable with array type needs an explicit size or an initializer{{$}}
void b68(int n) { int x[][n] = { { 1 } }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: variable-sized object may not be initialized{{$}}
void b69(void) { const int cn = 3; int x[][cn] = { { 1 } }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: variable-sized object may not be initialized{{$}}
void b70(void) { const int cn = 3; int x[][cn] = { { 1 }, { 2 } }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: variable-sized object may not be initialized{{$}}
void b71(void) { int x[-1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'x' declared as an array with a negative size{{$}}
void b72(void) { const int cn = 3; int x[-cn]; }
void b73(void) { int x[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: zero size arrays are an extension{{$}}
void b74(void) { const int cn = 3; int x[cn - 3]; }
void b75(int n) { int x[-n]; }
void b76(void) { const int cn = 3; static int x[-cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b77(void) { const int cn = 3; static int x[cn - 3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: variable length array folded to constant array as an extension{{$}}
void b78(void) { static int x[-1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: 'x' declared as an array with a negative size{{$}}
void b79(void) { const int cn = 3; int x[cn - 5]; }
void b80(void) { int x[1.5]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: size of array has non-integer type 'double'{{$}}
void b81(void) { int x[d]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: size of array has non-integer type 'double'{{$}}
void b82(void) { int x[p]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: size of array has non-integer type 'int *'{{$}}
void b83(void) { int x[s]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: size of array has non-integer type 'struct S'{{$}}
void b84(void) { int x["a"]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: size of array has non-integer type 'char[2]'{{$}}
void b85(void) { int x[(int)1.5]; }
void b86(void) { const int cn = 3; int x[(int)cn]; }
void b87(void) { const int cn = 3; int x[cn + 1]; }
void b88(void) { const int cn = 3; enum { K = 3 }; int x[cn * 2 + K]; }
void b89(int n) { int x[n + 1]; }
void b90(void) { int x[1 / 0]; }
void b91(int n) { int x[n / 0]; }
void b92(void) { const int cn = 3; int x[cn / 0]; }
void b93(void) { static int x[1 / 0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b94(void) { int x[f0()]; }
void b95(void) { static int x[f0()]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b96(int n) { int x[n++]; }
void b97(int n) { int x[(n, 3)]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: left operand of comma operator has no effect{{$}}
void b98(int n) { static int x[(n, 3)]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration cannot have 'static' storage duration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: left operand of comma operator has no effect{{$}}
void b99(void) { int x[(1, 3)]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: left operand of comma operator has no effect{{$}}
void b100(int n) { int x[n ? 3 : 4]; }
void b101(int n) { int x[1 ? 3 : n]; }
void b102(int n) { int x[0 && n]; }
void b103(int n) { static int x[1 ? 3 : n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: variable length array folded to constant array as an extension{{$}}
void b104(int n) { int x[sizeof(n)]; }
void b105(int n) { int x[__builtin_constant_p(n)]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: zero size arrays are an extension{{$}}
void b106(void) { int x[__builtin_strlen("abc")]; }
void b107(int n) { int x[__builtin_choose_expr(1, 3, n)]; }
void b108(void) { int x[&arr[2] - arr]; }
void b109(void) { int x[(long)&i]; }
void b110(void) { int x[1000000000000]; }
void b111(void) { int x[4611686018427387904]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: array is too large (4611686018427387904 elements){{$}}
void b112(int n) { int x[n][4611686018427387904]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: array is too large (4611686018427387904 elements){{$}}
void b113(void) { int x[0x7fffffffffffffff]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: array is too large (9223372036854775807 elements){{$}}
void b114(void) { int x[l]; }
void b115(void) { int x[c]; }
void b116(void) { int x[b]; }
void b117(void) { int x[e]; }
void b118(void) { int x[ai]; }
void b119(int n) { int x[n], y[n]; }
void b120(int n) { int x[n]; int y[sizeof x]; }
void b121(int n) { int x[n]; static int y[sizeof x]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b122(void) { const int cn = 3; int x[cn]; static int y[sizeof x]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b123(void) { const int cn = 3; int x[cn]; _Static_assert(sizeof x == 12, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: error: static assertion expression is not an integral constant expression{{$}}
void b124(void) { enum { K = 3 }; int x[K]; _Static_assert(sizeof x == 12, ""); }
void b125(int n) { int x[n]; _Static_assert(sizeof x, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: static assertion expression is not an integral constant expression{{$}}
void b126(void) { int x[*]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: star modifier used outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: definition of variable with array type needs an explicit size or an initializer{{$}}
void b127(void) { int x[static 3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'static' used in array declarator outside of function prototype{{$}}
void b128(void) { int x[const 3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: type qualifier used in array declarator outside of function prototype{{$}}
void b129(int n) { int g129(int x129[n]); }
void b130(void) { int g130(int x130[*]); }
void b131(void) { const int cn = 3; int g131(int x131[cn]); }
void b132(int n) { extern int g132(int (*x132)[n]); }
void b133(int n) { int g133(void)[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: function cannot return array type 'int[n]'{{$}}
void b134(int n) { int (*g134(void))[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: function declaration cannot have variably modified type{{$}}
void b135(void) { const int cn = 3; int (*g135(void))[cn]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: function declaration cannot have variably modified type{{$}}
void b136(int n) { int (*(*x)(void))[n]; }
void b137(int n) { void x[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: array has incomplete element type 'void'{{$}}
void b138(int n) { struct I x[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array has incomplete element type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-229]]:41: note: forward declaration of 'struct I'{{$}}
void b139(int n) { int x[n](void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: 'x' declared as array of functions of type 'int (void)'{{$}}
void b140(int n) { int (*x[n])(void); }
void b141(int n) { const int x[n]; }
void b142(int n) { _Atomic int x[n]; }
void b143(int n) { int x[n] __attribute__((aligned(16))); }
void b144(int n) { _Alignas(16) int x[n]; }
void b145(int n) { for (int x[n]; ; ) ; }
void b146(void) { const int cn = 3; for (static int x[cn]; ; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: declaration of non-local variable in 'for' loop{{$}}
void b147(void) { int x[nope]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'nope'{{$}}
void b148(void) { int x[1 = 2]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
void b149(int n) { int x[n] = { 1 }, y = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'nope'{{$}}
void b150(void) { volatile int vn = 3; int x[vn]; }
void b151(int n) { static int x[(int)sizeof(int[n])]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b152(void) { const int cn = 3; int x[cn] = { [cn] = 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: array designator index (3) exceeds array bounds (3){{$}}
void b153(int n) { const int cn = 3; int x[(int)cn == 3 ? 5 : n]; }
void b154(int n) { int x[1 ? 3 : n]; _Static_assert(sizeof x == 12, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: static assertion expression is not an integral constant expression{{$}}
void b155(int n) { int x[0 && n]; _Static_assert(sizeof x == 0, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: static assertion expression is not an integral constant expression{{$}}
void b156(void) { int x[__builtin_strlen("abc")]; _Static_assert(sizeof x == 12, ""); }
void b157(void) { int x[(int)1.5]; _Static_assert(sizeof x == 4, ""); }
void b158(void) { const int cn = 3; int x[cn + 1]; _Static_assert(sizeof x == 16, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: static assertion expression is not an integral constant expression{{$}}
void b159(int n) { int x[sizeof(n)]; _Static_assert(sizeof x == 16, ""); }
void b160(void) { int x[ci]; _Static_assert(sizeof x == 4, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: static assertion expression is not an integral constant expression{{$}}
void b161(void) { static const int sn = 4; int x[sn]; _Static_assert(sizeof x == 16, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void b162(int n) { int x[n << 40]; }
void b163(int n) { static int x[0 && n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: variable length array folded to constant array as an extension{{$}}
void b164(void) { static int x[__builtin_strlen("abc")]; }
// The names of types of variable length, declared again.
void b165(int n, int m) { typedef int T[n]; typedef int T[m]; T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: redefinition of typedef for variably-modified type 'int[m]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: note: previous definition is here{{$}}
void b166(int n) { typedef int T[3]; typedef int T[n]; T x; static T y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: redefinition of typedef for variably-modified type 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
void b167(int n) { typedef int T[n]; typedef int T[3]; T x; static T y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: typedef redefinition with different types ('int[3]' vs 'int[n]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b168(int n) { typedef int T[n]; typedef T T; T x; static T y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: redefinition of typedef for variably-modified type 'T' (aka 'int[n]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: variable length array declaration cannot have 'static' storage duration{{$}}
void b169(int n) { typedef int T; typedef int (*T)[n]; T x = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redefinition of typedef for variably-modified type 'int (*)[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
void b170(int n) { typedef int T[nope]; typedef int T[n]; T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'nope'{{$}}
void b171(int n) { typedef int T[n]; typedef int T[nope]; T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: use of undeclared identifier 'nope'{{$}}
void b172(int n) { typedef int T[n]; typedef int T[3][nope]; T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'nope'{{$}}
void b173(int n) { typedef int T[3]; typedef int T[n][nope]; T x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'nope'{{$}}
void b174(int n) { int T; typedef int T[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redefinition of 'T' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: previous definition is here{{$}}
void b175(int n) { typedef int T[n]; int T; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: redefinition of 'T' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
void b176(int n) { typedef int T[n]; extern T *x176; typedef struct { T *q; } S; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: variably modified type declaration cannot have 'extern' linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void b177(int n, int m) { typedef int T[n] __attribute__((aligned(16))), V[m]; T x; V v; }
void b178(const void *cvp) { int x[*cvp]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: ISO C does not allow indirection on operand of type 'const void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: size of array has non-integer type 'const void'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
