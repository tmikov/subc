// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// The assignment conversion, one check with three texts and carets: an initializer (at the
// name), the right operand of `=` (at the `=`) and an argument (at the argument, with the note at
// the parameter): the errors (structures, floating values and pointers), the errors by default
// (an integer to and from a pointer, incompatible function pointers), the warnings
// `-pedantic-errors` makes errors (incompatible object pointers, qualifiers discarded, nested
// ones too, pointer sign, `void *` and function pointers), Clang's suggestions (`; dereference
// with *`, `; take the address with &`, `; remove &`), null pointer constants (`-Wnon-literal-
// null-conversion`; through `_Generic` and `__builtin_choose_expr`, not through two casts),
// arrays and string literals named before their decay, transparent union arguments.
// clang-format off
int g; char gc; const int cg; long gl; int a3[3]; void fn(void);
int *p1 = 0;
int *p2 = 1;
int *p3 = (1 - 1);
int *p4 = '\0';
int *p5 = 0L;
int *p6 = (void *)0;
int *p7 = (char)0;
int *p8 = 0.0;
long l2 = &g;
int *pp = &gc;
int *pc = &cg;
void *vp = &cg;
int *pf = 0 * 5;
int *pk = (long)0;
int *pl = &gl;
double dd = &g;
void (*fp)(void) = 0;
void (*fq)(void) = (void *)0;
void (*fr)(void) = &g;
int *ps = 1 == 2;
int *pt = 1 > 2 ? 0 : 0;
int *pu = (0, 0);
int *pv = _Generic(1, int: (void *)0);
int *pw = __builtin_choose_expr(1, (void *)0, 1);
void (*fs)(void) = (void *)(void *)0;
int *ip = "x";
unsigned char *up = "x";
long *la = a3;
struct S { int m; } s = 1;
int i; int *p; const int *cp; long *lp; void *v; float fl; char c; _Bool b; void (*gp)(int);
unsigned *u; char *cs; signed char *scs; unsigned char *ucs; int **ipp; const int **cipp;
int *const *ipcp; int (*pa)[3]; int (*pb)[4]; int (*pu3)[]; const int (*cpa)[3]; void **vpp;
int y1 = sizeof(i = p);
int y2 = sizeof(p = i);
int y3 = sizeof(p = lp);
int y4 = sizeof(p = cp);
int y5 = sizeof(v = cp);
int y6 = sizeof(s = 1);
int y7 = sizeof(i = s);
int y8 = sizeof(b = p);
int y9 = sizeof(fp = gp);
int y10 = sizeof(fp = v);
int y11 = sizeof(v = fp);
int y12 = sizeof(p = u);
int y13 = sizeof(cs = ucs);
int y14 = sizeof(cs = scs);
int y15 = sizeof(fp = 1);
int y16 = sizeof(p = 1.0);
int y17 = sizeof(fl = p);
int y18 = sizeof(i = *p);
int y19 = sizeof(p = *ipp);
int y20 = sizeof(i = &i);
int y21 = sizeof(cipp = ipp);
int y22 = sizeof(ipcp = ipp);
int y23 = sizeof(pa = pb);
int y24 = sizeof(pa = pu3);
int y25 = sizeof(cpa = pa);
int y26 = sizeof(pa = cpa);
int y27 = sizeof(vpp = ipp);
int y28 = sizeof(ipp = cipp);
int y29 = sizeof(lp = a3);
int f1(int x); int fp1(int *p); int fcp(const int *p); int fd(double d);
int ffn(int (*g)(void));
int a1 = sizeof(f1(p));
int a2 = sizeof(fp1(i));
int a3x = sizeof(fp1(0));
int a4 = sizeof(fp1(1));
int a5 = sizeof(fp1(lp));
int a6 = sizeof(fp1(cp));
int a7 = sizeof(fcp(p));
int a8 = sizeof(f1(s));
int a9 = sizeof(fd(p));
int a10 = sizeof(ffn(f1));
int a11 = sizeof(fp1(a3));
int a12 = sizeof(fp1((1 - 1)));
typedef union { long n; int *ptr; } U __attribute__((transparent_union));
typedef union { int *ptr; long n; } V __attribute__((transparent_union));
int tu(U); int tv(V); double d;
int t1 = sizeof(tu(0));
int t2 = sizeof(tu(v));
int t3 = sizeof(tu(p));
int t4 = sizeof(tu(1.5));
int t5 = sizeof(tu(s));
int t6 = sizeof(tv(0));
int t7 = sizeof(tv(lp));
int t8 = sizeof(tu(d));
U u1 = p;
U u2;
int t9 = sizeof(u2 = p);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:15:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:16:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:17:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:21:6: error: initializing 'int *' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:22:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:23:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char *'
// CHECK-NEXT: {{.*}}.c:24:6: warning: initializing 'int *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:25:7: warning: initializing 'void *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:26:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:27:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:28:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'long *'
// CHECK-NEXT: {{.*}}.c:29:8: error: initializing 'double' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:32:8: warning: incompatible pointer types initializing 'void (*)(void)' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:33:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:34:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:35:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:35:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:39:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:40:16: warning: initializing 'unsigned char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:41:7: warning: incompatible pointer types initializing 'long *' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:42:21: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:46:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with *
// CHECK-NEXT: {{.*}}.c:46:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:47:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with &
// CHECK-NEXT: {{.*}}.c:47:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:48:19: warning: incompatible pointer types assigning to 'int *' from 'long *'
// CHECK-NEXT: {{.*}}.c:48:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:49:19: warning: assigning to 'int *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:50:19: warning: assigning to 'void *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:50:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:19: error: assigning to 'struct S' from incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:52:19: error: assigning to 'int' from incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:53:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:54:20: error: incompatible function pointer types assigning to 'void (*)(void)' from 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:20: warning: assigning to 'int *' from 'unsigned int *' converts between pointers to integer types with different sign
// CHECK-NEXT: {{.*}}.c:57:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:58:21: warning: assigning to 'char *' from 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:58:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:59:21: warning: assigning to 'char *' from 'signed char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:59:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:60:21: error: incompatible integer to pointer conversion assigning to 'void (*)(void)' from 'int'
// CHECK-NEXT: {{.*}}.c:60:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:61:20: error: assigning to 'int *' from incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:62:21: error: assigning to 'float' from incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:63:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:65:20: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; remove &
// CHECK-NEXT: {{.*}}.c:65:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:66:23: warning: assigning to 'const int **' from 'int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:66:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:67:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:68:21: warning: incompatible pointer types assigning to 'int (*)[3]' from 'int (*)[4]'
// CHECK-NEXT: {{.*}}.c:68:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:69:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:70:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:71:21: warning: assigning to 'int (*)[3]' from 'const int (*)[3]' discards qualifiers
// CHECK-NEXT: {{.*}}.c:71:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:72:22: warning: incompatible pointer types assigning to 'void **' from 'int **'
// CHECK-NEXT: {{.*}}.c:72:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:73:22: warning: assigning to 'int **' from 'const int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:73:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:74:21: warning: incompatible pointer types assigning to 'long *' from 'int[3]'
// CHECK-NEXT: {{.*}}.c:74:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:77:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:78:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with &
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:80:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:81:21: warning: incompatible pointer types passing 'long *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:82:21: warning: passing 'const int *' to parameter of type 'int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:84:20: error: passing 'struct S' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:85:20: error: passing 'int *' to parameter of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:75:70: note: passing argument to parameter 'd' here
// CHECK-NEXT: {{.*}}.c:86:22: error: incompatible function pointer types passing 'int (int)' to parameter of type 'int (*)(void)'
// CHECK-NEXT: {{.*}}.c:76:15: note: passing argument to parameter 'g' here
// CHECK-NEXT: {{.*}}.c:96:20: error: passing 'struct S' to parameter of incompatible type 'U'
// CHECK-NEXT: {{.*}}.c:91:9: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:98:20: error: passing 'long *' to parameter of incompatible type 'V'
// CHECK-NEXT: {{.*}}.c:91:20: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:100:3: error: initializing 'U' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:102:20: error: assigning to 'U' from incompatible type 'int *'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:15:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:16:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:17:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:21:6: error: initializing 'int *' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:22:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:23:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char *'
// CHECK-NEXT: {{.*}}.c:24:6: warning: initializing 'int *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:25:7: warning: initializing 'void *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:26:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:27:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:28:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'long *'
// CHECK-NEXT: {{.*}}.c:29:8: error: initializing 'double' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:32:8: warning: incompatible pointer types initializing 'void (*)(void)' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:33:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:34:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:35:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:35:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:38:8: warning: initializing 'void (*)(void)' with an expression of type 'void *' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:39:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:40:16: warning: initializing 'unsigned char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:41:7: warning: incompatible pointer types initializing 'long *' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:42:21: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:46:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with *
// CHECK-NEXT: {{.*}}.c:46:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:47:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with &
// CHECK-NEXT: {{.*}}.c:47:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:48:19: warning: incompatible pointer types assigning to 'int *' from 'long *'
// CHECK-NEXT: {{.*}}.c:48:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:49:19: warning: assigning to 'int *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:50:19: warning: assigning to 'void *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:50:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:19: error: assigning to 'struct S' from incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:52:19: error: assigning to 'int' from incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:53:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:54:20: error: incompatible function pointer types assigning to 'void (*)(void)' from 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:21: warning: assigning to 'void (*)(void)' from 'void *' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:55:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:20: warning: assigning to 'void *' from 'void (*)(void)' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:56:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:20: warning: assigning to 'int *' from 'unsigned int *' converts between pointers to integer types with different sign
// CHECK-NEXT: {{.*}}.c:57:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:58:21: warning: assigning to 'char *' from 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:58:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:59:21: warning: assigning to 'char *' from 'signed char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:59:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:60:21: error: incompatible integer to pointer conversion assigning to 'void (*)(void)' from 'int'
// CHECK-NEXT: {{.*}}.c:60:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:61:20: error: assigning to 'int *' from incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:62:21: error: assigning to 'float' from incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:63:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:65:20: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; remove &
// CHECK-NEXT: {{.*}}.c:65:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:66:23: warning: assigning to 'const int **' from 'int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:66:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:67:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:68:21: warning: incompatible pointer types assigning to 'int (*)[3]' from 'int (*)[4]'
// CHECK-NEXT: {{.*}}.c:68:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:69:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:70:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:71:21: warning: assigning to 'int (*)[3]' from 'const int (*)[3]' discards qualifiers
// CHECK-NEXT: {{.*}}.c:71:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:72:22: warning: incompatible pointer types assigning to 'void **' from 'int **'
// CHECK-NEXT: {{.*}}.c:72:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:73:22: warning: assigning to 'int **' from 'const int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:73:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:74:21: warning: incompatible pointer types assigning to 'long *' from 'int[3]'
// CHECK-NEXT: {{.*}}.c:74:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:77:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:78:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with &
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:80:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:81:21: warning: incompatible pointer types passing 'long *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:82:21: warning: passing 'const int *' to parameter of type 'int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:84:20: error: passing 'struct S' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:85:20: error: passing 'int *' to parameter of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:75:70: note: passing argument to parameter 'd' here
// CHECK-NEXT: {{.*}}.c:86:22: error: incompatible function pointer types passing 'int (int)' to parameter of type 'int (*)(void)'
// CHECK-NEXT: {{.*}}.c:76:15: note: passing argument to parameter 'g' here
// CHECK-NEXT: {{.*}}.c:96:20: error: passing 'struct S' to parameter of incompatible type 'U'
// CHECK-NEXT: {{.*}}.c:91:9: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:98:20: error: passing 'long *' to parameter of incompatible type 'V'
// CHECK-NEXT: {{.*}}.c:91:20: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:100:3: error: initializing 'U' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:102:20: error: assigning to 'U' from incompatible type 'int *'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:15:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:16:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:17:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:21:6: error: initializing 'int *' with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:22:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:23:6: error: incompatible pointer types initializing 'int *' with an expression of type 'char *'
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing 'int *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:25:7: error: initializing 'void *' with an expression of type 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:26:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:27:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:28:6: error: incompatible pointer types initializing 'int *' with an expression of type 'long *'
// CHECK-NEXT: {{.*}}.c:29:8: error: initializing 'double' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:32:8: error: incompatible pointer types initializing 'void (*)(void)' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:33:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:34:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:35:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:35:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:38:8: error: initializing 'void (*)(void)' with an expression of type 'void *' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:39:6: error: incompatible pointer types initializing 'int *' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:40:16: error: initializing 'unsigned char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:41:7: error: incompatible pointer types initializing 'long *' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:42:21: error: initializing 'struct S' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:46:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with *
// CHECK-NEXT: {{.*}}.c:46:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:47:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with &
// CHECK-NEXT: {{.*}}.c:47:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:48:19: error: incompatible pointer types assigning to 'int *' from 'long *'
// CHECK-NEXT: {{.*}}.c:48:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:49:19: error: assigning to 'int *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:49:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:50:19: error: assigning to 'void *' from 'const int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:50:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:19: error: assigning to 'struct S' from incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:52:19: error: assigning to 'int' from incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:53:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:54:20: error: incompatible function pointer types assigning to 'void (*)(void)' from 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:21: error: assigning to 'void (*)(void)' from 'void *' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:55:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:20: error: assigning to 'void *' from 'void (*)(void)' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:56:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:20: error: assigning to 'int *' from 'unsigned int *' converts between pointers to integer types with different sign
// CHECK-NEXT: {{.*}}.c:57:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:58:21: error: assigning to 'char *' from 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:58:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:59:21: error: assigning to 'char *' from 'signed char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not
// CHECK-NEXT: {{.*}}.c:59:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:60:21: error: incompatible integer to pointer conversion assigning to 'void (*)(void)' from 'int'
// CHECK-NEXT: {{.*}}.c:60:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:61:20: error: assigning to 'int *' from incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:62:21: error: assigning to 'float' from incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:63:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:65:20: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; remove &
// CHECK-NEXT: {{.*}}.c:65:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:66:23: error: assigning to 'const int **' from 'int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:66:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:67:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:68:21: error: incompatible pointer types assigning to 'int (*)[3]' from 'int (*)[4]'
// CHECK-NEXT: {{.*}}.c:68:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:69:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:70:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:71:21: error: assigning to 'int (*)[3]' from 'const int (*)[3]' discards qualifiers
// CHECK-NEXT: {{.*}}.c:71:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:72:22: error: incompatible pointer types assigning to 'void **' from 'int **'
// CHECK-NEXT: {{.*}}.c:72:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:73:22: error: assigning to 'int **' from 'const int **' discards qualifiers in nested pointer types
// CHECK-NEXT: {{.*}}.c:73:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:74:21: error: incompatible pointer types assigning to 'long *' from 'int[3]'
// CHECK-NEXT: {{.*}}.c:74:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:77:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:78:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with &
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:80:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:81:21: error: incompatible pointer types passing 'long *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:82:21: error: passing 'const int *' to parameter of type 'int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:75:29: note: passing argument to parameter 'p' here
// CHECK-NEXT: {{.*}}.c:84:20: error: passing 'struct S' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:75:12: note: passing argument to parameter 'x' here
// CHECK-NEXT: {{.*}}.c:85:20: error: passing 'int *' to parameter of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:75:70: note: passing argument to parameter 'd' here
// CHECK-NEXT: {{.*}}.c:86:22: error: incompatible function pointer types passing 'int (int)' to parameter of type 'int (*)(void)'
// CHECK-NEXT: {{.*}}.c:76:15: note: passing argument to parameter 'g' here
// CHECK-NEXT: {{.*}}.c:96:20: error: passing 'struct S' to parameter of incompatible type 'U'
// CHECK-NEXT: {{.*}}.c:91:9: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:98:20: error: passing 'long *' to parameter of incompatible type 'V'
// CHECK-NEXT: {{.*}}.c:91:20: note: passing argument to parameter here
// CHECK-NEXT: {{.*}}.c:100:3: error: initializing 'U' with an expression of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:102:20: error: assigning to 'U' from incompatible type 'int *'
// CHECK-NEXT: {{^}}END{{$}}
