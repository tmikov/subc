// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Function definitions with an identifier list: the declarations of the list, what is said of the
// parameters it leaves out, and the recovery after an error in it. The function is declared, and
// its body parsed, whatever the list holds: each body here has an error to show it.
// clang-format off
struct I; typedef int T; typedef float Fl;

// Every parameter declared, in any order, in one declaration or more.
int a01(a) int a; { return a + nope; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a02(a, b) int a, b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a03(a, b, c) char *c; float b; int a; { return a + *c + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a04(a) register int a; { return &a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a05(a) const int a; { a = 1; return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: cannot assign to variable 'a' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: variable 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a06(a, b) int a[3]; int b[]; { a = b; return a[0] + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a07(a) int a(int); { return a() + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a08(a) int (*a)(int); { return a("x"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a09(n, a) int n; int a[n][n]; { return sizeof *a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a10(a) T a; { T b; return b + a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a11(a, a12) struct I *a; Fl a12; { return a->x + a12; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a13(a13) int a13; { return a13(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int (a14)(a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int (*a15(a))(int) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a16(a) int a __attribute__((unused)); { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a17(a) __attribute__((unused)) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: GCC does not allow 'unused' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a18(a) int a[const static 3]; { a = 0; return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: cannot assign to variable 'a' with const-qualified type 'int *const'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: variable 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int a19(a) _Atomic int a; { return a = "x"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: incompatible pointer to integer conversion assigning to '_Atomic(int)' from 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
_Noreturn void a20(a) int a; { for (;;) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Not declared: the last one first.
int b01(a) { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int b02(a, b, c) int b; { return a + b + c + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: parameter 'c' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
b03(a) { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
static b04(a, b) int a; { return b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void b05(a) { { int a; } a = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Declared and not in the list, twice, or twice in the list.
int c01(a) int a, b; { return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: parameter named 'b' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'b'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c02(a) int b; int a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: parameter named 'b' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c03(a) int a; float a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c04(a) int *a, a[3]; { return a = 1.0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: assigning to 'int *' from incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c05(a, a) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c06(a) int T; { T b; return b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: parameter named 'T' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int c07(a, T) int a; { return T + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unexpected type name 'T': expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: parameter 'T' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Specifiers a parameter does not have.
int d01(a, b) static int a, b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d02(a) extern int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d03(a) auto int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d04(a) typedef int a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d05(a) _Thread_local int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d06(a) static _Thread_local int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d07(a, b) inline int a, b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d08(a) _Alignas(16) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: '_Alignas' attribute cannot be applied to a function parameter{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int d09(a) const a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// No declarator, or an unknown one.
int e01(a) int; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: declaration does not declare a parameter{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e02(a) struct S; int a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: declaration does not declare a parameter{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e03(a, b) int *; int b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e04(a, b) int if; int b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int e05(a, b) int [3] a; int b; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: brackets are not allowed here; to declare an array, place the brackets after the identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// Types a parameter does not have.
int f01(a) void a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: argument may not have 'void' type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f02(a, b) int a; void b; { return b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: 'void' must be the first and only parameter if specified{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f03(a) struct I a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-203]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f04(a) enum E a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'enum E' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: variable has incomplete type 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: forward declaration of 'enum E'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f05(a) int a[][]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array has incomplete element type 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f06(n, a) int n, a[*]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: star modifier used outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f07(n, a) int n, a[2][*]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: star modifier used outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: array has incomplete element type 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f08(n, a) int n, (*a)[static 2]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: 'static' used in non-outermost array type derivation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f09(a, n) int a[n], n; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'n'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int f10(a) int a[-1]; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'a' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// What ends a declaration of the list too early.
int g01(a, b) int a = 1; int b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g02(a, b) int a = {1}; int b; { return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:24: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:35: error: expected identifier or '('{{$}}
int g03(a, b) int a b; int b; { return a + b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g04(a) int a { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g05(a, b) int a : 3; int b; { return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: expected identifier or '('{{$}}
int g06(a, b) int a; int g07(void) { return b + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: parameter named 'g07' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g08(a, b) int a, b; int z = 1; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: parameter named 'z' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g09(a) int a; _Static_assert(1, ""); { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g10(a, b) int a, __attribute__((unused)) b; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// No body: nothing is declared.
int h01(a) int a;; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected identifier or '('{{$}}
int h02(a) foo a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected identifier or '('{{$}}
int h03(a) int a; foo b; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected identifier or '('{{$}}
int h04(a) int a; foo;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected function body after function declarator{{$}}
int h05(a) int a; __asm__("x") { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int h06 = sizeof h01 + sizeof h02 + sizeof h03 + sizeof h04;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'h01'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'h02'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: use of undeclared identifier 'h03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: use of undeclared identifier 'h04'{{$}}

// Not an identifier list, or not one of a definition.
int i01(a,) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: expected identifier or '('{{$}}
int i02(a b) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: unknown type name 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: expected identifier or '('{{$}}
int i03(a, int b) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: expected identifier or '('{{$}}
int i04(int a, b) int b; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: expected identifier or '('{{$}}
int i05(a, ...) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: expected identifier or '('{{$}}
int i06(int a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected identifier or '('{{$}}
int i07(void) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected identifier or '('{{$}}
int i08() int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected identifier or '('{{$}}
int i09(a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: a parameter list without types is only allowed in a function definition{{$}}
int (*i10)(a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: a parameter list without types is only allowed in a function definition{{$}}
int i11(T) int T; { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: redefinition of 'T' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-346]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: expected identifier or '('{{$}}
int (*i12(a))(b) int a; { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: a parameter list without types is only allowed in a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:7: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
typedef int i13(a) int a; { return a + nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: function definition declared 'typedef'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int i14(a, b) int a, b; { return a + 1 }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected ';' after return statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// Neither a declaration nor a body.
int i15(a, b) int a, b; int i16; =;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: parameter named 'i16' is missing{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expected function body after function declarator{{$}}
int k01(a, b) int a[nope], b; { b = &a; return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int k02(a, b) int a, a, b; { b = &a; return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int k03(a, b, c) int a[-1], c; int b; { b = &a; c = &a; return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'a' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int k04(a, b) int , b; int a; { return a = b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int k05[sizeof k06(1)]; int k06(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: call to undeclared function 'k06'; ISO C99 and later do not support implicit function declarations{{$}}
int k07[sizeof k08(1)]; int k08(); int k08(a) int a; { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: call to undeclared function 'k08'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
int k09(X, a) enum K9 { X } a; { return a = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration of 'enum K9' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: parameter 'X' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: error: redefinition of parameter 'X'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}

// A definition with `typedef`, of either form: the first thing reported.
typedef int m01(void) __attribute__((weak)) __attribute__((cold)) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: function definition declared 'typedef'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: GCC does not allow 'weak' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: GCC does not allow 'cold' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: error: use of undeclared identifier 'nope'{{$}}
typedef int m02(a) int a; __attribute__((weak)) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: function definition declared 'typedef'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:13: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
typedef struct S { int f; } m03(int a, struct T b) __attribute__((hot)) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: declaration of 'struct T' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: error: function definition declared 'typedef'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: GCC does not allow 'hot' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: error: variable has incomplete type 'struct T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: note: forward declaration of 'struct T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:82: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
