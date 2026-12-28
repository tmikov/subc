// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Function definitions with an identifier list and the other declarations of the function, before
// and after: the promoted types are compared (C11 6.7.6.3p15), or, as an extension, the
// parameters' own with those of an earlier prototype.
// clang-format off
typedef int F(char, float); enum E { A }; struct S { int x; };

// A prototype before.
int a01(int); int a01(a) int a; { return nope; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'nope'{{$}}
int a02(double); int a02(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'nope'{{$}}
int a03(float); int a03(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: use of undeclared identifier 'nope'{{$}}
int a04(char a, float b); int a04(a, b) char a; float b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: error: use of undeclared identifier 'nope'{{$}}
int a05(int); int a05(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: conflicting types for 'a05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a06(float); int a06(a) double a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: conflicting types for 'a06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a07(int, int); int a07(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: conflicting types for 'a07'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a08(void); int a08(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: conflicting types for 'a08'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a09(int, ...); int a09(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'nope'{{$}}
int a10(char, ...); int a10(a) char a; { return nope; } int a10(char, ...); int a10(char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:25: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:61: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:81: error: conflicting types for 'a10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:61: note: previous declaration is here{{$}}
int a11(unsigned); int a11(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: conflicting types for 'a11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a12(char *); int a12(a) char a[]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: use of undeclared identifier 'nope'{{$}}
F a13; int a13(a, b) char a; float b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:3: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:48: error: use of undeclared identifier 'nope'{{$}}
int a14(const char a, const int b); int a14(a, b) char a; int b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'const char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'const int' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:33: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:75: error: use of undeclared identifier 'nope'{{$}}
int a15(short); long a15(a) short a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: conflicting types for 'a15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a16(int); int a16(a, b) int a, b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: conflicting types for 'a16'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a17(float, int); int a17(a, b) float a; char *b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: conflicting types for 'a17'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:26: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a18(_Bool); int a18(a) _Bool a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type '_Bool' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: use of undeclared identifier 'nope'{{$}}
int a19(enum E); int a19(a) enum E a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: use of undeclared identifier 'nope'{{$}}
int a20(unsigned char); int a20(a) enum E a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: conflicting types for 'a20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a21(_Float16); int a21(a) _Float16 a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: use of undeclared identifier 'nope'{{$}}
int a22(_Atomic float); int a22(a) _Atomic float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: use of undeclared identifier 'nope'{{$}}
int a23(char); int a23(int); int a23(a) char a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: conflicting types for 'a23'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:13: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:58: error: use of undeclared identifier 'nope'{{$}}
int a24(int); int a24(int); int a24(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: use of undeclared identifier 'nope'{{$}}
static int a25(int); static int a25(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: use of undeclared identifier 'nope'{{$}}
int a26(int); static int a26(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: static declaration of 'a26' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a27(int); inline int a27(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared identifier 'nope'{{$}}

// `()` before.
int b01(); int b01(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int b02(); int b02(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
static int b03(); static int b03(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int b04(); int b04(); int b04(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int b05(int); int b05(); int b05(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int b06(); int b06(int); int b06(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: error: use of undeclared identifier 'nope'{{$}}
int b07(char); int b07(); int b07(a) char a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: conflicting types for 'b07'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:31: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:13: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:55: error: use of undeclared identifier 'nope'{{$}}
int b08(int); int b08(); int b08(a, b) int a, b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: conflicting types for 'b08'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:59: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// In a block.
void c01(void) { int c02(); } int c02(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c03(void) { int c04(int); } int c04(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c05(void) { int c06(float); } int c06(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c07(void) { int c08(int); } int c08(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: conflicting types for 'c08'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c09(void) { c10(1); } int c10(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'c10'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'a10'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-159]]:61: note: 'a10' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c11(int); void c12(void) { int c11(); } int c11(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: error: use of undeclared identifier 'nope'{{$}}

// Declared after the definition.
int d01(a) int a; { return nope; } int d01();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d02(a) int a; { return nope; } int d02(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: note: conflicting prototype is here{{$}}
int d03(a) int a; { return nope; } int d03(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: conflicting types for 'd03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
int d04(a) int a; { return nope; } int d04(int, int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: error: conflicting types for 'd04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous definition is here{{$}}
int d05(a) int a; { return nope; } int d05(int, ...);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: error: conflicting types for 'd05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous definition is here{{$}}
int d06(a) float a; { return nope; } int d06(float);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: error: conflicting types for 'd06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous definition is here{{$}}
int d07(a) float a; { return nope; } int d07(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: conflicting prototype is here{{$}}
int d08(a) float a; { return nope; } int d08(); int d08(float); int d08(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: error: conflicting types for 'd08'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:42: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:69: note: conflicting prototype is here{{$}}
int d09(float); int d09(a) float a; { return nope; } int d09(); int d09(float); int d09(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: error: conflicting types for 'd09'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:21: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:69: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:85: error: conflicting types for 'd09'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:69: note: previous declaration is here{{$}}
int d10(char); int d10(a) char a; { return nope; } int d10(char); int d10(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:20: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:56: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:71: error: conflicting types for 'd10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:56: note: previous declaration is here{{$}}
int d11(a) int a; { return nope; } void d12(void) { int d11(int); int d11(float); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: error: conflicting types for 'd11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:57: note: previous declaration is here{{$}}
int d13(a) int a; { return nope; } float d13();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: conflicting types for 'd13'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}

// Defined twice.
int e01(a) int a; { return 1; } int e01(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: redefinition of 'e01'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int e02(a) char a; { return 1; } int e02(a) char a; { return nope; } int e02(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: redefinition of 'e02'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int e03(int a) { return 1; } int e03(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: redefinition of 'e03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: use of undeclared identifier 'nope'{{$}}
int e04(a) int a; { return 1; } int e04(int a) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: error: redefinition of 'e04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:57: error: use of undeclared identifier 'nope'{{$}}
int e05(a) int a; { return 1; } int e05(a) char *a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: conflicting types for 'e05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e06(a) int a; { return 1; } int e06(a, b) int a, b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: conflicting types for 'e06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e07(a) int a; { return 1; } int e07() { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: redefinition of 'e07'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int e08() { return 1; } int e08(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: redefinition of 'e08'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
extern inline __attribute__((gnu_inline)) int e09(a) int a; { return 1; } int e09(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:102: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int e10; int e10(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: redefinition of 'e10' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Overload sets.
__attribute__((overloadable)) int f01(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
__attribute__((overloadable)) int f02(int); __attribute__((overloadable)) int f02(a) float a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:104: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
__attribute__((overloadable)) int f03(int); __attribute__((overloadable)) int f03(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:79: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:102: error: use of undeclared identifier 'nope'{{$}}
int n01(a, b) int a, b; { return a; } int n01(); int n01(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: conflicting types for 'n01'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int n02(a, b) int a, b; { return a; } int n02(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: conflicting types for 'n02'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int n03(int a, int b); int n03(); int n03(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: conflicting types for 'n03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:39: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void n04(void) { n05(1); int n05(); } int n05(a) char *a; { return *a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'n05'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int n06(void); int n06() { return 1; } int n06(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: conflicting types for 'n06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int q01(char *); int q01(a) const char *a; { return q01("x") + q01(a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: promoted type 'const char *' of K&R function parameter is not compatible with the parameter type 'char *' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: previous declaration is here{{$}}
int q02(const char *, float, int (*)(char *)); int q02(a, b, c) char *a; float b; int (*c)(const char *); { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: promoted type 'char *' of K&R function parameter is not compatible with the parameter type 'const char *' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:80: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:89: warning: promoted type 'int (*)(const char *)' of K&R function parameter is not compatible with the parameter type 'int (*)(char *)' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:36: note: previous declaration is here{{$}}
int q03(char **); int q03(a) char *const *a; { return 1; } int q03(char **);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: promoted type 'char *const *' of K&R function parameter is not compatible with the parameter type 'char **' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: error: conflicting types for 'q03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:23: note: previous definition is here{{$}}
int q04(char (*)[2]); int q04(a) const char (*a)[2]; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: conflicting types for 'q04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int q05(unsigned char *); int q05(a) const char *a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: conflicting types for 'q05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int n07(void); int n07(); int n07() { return n07(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: too many arguments to function call, expected 0, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: 'n07' declared here{{$}}
int r00(a) char *a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r00(a) const char *a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r00'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r03(int, float);
int r03(a, b) char a; float b; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: previous declaration is here{{$}}
int r04(unsigned, float);
int r04(a, b) char a; float b; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: conflicting types for 'r04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r05(float);
int r05();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: conflicting types for 'r05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous declaration is here{{$}}
int r05(a) float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:14: note: previous declaration is here{{$}}
int r06(a) _Atomic float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r06();
int r06(_Atomic int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: conflicting types for 'r06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous declaration is here{{$}}
int r07(a) _Atomic float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r07();
int r07(_Atomic float);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
int r07(double);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r07'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous declaration is here{{$}}
int r08(_Atomic float);
int r08(a) _Atomic float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r08();
int r09(int, ...);
int r09(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r09();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r09'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
int r10(float);
int r10(a) float a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: note: previous declaration is here{{$}}
int r10();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: note: previous definition is here{{$}}
int r11(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r11(a, b) int a, b; { r11(1); r11(1, 2); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: too many arguments in call to 'r11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g11(void) { r11(1); r11(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: too many arguments in call to 'r11'{{$}}
int r12(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r12() { r12(1); r12(1, 2); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: redefinition of 'r12'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
void g12(void) { r12(1); r12(1, 2); r12(); }
int r13() { return 1; }
int r13(a) int a; { r13(1); r13(1, 2); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: redefinition of 'r13'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
void g13(void) { r13(1); r13(1, 2); r13(); }
int r14(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r14(a) char *a; { r14(1); r14(1, 2); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: too many arguments in call to 'r14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g14(void) { r14(1); r14(1, 2); r14(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: too many arguments in call to 'r14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: too few arguments in call to 'r14'{{$}}
int r15(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r15(a, b) char *a, *b; { r15(1); r15(1, 2); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'r15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: too many arguments in call to 'r15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r15();
void g15(void) { r15(1); r15(1, 2); r15(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 'r15' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: 'r15' declared here{{$}}
int r16(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r16();
void g16(void) { r16(1); r16(1, 2); r16(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 'r16' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: 'r16' declared here{{$}}
void g17(void) { int r17(); r17(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: passing arguments to 'r17' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r17(a, b) int a, b; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void h17(void) { int r17(); r17(1); { extern int r17(); r17(1); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: too few arguments to function call, expected 2, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'r17' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: too few arguments to function call, expected 2, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: note: 'r17' declared here{{$}}
int r18(a) int a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int r18(a) nope a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected identifier or '('{{$}}
void g18(void) { r18(1); r18(1, 2); r18(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: too many arguments in call to 'r18'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: too few arguments in call to 'r18'{{$}}
int r19(a, b) int a; nope b; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: expected identifier or '('{{$}}
void g19(void) { r19(1); r19(1, 2); r19(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'r19'; ISO C99 and later do not support implicit function declarations{{$}}
int r20(a) int (*a)[nope]; { r20("x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g20(void) { r20("x"); }
int r21(a) __typeof__(nope) *a; { r21("x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g21(void) { r21("x"); }
int r22(a) int a[sizeof(nope)]; { r22("x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g22(void) { r22("x"); r22(1.5); }
int r23(a) int a[nope ? 1 : 2]; { r23("x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g23(void) { r23("x"); r23(1.5); }
int r24(a, n) int a[n + nope]; int n; { r24("x", 1); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'n'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g24(void) { r24("x", 1); r24(1.5); }
int r25(n, a) int n; int a[2][n + nope]; { r25(1, "x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g25(void) { r25(1, "x"); r25(1, 1.5); }
int r26(n, a) int n; __typeof__(int [n + nope]) *a; { r26(1, "x"); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g26(void) { r26(1, "x"); r26(1, 1.5); }
int q06(int *(*)(void)); int q06(a) const int *(*a)(void); { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: warning: promoted type 'const int *(*)(void)' of K&R function parameter is not compatible with the parameter type 'int *(*)(void)' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: previous declaration is here{{$}}
int q07(char *); int q07(); int q07(a) const char *a; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: warning: promoted type 'const char *' of K&R function parameter is not compatible with the parameter type 'char *' declared in a previous prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
// CHECK-NEXT: {{^}}END{{$}}
