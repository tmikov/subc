// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The overload sets of the `overloadable` functions, resolved as Clang does in C: a call by the
// implicit conversions of its arguments, ranked (exact match, promotion, conversion, the
// conversions only C allows, incompatible pointers last), `call to 'f' is ambiguous` with the
// best candidates, `no matching function for call to 'f'` with why each candidate is not
// viable; the address of a member by the target type, or the error with each candidate's
// mismatch. The types of the calls shown by redeclaring typedefs of them, on the four targets.
// clang-format off
int f(int) __attribute__((overloadable));
double f(double) __attribute__((overloadable));
int f(int, int) __attribute__((overloadable));
typedef __typeof__(f(1)) T1; typedef struct Z T1;
typedef __typeof__(f(1.0)) T2; typedef struct Z T2;
typedef __typeof__(f(1.0f)) T3; typedef struct Z T3;
typedef __typeof__(f('a')) T4; typedef struct Z T4;
typedef __typeof__(f((short)1)) T5; typedef struct Z T5;
typedef __typeof__(f(1, 2.0)) T6; typedef struct Z T6;
int s1[sizeof(f(1))];
int s2[sizeof(f(1.0))];
int (*p)(int) = f;
double (*q)(double) = &f;
int (*r)(int, int) = f;
int s3 = sizeof(f(1L));
int s4 = sizeof(f(1u));
int s5 = sizeof(f());
int s6 = sizeof(f(1, 2, 3));
int s7 = sizeof(f((void *)0));
int *ip; int s8 = sizeof(f(ip));
long (*e1)(long) = f;
float (*e2)(int) = f;
int e3 = f;
void *e4 = f;
int g(int *) __attribute__((overloadable)); int g(void *) __attribute__((overloadable));
long *lp; int s9 = sizeof(g(lp)); int s10 = sizeof(g(0)); typedef __typeof__(g(lp)) T7;
int h(long) __attribute__((overloadable)); int h(char *) __attribute__((overloadable));
int s11 = sizeof(h(0));
int k(int, double) __attribute__((overloadable)); int k(double, int) __attribute__((overloadable));
int s12 = sizeof(k(1, 1));
int m(int x) __attribute__((overloadable)); int m(int *, ...) __attribute__((overloadable));
int s13 = sizeof(m());
int s14 = sizeof(m(1, 2));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:13:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.F))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:15:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f('a'))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:16:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (f((short)1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:17:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1, 2.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:25:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:26:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 0 were provided
// CHECK-NEXT: {{.*}}.c:27:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 3 were provided
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:28:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'int' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'double' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:29:26: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: no known conversion from 'int *' to 'int' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: no known conversion from 'int *' to 'double' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:30:8: error: initializing 'long (*)(long)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'int')
// CHECK-NEXT: {{.*}}.c:31:9: error: initializing 'float (*)(int)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has different return type ('float' expected but has 'int')
// CHECK-NEXT: {{.*}}.c:32:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:33:7: error: initializing 'void *' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:35:52: error: call to 'g' is ambiguous
// CHECK-NEXT: {{.*}}.c:34:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:34:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:37:18: error: call to 'h' is ambiguous
// CHECK-NEXT: {{.*}}.c:36:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:36:48: note: candidate function
// CHECK-NEXT: {{.*}}.c:39:18: error: call to 'k' is ambiguous
// CHECK-NEXT: {{.*}}.c:38:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:38:55: note: candidate function
// CHECK-NEXT: {{.*}}.c:41:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: requires at least 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but no arguments were provided
// CHECK-NEXT: {{.*}}.c:42:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: no known conversion from 'int' to 'int *' for 1st argument
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but 2 arguments were provided
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:13:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.F))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:15:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f('a'))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:16:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (f((short)1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:17:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1, 2.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:25:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:26:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 0 were provided
// CHECK-NEXT: {{.*}}.c:27:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 3 were provided
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:28:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'int' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'double' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:29:26: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: no known conversion from 'int *' to 'int' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: no known conversion from 'int *' to 'double' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:30:8: error: initializing 'long (*)(long)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'int')
// CHECK-NEXT: {{.*}}.c:31:9: error: initializing 'float (*)(int)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has different return type ('float' expected but has 'int')
// CHECK-NEXT: {{.*}}.c:32:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:33:7: error: initializing 'void *' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:35:52: error: call to 'g' is ambiguous
// CHECK-NEXT: {{.*}}.c:34:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:34:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:37:18: error: call to 'h' is ambiguous
// CHECK-NEXT: {{.*}}.c:36:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:36:48: note: candidate function
// CHECK-NEXT: {{.*}}.c:39:18: error: call to 'k' is ambiguous
// CHECK-NEXT: {{.*}}.c:38:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:38:55: note: candidate function
// CHECK-NEXT: {{.*}}.c:41:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: requires at least 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but no arguments were provided
// CHECK-NEXT: {{.*}}.c:42:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: no known conversion from 'int' to 'int *' for 1st argument
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but 2 arguments were provided
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:13:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:13:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.F))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:15:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f('a'))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:16:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (f((short)1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:17:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1, 2.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:25:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:26:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 0 were provided
// CHECK-NEXT: {{.*}}.c:27:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 3 were provided
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:28:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'int' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'double' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:29:26: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: no known conversion from 'int *' to 'int' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: no known conversion from 'int *' to 'double' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:30:8: error: initializing 'long (*)(long)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'int')
// CHECK-NEXT: {{.*}}.c:31:9: error: initializing 'float (*)(int)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has different return type ('float' expected but has 'int')
// CHECK-NEXT: {{.*}}.c:32:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:33:7: error: initializing 'void *' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:35:52: error: call to 'g' is ambiguous
// CHECK-NEXT: {{.*}}.c:34:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:34:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:37:18: error: call to 'h' is ambiguous
// CHECK-NEXT: {{.*}}.c:36:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:36:48: note: candidate function
// CHECK-NEXT: {{.*}}.c:39:18: error: call to 'k' is ambiguous
// CHECK-NEXT: {{.*}}.c:38:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:38:55: note: candidate function
// CHECK-NEXT: {{.*}}.c:41:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: requires at least 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but no arguments were provided
// CHECK-NEXT: {{.*}}.c:42:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: no known conversion from 'int' to 'int *' for 1st argument
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but 2 arguments were provided
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:13:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:13:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:14:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1.F))' (aka 'double'))
// CHECK-NEXT: {{.*}}.c:15:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (f('a'))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:16:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:54: error: typedef redefinition with different types ('struct Z' vs 'typeof (f((short)1))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:17:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:52: error: typedef redefinition with different types ('struct Z' vs 'typeof (f(1, 2.))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:18:31: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:25:17: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:26:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 0 were provided
// CHECK-NEXT: {{.*}}.c:27:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 3 were provided
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: requires 1 argument, but 3 were provided
// CHECK-NEXT: {{.*}}.c:28:17: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'int' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: cannot convert argument of incomplete type 'void *' to 'double' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:29:26: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function not viable: no known conversion from 'int *' to 'int' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function not viable: no known conversion from 'int *' to 'double' for 1st argument; dereference the argument with *
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function not viable: requires 2 arguments, but 1 was provided
// CHECK-NEXT: {{.*}}.c:30:8: error: initializing 'long (*)(long)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has type mismatch at 1st parameter (expected 'long' but has 'int')
// CHECK-NEXT: {{.*}}.c:31:9: error: initializing 'float (*)(int)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function has different number of parameters (expected 1 but has 2)
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'double')
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function has different return type ('float' expected but has 'int')
// CHECK-NEXT: {{.*}}.c:32:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:33:7: error: initializing 'void *' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:12:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:8: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:35:52: error: call to 'g' is ambiguous
// CHECK-NEXT: {{.*}}.c:34:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:34:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:37:18: error: call to 'h' is ambiguous
// CHECK-NEXT: {{.*}}.c:36:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:36:48: note: candidate function
// CHECK-NEXT: {{.*}}.c:39:18: error: call to 'k' is ambiguous
// CHECK-NEXT: {{.*}}.c:38:5: note: candidate function
// CHECK-NEXT: {{.*}}.c:38:55: note: candidate function
// CHECK-NEXT: {{.*}}.c:41:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: requires at least 1 argument, but 0 were provided
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but no arguments were provided
// CHECK-NEXT: {{.*}}.c:42:18: error: no matching function for call to 'm'
// CHECK-NEXT: {{.*}}.c:40:49: note: candidate function not viable: no known conversion from 'int' to 'int *' for 1st argument
// CHECK-NEXT: {{.*}}.c:40:5: note: candidate function not viable: requires single argument 'x', but 2 arguments were provided
// CHECK-NEXT: {{^}}END{{$}}
