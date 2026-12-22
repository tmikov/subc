// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Casts to any type: to `void`, to scalar types, to the same structure and (GNU) to a union with
// a member of the operand's type, with their types (shown by redeclaring typedefs of them); and
// their errors: to and from structures, arrays and functions, between pointers and floating
// types, to an incomplete type, to a union without a member of the operand's type.
// clang-format off
struct S { int m; } s; union U { int i; float f; } u; int i; double d; int *p; void (*fp)(void);
int a[2];
int c1 = sizeof((struct S)s);
int c2 = sizeof((struct S)1);
int c3 = sizeof((int)s);
int c4 = sizeof((union U)i);
int c5 = sizeof((union U)d);
int c6 = sizeof((union U)u);
int c7 = sizeof((union U)1.5f);
int c8 = sizeof((int[2])p);
int c9 = sizeof((void(void))fp);
int c10 = sizeof((void)s);
int c11 = sizeof((float)p);
int c12 = sizeof((int *)d);
int c14 = sizeof((const struct S)s);
int c15 = sizeof((struct I)s);
int c16 = sizeof((void *)s);
int c17 = sizeof((union U)s);
typedef __typeof__((const int)i) T1; typedef struct Z T1;
typedef __typeof__((union U)i) T2; typedef struct Z T2;
typedef __typeof__((void)i) T3; typedef struct Z T3;
const int *cp; void *v;
typedef __typeof__((void *)fp) T4; typedef struct Z T4;
typedef __typeof__((void (*)(void))v) T5; typedef struct Z T5;
typedef __typeof__((int (*)(int))fp) T6; typedef struct Z T6;
typedef __typeof__((int *)cp) T7; typedef struct Z T7;
typedef __typeof__((double *)p) T8; typedef struct Z T8;
typedef __typeof__((int)1.5) T9; typedef struct Z T9;
typedef __typeof__((_Complex double)1) T10; typedef struct Z T10;
typedef __typeof__((long)&i) T11; typedef struct Z T11;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:17: error: used type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:12:22: error: operand of type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:14:17: error: cast to union type from type 'double' not present in union
// CHECK-NEXT: {{.*}}.c:17:17: error: used type 'int[2]' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:18:17: error: used type 'void (void)' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:20:25: error: pointer cannot be cast to type 'float'
// CHECK-NEXT: {{.*}}.c:21:25: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:23:18: error: cast to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:23:26: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:24:26: error: operand of type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:25:18: error: cast to union type from type 'struct S' not present in union
// CHECK-NEXT: {{.*}}.c:26:55: error: typedef redefinition with different types ('struct Z' vs 'typeof ((const int)i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:26:34: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((union U)i)' (aka 'union U'))
// CHECK-NEXT: {{.*}}.c:27:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void)i)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:28:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void *)fp)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:30:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:60: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void (*)(void))v)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:31:39: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:59: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int (*)(int))fp)' (aka 'int (*)(int)'))
// CHECK-NEXT: {{.*}}.c:32:38: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int *)cp)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:33:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:54: error: typedef redefinition with different types ('struct Z' vs 'typeof ((double *)p)' (aka 'double *'))
// CHECK-NEXT: {{.*}}.c:34:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:51: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int)1.5)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:35:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:62: error: typedef redefinition with different types ('struct Z' vs 'typeof ((_Complex double)1)' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:36:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((long)&i)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:37:30: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: warning: C99 forbids casting nonscalar type 'struct S' to the same type
// CHECK-NEXT: {{.*}}.c:11:17: error: used type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:12:22: error: operand of type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:13:17: warning: cast to union type is a GNU extension
// CHECK-NEXT: {{.*}}.c:14:17: error: cast to union type from type 'double' not present in union
// CHECK-NEXT: {{.*}}.c:15:17: warning: C99 forbids casting nonscalar type 'union U' to the same type
// CHECK-NEXT: {{.*}}.c:16:17: warning: cast to union type is a GNU extension
// CHECK-NEXT: {{.*}}.c:17:17: error: used type 'int[2]' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:18:17: error: used type 'void (void)' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:19:17: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:20:25: error: pointer cannot be cast to type 'float'
// CHECK-NEXT: {{.*}}.c:21:25: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:22:18: warning: C99 forbids casting nonscalar type 'const struct S' to the same type
// CHECK-NEXT: {{.*}}.c:23:18: error: cast to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:23:26: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:24:26: error: operand of type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:25:18: error: cast to union type from type 'struct S' not present in union
// CHECK-NEXT: {{.*}}.c:26:55: error: typedef redefinition with different types ('struct Z' vs 'typeof ((const int)i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:26:34: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:20: warning: cast to union type is a GNU extension
// CHECK-NEXT: {{.*}}.c:27:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((union U)i)' (aka 'union U'))
// CHECK-NEXT: {{.*}}.c:27:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void)i)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:28:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:53: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void *)fp)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:30:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:60: error: typedef redefinition with different types ('struct Z' vs 'typeof ((void (*)(void))v)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:31:39: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:59: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int (*)(int))fp)' (aka 'int (*)(int)'))
// CHECK-NEXT: {{.*}}.c:32:38: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int *)cp)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:33:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:54: error: typedef redefinition with different types ('struct Z' vs 'typeof ((double *)p)' (aka 'double *'))
// CHECK-NEXT: {{.*}}.c:34:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:51: error: typedef redefinition with different types ('struct Z' vs 'typeof ((int)1.5)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:35:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:62: error: typedef redefinition with different types ('struct Z' vs 'typeof ((_Complex double)1)' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:36:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ((long)&i)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:37:30: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
