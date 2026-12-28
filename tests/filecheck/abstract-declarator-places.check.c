// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Where Clang says a declarator without a name is: a function's, whose parentheses would stand
// after the name, after their `(`.
// clang-format off
void f1((void)); void f2(const (int), ((int)), (((int))));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:10: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
void f3(int (int), int (void), int (*)(int), int (int)[2]) {}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: function cannot return array type 'int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
void f4(struct I (int), int ()) {}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: declaration of 'struct I' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: a function declaration without a prototype is deprecated in all versions of C{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
int k = sizeof(const (int)) + sizeof(int (int)[2]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: warning: invalid application of 'sizeof' to a function type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: function cannot return array type 'int[2]'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
