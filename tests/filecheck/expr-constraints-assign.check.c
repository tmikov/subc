// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Assignments, compound assignments, `++` and `--`: the operand that must be a modifiable lvalue
// (a value, a cast, an array, a function, `void`, an incomplete type, a const-qualified object
// or member, a structure with a const-qualified member at any depth, with the notes at the
// declarations), the constraints of the right operand (see expr-conversions.check.c), the
// computation of a compound assignment, `++` and `--` on pointers to `void`, functions and
// incomplete types and on complex values, `x =- 1`.
// clang-format off
int i; const int ci; int a[2]; int f(void); struct S { int m; const int cm; } s;
const int *cp; struct S g(void); struct S2 { int m; } const cs2; extern struct I si;
struct N { int n; struct { const int d; } in; } n1, n2; const struct N cn; struct N *pn;
const int ca[3]; const int *const *cpp; int *p; float fl; void *v; void (*fp)(void);
struct I *ip; _Complex double cd; double d; enum E { X } e; char c; _Bool b;
int x1 = sizeof(1 = i);
int x2 = sizeof(ci = 1);
int x3 = sizeof(a = a);
int x4 = sizeof(f = f);
int x5 = sizeof((i, i) = 1);
int x6 = sizeof((int)i = 1);
int x7 = sizeof(s.cm = 1);
int x8 = sizeof(s = s);
int x9 = sizeof(*cp = 1);
int x10 = sizeof(g().m = 1);
int x11 = sizeof(cs2.m = 1);
int x12 = sizeof(cs2 = cs2);
int x13 = sizeof((i) = 1);
int x14 = sizeof(i + 1 = 1);
int x15 = sizeof(si = si);
int x16 = sizeof(n1 = n2);
int x17 = sizeof(n1.in = n2.in);
int x18 = sizeof(cn.in.d = 1);
int x19 = sizeof(**cpp = 1);
int x20 = sizeof(ca[0] = 1);
int x21 = sizeof(pn->in.d = 1);
int x22 = sizeof(ca = ca);
int x23 = sizeof(g() = s);
int c1 = sizeof(i += p);
int c2 = sizeof(p *= 2);
int c3 = sizeof(p -= p);
int c4 = sizeof(fl %= 2);
int c5 = sizeof(s += 1);
int c6 = sizeof(v += 1);
int c7 = sizeof(ci += 1);
int c8 = sizeof(p += 1.0);
int c9 = sizeof(i |= 1.0);
typedef __typeof__(i += d) T1; typedef struct Z T1;
typedef __typeof__(p += 1) T2; typedef struct Z T2;
int d1 = sizeof(++ci);
int d2 = sizeof(1++);
int d3 = sizeof(v++);
int d4 = sizeof(fp++);
int d5 = sizeof(s++);
int d6 = sizeof(a++);
int d7 = sizeof(ip++);
int d8 = sizeof(cd++);
int d9 = sizeof(i++++);
int d10 = sizeof(ci--);
typedef __typeof__(c++) U1; typedef struct Z U1;
typedef __typeof__(b++) U2; typedef struct Z U2;
typedef __typeof__(e--) U3; typedef struct Z U3;
int k1 = sizeof(i =- 1);
int k2 = sizeof(i =-1);
int k3 = sizeof(i =+ 1);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:15:19: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:16:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:17:19: error: array type 'int[2]' is not assignable
// CHECK-NEXT: {{.*}}.c:18:19: error: non-object type 'int (void)' is not assignable
// CHECK-NEXT: {{.*}}.c:19:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:20:17: error: assignment to cast is illegal, lvalue casts are not supported
// CHECK-NEXT: {{.*}}.c:21:22: error: cannot assign to non-static data member 'cm' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:73: note: non-static data member 'cm' declared const here
// CHECK-NEXT: {{.*}}.c:22:19: error: cannot assign to variable 's' with const-qualified data member 'cm'
// CHECK-NEXT: {{.*}}.c:10:73: note: data member 'cm' declared const here
// CHECK-NEXT: {{.*}}.c:23:21: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:24:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:25:24: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'
// CHECK-NEXT: {{.*}}.c:11:61: note: variable 'cs2' declared const here
// CHECK-NEXT: {{.*}}.c:26:22: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'
// CHECK-NEXT: {{.*}}.c:11:61: note: variable 'cs2' declared const here
// CHECK-NEXT: {{.*}}.c:27:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:28:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:29:21: error: incomplete type 'struct I' is not assignable
// CHECK-NEXT: {{.*}}.c:11:80: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:30:21: error: cannot assign to variable 'n1' with nested const-qualified data member 'd'
// CHECK-NEXT: {{.*}}.c:12:38: note: nested data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:31:24: error: cannot assign to non-static data member 'in' with const-qualified data member 'd'
// CHECK-NEXT: {{.*}}.c:12:38: note: data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:32:26: error: cannot assign to non-static data member 'd' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:12:38: note: non-static data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:12:72: note: variable 'cn' declared const here
// CHECK-NEXT: {{.*}}.c:33:24: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:34:24: error: cannot assign to variable 'ca' with const-qualified type 'const int[3]'
// CHECK-NEXT: {{.*}}.c:13:11: note: variable 'ca' declared const here
// CHECK-NEXT: {{.*}}.c:35:27: error: cannot assign to non-static data member 'd' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:12:38: note: non-static data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:36:21: error: cannot assign to variable 'ca' with const-qualified type 'const int[3]'
// CHECK-NEXT: {{.*}}.c:13:11: note: variable 'ca' declared const here
// CHECK-NEXT: {{.*}}.c:37:22: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:38:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with *
// CHECK-NEXT: {{.*}}.c:38:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:39:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:40:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'long'
// CHECK-NEXT: {{.*}}.c:40:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:41:20: error: invalid operands to binary expression ('float' and 'int')
// CHECK-NEXT: {{.*}}.c:42:19: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:43:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:44:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:45:19: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:46:19: error: invalid operands to binary expression ('int' and 'double')
// CHECK-NEXT: {{.*}}.c:47:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (i += d)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:47:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p += 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:48:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:17: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:50:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:52:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:18: error: cannot increment value of type 'struct S'
// CHECK-NEXT: {{.*}}.c:54:18: error: cannot increment value of type 'int[2]'
// CHECK-NEXT: {{.*}}.c:55:19: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:80: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:20: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:58:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:59:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:59:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:60:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (b++)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:60:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:61:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:62:19: warning: use of unary operator that may be intended as compound assignment (-=)
// CHECK-NEXT: {{.*}}.c:62:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:63:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:19: warning: use of unary operator that may be intended as compound assignment (+=)
// CHECK-NEXT: {{.*}}.c:64:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:15:19: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:16:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:17:19: error: array type 'int[2]' is not assignable
// CHECK-NEXT: {{.*}}.c:18:19: error: non-object type 'int (void)' is not assignable
// CHECK-NEXT: {{.*}}.c:19:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:20:17: error: assignment to cast is illegal, lvalue casts are not supported
// CHECK-NEXT: {{.*}}.c:21:22: error: cannot assign to non-static data member 'cm' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:73: note: non-static data member 'cm' declared const here
// CHECK-NEXT: {{.*}}.c:22:19: error: cannot assign to variable 's' with const-qualified data member 'cm'
// CHECK-NEXT: {{.*}}.c:10:73: note: data member 'cm' declared const here
// CHECK-NEXT: {{.*}}.c:23:21: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:24:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:25:24: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'
// CHECK-NEXT: {{.*}}.c:11:61: note: variable 'cs2' declared const here
// CHECK-NEXT: {{.*}}.c:26:22: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'
// CHECK-NEXT: {{.*}}.c:11:61: note: variable 'cs2' declared const here
// CHECK-NEXT: {{.*}}.c:27:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:28:24: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:29:21: error: incomplete type 'struct I' is not assignable
// CHECK-NEXT: {{.*}}.c:11:80: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:30:21: error: cannot assign to variable 'n1' with nested const-qualified data member 'd'
// CHECK-NEXT: {{.*}}.c:12:38: note: nested data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:31:24: error: cannot assign to non-static data member 'in' with const-qualified data member 'd'
// CHECK-NEXT: {{.*}}.c:12:38: note: data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:32:26: error: cannot assign to non-static data member 'd' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:12:38: note: non-static data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:12:72: note: variable 'cn' declared const here
// CHECK-NEXT: {{.*}}.c:33:24: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:34:24: error: cannot assign to variable 'ca' with const-qualified type 'const int[3]'
// CHECK-NEXT: {{.*}}.c:13:11: note: variable 'ca' declared const here
// CHECK-NEXT: {{.*}}.c:35:27: error: cannot assign to non-static data member 'd' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:12:38: note: non-static data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:36:21: error: cannot assign to variable 'ca' with const-qualified type 'const int[3]'
// CHECK-NEXT: {{.*}}.c:13:11: note: variable 'ca' declared const here
// CHECK-NEXT: {{.*}}.c:37:22: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:38:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with *
// CHECK-NEXT: {{.*}}.c:38:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:39:19: error: invalid operands to binary expression ('int *' and 'int')
// CHECK-NEXT: {{.*}}.c:40:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'long'
// CHECK-NEXT: {{.*}}.c:40:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:41:20: error: invalid operands to binary expression ('float' and 'int')
// CHECK-NEXT: {{.*}}.c:42:19: error: invalid operands to binary expression ('struct S' and 'int')
// CHECK-NEXT: {{.*}}.c:43:19: warning: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:44:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:45:19: error: invalid operands to binary expression ('int *' and 'double')
// CHECK-NEXT: {{.*}}.c:46:19: error: invalid operands to binary expression ('int' and 'double')
// CHECK-NEXT: {{.*}}.c:47:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (i += d)' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:47:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (p += 1)' (aka 'int *'))
// CHECK-NEXT: {{.*}}.c:48:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:17: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:50:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:51:18: warning: arithmetic on a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:52:19: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension
// CHECK-NEXT: {{.*}}.c:52:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:18: error: cannot increment value of type 'struct S'
// CHECK-NEXT: {{.*}}.c:54:18: error: cannot increment value of type 'int[2]'
// CHECK-NEXT: {{.*}}.c:55:19: error: arithmetic on a pointer to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:80: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:56:19: warning: ISO C does not support '++'/'--' on complex integer type '_Complex double'
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:20: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:58:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'
// CHECK-NEXT: {{.*}}.c:10:18: note: variable 'ci' declared const here
// CHECK-NEXT: {{.*}}.c:59:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (c++)' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:59:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:60:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (b++)' (aka '_Bool'))
// CHECK-NEXT: {{.*}}.c:60:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (e--)' (aka 'enum E'))
// CHECK-NEXT: {{.*}}.c:61:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:62:19: warning: use of unary operator that may be intended as compound assignment (-=)
// CHECK-NEXT: {{.*}}.c:62:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:63:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:19: warning: use of unary operator that may be intended as compound assignment (+=)
// CHECK-NEXT: {{.*}}.c:64:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}END{{$}}
