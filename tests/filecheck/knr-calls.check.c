// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Calls of functions defined without a parameter type list, `()` or an identifier list: the number
// of the arguments is compared with the parameters of the definition, and converted to their
// promoted types, but in the body of the function itself only converted.
// clang-format off
struct S { int x; } s; struct I;
int fi(a) int a; { return a; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int ff(a) float a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int fc(a, b) char a, *b; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int fs(a) struct S a; { return a.x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int fn() { return 1; }
int fk(a) const int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int fv(a) void (*a)(int); { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void g(int i);

void a01(void) { fi(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: too few arguments in call to 'fi'{{$}}
void a02(void) { fi(1); }
void a03(void) { fi(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: too many arguments in call to 'fi'{{$}}
void a04(void) { fi(1, 2, "x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: too many arguments in call to 'fi'{{$}}
void a05(void) { fi("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
void a06(void) { fi("x", 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: too many arguments in call to 'fi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
void a07(void) { fi(s); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
void a08(void) { fi(1.5); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
void a09(void) { fi(nope); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
void a10(void) { fi(1, nope); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
void a11(void) { ff(1); ff(s); ff("x"); ff(1.5L); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: passing 'struct S' to parameter of incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
void a12(void) { fc(1000, "x"); fc(1); fc(1, 2); fc(s, "x"); fc("x", "x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: too few arguments in call to 'fc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
void a13(void) { fs(s); fs(1); fs(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: passing 'int' to parameter of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: too few arguments in call to 'fs'{{$}}
void a14(void) { fk("x"); fk(1); fk(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: too few arguments in call to 'fk'{{$}}
void a15(void) { fv(g); fv(a01); fv(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: incompatible function pointer types passing 'void (void)' to parameter of type 'void (*)(int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'void (*)(int)'{{$}}
void a16(void) { fi(g(1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: passing 'void' to parameter of incompatible type 'int'{{$}}

// Without parameters.
void b01(void) { fn(); }
void b02(void) { fn(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b03(void) { fn(1, s, "x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// The function is named through parentheses, `&` and more, not through a pointer.
void c01(void) { (fi)(); (&fi)(); (&(fi))(1, 2); (*fi)(); (&fn)(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: too few arguments in call to 'fi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: too few arguments in call to 'fi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: warning: too many arguments in call to 'fi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c02(void) { (*fi)(1); (*fi)("x"); (*fn)(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c03(void) { int (*p)() = fi; p(); p(1, 2); p("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void c04(void) { __extension__ fi(); _Generic(1, int: fi)(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: too few arguments in call to 'fi'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: warning: too few arguments in call to 'fi'{{$}}
void c05(int i) { (i ? fi : fi)("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// In the function itself, before the end of its body.
int d01(a) int a; { return d01() + d01(1, 2) + d01("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d02(a) float a; { return d02(1) + d02(s); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: passing 'struct S' to parameter of incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d03() { return d03() + d03(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: passing arguments to 'd03' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void d04(void) { d01(); d02(); d03(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: too few arguments in call to 'd01'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: too few arguments in call to 'd02'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: too many arguments in call to 'd03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: warning: passing arguments to 'd03' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Declared before or in the block, or again after it.
int e01(); void e02(void) { e01(1, 2); } int e01(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: passing arguments to 'e01' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
void e03(void) { e01(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: too many arguments in call to 'e01'{{$}}
void e07(void) { int fn(); fn(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e10() { return 1; } int e10(); void e11(void) { e10(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: too many arguments in call to 'e10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: passing arguments to 'e10' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// What the reference is: no prototype.
int (*p01)(int) = fi;
int (*p02)(float) = ff;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: incompatible function pointer types initializing 'int (*)(float)' with an expression of type 'int ()'{{$}}
int (*p03)(double) = ff;
int (*p04)(int, int) = fi;
int (*p05)(void) = fi;
int (*p06)(char, char *) = fc;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: incompatible function pointer types initializing 'int (*)(char, char *)' with an expression of type 'int ()'{{$}}
float (*p07)(int) = fi;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: incompatible function pointer types initializing 'float (*)(int)' with an expression of type 'int ()'{{$}}
_Static_assert(_Generic(&fi, int (*)(int): 1, default: 2) == 1, "");
_Static_assert(_Generic(&fi, int (*)(int, int): 1, default: 2) == 1, "");
_Static_assert(_Generic(&ff, int (*)(float): 1, default: 2) == 2, "");
__attribute__((overloadable)) int h01(a) double a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void h02(void) { h01("x"); h01(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: passing 'char[2]' to parameter of incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: too many arguments in call to 'h01'{{$}}
__attribute__((overloadable)) int h01(a) char *a; { return *a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void h03(void) { h01(h02); h01(1.5); h01("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: incompatible pointer types passing 'void (void)' to parameter of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: note: passing argument to parameter 'a' here{{$}}

// Outside of a function body the function and its parameters are named as they are inside.
int (*q01)[sizeof (&fn)(1)], (*q02)[sizeof (fn)(1)], (*q03)[sizeof (*fn)(1)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: too many arguments in call to 'fn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:73: warning: passing arguments to a function without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int q04(int *); int q04(); int (*q05)[sizeof q04(1)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'{{$}}
int (*q06)[sizeof fi("x")], (*q07)[sizeof fi(1, 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: warning: too many arguments in call to 'fi'{{$}}

// The parameter's type has its qualifiers where the call names no function.
int q08(const int);
int (*q09)[sizeof (*q08)("x")], (*q10)[sizeof (&q08)("x")], (*q11)[sizeof q08("x")];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:18: note: passing argument to parameter here{{$}}
void q12(void) { (*q08)("x"); (&q08)("x"); q08("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:18: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:18: note: passing argument to parameter here{{$}}
void q15(int (*p)(const struct S, struct S *const, int *restrict)) { p(1, 1, "x"); p(s, &s, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: passing 'int' to parameter of incompatible type 'const struct S'{{$}}
int q13(const int); int q13();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
void q14(void) { q13("x"); (*q13)("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'const int'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
