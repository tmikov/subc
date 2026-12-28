// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A bracket that an error leaves open stops the skipping of the rest of its external declaration at
// its closer, as in Clang, which goes on from there: what follows is not lost. After the
// declaration it is forgotten.
// clang-format off
int i;
void f1(int }) { 1 = 2; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: error: expected identifier or '('{{$}}
void f2(int a, }) { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:17: error: expected identifier or '('{{$}}
void f3(}) { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:10: error: expected identifier or '('{{$}}
int f4(int n, int m }) { return 1; } int last4 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: error: use of undeclared identifier 'nothing'{{$}}
void f5(int a } int b) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:26: error: extraneous closing brace ('}'){{$}}
int f6(}, y) int x; char *y; { return x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:7: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:12: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: error: expected identifier or '('{{$}}
int f7(x, g, z) double x, z; int (} g)(int); { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: parameter 'g' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:44: warning: extra ';' outside of a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:46: error: expected identifier or '('{{$}}
int f8(x, g) double x; int (; g)(int); { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: parameter 'g' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:31: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:32: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:40: error: expected identifier or '('{{$}}
int a9[(1; 2)]; int last9 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:7: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:12: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:29: error: use of undeclared identifier 'nothing'{{$}}
struct S10 { int a[(1; int b; }; int last10 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: use of undeclared identifier 'nothing'{{$}}
int f11(int a }) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:16: error: expected identifier or '('{{$}}
int b11 5); int last11 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'nothing'{{$}}
int f12(int a };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: expected function body after function declarator{{$}}
void f13(int b) 5 ); int last13 = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected function body after function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared identifier 'nothing'{{$}}
int last = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nothing'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
