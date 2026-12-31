// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Whether a function defined with an identifier list has a prototype (C11 6.2.7p3): one that was
// declared before the definition stays, and `()` after the definition gives none. Clang 18 has both
// the other way round, so most of the diagnostics here are not its.
// clang-format off

// A prototype before: calls and conversions of the function are checked against it, as in GCC. For
// Clang the function has none: the numbers of arguments are warnings, and a pointer to a function
// with other parameters accepts it.
int a01(int); int a01(a) int a; { a01(1, 2); a01("x"); return a; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: note: passing argument to parameter 'a' here{{$}}
void b01(void) { a01(); a01(1, 2); a01("x"); a01(1.5); a01(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: too few arguments to function call, single argument 'a' was not specified{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:19: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:19: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:30: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:50: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
void d01(void) { (a01)(1, 2); (&a01)(1, 2); (*a01)("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:19: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:19: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:52: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
void c01(void) { int a01(); a01(1, 2); a01("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'a01' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
int (*p01)(char *) = a01;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: incompatible function pointer types initializing 'int (*)(char *)' with an expression of type 'int (int)'{{$}}
int (*q01)(int) = a01;
_Static_assert(_Generic(a01, int (*)(char *): 1, int (*)(int): 2) == 2, "");
int a02(float, char);
int a02(a, b) float a; char b; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: note: previous declaration is here{{$}}
void b02(void) { a02(1.0, 300); a02(1.0); a02("x", 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: too few arguments to function call, expected 2, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:5: note: 'a02' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: passing 'char[2]' to parameter of incompatible type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:21: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:27: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
int (*p02)(double, int) = a02;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: incompatible function pointer types initializing 'int (*)(double, int)' with an expression of type 'int (float, char)'{{$}}
int (*q02)(float, char) = a02;
int a03(int, ...); int a03(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b03(void) { a03(); a03(1, 2, 3); a03("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: too few arguments to function call, at least argument 'a' must be specified{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: 'a03' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:35: note: passing argument to parameter 'a' here{{$}}
int a04(int); int a04(); int a04(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
void b04(void) { a04(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:30: note: 'a04' declared here{{$}}
double sin(double); double sin(a) double a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b05(void) { sin(1, 2); sin("x"); sin(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: too many arguments to function call, expected single argument 'a', have 2 arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: note: passing argument to parameter 'a' here{{$}}
int a06(_Atomic float); int a06(a) _Atomic float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// `()` does not match a parameter that the promotions change (6.7.6.3p15).
int a06();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'a06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: note: previous definition is here{{$}}

// After the definition, the prototype counts for Clang too.
int a10(a) int a; { return a; } int a10(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: conflicting prototype is here{{$}}
void b10(void) { a10(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: 'a10' declared here{{$}}
int (*p10)(char *) = a10;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: incompatible function pointer types initializing 'int (*)(char *)' with an expression of type 'int (int)'{{$}}

// Not in scope at the definition (6.2.7p4).
void a11(void) { int a12(int); a12(1); }
int a12(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b12(void) { a12(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: too many arguments in call to 'a12'{{$}}
int (*p12)(char *) = a12;

// The parameters differ in qualifiers from those of the prototype, which is an extension: there is
// no composite type.
int a13(int *); int a13(a) const int *a; { return *a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: warning: promoted type 'const int *' of K&R function parameter is not compatible with the parameter type 'int *' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: previous declaration is here{{$}}
void b13(const int *a) { a13(a); a13(a, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: too many arguments in call to 'a13'{{$}}
int (*p13)(int *) = a13;

// `()` after the definition, at file scope or in a block: the calls have the warnings they have
// without it. For Clang it has the prototype of the definition: the numbers of arguments are
// errors.
int a20(a) int a; { return a; } int a20();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b20(void) { a20(); a20(1, 2); a20("x"); a20(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: too few arguments in call to 'a20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: too many arguments in call to 'a20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
void c20(void) { int a20(); a20(1, 2); a20(); a20("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: too many arguments in call to 'a20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: too few arguments in call to 'a20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
int (*p20)(char *) = a20;
int (*q20)(int, int) = &a20;
int a21(a, b, c) char *a; int b, c; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int b21(char *n) { int a21(), d; if ((d = a21(n, 0)) < 0) return 1; return d; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: too few arguments in call to 'a21'{{$}}
void c21(void) { int a21(); { extern int a21(); a21(1); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: too few arguments in call to 'a21'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
int a22(a) int a; { int a22(); a22(1, 2); a22(); a22("x"); return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void a23(void) { int a24(); a24(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: passing arguments to 'a24' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a24(a, b) int a, b; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b24(void) { int a24(); a24(1); { extern int a24(); a24(1); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: too few arguments in call to 'a24'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: warning: too few arguments in call to 'a24'{{$}}
int a25(a) _Atomic float a; { return 1; } int a25(); int a25();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b25(void) { a25(1.5); a25(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: too few arguments in call to 'a25'{{$}}
long labs(a) long a; { return a; } long labs();
void b26(void) { labs(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: too many arguments in call to 'labs'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: ignoring return value of function declared with const attribute{{$}}
int a27(a) int a; { return a; } int a27(); int a27(int); int a27();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:48: note: conflicting prototype is here{{$}}
void b27(void) { a27(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:62: note: 'a27' declared here{{$}}

// In an overload set, where a call names the parameter of the declaration chosen, if it has one.
__attribute__((overloadable)) int a28(double);
int a28(a) char *a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b28(int **p) { a28(p); a28(1.5); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types passing 'int **' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: note: passing argument to parameter 'a' here{{$}}
int a28();
void c28(int **p) { a28(p); a28("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: incompatible pointer types passing 'int **' to parameter of type 'char *'{{$}}

// The type of the result is a typedef of a function type: Clang takes the parameters of that for
// the function's own, and has errors here.
typedef int cb(int);
cb *a30(a) int a; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b30(void) { a30(1, 2); a30(); a30("x"); a30(1)("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: too many arguments in call to 'a30'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: too few arguments in call to 'a30'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
cb *(*p30)(char *) = a30;
// CHECK-NEXT: {{^}}END{{$}}
