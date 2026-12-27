// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The definition of a function in a block (a GNU extension, which Clang does not have): one error
// at its body, which is skipped, and its name is not declared.
// clang-format off
void na1(void) { int nb1(void) { 1 = 2; undeclared; } 3 = 4; nb1(); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:32: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: call to undeclared function 'nb1'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: note: did you mean 'na1'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:6: note: 'na1' declared here{{$}}
void na2(void) { { void nb2(int a) { if (a) { return 1; } } } int nb2 = 1; nb2 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: function definition is not allowed here{{$}}
void na3(void) { static int nb3(void) { return 1; } 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: expression is not assignable{{$}}
void na4(void) { int x, nb4(void) { return 1; } x = 1; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: expression is not assignable{{$}}
void na5(void) { typedef int F(void); F nb5 { } 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void na7(void) { for (int nb7(void) { } ; ; ) { } 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: expression is not assignable{{$}}
void na8(void) { int nb8(void) { int nc8(void) { 1 = 2; } } 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: expression is not assignable{{$}}
void na9(void) { __extension__ int nb9(void) { } 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
void na10(void) { int nb10(void) { } int nb10(int); int nb10(char *); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: conflicting types for 'nb10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: note: previous declaration is here{{$}}
int nb11(int); void na11(void) { int nb11(void) { } nb11(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: function definition is not allowed here{{$}}
void na12(void) { int nb12(void) { }; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
