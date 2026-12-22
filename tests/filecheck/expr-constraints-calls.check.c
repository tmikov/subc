// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Calls: the called expression, the number of arguments against the prototype (`'f' declared
// here`, but for a builtin or a call through a pointer), each argument converted to its
// parameter (the note at the parameter, named or not, or at the function of a typedef's type),
// an argument of an incomplete type, calls to functions without a prototype, the arguments of
// the builtins (counts, the value and order arguments of the atomic ones).
// clang-format off
int f0(void); int f1(int x); int f1u(int); int f2(int, int); int fv(int, ...); int fk();
int i; int *ip; int (*fp)(int); void fvoid(void); long *lp; double d; int (*pk)();
typedef int F(int z); F g; struct I; int fi(struct I); extern struct I si; int **pp;
int fc(const int x);
int c1 = sizeof(f0(1));
int c2 = sizeof(f1());
int c3 = sizeof(f1u());
int c4 = sizeof(f2(1));
int c5 = sizeof(f2(1, 2, 3));
int c6 = sizeof(fv());
int c7 = sizeof(fk(1, 2));
int c8 = sizeof(i());
int c9 = sizeof(ip(1));
int c10 = sizeof(fp(1));
int c11 = sizeof((**fp)(1));
int c12 = sizeof(fp());
int c13 = sizeof(fp(1, 2));
int c14 = sizeof(f0(fvoid()));
int c15 = sizeof(fv(1, fvoid()));
int c16 = sizeof(f1(1, 2, 3));
int c17 = sizeof(fk());
int c18 = sizeof(pk(1));
int c19 = sizeof((*fk)(1));
int c20 = sizeof(fi(si));
int c21 = sizeof(fk(fvoid()));
int a1 = sizeof(f1u(ip));
int a2 = sizeof(f1(ip));
int a3 = sizeof(fp(ip));
int a4 = sizeof(g(ip));
int a5 = sizeof(g());
int a6 = sizeof(fc(ip));
int a7 = sizeof(f2(1, (void)0));
int b1 = sizeof(__builtin_inf(1));
int b2 = sizeof(__builtin_expect(1));
int b3 = sizeof(__builtin_strlen(1));
int b4 = sizeof(__builtin_abs());
int b5 = sizeof(__builtin_expect(ip, 1));
int b6 = sizeof(__sync_fetch_and_add(pp, 1));
int b7 = sizeof(__sync_fetch_and_add(ip, ip));
int b8 = sizeof(__sync_val_compare_and_swap(ip, 1, ip));
int b9 = sizeof(__atomic_fetch_add(ip, ip, 0));
int b10 = sizeof(__atomic_load_n(ip, ip));
int b11 = sizeof(__atomic_exchange(ip, lp, ip, 0));
int b12 = sizeof(__atomic_fetch_add(pp, 1.5, 0));
int b13 = sizeof(__atomic_load(ip, 1, 0));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:20: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:9:5: note: 'f0' declared here
// CHECK-NEXT: {{.*}}.c:14:20: error: too few arguments to function call, single argument 'x' was not specified
// CHECK-NEXT: {{.*}}.c:9:19: note: 'f1' declared here
// CHECK-NEXT: {{.*}}.c:15:21: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:9:34: note: 'f1u' declared here
// CHECK-NEXT: {{.*}}.c:16:21: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:9:48: note: 'f2' declared here
// CHECK-NEXT: {{.*}}.c:17:26: error: too many arguments to function call, expected 2, have 3
// CHECK-NEXT: {{.*}}.c:9:48: note: 'f2' declared here
// CHECK-NEXT: {{.*}}.c:18:20: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:9:66: note: 'fv' declared here
// CHECK-NEXT: {{.*}}.c:19:19: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:20:18: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:21:19: error: called object type 'int *' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:24:21: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:25:24: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:26:21: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:9:5: note: 'f0' declared here
// CHECK-NEXT: {{.*}}.c:27:24: error: argument type 'void' is incomplete
// CHECK-NEXT: {{.*}}.c:28:24: error: too many arguments to function call, expected single argument 'x', have 3 arguments
// CHECK-NEXT: {{.*}}.c:9:19: note: 'f1' declared here
// CHECK-NEXT: {{.*}}.c:30:20: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:31:23: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:32:21: error: argument type 'struct I' is incomplete
// CHECK-NEXT: {{.*}}.c:11:35: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:33:20: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:33:21: error: argument type 'void' is incomplete
// CHECK-NEXT: {{.*}}.c:34:21: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:9:41: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:35:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:9:26: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:36:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:37:19: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:11:25: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:38:19: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:11:25: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:39:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:12:18: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:40:23: error: passing 'void' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:9:59: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:41:31: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:42:35: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:43:34: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:44:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:45:34: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'long'
// CHECK-NEXT: {{.*}}.c:46:42: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:47:42: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:48:52: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:49:40: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:50:38: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:50:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:40: warning: incompatible pointer types passing 'long *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:51:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:52:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:36: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:53:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:9:86: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:10:80: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:13:20: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:9:5: note: 'f0' declared here
// CHECK-NEXT: {{.*}}.c:14:20: error: too few arguments to function call, single argument 'x' was not specified
// CHECK-NEXT: {{.*}}.c:9:19: note: 'f1' declared here
// CHECK-NEXT: {{.*}}.c:15:21: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:9:34: note: 'f1u' declared here
// CHECK-NEXT: {{.*}}.c:16:21: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:9:48: note: 'f2' declared here
// CHECK-NEXT: {{.*}}.c:17:26: error: too many arguments to function call, expected 2, have 3
// CHECK-NEXT: {{.*}}.c:9:48: note: 'f2' declared here
// CHECK-NEXT: {{.*}}.c:18:20: error: too few arguments to function call, expected at least 1, have 0
// CHECK-NEXT: {{.*}}.c:9:66: note: 'fv' declared here
// CHECK-NEXT: {{.*}}.c:19:19: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:20:18: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:21:19: error: called object type 'int *' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:24:21: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:25:24: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:26:21: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:9:5: note: 'f0' declared here
// CHECK-NEXT: {{.*}}.c:27:24: error: argument type 'void' is incomplete
// CHECK-NEXT: {{.*}}.c:28:24: error: too many arguments to function call, expected single argument 'x', have 3 arguments
// CHECK-NEXT: {{.*}}.c:9:19: note: 'f1' declared here
// CHECK-NEXT: {{.*}}.c:30:20: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:31:23: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:32:21: error: argument type 'struct I' is incomplete
// CHECK-NEXT: {{.*}}.c:11:35: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:33:20: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:33:21: error: argument type 'void' is incomplete
// CHECK-NEXT: {{.*}}.c:34:21: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:9:41: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:35:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:9:26: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:36:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:37:19: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:11:25: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:38:19: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:11:25: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:39:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:12:18: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:40:23: error: passing 'void' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:9:59: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:41:31: error: too many arguments to function call, expected 0, have 1
// CHECK-NEXT: {{.*}}.c:42:35: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:43:34: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'const char *'
// CHECK-NEXT: {{.*}}.c:44:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:45:34: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'long'
// CHECK-NEXT: {{.*}}.c:46:42: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:47:42: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:48:52: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:49:40: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:50:38: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:50:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:40: warning: incompatible pointer types passing 'long *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:51:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:17: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:52:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:36: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:53:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:17: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{^}}END{{$}}
