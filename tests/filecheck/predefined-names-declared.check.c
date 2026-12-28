// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The predefined identifiers (C11 6.4.2.2, and GNU's) are keywords: no declarator, tag, member or
// designator can have their names.
// clang-format off
int __func__;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:5: error: expected identifier or '('{{$}}
int __FUNCTION__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: expected identifier or '('{{$}}
int __PRETTY_FUNCTION__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: expected identifier or '('{{$}}
extern int *__func__[3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected identifier or '('{{$}}
int a01, __func__, a02;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: expected ';' after top level declarator{{$}}
int (__func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: to match this '('{{$}}
int (*__FUNCTION__)(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: to match this '('{{$}}
int __func__(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: expected identifier or '('{{$}}
int __FUNCTION__ = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: expected identifier or '('{{$}}
typedef int __func__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected identifier or '('{{$}}
typedef int T; T __PRETTY_FUNCTION__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected identifier or '('{{$}}
struct __func__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: declaration of anonymous struct must be a definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
struct __FUNCTION__ { int m; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: declaration of anonymous struct must be a definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
union __PRETTY_FUNCTION__ *b01;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: declaration of anonymous union must be a definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
enum __func__ { B02 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: expected identifier or '{'{{$}}
enum E { __func__ };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected identifier{{$}}
enum F { C01, __FUNCTION__ = 2, C02 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected identifier{{$}}
struct M1 { int __func__; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expected ';' at end of declaration list{{$}}
struct M2 { int a, __FUNCTION__, b; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ';' at end of declaration list{{$}}
struct M3 { int __PRETTY_FUNCTION__ : 3; int after; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expected ';' at end of declaration list{{$}}
struct M3 d01 = {.__func__ = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected a field designator, such as '.field = 4'{{$}}
struct M3 d02 = {.after = 1};
int d03 = __builtin_offsetof(struct M3, __func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: expected identifier{{$}}
int d04 = sizeof(((struct M3 *)0)->__FUNCTION__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected identifier{{$}}
int d05 = sizeof(d02.__func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected identifier{{$}}

// In the place of the name of a parameter any keyword is reported, and left out.
void e01(int __func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: '__func__' is a keyword{{$}}
void e02(int __FUNCTION__, int __PRETTY_FUNCTION__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: '__FUNCTION__' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: invalid parameter name: '__PRETTY_FUNCTION__' is a keyword{{$}}
void e03(int *__func__[3]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: invalid parameter name: '__func__' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e04(int (*__func__)(void));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: to match this '('{{$}}
void e05(__func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e06(int, __func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e07(a, __func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected identifier{{$}}
void e08(int if, int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: 'if' is a keyword{{$}}
void e09(int [3] else, struct S *do);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid parameter name: 'else' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: declaration of 'struct S' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: invalid parameter name: 'do' is a keyword{{$}}
void e10(register while);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: invalid parameter name: 'while' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
void e11(int (*)(int for) switch);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: invalid parameter name: 'for' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: invalid parameter name: 'switch' is a keyword{{$}}
void e12(int const int, int x);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot combine with previous 'int' declaration specifier{{$}}
void e13(int if = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: 'if' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: C does not support default arguments{{$}}
void e14(int if) __attribute__((unused));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: 'if' is a keyword{{$}}
void e15(int if while);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid parameter name: 'if' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e16(int x if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: note: to match this '('{{$}}
int e17 = sizeof(int (*)(int if));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: invalid parameter name: 'if' is a keyword{{$}}
int e18(int __func__) { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: invalid parameter name: '__func__' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
int e19(int if, int b) { return b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: invalid parameter name: 'if' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: warning: omitting the parameter name in a function definition is a C23 extension{{$}}

// Not after a declarator with an error, but after one whose type is wrong.
void e20(int [nope] if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e21(int [1.5] if, int if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: invalid parameter name: 'if' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: size of array has non-integer type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: error: invalid parameter name: 'if' is a keyword{{$}}
void e22(int [] [] if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: invalid parameter name: 'if' is a keyword{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: array has incomplete element type 'int[]'{{$}}
void e23(nope [3] if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e24(int (*)[nope] if, int a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
void e25(int (*3) if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: invalid parameter name: 'if' is a keyword{{$}}
void e26(int [3 if);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: to match this '['{{$}}

// Used, they are what they were, and other names like them are free.
int f01 = sizeof(__func__);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: predefined identifier is only valid inside function{{$}}
const char *f02 = __FUNCTION__;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: predefined identifier is only valid inside function{{$}}
int __func, func__, __Func__, __function__;
int f03 __asm__("__func__");
int f04 __attribute__((__func__));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: unknown attribute '__func__' ignored{{$}}
// CHECK-NEXT: {{^}}END{{$}}
