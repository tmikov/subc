// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Assignments, `++` and `--`: their types (shown by redeclaring typedefs of them), and their
// operands that are not lvalues (`expression is not assignable`, a cast `assignment to cast is
// illegal`), arrays and functions; operands of `++` and `--` that are neither arithmetic nor
// pointers.
// clang-format off
int i; char c; _Bool b; enum E { X } e; int *p; double d; struct S { int m; } s; int a[2];
int f(void); struct S g(void);
typedef __typeof__(i = 1) T1; typedef struct Z T1;
typedef __typeof__(c = 1.5) T2; typedef struct Z T2;
typedef __typeof__(c += 1) T3; typedef struct Z T3;
typedef __typeof__(p += 1) T4; typedef struct Z T4;
typedef __typeof__(d /= 2) T5; typedef struct Z T5;
typedef __typeof__(c <<= 1L) T6; typedef struct Z T6;
typedef __typeof__(s = s) T7; typedef struct Z T7;
typedef __typeof__(c++) T8; typedef struct Z T8;
typedef __typeof__(--b) T9; typedef struct Z T9;
typedef __typeof__(e--) T10; typedef struct Z T10;
typedef __typeof__(p++) T11; typedef struct Z T11;
typedef __typeof__(i = c = d) T12; typedef struct Z T12;
typedef __typeof__(1 = i) U1;
typedef __typeof__(a = a) U2;
typedef __typeof__(f = f) U3;
typedef __typeof__((i, i) = 1) U4;
typedef __typeof__((int)i = 1) U5;
typedef __typeof__(g().m = 1) U6;
typedef __typeof__((i) = 1) U7; typedef struct Z U7;
typedef __typeof__(i + 1 = 1) U8;
typedef __typeof__(1++) U9;
typedef __typeof__(s++) U10;
typedef __typeof__(a++) U11;
typedef __typeof__(i++++) U12;
typedef __typeof__(++i++) U13;
typedef __typeof__(i ? i : i = 1) U14;
typedef __typeof__(i ? i = 1 : i) U15; typedef struct Z U15;
typedef __typeof__(s += 1) U16;
typedef __typeof__(p *= 2) U17;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (c = 1.5)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:11:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (c += 1)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:12:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p += 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:13:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (d /= 2)' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (c <<= 1L)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:15:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (s = s)' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:16:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (--b)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:18:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:19:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (p++)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:20:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = c = d)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:21:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:22: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:23:22: error: array type 'int[2]' is not assignable
// CHECK-NEXT: {{.*}}.c:24:22: error: non-object type 'int (void)' is not assignable
// CHECK-NEXT: {{.*}}.c:25:27: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:26:20: error: assignment to cast is illegal, lvalue casts are not supported
// CHECK-NEXT: {{.*}}.c:27:26: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:28:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((i) = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:28:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:26: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:30:21: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:31:21: error: cannot increment value of type 'struct S'
// CHECK-NEXT: {{.*}}.c:32:21: error: cannot increment value of type 'int[2]'
// CHECK-NEXT: {{.*}}.c:33:23: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:34:20: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:35:30: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:36:57: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? i = 1 : i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:36:35: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:22: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:38:22: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (c = 1.5)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:11:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (c += 1)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:12:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p += 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:13:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (d /= 2)' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (c <<= 1L)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:15:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (s = s)' (aka 'struct S'))
// CHECK-NEXT: {{.*}}.c:16:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (--b)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:18:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:19:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (p++)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:20:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:53: error: typedef redefinition with different types ('struct Z' vs 'typeof (i = c = d)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:21:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:22: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:23:22: error: array type 'int[2]' is not assignable
// CHECK-NEXT: {{.*}}.c:24:22: error: non-object type 'int (void)' is not assignable
// CHECK-NEXT: {{.*}}.c:25:27: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:26:20: error: assignment to cast is illegal, lvalue casts are not supported
// CHECK-NEXT: {{.*}}.c:27:26: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:28:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ((i) = 1)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:28:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:26: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:30:21: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:31:21: error: cannot increment value of type 'struct S'
// CHECK-NEXT: {{.*}}.c:32:21: error: cannot increment value of type 'int[2]'
// CHECK-NEXT: {{.*}}.c:33:23: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:34:20: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:35:30: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:36:57: error: typedef redefinition with different types ('struct Z' vs 'typeof (i ? i = 1 : i)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:36:35: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:22: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:38:22: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{^}}END{{$}}
