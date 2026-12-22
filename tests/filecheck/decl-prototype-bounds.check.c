// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Parameters named in the array bounds of later parameters (prototype scope), as Clang 18 takes
// them: the parameter adjusted to a pointer, a bound of a pointer's array kept as a variable
// length array spelled with its expression (shown by initializing an `int` with each function),
// glibc's `regex.h` declaration of `regexec`, the constraints on the bound (a later parameter,
// a non-integer type, an invalid call, `&`), the bound's warnings (a comma operand, side effects
// in `sizeof`, none for division by zero), the constant contexts a parameter cannot enter, and
// the composite types of redeclarations (Clang keeps the earlier `[n]` or `[*]` of two).
// clang-format off
void f1(int n, int a[n]);
void f2(int a[n], int n);
void f3(int n, int a[n][n]);
void f4(int n, int (*p)[n]);
void f5(int n, int a[static n]);
void f6(int n, char (*buf)[sizeof(n)]);
int (*fp)(int n, int a[n]);
typedef void T(int n, int a[n]);
void f7(int n, int a[n + 1], int b[*]);
void f8(double d, int a[d]);
void f9(int n, int a[n = 3]);
void f10(int n, int a[sizeof(int[n])]);
void f11(int n, int (*p)[n]) { }
void f12(int n, int a[__typeof__(n)]);
int z1 = f1; int z3 = f3; int z4 = f4; int z5 = f5; int z6 = f6; int zp = fp;
typedef struct Z T; int z7 = f7; int z9 = f9; int z10 = f10; int z11 = f11;
typedef struct re_pattern_buffer regex_t; typedef long regoff_t; typedef unsigned long size_t;
typedef struct { regoff_t rm_so; regoff_t rm_eo; } regmatch_t;
extern int regexec(const regex_t *__restrict __preg, const char *__restrict __String,
                   size_t __nmatch, regmatch_t __pmatch[__restrict __nmatch], int __eflags);
int zr = regexec;
void a1(int *p, int a[p]);
struct S { int x; } s;
void a2(struct S q, int a[q]);
void a3(int n, int a[n()]);
void a4(int n, int a[&n]);
void a5(int n, int a[(n, 1)]);
void a6(int n, int a[n++]);
void a7(int n, int (*q)[sizeof(n = 1)]);
void a8(int n, int a[n / 0], int b[n << 99], int c[n % 0]);
void b1(int n, enum { A = n } e);
void b2(int n, struct T2 { int a[n]; } *p);
void b3(int n, struct U { int b : n; } *p);
void b4(int n, _Alignas(n) int a);
void b5(int n, int a[_Generic(n, double: n, default: 1.0)]);
void p1(int n, void (*g)(int (*)[n]));
void p2(int n, int (*p)[n][n + 1], int (*q)[-n], int (*r)[(n)], int (*s)[n ? 1 : 2]);
void p3(int n, int (*p)[n][2][n], const int (*q)[n], int (*const r)[n], int s[const n]);
void p4(long n, float f, char *c, int (*p)[(int)f], int (*q)["abc"[1] + c[0]], int (*r)[n + 1UL]);
void p5(int n, int m, int (*p)[n * m + 1], int (*q)[(int)1.5 + n]);
void p6(int n, int (*p)[n], char (*q)[sizeof(*p)], int (*r)[sizeof(int[n])]);
void p7(int n, int (*p)[*], int (*q)[sizeof(n)]);
typedef int I;
void p8(int n, I (*p)[sizeof(I) * n]);
int y1 = p1; int y2 = p2; int y3 = p3; int y4 = p4; int y5 = p5; int y6 = p6; int y7 = p7;
int y8 = p8;
int (*fp2)(int n, int (*a)[n][n]); typedef struct Z FP2; typedef __typeof__(fp2) FP2;
struct V { void (*fp)(int n, int (*a)[n]); } v; int y9 = v.fp;
int y10 = sizeof(void (*)(int n, int (*)[n]));
void c1(int n, int (*p)[n]); void c1(int n, int (*p)[n + 1]);
void c2(int n, int (*p)[n]); void c2(int n, int (*p)[3]);
void c3(int n, int (*p)[*]); void c3(int n, int (*p)[n]);
void c4(int n, int (*p)[n]); void c4(int n, int (*p)[*]);
void c5(int n, int (*q)[*], int (*p)[n]); void c5(int n, int (*q)[n], int (*p)[*]);
void c6(int n, int (*p)[n][*]); void c6(int n, int (*p)[*][n]);
void c7(int n, int (*p)[n][3]); void c7(int n, int (*p)[*][n]);
void c8(int n, int (*p)[n][4]); void c8(int n, int (*p)[n][5]);
int x1 = c1; int x2 = c2; int x3 = c3; int x4 = c4; int x5 = c5; int x6 = c6; int x7 = c7;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:15: error: use of undeclared identifier 'n'
// CHECK-NEXT: {{.*}}.c:20:25: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:24:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:25:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:25:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:25:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:25:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:25:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, char (*)[4])'
// CHECK-NEXT: {{.*}}.c:25:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (*)(int, int *)'
// CHECK-NEXT: {{.*}}.c:25:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:18: error: typedef redefinition with different types ('struct Z' vs 'void (int, int *)')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:25: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *, int *)'
// CHECK-NEXT: {{.*}}.c:26:30: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:38: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:26:43: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:51: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:26:57: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:66: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:26:72: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:31:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (const regex_t *restrict, const char *restrict, size_t, regmatch_t *restrict, int)' (aka 'int (const struct re_pattern_buffer *restrict, const char *restrict, unsigned long, regmatch_t *restrict, int)')
// CHECK-NEXT: {{.*}}.c:31:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:23: error: size of array has non-integer type 'int *'
// CHECK-NEXT: {{.*}}.c:34:27: error: size of array has non-integer type 'struct S'
// CHECK-NEXT: {{.*}}.c:35:23: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:36:22: error: size of array has non-integer type 'int *'
// CHECK-NEXT: {{.*}}.c:37:23: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:39:31: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:41:16: warning: declaration of 'enum (unnamed at {{.*}}.c:41:16)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:41:27: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:23: warning: declaration of 'struct T2' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:42:32: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:43:23: warning: declaration of 'struct U' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:43:35: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:16: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:45:22: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:55:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, void (*)(int (*)[n]))'
// CHECK-NEXT: {{.*}}.c:55:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][n + 1], int (*)[-n], int (*)[(n)], int (*)[n ? 1 : 2])'
// CHECK-NEXT: {{.*}}.c:55:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][2][n], const int (*)[n], int (*const)[n], int *const)'
// CHECK-NEXT: {{.*}}.c:55:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (long, float, char *, int (*)[(int)f], int (*)["abc"[1] + c[0]], int (*)[n + 1UL])'
// CHECK-NEXT: {{.*}}.c:55:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int, int (*)[n * m + 1], int (*)[(int)1.5 + n])'
// CHECK-NEXT: {{.*}}.c:55:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], char (*)[sizeof (*p)], int (*)[sizeof(int[n])])'
// CHECK-NEXT: {{.*}}.c:55:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:83: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*], int (*)[4])'
// CHECK-NEXT: {{.*}}.c:55:88: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, I (*)[sizeof(I) * n])' (aka 'void (int, int (*)[sizeof(I) * n])')
// CHECK-NEXT: {{.*}}.c:56:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:57:82: error: typedef redefinition with different types ('typeof (fp2)' (aka 'int (*)(int, int (*)[n][n])') vs 'struct Z')
// CHECK-NEXT: {{.*}}.c:57:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:58:53: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (*)(int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:58:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:67:38: error: conflicting types for 'c8'
// CHECK-NEXT: {{.*}}.c:67:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:68:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[3])'
// CHECK-NEXT: {{.*}}.c:68:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*])'
// CHECK-NEXT: {{.*}}.c:68:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*], int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][*])'
// CHECK-NEXT: {{.*}}.c:68:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:83: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][3])'
// CHECK-NEXT: {{.*}}.c:68:88: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:12:15: error: use of undeclared identifier 'n'
// CHECK-NEXT: {{.*}}.c:20:25: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:24:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:25:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:25:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:25:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:25:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:25:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, char (*)[4])'
// CHECK-NEXT: {{.*}}.c:25:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (*)(int, int *)'
// CHECK-NEXT: {{.*}}.c:25:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:18: error: typedef redefinition with different types ('struct Z' vs 'void (int, int *)')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:25: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *, int *)'
// CHECK-NEXT: {{.*}}.c:26:30: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:38: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:26:43: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:51: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int *)'
// CHECK-NEXT: {{.*}}.c:26:57: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:66: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:26:72: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:31:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (const regex_t *restrict, const char *restrict, size_t, regmatch_t *restrict, int)' (aka 'int (const struct re_pattern_buffer *restrict, const char *restrict, unsigned long, regmatch_t *restrict, int)')
// CHECK-NEXT: {{.*}}.c:31:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:23: error: size of array has non-integer type 'int *'
// CHECK-NEXT: {{.*}}.c:34:27: error: size of array has non-integer type 'struct S'
// CHECK-NEXT: {{.*}}.c:35:23: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:36:22: error: size of array has non-integer type 'int *'
// CHECK-NEXT: {{.*}}.c:37:23: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:39:31: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:41:16: warning: declaration of 'enum (unnamed at {{.*}}.c:41:16)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:41:27: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:23: warning: declaration of 'struct T2' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:42:32: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:43:23: warning: declaration of 'struct U' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:43:35: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:44:16: error: '_Alignas' attribute cannot be applied to a function parameter
// CHECK-NEXT: {{.*}}.c:45:22: error: size of array has non-integer type 'double'
// CHECK-NEXT: {{.*}}.c:55:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, void (*)(int (*)[n]))'
// CHECK-NEXT: {{.*}}.c:55:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][n + 1], int (*)[-n], int (*)[(n)], int (*)[n ? 1 : 2])'
// CHECK-NEXT: {{.*}}.c:55:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][2][n], const int (*)[n], int (*const)[n], int *const)'
// CHECK-NEXT: {{.*}}.c:55:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (long, float, char *, int (*)[(int)f], int (*)["abc"[1] + c[0]], int (*)[n + 1UL])'
// CHECK-NEXT: {{.*}}.c:55:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int, int (*)[n * m + 1], int (*)[(int)1.5 + n])'
// CHECK-NEXT: {{.*}}.c:55:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n], char (*)[sizeof (*p)], int (*)[sizeof(int[n])])'
// CHECK-NEXT: {{.*}}.c:55:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:83: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*], int (*)[4])'
// CHECK-NEXT: {{.*}}.c:55:88: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, I (*)[sizeof(I) * n])' (aka 'void (int, int (*)[sizeof(I) * n])')
// CHECK-NEXT: {{.*}}.c:56:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:57:82: error: typedef redefinition with different types ('typeof (fp2)' (aka 'int (*)(int, int (*)[n][n])') vs 'struct Z')
// CHECK-NEXT: {{.*}}.c:57:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:58:53: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (*)(int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:58:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:67:38: error: conflicting types for 'c8'
// CHECK-NEXT: {{.*}}.c:67:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:68:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:18: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[3])'
// CHECK-NEXT: {{.*}}.c:68:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:31: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*])'
// CHECK-NEXT: {{.*}}.c:68:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:44: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:49: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:57: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[*], int (*)[n])'
// CHECK-NEXT: {{.*}}.c:68:62: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:70: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][*])'
// CHECK-NEXT: {{.*}}.c:68:75: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:83: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[n][3])'
// CHECK-NEXT: {{.*}}.c:68:88: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}END{{$}}
