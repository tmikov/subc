// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// The additive, multiplicative, shift, bitwise, relational and equality operators: their
// operands' constraints and the types of their results (shown by redeclaring typedefs of them),
// pointer arithmetic (`void *` and function pointers as GNU extensions, incomplete types,
// incompatible pointers subtracted), pointer comparisons (distinct types, integers, null
// pointer constants, function pointers), `~` and `++` on complex values, a string plus an
// integer.
// clang-format off
int a[4]; int *p, *q; const int *cp; void *v; long *l; char *c; unsigned *u; char ch;
void f(void); void (*fp)(void); void (*gp)(int); struct I *ip; int (*pa)[]; int i; float fl;
struct S { int m; } s; double d; _Complex double cd; _Bool b; enum E { X } e;
int x1 = sizeof(p + q);
int x2 = sizeof(1 - p);
int x3 = sizeof(p * 2);
int x4 = sizeof(p % 2);
int x5 = sizeof(p << 1);
int x6 = sizeof(~p);
int x7 = sizeof(-p);
int x8 = sizeof(p + 1.0);
int y1 = sizeof(p - l);
int y2 = sizeof(p - cp);
int y3 = sizeof(v - v);
int y4 = sizeof(v + 1);
int y5 = sizeof(c - v);
int y6 = sizeof(p - u);
int y7 = sizeof(1 + v);
int z1 = sizeof(fp + 1);
int z2 = sizeof(f + 1);
int z3 = sizeof(ip + 1);
int z4 = sizeof(ip - ip);
int z5 = sizeof(fp - fp);
int z6 = sizeof(pa + 1);
int z7 = sizeof(fp - (void (*)(void))gp);
int z8 = sizeof((char *)0 + i);
int w1 = sizeof(d % 2);
int w2 = sizeof(1 << d);
int w3 = sizeof(~d);
int w4 = sizeof(s * s);
int w5 = sizeof(~cd);
int w6 = sizeof(cd % 2);
int w7 = sizeof(!s);
int w8 = sizeof("abc" + 1);
int w9 = sizeof(c + 'a');
typedef __typeof__(p + 1) T1; typedef struct Z T1;
typedef __typeof__(1 + p) T2; typedef struct Z T2;
typedef __typeof__(p - p) T3; typedef struct Z T3;
typedef __typeof__(p - cp) T4; typedef struct Z T4;
typedef __typeof__(~cd) T5; typedef struct Z T5;
typedef __typeof__(-b) T6; typedef struct Z T6;
typedef __typeof__(-e) T7; typedef struct Z T7;
typedef __typeof__(p + (char)1) T8; typedef struct Z T8;
int c1 = sizeof(p == l);
int c2 = sizeof(p < l);
int c3 = sizeof(p == v);
int c4 = sizeof(p < v);
int c5 = sizeof(p == cp);
int c6 = sizeof(fp == v);
int c7 = sizeof(fp < gp);
int c8 = sizeof(fp == gp);
int c9 = sizeof(fp < fp);
int c10 = sizeof(v < fp);
int c11 = sizeof(ip < v);
int c12 = sizeof(p == fl);
int d1 = sizeof(p == 0);
int d2 = sizeof(p == 1);
int d3 = sizeof(p < 0);
int d4 = sizeof(p < i);
int d5 = sizeof(p == ch);
int d6 = sizeof(0 > p);
int d7 = sizeof(fp == (void *)0);
int d8 = sizeof(p == '\0');
int d9 = sizeof(p == (char)0);
int d10 = sizeof(fp < 0);
int d11 = sizeof(p == (1 - 1));
int e1 = sizeof(s == s);
int e2 = sizeof(s && 1);
int e3 = sizeof(d && p);
typedef __typeof__(p == p) U1; typedef struct Z U1;
typedef __typeof__(1 && p) U2; typedef struct Z U2;
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:19: error: invalid operands to binary expression ('int *' and 'int *')
// CHECK-NEXT: {{.*}}.c:14:19: error: invalid operands to binary expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:15:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:16:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:17:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:18:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:19:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:20:19: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:21:19: error: 'int *' and 'long *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:25:19: error: 'char *' and 'void *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:26:19: error: 'int *' and 'unsigned int *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:30:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:31:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:33:20: error: arithmetic on a pointer to an incomplete type 'int[]'
// CHECK-NEXT: {{.*}}.c:36:19: error: invalid operands to binary expression ('double' and 'int')
// CHECK-NEXT: {{.*}}.c:37:19: error: invalid operands to binary expression ('int' and 'double')
// CHECK-NEXT: {{.*}}.c:38:17: error: invalid argument type 'double' to unary expression
// CHECK-NEXT: {{.*}}.c:39:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:41:20: error: invalid operands to binary expression ('_Complex double' and 'int')
// CHECK-NEXT: {{.*}}.c:42:17: error: invalid argument type 'struct S' to unary expression
// CHECK-NEXT: {{.*}}.c:43:23: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:43:23: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:43:23: warning: sizeof on pointer operation will return size of 'char *' instead of 'char[4]'
// CHECK-NEXT: {{.*}}.c:44:19: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:44:19: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:45:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:45:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 + p)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:46:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - p)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:47:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - cp)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:48:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (~cd)' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-b)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:50:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-e)' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:51:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + (char)1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:52:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:19: warning: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:54:19: warning: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:56:19: warning: comparison of distinct pointer types ('int *' and 'void *')
// CHECK-NEXT: {{.*}}.c:59:20: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:59:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:60:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:61:20: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:62:20: warning: comparison of distinct pointer types ('void *' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:63:21: warning: comparison of distinct pointer types ('struct I *' and 'void *')
// CHECK-NEXT: {{.*}}.c:64:20: error: invalid operands to binary expression ('int *' and 'float')
// CHECK-NEXT: {{.*}}.c:66:19: warning: comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:68:19: warning: ordered comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:69:19: warning: comparison between pointer and integer ('int *' and 'char')
// CHECK-NEXT: {{.*}}.c:72:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:73:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:76:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:77:19: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:79:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p == p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:79:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 && p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:80:28: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:13:19: error: invalid operands to binary expression ('int *' and 'int *')
// CHECK-NEXT: {{.*}}.c:14:19: error: invalid operands to binary expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:15:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:16:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:17:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:18:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:19:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:20:19: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:21:19: error: 'int *' and 'long *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:23:19: warning: arithmetic on pointers to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:24:19: warning: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:25:19: error: 'char *' and 'void *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:26:19: error: 'int *' and 'unsigned int *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:27:19: warning: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:28:20: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:19: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:31:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:32:20: warning: arithmetic on pointers to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:33:20: error: arithmetic on a pointer to an incomplete type 'int[]'
// CHECK-NEXT: {{.*}}.c:34:20: warning: arithmetic on pointers to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:35:27: warning: arithmetic on a null pointer treated as a cast from integer to pointer is a GNU extension
// CHECK-NEXT: {{.*}}.c:36:19: error: invalid operands to binary expression ('double' and 'int')
// CHECK-NEXT: {{.*}}.c:37:19: error: invalid operands to binary expression ('int' and 'double')
// CHECK-NEXT: {{.*}}.c:38:17: error: invalid argument type 'double' to unary expression
// CHECK-NEXT: {{.*}}.c:39:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:40:17: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}.c:41:20: error: invalid operands to binary expression ('_Complex double' and 'int')
// CHECK-NEXT: {{.*}}.c:42:17: error: invalid argument type 'struct S' to unary expression
// CHECK-NEXT: {{.*}}.c:43:23: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:43:23: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:43:23: warning: sizeof on pointer operation will return size of 'char *' instead of 'char[4]'
// CHECK-NEXT: {{.*}}.c:44:19: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:44:19: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:45:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:45:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 + p)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:46:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - p)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:47:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - cp)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:48:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:20: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (~cd)' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-b)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:50:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-e)' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:51:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + (char)1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:52:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:19: warning: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:54:19: warning: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:56:19: warning: comparison of distinct pointer types ('int *' and 'void *')
// CHECK-NEXT: {{.*}}.c:58:20: warning: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:59:20: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:59:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:60:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:61:20: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:62:20: warning: comparison of distinct pointer types ('void *' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:63:21: warning: comparison of distinct pointer types ('struct I *' and 'void *')
// CHECK-NEXT: {{.*}}.c:64:20: error: invalid operands to binary expression ('int *' and 'float')
// CHECK-NEXT: {{.*}}.c:66:19: warning: comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:67:19: warning: ordered comparison between pointer and zero ('int *' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:68:19: warning: ordered comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:69:19: warning: comparison between pointer and integer ('int *' and 'char')
// CHECK-NEXT: {{.*}}.c:70:19: warning: ordered comparison between pointer and zero ('int' and 'int *') is an extension
// CHECK-NEXT: {{.*}}.c:72:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:73:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:74:21: warning: ordered comparison between pointer and zero ('void (*)(void)' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:76:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:77:19: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:79:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p == p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:79:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 && p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:80:28: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:13:19: error: invalid operands to binary expression ('int *' and 'int *')
// CHECK-NEXT: {{.*}}.c:14:19: error: invalid operands to binary expression ('int' and 'int *')
// CHECK-NEXT: {{.*}}.c:15:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:16:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:17:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:18:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:19:17: error: invalid argument type 'int *' to unary expression
// CHECK-NEXT: {{.*}}.c:20:19: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:21:19: error: 'int *' and 'long *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:23:19: error: arithmetic on pointers to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:24:19: error: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:25:19: error: 'char *' and 'void *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:26:19: error: 'int *' and 'unsigned int *' are not pointers to compatible types
// CHECK-NEXT: {{.*}}.c:27:19: error: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:28:20: error: arithmetic on a pointer to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:19: error: arithmetic on a pointer to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:31:20: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:57: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:32:20: error: arithmetic on pointers to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:33:20: error: arithmetic on a pointer to an incomplete type 'int[]'
// CHECK-NEXT: {{.*}}.c:34:20: error: arithmetic on pointers to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:35:27: error: arithmetic on a null pointer treated as a cast from integer to pointer is a GNU extension
// CHECK-NEXT: {{.*}}.c:36:19: error: invalid operands to binary expression ('double' and 'int')
// CHECK-NEXT: {{.*}}.c:37:19: error: invalid operands to binary expression ('int' and 'double')
// CHECK-NEXT: {{.*}}.c:38:17: error: invalid argument type 'double' to unary expression
// CHECK-NEXT: {{.*}}.c:39:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:40:17: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}.c:41:20: error: invalid operands to binary expression ('_Complex double' and 'int')
// CHECK-NEXT: {{.*}}.c:42:17: error: invalid argument type 'struct S' to unary expression
// CHECK-NEXT: {{.*}}.c:43:23: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:43:23: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:43:23: warning: sizeof on pointer operation will return size of 'char *' instead of 'char[4]'
// CHECK-NEXT: {{.*}}.c:44:19: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:44:19: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:45:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:45:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 + p)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:46:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - p)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:47:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p - cp)' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:48:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:20: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (~cd)' (aka '_Complex double'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-b)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:50:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (-e)' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:51:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (p + (char)1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:52:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:19: error: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:54:19: error: comparison of distinct pointer types ('int *' and 'long *')
// CHECK-NEXT: {{.*}}.c:56:19: error: comparison of distinct pointer types ('int *' and 'void *')
// CHECK-NEXT: {{.*}}.c:58:20: error: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *')
// CHECK-NEXT: {{.*}}.c:59:20: error: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:59:20: error: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:60:20: error: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)')
// CHECK-NEXT: {{.*}}.c:61:20: error: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:62:20: error: comparison of distinct pointer types ('void *' and 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:63:21: error: comparison of distinct pointer types ('struct I *' and 'void *')
// CHECK-NEXT: {{.*}}.c:64:20: error: invalid operands to binary expression ('int *' and 'float')
// CHECK-NEXT: {{.*}}.c:66:19: error: comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:67:19: error: ordered comparison between pointer and zero ('int *' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:68:19: error: ordered comparison between pointer and integer ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:69:19: error: comparison between pointer and integer ('int *' and 'char')
// CHECK-NEXT: {{.*}}.c:70:19: error: ordered comparison between pointer and zero ('int' and 'int *') is an extension
// CHECK-NEXT: {{.*}}.c:72:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:73:22: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0?
// CHECK-NEXT: {{.*}}.c:74:21: error: ordered comparison between pointer and zero ('void (*)(void)' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:76:19: error: invalid operands to binary expression ('struct S' and 'struct S')
// CHECK-NEXT: {{.*}}.c:77:19: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:79:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p == p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:79:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:80:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (1 && p)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:80:28: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
