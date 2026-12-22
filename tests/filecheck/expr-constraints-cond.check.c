// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// The conditional operator: the types of its result (shown by redeclaring typedefs of them) and
// the conversions of its operands to them (composite pointer types with the qualifiers of both,
// `void *` with an object pointer, null pointer constants), its mismatches (`pointer type
// mismatch`, `pointer/integer type mismatch in conditional expression`, `incompatible operand
// types`, one `void` side), its condition, GNU `?:` with the middle operand omitted.
// clang-format off
struct S { int m; } s; struct T { int m; } t; int i, j; int *p; long *l; void *v;
const int *cp; volatile int *vp; void (*fp)(void); void (*gp)(int); double d; const void *cv;
const char *cc; int (*pa)[]; int (*pb)[3];
typedef __typeof__(i ? p : v) T1; typedef struct Z T1;
typedef __typeof__(i ? p : cp) T2; typedef struct Z T2;
typedef __typeof__(i ? p : 0) T3; typedef struct Z T3;
typedef __typeof__(i ? cp : v) T4; typedef struct Z T4;
typedef __typeof__(i ? cp : vp) T5; typedef struct Z T5;
typedef __typeof__(i ? fp : 0) T6; typedef struct Z T6;
typedef __typeof__(i ? 1 : d) T7; typedef struct Z T7;
typedef __typeof__(i ? s : s) T8; typedef struct Z T8;
typedef __typeof__(i ? (void)0 : (void)1) T9; typedef struct Z T9;
typedef __typeof__(i ? p : (void *)0) T10; typedef struct Z T10;
typedef __typeof__(i ? fp : (void *)0) T11; typedef struct Z T11;
typedef __typeof__(i ? cv : p) T12; typedef struct Z T12;
typedef __typeof__(i ? v : cc) T13; typedef struct Z T13;
typedef __typeof__(i ? pa : pb) T14; typedef struct Z T14;
typedef __typeof__(i ? fp : _Generic(1, int: (void *)0)) T15; typedef struct Z T15;
typedef __typeof__(i ? fp : (void *)(void *)0) T16; typedef struct Z T16;
int f1 = sizeof(i ? s : 1);
int f2 = sizeof(i ? s : t);
int f3 = sizeof(i ? p : l);
int f4 = sizeof(i ? p : 1);
int f5 = sizeof(i ? 1 : p);
int f6 = sizeof(s ? 1 : 2);
int f7 = sizeof(i ? (void)0 : 1);
int f8 = sizeof(i ? fp : gp);
int f9 = sizeof(i ? fp : v);
int f10 = sizeof(i ? p : i);
typedef __typeof__(i ? p : l) U1; typedef struct Z U1;
typedef __typeof__(i ? p : 1) U2; typedef struct Z U2;
typedef __typeof__(i ? fp : gp) U3; typedef struct Z U3;
typedef __typeof__(i ? (void)0 : 1) U4; typedef struct Z U4;
int g1 = sizeof(i ?: 2);
typedef __typeof__(p ?: 0) V1; typedef struct Z V1;
int g2 = sizeof((i ? i : j) = 1);
int g3 = 1 ?: 2;
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:12:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : cp)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:13:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:14:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : v)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:15:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : vp)' (aka 'const volatile int *'))
// CHECK-NEXT: {{.*}}.c:16:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : 0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:17:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? 1 : d)' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? s : s)' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:19:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : (void)1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:20:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:61: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : (void *)0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:21:39: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:62: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:22:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cv : p)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:23:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? v : cc)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:24:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:55: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? pa : pb)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:25:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:80: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : _Generic(1, int: (void *)0))' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:26:58: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:22: warning: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:27:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)(void *)0)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:27:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:19: error: incompatible operand types ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:29:19: error: incompatible operand types ('struct S' and 'struct T')
// CHECK-NEXT: {{.*}}.c:30:19: warning: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:31:19: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:32:19: warning: pointer/integer type mismatch in conditional expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:33:19: error: used type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:35:19: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:36:19: warning: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:37:20: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:38:22: warning: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:38:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : l)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:38:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:22: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:39:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:39:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:22: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:40:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : gp)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:40:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:58: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : 1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:41:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p ?: 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:43:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:29: error: expression is not assignable
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:12:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:12:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : cp)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:13:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:14:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : v)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:15:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : vp)' (aka 'const volatile int *'))
// CHECK-NEXT: {{.*}}.c:16:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : 0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:17:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? 1 : d)' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? s : s)' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:19:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : (void)1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:20:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:61: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : (void *)0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:21:39: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:62: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:22:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cv : p)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:23:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? v : cc)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:24:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:55: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? pa : pb)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:25:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:80: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : _Generic(1, int: (void *)0))' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:26:58: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:22: warning: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:27:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)(void *)0)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:27:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:19: error: incompatible operand types ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:29:19: error: incompatible operand types ('struct S' and 'struct T')
// CHECK-NEXT: {{.*}}.c:30:19: warning: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:31:19: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:32:19: warning: pointer/integer type mismatch in conditional expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:33:19: error: used type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:34:21: warning: C99 forbids conditional expressions with only one void side
// CHECK-NEXT: {{.*}}.c:34:16: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:35:19: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:36:19: warning: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:37:20: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:38:22: warning: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:38:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : l)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:38:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:22: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:39:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:39:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:22: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:40:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : gp)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:40:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:24: warning: C99 forbids conditional expressions with only one void side
// CHECK-NEXT: {{.*}}.c:41:58: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : 1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:41:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:20: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:43:23: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:43:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p ?: 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:43:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:29: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:45:13: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:12:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:12:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : cp)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:13:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:14:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : v)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:15:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cp : vp)' (aka 'const volatile int *'))
// CHECK-NEXT: {{.*}}.c:16:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : 0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:17:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? 1 : d)' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? s : s)' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:19:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:64: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : (void)1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:20:43: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:61: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : (void *)0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:21:39: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:62: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)0)' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:22:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? cv : p)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:23:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? v : cc)' (aka 'const void *'))
// CHECK-NEXT: {{.*}}.c:24:32: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:55: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? pa : pb)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:25:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:80: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : _Generic(1, int: (void *)0))' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:26:58: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:22: error: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:27:70: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : (void *)(void *)0)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:27:48: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:19: error: incompatible operand types ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:29:19: error: incompatible operand types ('struct S' and 'struct T')
// CHECK-NEXT: {{.*}}.c:30:19: error: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:31:19: error: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:32:19: error: pointer/integer type mismatch in conditional expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:33:19: error: used type 'struct S' where arithmetic or pointer type is required
// CHECK-NEXT: {{.*}}.c:34:21: error: C99 forbids conditional expressions with only one void side
// CHECK-NEXT: {{.*}}.c:34:16: error: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:35:19: error: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:36:19: error: pointer type mismatch ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:37:20: error: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:38:22: error: pointer type mismatch ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:38:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : l)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:38:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:22: error: pointer/integer type mismatch in conditional expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:39:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? p : 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:39:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:40:22: error: pointer type mismatch ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:40:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? fp : gp)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:40:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:24: error: C99 forbids conditional expressions with only one void side
// CHECK-NEXT: {{.*}}.c:41:58: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? (void)0 : 1)' (aka 'void'))
// CHECK-NEXT: {{.*}}.c:41:37: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:42:20: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:43:23: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:43:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p ?: 0)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:43:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:29: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:45:13: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{^}}END{{$}}
