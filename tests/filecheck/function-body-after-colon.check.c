// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A `:` after the declarator of a function starts a definition, as where C++ has the initializers
// of a constructor: an error at it, and the body is parsed. Not after an identifier list, nor in a
// block. The expectations are Clang 18's.
// clang-format off
void f(void) : { int x = ; int y = ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: expected expression{{$}}
void g(void) { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
int last[1];int last[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: redefinition of 'last' with a different type: 'int[2]' vs 'int[1]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
void a1(void) : ; void a2(void) { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: warning: extra ';' outside of a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void b1(void) : x(1), y(2) { 1 = 2; } int b2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: use of undeclared identifier 'nothing'{{$}}
typedef void c1(void) : { 1 = 2; } int c2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: function definition declared 'typedef'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: use of undeclared identifier 'nothing'{{$}}
void d1() : { 1 = 2; } int d2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: warning: a function declaration without a prototype is deprecated in all versions of C{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: use of undeclared identifier 'nothing'{{$}}
void e1(a) : int a; { 1 = 2; } int e2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'nothing'{{$}}
void f1(a) int a; : { 1 = 2; } int f2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: use of undeclared identifier 'nothing'{{$}}
void g1(void) : : (;) { 1 = 2; } int g2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: use of undeclared identifier 'nothing'{{$}}
void h1(void) __attribute__((unused)) : { 1 = 2; } int h2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: GCC does not allow 'unused' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: use of undeclared identifier 'nothing'{{$}}
void i1(void) { void i2(void) : { 1 = 2; } } int i3 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: use of undeclared identifier 'nothing'{{$}}
int (*j1)(void) : { 1; } int j2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'nothing'{{$}}
void k1(int) : { 1 = 2; } int k2 = nothing; k1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: error: use of undeclared identifier 'nothing'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:45: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: redefinition of 'k1' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:6: note: previous definition is here{{$}}
void l1(void) = { 1 = 2; } int l2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: unexpected ';' before '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: error: illegal initializer (only variables can be initialized){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: error: use of undeclared identifier 'nothing'{{$}}
_Noreturn void m1(void) : { 1 = 2; } int m2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: use of undeclared identifier 'nothing'{{$}}
void n1(void) _Noreturn : { 1 = 2; } int n2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: '_Noreturn' keyword must precede function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nothing'{{$}}
struct S { int o1(void) : 3; int o2(void) : { 1; }; }; int o3 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: bit-field 'o1' has non-integral type 'int (void)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: field 'o2' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: use of undeclared identifier 'nothing'{{$}}
int p1 : 3; int p2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: use of undeclared identifier 'nothing'{{$}}
void q1(void) [ : { 1 = 2; } int q2 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
void r1(void) :
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
