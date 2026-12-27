// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The builtin functions declared without a prototype have that of the builtin, at file scope and in
// blocks: a later prototype is no surprise, and none of theirs is a cause.
// clang-format off
int abs(); int abs(int);
int labs(int); int labs();
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:5: warning: incompatible redeclaration of library function 'labs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: 'labs' is a builtin with type 'long (long)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: conflicting prototype is here{{$}}
double sin(double); double sin();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
double cos(); double cos(double x) { return x; }
double tan() { return 1; } double tan(double);
double exp(double x) { return x; } double exp();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
double log(); double log() { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: conflicting types for 'log'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: previous declaration is here{{$}}
static int ffs(); static int ffs(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: conflicting prototype is here{{$}}
static double exp2(); double exp2(); double exp2(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: note: conflicting prototype is here{{$}}
int toupper(); int toupper(char *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: conflicting types for 'toupper'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
int tolower(char); int tolower();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: incompatible redeclaration of library function 'tolower'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: 'tolower' is a builtin with type 'int (int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: error: conflicting types for 'tolower'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous declaration is here{{$}}
int printf(); int printf(const char *, ...);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: incompatible redeclaration of library function 'printf'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: 'printf' is a builtin with type 'int (const char *, ...)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: error: conflicting types for 'printf'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous declaration is here{{$}}
int puts(const char *); int puts(); int *p1 = puts;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: incompatible pointer types initializing 'int *' with an expression of type 'int (const char *)'{{$}}
int memcmp(); int f1(char *p) { return memcmp(p, p, 1); }
double sqrt(); int x1 = sizeof(sqrt("a")); int x2 = sizeof(sqrt(1, 2)); int *p2 = sqrt;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: incompatible pointer types initializing 'int *' with an expression of type 'double (double)'{{$}}
static double floor(); int x3 = sizeof(floor(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: passing arguments to 'floor' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void *malloc(); void *malloc(unsigned long); void *malloc(char *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: conflicting types for 'malloc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: previous declaration is here{{$}}
int __builtin_abs(); int __builtin_abs(int);
double ceil() __asm__("foo"); double ceil(double);
typedef double F(); F fabs; F fabs; double fabs(double); int *p3 = fabs;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: warning: incompatible pointer types initializing 'int *' with an expression of type 'double (double)'{{$}}
int other(); int other(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: conflicting prototype is here{{$}}
void f2(void) { double round(); { double round(double); } }
void f3(void) { double trunc(double); double trunc(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
void f4(void) { double rint(double); { double rint(); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
void f5(void) { double sinh(); } double sinh() { return 1; }
void f6(void) { double cosh(); } double cosh(double x) { return x; }
void f7(void) { int tanh(char *); { int tanh(); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: incompatible redeclaration of library function 'tanh'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'tanh' is a builtin with type 'double (double)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: conflicting prototype is here{{$}}
void f8(void) { int asin; { double asin(); double asin(double); } }
void f9(void) { int acos; { double acos(double); { double acos(); acos("a"); } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
void f10(void) { int inner(); { int inner(int); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: conflicting prototype is here{{$}}
void f11(void) { double atan(); atan("a"); double atan(double); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
double atan2(double, double) __attribute__((overloadable)); double atan2() __attribute__((overloadable));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: conflicting prototype is here{{$}}
void f12(void) { double pow() __attribute__((overloadable)); double pow(double, double) __attribute__((overloadable)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
