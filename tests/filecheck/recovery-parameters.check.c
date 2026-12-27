// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Functions and pointers to them whose parameters are of types with an error, and what else asks
// whether a type has one, as Clang.
// clang-format off
struct S { int a; } s; int i; const int ci = 3;
#define G _Generic(1, int: 7, default: (1 = 2))
// A parameter of an unknown type, of one with an error in it and of one whose operand has an error
// and a type: an argument is converted to the last only.
int (*t01)(__typeof__((1 = 2)) x); int a01 = t01(s); int b01 = t01 + s;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
int (*t02)(__typeof__((int)(1 = 2)) x); int a02 = t02(s); int b02 = t02 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
int (*t03)(__typeof__(G) x); int a03 = t03(s); int b03 = t03 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: passing 'struct S' to parameter of incompatible type 'typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2))))' (aka 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: invalid operands to binary expression ('int (*)(typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2)))))' (aka 'int (*)(int)') and 'struct S'){{$}}
int (*t04)(int x[(1 = 2)]); int a04 = t04(s); int b04 = t04 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
int (*t05)(nosuch x); int a05 = t05(s); int b05 = t05 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: invalid operands to binary expression ('int (*)(int)' and 'struct S'){{$}}
int (*t06)(int (*)(__typeof__((1 = 2)))); int a06 = t06(s); int b06 = t06 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
int (*t07)(int, __typeof__((1 = 2)) *); int a07 = t07(s, s); int b07 = t07(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
int f08(__typeof__((1 = 2)) x); int f08(double); int a08 = f08(s, s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// In arrays of pointers to functions, through pointers, typedefs, members and results.
int (*t11[2])(int x[(1 = 2)]); int a11 = t11[0](s); int b11 = (*t11)(s); int c11 = t11[0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
int (*t12[2])(__typeof__((1 = 2)) x); int a12 = t12[0](s); int b12 = t12[0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expression is not assignable{{$}}
int (**t13)(int x[(1 = 2)]); int a13 = t13[0](s); int b13 = (*t13)(s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
int (*t14[2])(__typeof__(G) x); int a14 = t14[0](s); int b14 = t14[0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: passing 'struct S' to parameter of incompatible type 'typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2))))' (aka 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: invalid operands to binary expression ('int (*)(typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2)))))' (aka 'int (*)(int)') and 'struct S'){{$}}
typedef int F1(int x[(1 = 2)]); F1 f21; int a21 = f21(s); F1 *t22[2]; int a22 = t22[0](s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: error: initializer element is not a compile-time constant{{$}}
typedef int F2(__typeof__((1 = 2)) x); F2 f23; int a23 = f23(s); F2 *t24; int a24 = t24 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
typedef int F3(__typeof__((int)(1 = 2)) x); F3 f25; int a25 = f25(s); int b25 = f25 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: error: invalid operands to binary expression ('F3' (aka 'int (int)') and 'struct S'){{$}}
struct M { int (*m)(int x[(1 = 2)]); int (*n[2])(__typeof__((1 = 2)) x); } q, *pq;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: expression is not assignable{{$}}
int a26 = q.m(s); int b26 = q.m + s; int a27 = pq->n[0](s); int b27 = pq->n[0] + s;
int (*f28(void))(int x[(1 = 2)]); int a28 = f28()(s); int b28 = f28() + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
struct N { int (*m)(int x[(1 = 2)]) : 3; int (*n)(__typeof__((1 = 2)) x) : 3; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: expression is not assignable{{$}}
struct O { int (*m)(__typeof__(G) x) : 3; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:43: note: expanded from macro 'G'{{$}}
// A result that is such an array.
typedef int TB[(1 = 2)]; typedef TB F4(int); F4 f61; int a61 = f61 + s; int b61 = f61(s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
typedef TB (*T62)(int) __attribute__((aligned((1 = 2)))); TB (*m62)(int) __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: expression is not assignable{{$}}
struct K { _Alignas(1) TB (*f)(int); TB (*g)(int) : 3; __typeof__(int[G]) (*h)(int); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: function cannot return array type 'typeof(int[7])' (aka 'int[7]'){{$}}
typedef int F6(int)[(1 = 2)]; F6 f66; int a66 = f66 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: function cannot return array type 'int[(<recovery-expr>(1, 2))]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: invalid operands to binary expression ('F6' (aka 'int (int)') and 'struct S'){{$}}
typedef __typeof__(int[G]) F7(int); F7 f67; int a67 = f67 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-74]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: function cannot return array type 'typeof(int[7])' (aka 'int[7]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: invalid operands to binary expression ('F7' (aka 'int (int)') and 'struct S'){{$}}
// A function without a prototype is known, whatever it returns.
int (*(*t68)())[(1 = 2)]; int a68 = t68 + s; int f68(int (*g())[(1 = 2)]); int b68 = f68(s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid operands to binary expression ('int (*(*)())[(<recovery-expr>(1, 2))]' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:90: error: passing 'struct S' to parameter of incompatible type 'int (*(*)())[(<recovery-expr>(1, 2))]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: note: passing argument to parameter 'g' here{{$}}
typedef int (*(*T69)())[(1 = 2)]; typedef int T69; __typeof__((1 = 2)) *(*t70)() = 1.0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: typedef redefinition with different types ('int' vs 'int (*(*)())[(<recovery-expr>(1, 2))]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: error: expression is not assignable{{$}}
_Alignas(1) int (*(*t71)())[(1 = 2)]; int (*(*t72)())[(1 = 2)] __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: error: requested alignment is less than minimum alignment of 8 for type 'int (*(*)())[(<recovery-expr>(1, 2))]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: mode attribute only supported for integer and floating-point types{{$}}
// The bound of a parameter whose error shows only when it is evaluated.
const int kx = (1 = 2); int (*t63)(int (*x)[kx]); int (*t63)(double); int a63 = t63 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:85: error: invalid operands to binary expression ('int (*)(double)' and 'struct S'){{$}}
struct L { int m(int x[kx]); int (*n)(int x[2][kx]) : 3; int (*o)(int (*x)[kx]); } l;
int a64 = l.o + s; int (*t65)(int x[kx]); int a65 = t65 + s; int b65 = t65(s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: invalid operands to binary expression ('int (*)(int *)' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: passing 'struct S' to parameter of incompatible type 'int *'{{$}}
// The number of arguments is still checked, and the arguments with an error of their own.
int a31 = f21(); int b31 = f21(1, 2); int c31 = f21((void)0); int d31 = f21(1 + &s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:36: note: 'f21' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:36: note: 'f21' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:73: error: initializer element is not a compile-time constant{{$}}
// Such a type agrees with any other in a redeclaration.
int (*t41)(__typeof__(G) x); int (*t41)(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-113]]:43: note: expanded from macro 'G'{{$}}
int (*t42)(int x[(1 = 2)]); int (*t42)(double); int a42 = t42 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: invalid operands to binary expression ('int (*)(double)' and 'struct S'){{$}}
double t43; int (*t43)(__typeof__(G) x); int a43 = t43 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-119]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: invalid operands to binary expression ('int (*)(typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2)))))' (aka 'int (*)(int)') and 'struct S'){{$}}
typedef int (*T44)(__typeof__((1 = 2)) x); typedef int (*T44)(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
typedef int (*T45)(__typeof__((int)(1 = 2)) x); typedef int (*T45)(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expression is not assignable{{$}}
extern double t47[2]; __typeof__(G) t47[] = {(1 = 2)}; int a47 = t47 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-127]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: error: invalid operands to binary expression ('double[2]' and 'struct S'){{$}}
int (*t48[])(__typeof__(G) x) = {(1 = 2)}; int (*t48[2])(double); int a48 = t48 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-132]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:81: error: invalid operands to binary expression ('int (*[2])(double)' and 'struct S'){{$}}
F2 f46; int f46(int); int a46 = f46(s);
// An alignment is not compared with that of such a type, but with that of any other pointer.
_Alignas(2) int (*t51)(int x[(1 = 2)]); _Alignas(2) int (*t52)(__typeof__((1 = 2)) x);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: error: expression is not assignable{{$}}
_Alignas(2) int (*t53)(__typeof__(G) x);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-142]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:1: error: requested alignment is less than minimum alignment of 8 for type 'int (*)(typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2)))))' (aka 'int (*)(int)'){{$}}
// `mode` leaves alone a type with an error in it, and not one whose operand alone has an error.
__typeof__((1 = 2)) *m01 __attribute__((mode(DI))); nosuch *m02 __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: error: mode attribute only supported for integer and floating-point types{{$}}
__typeof__(G) *m03 __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-151]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: mode attribute only supported for integer and floating-point types{{$}}
int (*m04)(__typeof__((1 = 2)) x) __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
typedef __typeof__((1 = 2)) *m05 __attribute__((mode(DI)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
struct Q { __typeof__((1 = 2)) *b __attribute__((mode(DI))); int *c __attribute__((mode(DI))); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:84: error: mode attribute only supported for integer and floating-point types{{$}}
// A typedef name of a type that is not known; of one that was replaced by `int` it is an `int`.
typedef __typeof__((1 = 2)) T81; T81 x81; int a81 = x81 + s; T81 restrict y81; unsigned T81 z81;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:89: error: redefinition of 'T81' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:92: error: expected ';' after top level declarator{{$}}
typedef __typeof__((1 = 2)) T82[-1]; T82 x82; int a82 = x82 + s; T82 restrict y82;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: 'T82' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: invalid operands to binary expression ('T82' (aka 'int') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: error: restrict requires a pointer or reference ('T82' (aka 'int') is invalid){{$}}
// The bound of an array with an initializer is folded first, whatever its element type is; without
// one, only if the declaration is valid.
__typeof__(kx) v01[ci] = {1}; __typeof__(kx) v02[ci];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: variable length array folded to constant array as an extension{{$}}
__typeof__(G) v03[ci] = {1}; __typeof__(G) v04[ci]; int a04a = v04 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-177]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-180]]:43: note: expanded from macro 'G'{{$}}
__typeof__((1 = 2)) v05[ci] = {1}; __typeof__((int)(1 = 2)) v06[ci] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
nosuch v07[ci] = {1}; nosuch v08[ci]; __typeof__(G) v09[i] = {1}; int v10[ci] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-189]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:71: warning: variable length array folded to constant array as an extension{{$}}
inline int v11[ci] = {1}; inline int v12[ci]; register int v13[ci] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: error: illegal storage class on file-scoped variable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:60: warning: variable length array folded to constant array as an extension{{$}}
typedef int v14[ci] = {1}; const int nn = -3; int v15[nn] = {1}; int v16[2][ci] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: illegal initializer (only variables can be initialized){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: warning: variable length array folded to constant array as an extension{{$}}
// A bound under a `__typeof__` that is negative or too large is only one that is not folded.
__typeof__(int[nn]) v21 = {1}; __typeof__(int[nn]) v22[2] = {1}; __typeof__(int[1l << 62]) v23;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: error: array is too large (4611686018427387904 elements){{$}}
typedef __typeof__(int[nn]) v24; struct R { __typeof__(int[nn]) m; int n[nn]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: error: array size is negative{{$}}
const long big = 1l << 62; __typeof__(int[big]) v25 = {1}; int v26[big] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: array is too large (4611686018427387904 elements){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: error: variable length array declaration not allowed at file scope{{$}}
typedef int I2[2]; I2 v27[nn] = {1}; typedef I2 v28[big];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: variable length array declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: variable length array declaration not allowed at file scope{{$}}
// The type of an element of an array is printed as it is written.
typedef int *P; P e01[2]; int e02 = e01[0] + s; int e03 = *e01 + s; int e04 = (e01 + 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: invalid operands to binary expression ('P' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: invalid operands to binary expression ('P' (aka 'int *') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: error: invalid operands to binary expression ('P *' (aka 'int **') and 'struct S'){{$}}
int *gp; int f1(int);
// A parameter whose array has an error in its bound is a pointer of which nothing is checked. The
// value read from one with qualifiers in the brackets is any other pointer.
int p01(int a[(1 = 2)], int b[a], int c[a + s], int d[-a], int e[(a, s)], int f[sizeof(a) + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:91: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int p02(const int a[static (1 = 2)], int b[-a]); int p03(int a[_Atomic (1 = 2)], int b[-a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: error: expression is not assignable{{$}}
int p04(int a[const (1 = 2)], int b[-a], int c[a[0]]); int p05(int a[G], int b[-a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-239]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: error: invalid argument type 'int *' to unary expression{{$}}
typedef int TP[(1 = 2)]; int p06(TP a, int b[-a]); int p07(int a[2][(1 = 2)], int b[a + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: error: expression is not assignable{{$}}
// Operators that convert nothing first: nothing more is said of either.
int p08(int a[const (1 = 2)], int b[a + s], int c[(1 = 2)], int d[c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
int p09(int a[const (1 = 2)], int b[s - a], int c[(1 = 2)], int d[s - c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
int p10(int a[const (1 = 2)], int b[a == s], int c[(1 = 2)], int d[c == s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
int p11(int a[const (1 = 2)], int b[a < s], int c[(1 = 2)], int d[c < s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
int p12(int a[const (1 = 2)], int b[a && s], int c[(1 = 2)], int d[c && s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
int p13(int a[const (1 = 2)], int b[s || a], int c[(1 = 2)], int d[s || c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
int p14(int a[const (1 = 2)], int b[a ? s : 1], int c[(1 = 2)], int d[c ? s : 1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: expression is not assignable{{$}}
int p15(int a[const (1 = 2)], int b[i ? a : gp], int c[(1 = 2)], int d[i ? c : gp]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: expression is not assignable{{$}}
int p16(int a[const (1 = 2)], int b[(a, s)], int c[(1 = 2)], int d[(c, s)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
int p17(int a[const (1 = 2)], int b[a = 1], int c[(1 = 2)], int d[c = 1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
int p18(int a[const (1 = 2)], int b[a += s], int c[(1 = 2)], int d[c += s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
int p19(int a[const (1 = 2)], int b[i = a], int c[(1 = 2)], int d[i = c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
int p20(int a[const (1 = 2)], int b[++a], int c[(1 = 2)], int d[++c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
int p21(int a[const (1 = 2)], int b[a--], int c[(1 = 2)], int d[c--]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
int p22(int a[const (1 = 2)], int b[&a], int c[(1 = 2)], int d[&c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
int p23(int a[const (1 = 2)], int b[*&a + s], int c[(1 = 2)], int d[*&c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: expression is not assignable{{$}}
int p24(int a[const (1 = 2)], int b[a->a], int c[(1 = 2)], int d[c->a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expression is not assignable{{$}}
int p25(int a[const (1 = 2)], int b[a(1)], int c[(1 = 2)], int d[c(1)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expression is not assignable{{$}}
int p26(int a[const (1 = 2)], int b[f1(a)], int c[(1 = 2)], int d[f1(c)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
// Operators that read the value first: only that of the unqualified one is not checked.
int p27(int a[const (1 = 2)], int b[gp[a]], int c[(1 = 2)], int d[gp[c]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: array subscript is not an integer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: expression is not assignable{{$}}
int p28(int a[const (1 = 2)], int b[-a], int c[(1 = 2)], int d[-c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not assignable{{$}}
int p29(int a[const (1 = 2)], int b[~a], int c[(1 = 2)], int d[~c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not assignable{{$}}
int p30(int a[const (1 = 2)], int b[+a], int c[(1 = 2)], int d[+c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not assignable{{$}}
int p31(int a[const (1 = 2)], int b[!a + s], int c[(1 = 2)], int d[!c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: expression is not assignable{{$}}
int p32(int a[const (1 = 2)], int b[**a], int c[(1 = 2)], int d[**c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: indirection requires pointer operand ('int' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: expression is not assignable{{$}}
int p33(int a[const (1 = 2)], int b[*a + s], int c[(1 = 2)], int d[*c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: expression is not assignable{{$}}
int p34(int a[const (1 = 2)], int b[&*a + s], int c[(1 = 2)], int d[&*c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: expression is not assignable{{$}}
int p35(int a[const (1 = 2)], int b[*a = s], int c[(1 = 2)], int d[*c = s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: assigning to 'int' from incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: expression is not assignable{{$}}
int p36(int a[const (1 = 2)], int b[(*a).a], int c[(1 = 2)], int d[(*c).a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: expression is not assignable{{$}}
int p37(int a[const (1 = 2)], int b[a.a], int c[(1 = 2)], int d[c.a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: member reference base type 'int *const' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: error: member reference base type 'int *' is not a structure or union{{$}}
int p38(int a[const (1 = 2)], int b[a[0] + s], int c[(1 = 2)], int d[c[0] + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: expression is not assignable{{$}}
int p39(int a[const (1 = 2)], int b[a[s]], int c[(1 = 2)], int d[c[s]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: array subscript is not an integer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: error: array subscript is not an integer{{$}}
int p40(int a[const (1 = 2)], int b[a[0].a], int c[(1 = 2)], int d[c[0].a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: expression is not assignable{{$}}
int p41(int a[const (1 = 2)], int b[a[0]->a], int c[(1 = 2)], int d[c[0]->a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: member reference type 'int' is not a pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: expression is not assignable{{$}}
int p42(int a[const (1 = 2)], int b[a[0](1)], int c[(1 = 2)], int d[c[0](1)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: expression is not assignable{{$}}
int p43(int a[const (1 = 2)], int b[-a[0] + s], int c[(1 = 2)], int d[-c[0] + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: error: expression is not assignable{{$}}
int p44(int a[const (1 = 2)], int b[a], int c[(1 = 2)], int d[c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: size of array has non-integer type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: expression is not assignable{{$}}
int p45(int a[const (1 = 2)], int b[(a)], int c[(1 = 2)], int d[(c)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: size of array has non-integer type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: expression is not assignable{{$}}
// A type of its own: both are checked by it.
int p46(int a[const (1 = 2)], int b[(int)a + s], int c[(1 = 2)], int d[(int)c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int p47(int a[const (1 = 2)], int b[(int *)a + s], int c[(1 = 2)], int d[(int *)c + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int p48(int a[const (1 = 2)], int b[sizeof(a) + s], int c[(1 = 2)], int d[sizeof(c) + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:85: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int p49(int a[const (1 = 2)], int b[(void)a], int c[(1 = 2)], int d[(void)c]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: size of array has non-integer type 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:69: error: size of array has non-integer type 'void'{{$}}
// The other qualifiers, and `static` and `_Atomic`.
int p50(int a[volatile (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: member reference base type 'int' is not a structure or union{{$}}
int p51(int a[restrict (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: member reference base type 'int' is not a structure or union{{$}}
int p52(int a[const volatile (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: member reference base type 'int' is not a structure or union{{$}}
int p53(int a[static const (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: error: member reference base type 'int' is not a structure or union{{$}}
int p54(int a[static (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
int p55(int a[_Atomic (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
int p56(int a[const _Atomic (1 = 2)], int b[a + s], int c[-a], int d[a[0].a], int e[&a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: member reference base type 'int' is not a structure or union{{$}}
// Elements that are structures or arrays.
int p57(struct S a[const (1 = 2)], int b[a[0].z], int c[a.a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: no member named 'z' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: error: member reference base type 'struct S *const' is not a structure or union{{$}}
int p58(struct S a[(1 = 2)], int b[a[0].z], int c[a.a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: member reference base type 'struct S *' is not a structure or union{{$}}
int p59(int a[const][(1 = 2)], int b[a[0] + 1.0], int c[-a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
int p60(int a[][(1 = 2)], int b[a[0] + 1.0], int c[-a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// The size of an array is the value read from an lvalue: its type is known where the lvalue has an
// error, and has no qualifiers.
struct W { int *m; double e; int n; } *wp; int *const wcp;
int q01[(wp = (1 = 2))->m]; int q02[wcp]; int q03[(wcp)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: size of array has non-integer type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: size of array has non-integer type 'int *'{{$}}
int q04[((wp = (1 = 2))->e)]; int q05[(wp = (1 = 2))->n]; int q06[*(wp = (1 = 2))];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: error: expression is not assignable{{$}}
int q07[(wp = (1 = 2))[0]]; int p61(int a[(1 = 2)]); int q08 = p61[0];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'struct W'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: subscript of pointer to function type 'int (int *)'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
