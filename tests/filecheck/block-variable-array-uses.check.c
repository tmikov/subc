// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Arrays of variable length in the expressions and declarations of blocks: `sizeof`, casts,
// compound literals, `__typeof__`, `_Generic`, conversions of pointers to them, calls. The
// expectations are what Clang 18 says, but for its warning that such an array has no size
// (`q - q`).
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps;
union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC
= 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int
(*fp)(int); __attribute__((noreturn)) void die(void);
int (*parr)[4]; enum { K = 2 };
void u01(int n) { int v[n]; i = sizeof v; }
void u02(int n) { int v[n]; (void)(sizeof v); }
void u03(int n) { (void)(sizeof(int[n])); }
void u04(int n) { (void)(sizeof(int[n++])); }
void u05(int n) { (void)(sizeof(int (*)[n++])); }
void u06(void) { const int cn = 3; (void)(sizeof(int[cn])); }
void u07(int n, int m) { (void)(sizeof(int[n][m])); }
void u08(int n) { int v[n]; (void)(sizeof v[n++]); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:43: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u09(int n) { int v[n]; (void)(sizeof(v[0])); }
void u10(int n) { int v[n]; static int x = sizeof v; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: initializer element is not a compile-time constant{{$}}
void u11(void) { const int cn = 3; static int x = sizeof(int[cn]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: initializer element is not a compile-time constant{{$}}
void u12(int n) { static int x = sizeof(int[n]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: initializer element is not a compile-time constant{{$}}
void u13(void) { const int cn = 3; _Static_assert(sizeof(int[cn]) == 12, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: static assertion expression is not an integral constant expression{{$}}
void u14(int n) { int v[n]; enum { Z = sizeof v }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not an integer constant expression{{$}}
void u15(void) { const int cn = 3; enum { Z = sizeof(int[cn]) }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: expression is not an integer constant expression{{$}}
void u16(int n) { int x[sizeof(int[n])]; }
void u17(int n) { (void)(_Alignof(int[n])); }
void u18(int n) { int v[n]; (void)(_Alignof(v)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
void u19(int n) { _Alignas(int[n]) int x; }
void u20(int n) { __builtin_offsetof(int[n], [1]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expected identifier{{$}}
void u21(int n) { int v[n]; struct { int a : sizeof v; } x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expression is not an integer constant expression{{$}}
void u22(int n) { (void)((int (*)[n])p); }
void u23(int n) { int (*q)[n] = (int (*)[n])p; }
void u24(int n) { int (*q)[n] = p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types initializing 'int (*)[n]' with an expression of type 'int *'{{$}}
void u25(int n) { int v[n]; int (*q)[n] = &v; }
void u26(int n, int m) { int v[n]; int (*q)[m] = &v; }
void u27(int n) { int v[n]; int (*q)[3] = &v; }
void u28(int n) { int (*q)[n] = &arr; }
void u29(void) { const int cn = 3; int (*q)[cn] = &arr; }
void u30(void) { const int cn = 3; int (*q)[4] = (int (*)[cn])p; }
void u31(int n) { (int[n]){ 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: variable-sized object may not be initialized{{$}}
void u32(int n) { (void)((int[n]){ }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: use of an empty initializer is a C23 extension{{$}}
void u33(void) { const int cn = 3; (void)((int[cn]){ 1 }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: variable length array folded to constant array as an extension{{$}}
void u34(int n) { (void)((int (*)[n]){ p }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: incompatible pointer types initializing 'int (*)[n]' with an expression of type 'int *'{{$}}
void u35(void) { const int cn = 3; i = (int[cn]){ 1 }[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: variable length array folded to constant array as an extension{{$}}
void u36(int n) { (int[n])p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: used type 'int[n]' where arithmetic or pointer type is required{{$}}
void u37(int n) { int v[n]; (int[n])v; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: used type 'int[n]' where arithmetic or pointer type is required{{$}}
void u38(int n) { int v[n]; v = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: array type 'int[n]' is not assignable{{$}}
void u39(int n) { int v[n]; v++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: cannot increment value of type 'int[n]'{{$}}
void u40(int n) { int v[n]; (void)(&v); }
void u41(int n) { int v[n]; *v = 1; }
void u42(int n) { int v[n]; v[0] = 1; }
void u43(int n) { int v[n]; v[5] = 1; }
void u44(int n) { int v[n]; int *q = v; q = v + 1; }
void u45(int n) { int v[n]; int (*q)[n] = &v; q++; }
void u46(int n) { int (*q)[n]; i = q - q; }
void u47(int n) { int (*q)[n]; (void)(sizeof *q); }
void u48(int n) { typedef int T[n]; T x; n++; T y; (void)(sizeof(T)); }
void u49(int n) { typedef int T[n]; (void)(sizeof(T)); }
void u50(int n) { int v[n]; typedef int (*T)[n]; T x = &v; }
void u51(void) { const int cn = 3; typedef int T[cn]; _Static_assert(sizeof(T) == 12, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
void u52(int n) { typedef int T[n]; { typedef int T[n]; } }
void u53(int n) { typedef int T[n]; typedef int T[n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redefinition of typedef for variably-modified type 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: previous definition is here{{$}}
void u54(void) { const int cn = 3; typedef int T[cn]; typedef int T[3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: typedef redefinition with different types ('int[3]' vs 'int[cn]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: previous definition is here{{$}}
void u55(int n) { int x[n], *y = x, (*z)[n] = &x; }
void u56(int n) { int v[n]; (void)(_Generic(v, int *: 1)); }
void u57(int n) { int v[n]; _Generic(v, int[n]: 1, default: 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: type 'int[n]' in generic association is a variably modified type{{$}}
void u58(int n) { int v[n]; _Generic(&v, int (*)[n]: 1, default: 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: type 'int (*)[n]' in generic association is a variably modified type{{$}}
void u59(int n) { int v[n]; (void)(_Generic(&v, int (*)[3]: 1, default: 2)); }
void u60(int n) { (void)(__builtin_types_compatible_p(int[n], int[3])); }
void u61(int n) { int v[n]; (void)(__builtin_choose_expr(1, v, 0)); }
void u62(int n) { int v[n]; __typeof__(v) x; }
void u63(int n) { int v[n]; static __typeof__(v) x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: variable length array declaration cannot have 'static' storage duration{{$}}
void u64(int n) { __typeof__(int[n]) x; }
void u65(int n) { int v[n]; __typeof__(&v) x = &v; }
void u66(int n) { int v[n]; __typeof__(sizeof v) x; }
void u67(int n) { int v[n]; __typeof__(v) *x; }
void u68(int n) { int v[n]; return (void)v; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: void function 'u68' should not return void expression{{$}}
void u69(int n) { (void)sizeof(int[n = 2]); }
void u70(int n) { __builtin_va_list ap; __builtin_va_arg(ap, int[n]); }
void u71(int n) { __builtin_va_list ap; __builtin_va_arg(ap, int (*)[n]); }
void u72(int n) { int v[n]; extern int g72(int [n]); g72(v); }
void u73(int n) { int v[n]; extern int g73(int [*]); g73(v); }
void u74(int n) { int v[n]; extern int g74(int, int (*)[*]); g74(1, &v); }
void u75(int n, int m) { int (*q)[n][m]; (*q)[1][1] = 2; }
void u76(int n, int m) { int x[n][m]; x[1][2] = 3; (void)(sizeof x[1]); }
void u77(int n) { int v[n]; (void)(i ? v : p); }
void u78(int n, int m) { int v[n]; (void)(i ? &v : (int (*)[m])p); }
void u79(int n) { int v[n]; (void)(i ? &v : (int (*)[3])p); }
void u80(int n) { struct { int a[n]; } x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void u81(int n) { while (sizeof(int[n])) { } }
// `int[2][n]` is of variable length too: nothing is known of its size, or of an index into it.
void u82(int n) { int w[2][n]; w[3][0] = 1; w[-1][0] = 0; int (*q)[n] = w + 3; q = &w[4]; }
void u83(int n) { int w[n][2]; w[0][2] = 1; w[9][0] = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: array index 2 is past the end of the array (that has type 'int[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: array 'w' declared here{{$}}
void u84(int n) { int (*q)[2][n] = 0; int (*r)[2][3] = q; int (*t)[3][3] = q; r = 0; t = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: incompatible pointer types initializing 'int (*)[3][3]' with an expression of type 'int (*)[2][n]'{{$}}
void u85(int n) { static int (*q)[2][n] = (int (*)[2][n])&arr[1]; }
// The composite type of two, spelled in the warning (C11 6.2.7p3).
void u86(int n, int (*a)[n], int (*b)[3], int (*c)[]) { cp = i ? a : b; cp = i ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3]'{{$}}
void u87(int n, int m, int (*a)[n], int (*b)[m]) { cp = i ? a : b; cp = i ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: incompatible pointer types assigning to 'char *' from 'int (*)[m]'{{$}}
void u88(int n, int (*a)[n], int (*b)[]) { cp = i ? a : b; cp = i ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n]'{{$}}
void u89(int n, int (*a)[n][2], int (*b)[n][n]) { cp = i ? a : b; cp = i ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n][2]'{{$}}
// What an atomic builtin stores is passed to it: its type is that of a parameter.
void u90(int n, int (*q)[n]) { __sync_fetch_and_add(&q, 1); __atomic_store_n(&q, 1, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int (*)[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int (*)[*]'{{$}}
void u91(int n, int (*q)[n], int (*r)[4]) { __atomic_store_n(&q, r, 0); }
void u92(int n, int (*q)[n], int (*r)[4]) { r = __sync_lock_test_and_set(&q, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*]'{{$}}
// Types that are compatible with one of variable or unknown length, but not with each other.
void u93(int n, int (*a)[n]) { i = _Generic(a, int (*)[4]: 1, int *: 2, int (*)[3]: 3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: controlling expression type 'int (*)[n]' compatible with 2 generic association types{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: compatible type 'int (*)[4]' specified here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: note: compatible type 'int (*)[3]' specified here{{$}}
void u94(int (*a)[]) { i = _Generic(a, int (*)[4]: 1, default: 2, int (*)[3]: 3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: controlling expression type 'int (*)[]' compatible with 2 generic association types{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: compatible type 'int (*)[4]' specified here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: note: compatible type 'int (*)[3]' specified here{{$}}
void u95(int n, int (*a)[n]) { i = _Generic(a, int (*)[]: 1, default: 2); }
// An array that is assigned to is no pointer.
void u96(int n) { int v[n]; v += 1; v -= p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: invalid operands to binary expression ('int[n]' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: invalid operands to binary expression ('int[n]' and 'int *'){{$}}
void u97(void) { int v[2]; const int w[2]; v += 1; v -= p; w += 1; fv -= 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: invalid operands to binary expression ('int[2]' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: invalid operands to binary expression ('int[2]' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: invalid operands to binary expression ('const int[2]' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: invalid operands to binary expression ('void (void)' and 'int'){{$}}
// At the bound of the array that cannot be initialized.
void u98(int n) { int v[K][n] = {1}, w[n][K] = {{1}, {2}}, x[2][n] = {}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: use of an empty initializer is a C23 extension{{$}}
void u99(int n) { __typeof__(int[n]) v[4] = {0}; int (*w[2])[n] = {1}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: error: incompatible integer to pointer conversion initializing 'int (*)[n]' with an expression of type 'int'{{$}}
// An array of unknown length is no array for a cast.
void u100(int n) { (void)(int[])0; (void)(int[][n])0; (void)(int[n])0; (void)(int[2])0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cast to incomplete type 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: cast to incomplete type 'int[][n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: used type 'int[n]' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:78: error: used type 'int[2]' where arithmetic or pointer type is required{{$}}
// After an error in the type of an automatic object its initializer need not be constant.
void u101(int v[nope]) { int (*w)[sizeof(*v)] = parr; static int (*x)[sizeof(*v)] = parr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:85: error: initializer element is not a compile-time constant{{$}}
// The difference of pointers to a type of size zero; a type of variable length has no such size.
void u102(int n, int (*a)[0], int (*b)[2][0], int (*c)[n]) { l = a - a; l = b - b; l = c - c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: zero size arrays are an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: zero size arrays are an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: warning: subtraction of pointers to type 'int[0]' of zero size has undefined behavior{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: warning: subtraction of pointers to type 'int[2][0]' of zero size has undefined behavior{{$}}
// CHECK-NEXT: {{^}}END{{$}}
