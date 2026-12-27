// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Parameters whose arrays have bounds that are not constant, `[*]` and `static` (C11 6.7.6.3p7),
// and functions that return pointers to arrays of variable length. The expectations are what
// Clang 18 says, but for its warning that such an array has no size (`a - b`).
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps;
union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC
= 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int
(*fp)(int); __attribute__((noreturn)) void die(void);
int (*parr)[4]; enum { K = 2 };
void p01(int n, int a[n]) { (void)sizeof a; a++; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:42: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void p02(int n, int a[n][n]) { (void)sizeof *a; }
void p03(int n, int a[][n]) { (void)sizeof *a; }
void p04(int a[n], int n) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'n'{{$}}
int n05; void p05(int a[n05], int n) { }
void p06(int n, int a[*]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array must be bound in function definition{{$}}
void p07(int n, int a[*]);
void p08(int n, int a[][*]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array must be bound in function definition{{$}}
void p09(int n, int a[][*]);
void p10(int n, int (*a)[*]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: variable length array must be bound in function definition{{$}}
void p11(int a[static 3]) { }
void p12(int n, int a[static n]) { }
void p13(int a[static]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: 'static' may not be used without an array size{{$}}
void p14(int a[const]) { a++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: cannot assign to variable 'a' with const-qualified type 'int *const'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: variable 'a' declared const here{{$}}
void p15(int a[const 3]) { a = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: cannot assign to variable 'a' with const-qualified type 'int *const'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: variable 'a' declared const here{{$}}
void p16(int a[static const 3]) { }
void p17(int a[][static 3]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: 'static' used in non-outermost array type derivation{{$}}
void p18(int (*a)[static 3]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'static' used in non-outermost array type derivation{{$}}
void p19(int a[static 0]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: zero size arrays are an extension{{$}}
void p20(int a[static -1]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: 'a' declared as an array with a negative size{{$}}
void p21(int a[-1]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: 'a' declared as an array with a negative size{{$}}
void p22(int a[0]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: zero size arrays are an extension{{$}}
void p23(int a[static *]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: 'static' may not be used with an unspecified variable length array size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: variable length array must be bound in function definition{{$}}
void p24(int a[*]) { a[0] = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: variable length array must be bound in function definition{{$}}
void p25(int n, int a[n++]) { }
void p26(int n, int a[n]); void q26(void) { int x[2]; p26(3, x); }
void p27(int n, int a[static n]); void q27(void) { int x[2]; p27(3, x); }
void p28(int n, int a[n][n]); void p28(int n, int a[*][*]);
void p29(int n, int a[n][n]); void p29(int n, int a[][3]) { }
void p30(int n, int a[][3]); void p30(int n, int a[][4]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: conflicting types for 'p30'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous declaration is here{{$}}
void p31(int n, int a[][n]); void q31(int m) { int x[m][m], y[2][2]; p31(m, x); p31(2, y); }
int (*p32(int n))[n] { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'n'{{$}}
int n33; int (*p33(void))[n33] { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: function declaration cannot have variably modified type{{$}}
int (*p34(int n))[*] { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: star modifier used outside of function prototype{{$}}
int (*p35(int n))[*];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: star modifier used outside of function prototype{{$}}
void p36(int n) { extern int (*q36(int m))[m]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: use of undeclared identifier 'm'{{$}}
int p37(int n, int (*a)[n]) { int (*b)[n] = a; return sizeof *b; }
const int c38 = 3; void p38(int a[c38]) { }
const int c39 = 3; void p39(int a[][c39]) { }
void p40(int n) { int a[n = 5]; }
void p41(struct S { int a[3]; } s, int b[sizeof s]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
void p42(int n, int a[n], int b[sizeof *a]) { }
typedef int T43[*];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: star modifier used outside of function prototype{{$}}
void p44(void) { typedef int T[*]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: star modifier used outside of function prototype{{$}}
void p45(int a[n]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'n'{{$}}
void p46(int f, int a[f]) { }
void p47(int n, int a[1.5]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: size of array has non-integer type 'double'{{$}}
void p48(int n, void a[n]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array has incomplete element type 'void'{{$}}
void p49(int n, struct I a[n]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: array has incomplete element type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:41: note: forward declaration of 'struct I'{{$}}
void p50(int n, int a[n]) { static int x[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: variable length array declaration cannot have 'static' storage duration{{$}}
// The bounds of a constant, and a parameter after which it is used.
void p51(int n, int a[2][*]); void q51(int (*b)[3]) { p51(1, b); p51(1, &b); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: warning: incompatible pointer types passing 'int (**)[3]' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: passing argument to parameter 'a' here{{$}}
void p52(int n, int m, int (*a)[n], int (*b)[m]) { a = b; b = a; i = a == b; i = a - b; }
void p53(void (*a)(int n, int b[*]), int m) { int v[m]; a(m, v); a(m, &v); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: incompatible pointer types passing 'int (*)[m]' to parameter of type 'int *'{{$}}
void p54(int n, int a[n / 0], int b[n << 40]) { }
// The type an argument is passed as: `[*]` for each bound that is not constant, and for a constant
// one over such an array.
void p55(int n, int (*a)[n], int (*b)[2][n], int (*c)[n][2]) { p55(1, &d, &d, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: note: passing argument to parameter 'b' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:79: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: note: passing argument to parameter 'c' here{{$}}
void p56(int n, int (*a)[], int (*b)[][n], int (*e[3])[n]) { p56(1, &d, &d, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: note: passing argument to parameter 'b' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:77: warning: incompatible pointer types passing 'double *' to parameter of type 'int (**)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: note: passing argument to parameter 'e' here{{$}}
void p57(int n, int (*(*a)(void))[n], int a2[n][n], int (*const b)[n]) { p57(1, &d, &d, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:81: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*(*)(void))[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: passing argument to parameter 'a2' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:65: note: passing argument to parameter 'b' here{{$}}
void p58(int (*a)[2][*], int (*b)[*][2]); void q58(int (*a)[3][3]) { p58(a, a); p58(&d, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: warning: incompatible pointer types passing 'int (*)[3][3]' to parameter of type 'int (*)[*][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: passing argument to parameter 'b' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:32: note: passing argument to parameter 'b' here{{$}}
void p59(int n) { typedef int V[n]; void q59(V *a, V (*b)[2]); q59(&d, &d); i = q59; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: note: passing argument to parameter 'b' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:79: error: incompatible pointer to integer conversion assigning to 'int' from 'void (V *, V (*)[2])' (aka 'void (int (*)[n], int (*)[2][n])'){{$}}
void p60(int n, int (*a)[*], int (*b)[2][*]); void q60(void) { i = p60; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: incompatible pointer to integer conversion assigning to 'int' from 'void (int, int (*)[*], int (*)[2][*])'{{$}}
// A bound that is not of variable length itself is spelled as it is written too.
void p61(int n, int a[3][K][n], int (*b)['\2' + 1][n]) { cp = a; cp = b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: incompatible pointer types assigning to 'char *' from 'int (*)[K][n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: incompatible pointer types assigning to 'char *' from 'int (*)['\x02' + 1][n]'{{$}}
void p62(int n, int (*a)[-1][n], int (*b)[2][4], int (*c)[-1][3]) { a = b; a = c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: 'c' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: incompatible pointer types assigning to 'int (*)[-1][n]' from 'int (*)[2][4]'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
