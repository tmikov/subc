// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// __typeof__ of an expression: the type of the expression, qualifiers, arrays and functions
// kept, spelled as Clang prints the expression (shown by redeclaring each typedef with another
// type), as the type of declarations, and its errors: a bit-field, an overload set, a builtin
// function not called, an undeclared identifier (the declaration then `int`, invalid).
// clang-format off
int a[3]; int (*pa)[3]; void f(void); void *v; int *p; const int ci; struct S { int m[2]; } s;
typedef __typeof__(&a) T1; typedef struct Z T1;
typedef __typeof__(&a[0]) T2; typedef struct Z T2;
typedef __typeof__(*pa) T3; typedef struct Z T3;
typedef __typeof__(&f) T4; typedef struct Z T4;
typedef __typeof__(*f) T5; typedef struct Z T5;
typedef __typeof__(**f) T6; typedef struct Z T6;
typedef __typeof__(&*v) T7; typedef struct Z T7;
typedef __typeof__(&*p) T8; typedef struct Z T8;
typedef __typeof__(&ci) T9; typedef struct Z T9;
typedef __typeof__(&s.m) T10; typedef struct Z T10;
typedef __typeof__(&"ab") T11; typedef struct Z T11;
typedef __typeof__(*"ab") T12; typedef struct Z T12;
struct R { int a; const int c; int arr[3]; struct { int x; }; union { int y; float z; }; } r;
const struct R cr; volatile struct R vr; struct R g(void); struct R *pr;
typedef __typeof__(cr.a) U1; typedef struct Z U1;
typedef __typeof__(vr.a) U2; typedef struct Z U2;
typedef __typeof__(r.c) U3; typedef struct Z U3;
typedef __typeof__(g().a) U4; typedef struct Z U4;
typedef __typeof__(g().arr) U5; typedef struct Z U5;
typedef __typeof__(r.x) U6; typedef struct Z U6;
typedef __typeof__(r.z) U7; typedef struct Z U7;
typedef __typeof__(pr->arr) U8; typedef struct Z U8;
typedef __typeof__(cr.arr) U9; typedef struct Z U9;
typedef __typeof__(g().arr + 0) U10; typedef struct Z U10;
typedef __typeof__(&cr.arr[1]) U11; typedef struct Z U11;
int i; char c; _Bool b; enum E { X } e; float fl; double d;
typedef __typeof__(c++) V1; typedef struct Z V1;
typedef __typeof__(++c) V2; typedef struct Z V2;
typedef __typeof__(b++) V3; typedef struct Z V3;
typedef __typeof__(e--) V4; typedef struct Z V4;
typedef __typeof__((1, a)) V5; typedef struct Z V5;
typedef __typeof__((0, s)) V6; typedef struct Z V6;
typedef __typeof__((i, 1.0f)) V7; typedef struct Z V7;
typedef __typeof__((const int)i) V8; typedef struct Z V8;
typedef __typeof__((void)i) V9; typedef struct Z V9;
typedef __typeof__((void *)f) V10; typedef struct Z V10;
typedef __typeof__((int (*)(int))f) V11; typedef struct Z V11;
typedef __typeof__((int)1.5) V12; typedef struct Z V12;
typedef __typeof__(i = 1) V13; typedef struct Z V13;
typedef __typeof__(c += 1.5) V14; typedef struct Z V14;
typedef __typeof__(_Generic(1, int: 2L, default: 'c')) V15; typedef struct Z V15;
typedef __typeof__(__builtin_types_compatible_p(int, int)) V16; typedef struct Z V16;
typedef __typeof__(__builtin_choose_expr(1, 2, 3.0)) V17; typedef struct Z V17;
typedef __typeof__(__builtin_choose_expr(0, 2, 3.0)) V18; typedef struct Z V18;
typedef __typeof__(f()) V19; typedef struct Z V19;
typedef __typeof__(i ? p : 0) V20; typedef struct Z V20;
typedef __typeof__(i ? p : v) V21; typedef struct Z V21;
typedef __typeof__(i ? (const int *)p : v) V22; typedef struct Z V22;
typedef __typeof__(__func__) V23; typedef struct Z V23;
int x; const int cx = 1; int arr[3]; void fn(int);
__typeof__(x) t1 = 1;
__typeof__(cx) t2 = 2;
__typeof__(arr) t3;
__typeof__(fn) t4;
__typeof__(&fn) t5;
__typeof__(x + 1.0) t6;
__typeof__(undeclared) t7;
__typeof__((void)0) t8;
__typeof__(arr[0]) t9;
__typeof__(cx + 0) t10;
int t1; int t2; int t3; int t4; int t5; int t6; int t9; int t10;
struct B { int bf : 3; } bb;
typedef __typeof__(bb.bf) W1;
typedef __typeof__((bb.bf)) W2;
typedef __typeof__(bb.bf + 0) W3; typedef struct Z W3;
int ov(int) __attribute__((overloadable)); double ov(double) __attribute__((overloadable));
typedef __typeof__(ov) W4;
typedef __typeof__(&ov) W5;
typedef __typeof__(ov(1)) W6; typedef struct Z W6;
typedef __typeof__(__builtin_expect) W7;
typedef __typeof__(__builtin_expect(1, 0)) W8; typedef struct Z W8;
// In the prototype of a function: of a parameter named in a later parameter's type or bound,
// and of an expression of a variable length array type (shown by initializing an `int`).
void q1(int n, __typeof__(n) a[n]); int u1 = q1;
void q2(int n, int (*p)[n], __typeof__(*p) b, __typeof__(p) c); int u2 = q2;
void q3(int n, int (*p)[n], __typeof__(*p) *b, int (*c)[sizeof(__typeof__(*p))]); int u3 = q3;
void q4(int n, int a[sizeof(__typeof__(n))], int (*b)[sizeof(__typeof__(int[n]))]); int u4 = q4;
void q5(int n, __typeof__(int[n]) *p, __typeof__((int (*)[n])0) q); int u5 = q5;
void q6(int n, int (*p)[n], __typeof__(p[0][0]) e, __typeof__(&*p) f); int u6 = q6;
void q7(int n, int (*p)[n], __typeof__(n = 1) *g, int (*h)[sizeof(__typeof__(n++))]); int u7 = q7;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:9:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a[0])' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (*pa)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:11:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&f)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:12:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (*f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:13:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (**f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:14:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:15:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*p)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:16:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&ci)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:17:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&s.m)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:18:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"ab")' (aka 'char (*)[3]'))
// CHECK-NEXT: {{.*}}.c:19:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"ab")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:20:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (cr.a)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:23:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (vr.a)' (aka 'volatile int'))
// CHECK-NEXT: {{.*}}.c:24:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.c)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:25:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().a)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:26:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().arr)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:27:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.x)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:28:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.z)' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:29:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (pr->arr)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:30:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (cr.arr)' (aka 'const int[3]'))
// CHECK-NEXT: {{.*}}.c:31:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:55: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().arr + 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:32:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (&cr.arr[1])' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:33:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:35:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (++c)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:36:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (b++)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:37:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:38:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:49: error: typedef redefinition with different types ('struct Z' vs 'typeof ((1 , a))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:39:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:49: error: typedef redefinition with different types ('struct Z' vs 'typeof ((0 , s))' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:40:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((i , 1.F))' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:41:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:55: error: typedef redefinition with different types ('struct Z' vs 'typeof ((const int)i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:42:34: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void)i)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:43:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void *)f)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:44:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:59: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int (*)(int))f)' (aka 'int (*)(int)'))
// CHECK-NEXT: {{.*}}.c:45:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int)1.5)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:46:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:47:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (c += 1.5)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:48:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:78: error: typedef redefinition with different types ('struct Z' vs 'typeof (_Generic(1, int: 2L, default: 'c'))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:49:56: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:82: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_types_compatible_p(int, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:50:60: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:76: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_choose_expr(1, 2, 3.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:51:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:76: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_choose_expr(0, 2, 3.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:52:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f())' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:53:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:54:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:55:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (const int *)p : v)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:56:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:20: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:57:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (__func__)' (aka 'const char[1]'))
// CHECK-NEXT: {{.*}}.c:57:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:12: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:66:21: error: variable has incomplete type 'typeof ((void)0)' (aka 'void')
// CHECK-NEXT: {{.*}}.c:69:13: error: redefinition of 't2' with a different type: 'int' vs 'typeof (cx)' (aka 'const int')
// CHECK-NEXT: {{.*}}.c:60:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:21: error: redefinition of 't3' with a different type: 'int' vs 'typeof (arr)' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:61:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:29: error: redefinition of 't4' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:62:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:37: error: redefinition of 't5' with a different type: 'int' vs 'typeof (&fn)' (aka 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:63:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:45: error: redefinition of 't6' with a different type: 'int' vs 'typeof (x + 1.)' (aka 'double')
// CHECK-NEXT: {{.*}}.c:64:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:71:19: error: invalid application of 'typeof' to bit-field
// CHECK-NEXT: {{.*}}.c:72:19: error: invalid application of 'typeof' to bit-field
// CHECK-NEXT: {{.*}}.c:73:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (bb.bf + 0)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:73:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:75:19: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:74:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:74:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:76:19: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:74:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:74:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:77:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (ov(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:77:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:19: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:79:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_expect(1, 0))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:79:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:82:41: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, typeof (n) *)' (aka 'void (int, int *)')
// CHECK-NEXT: {{.*}}.c:82:46: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:69: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], int *, typeof (p))' (aka 'void (int, int (*)[n], int *, int (*)[n])')
// CHECK-NEXT: {{.*}}.c:83:74: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:87: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (*p) *, int (*)[sizeof(typeof (*p))])' (aka 'void (int, int (*)[n], int (*)[n], int (*)[sizeof(typeof (*p))])')
// CHECK-NEXT: {{.*}}.c:84:92: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:89: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *, int (*)[sizeof(typeof(int[n]))])'
// CHECK-NEXT: {{.*}}.c:85:94: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:86:73: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, typeof(int[n]) *, typeof ((int (*)[n])0))' (aka 'void (int, int (*)[n], int (*)[n])')
// CHECK-NEXT: {{.*}}.c:86:78: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:87:76: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (p[0][0]), typeof (&*p))' (aka 'void (int, int (*)[n], int, int (*)[n])')
// CHECK-NEXT: {{.*}}.c:87:81: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:88:91: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (n = 1) *, int (*)[4])' (aka 'void (int, int (*)[n], int *, int (*)[4])')
// CHECK-NEXT: {{.*}}.c:88:96: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:9:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:9:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a[0])' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (*pa)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:11:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&f)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:12:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (*f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:13:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (**f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:14:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:15:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*p)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:16:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&ci)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:17:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&s.m)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:18:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"ab")' (aka 'char (*)[3]'))
// CHECK-NEXT: {{.*}}.c:19:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"ab")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:20:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (cr.a)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:23:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (vr.a)' (aka 'volatile int'))
// CHECK-NEXT: {{.*}}.c:24:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.c)' (aka 'const int'))
// CHECK-NEXT: {{.*}}.c:25:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().a)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:26:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().arr)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:27:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.x)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:28:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (r.z)' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:29:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (pr->arr)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:30:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (cr.arr)' (aka 'const int[3]'))
// CHECK-NEXT: {{.*}}.c:31:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:55: error: typedef redefinition with different types ('struct Z' vs 'typeof (g().arr + 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:32:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (&cr.arr[1])' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:33:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:35:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (++c)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:36:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (b++)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:37:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:38:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:49: error: typedef redefinition with different types ('struct Z' vs 'typeof ((1 , a))' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:39:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:49: error: typedef redefinition with different types ('struct Z' vs 'typeof ((0 , s))' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:40:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((i , 1.F))' (aka 'float'))
// CHECK-NEXT: {{.*}}.c:41:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:55: error: typedef redefinition with different types ('struct Z' vs 'typeof ((const int)i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:42:34: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void)i)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:43:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void *)f)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:44:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:59: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int (*)(int))f)' (aka 'int (*)(int)'))
// CHECK-NEXT: {{.*}}.c:45:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int)1.5)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:46:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:47:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (c += 1.5)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:48:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:78: error: typedef redefinition with different types ('struct Z' vs 'typeof (_Generic(1, int: 2L, default: 'c'))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:49:56: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:82: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_types_compatible_p(int, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:50:60: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:76: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_choose_expr(1, 2, 3.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:51:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:76: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_choose_expr(0, 2, 3.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:52:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f())' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:53:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:54:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:55:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:66: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (const int *)p : v)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:56:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:20: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:57:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (__func__)' (aka 'const char[1]'))
// CHECK-NEXT: {{.*}}.c:57:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:12: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:66:21: error: variable has incomplete type 'typeof ((void)0)' (aka 'void')
// CHECK-NEXT: {{.*}}.c:69:13: error: redefinition of 't2' with a different type: 'int' vs 'typeof (cx)' (aka 'const int')
// CHECK-NEXT: {{.*}}.c:60:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:21: error: redefinition of 't3' with a different type: 'int' vs 'typeof (arr)' (aka 'int[3]')
// CHECK-NEXT: {{.*}}.c:61:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:29: error: redefinition of 't4' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:62:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:37: error: redefinition of 't5' with a different type: 'int' vs 'typeof (&fn)' (aka 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:63:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:69:45: error: redefinition of 't6' with a different type: 'int' vs 'typeof (x + 1.)' (aka 'double')
// CHECK-NEXT: {{.*}}.c:64:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:71:19: error: invalid application of 'typeof' to bit-field
// CHECK-NEXT: {{.*}}.c:72:19: error: invalid application of 'typeof' to bit-field
// CHECK-NEXT: {{.*}}.c:73:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (bb.bf + 0)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:73:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:75:19: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:74:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:74:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:76:19: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:74:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:74:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:77:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (ov(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:77:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:19: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:79:65: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_expect(1, 0))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:79:44: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:82:41: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, typeof (n) *)' (aka 'void (int, int *)')
// CHECK-NEXT: {{.*}}.c:82:46: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:69: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], int *, typeof (p))' (aka 'void (int, int (*)[n], int *, int (*)[n])')
// CHECK-NEXT: {{.*}}.c:83:74: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:84:87: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (*p) *, int (*)[sizeof(typeof (*p))])' (aka 'void (int, int (*)[n], int (*)[n], int (*)[sizeof(typeof (*p))])')
// CHECK-NEXT: {{.*}}.c:84:92: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:89: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *, int (*)[sizeof(typeof(int[n]))])'
// CHECK-NEXT: {{.*}}.c:85:94: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:86:73: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, typeof(int[n]) *, typeof ((int (*)[n])0))' (aka 'void (int, int (*)[n], int (*)[n])')
// CHECK-NEXT: {{.*}}.c:86:78: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:87:76: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (p[0][0]), typeof (&*p))' (aka 'void (int, int (*)[n], int, int (*)[n])')
// CHECK-NEXT: {{.*}}.c:87:81: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:88:91: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], typeof (n = 1) *, int (*)[4])' (aka 'void (int, int (*)[n], int *, int (*)[4])')
// CHECK-NEXT: {{.*}}.c:88:96: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}END{{$}}
