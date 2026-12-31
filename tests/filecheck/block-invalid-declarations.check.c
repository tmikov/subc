// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is said, and what is not, of a name once a declaration of it in a block is wrong; an array
// called, of storage class register too.
// clang-format off
void f1(void) { extern char *b1; b1(1); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:36: error: called object type 'char *' is not a function or function pointer{{$}}
void f2(void) { extern char *b2, b2[]; } void g2(void) { b2(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redeclaration of 'b2' with a different type: 'char[]' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: warning: use of out-of-scope declaration of 'b2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: error: called object type 'char *' is not a function or function pointer{{$}}
void f3(void) { extern char *b3; extern char b3[]; } void g3(void) { b3(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: redeclaration of 'b3' with a different type: 'char[]' vs 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: use of out-of-scope declaration of 'b3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:72: error: called object type 'char *' is not a function or function pointer{{$}}
void f4(void) { extern char *b4; } void g4(void) { b4(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: use of out-of-scope declaration of 'b4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: called object type 'char *' is not a function or function pointer{{$}}
void f5(void) { extern char *b5 = 0; } void g5(void) { b5(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: use of out-of-scope declaration of 'b5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: note: previous declaration is here{{$}}
void f6(void) { extern char *b6 = 0; b6(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
void f7(void) { extern int b7[2]; b7(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: called object type 'int[2]' is not a function or function pointer{{$}}
void f8(void) { extern long b8(int); } void g8(void) { b8(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: use of out-of-scope declaration of 'b8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: 'b8' declared here{{$}}
void f9(void) { extern char *b9; } void g9(void) { b9(1); (void)b9; b9(2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: use of out-of-scope declaration of 'b9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: called object type 'char *' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: called object type 'char *' is not a function or function pointer{{$}}
void f10(void) { long a10[3] = 0, a10[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: redefinition of 'a10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: previous definition is here{{$}}
void f11(void) { long a11[3] = 0; long a11[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: redefinition of 'a11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: previous definition is here{{$}}
void f12(void) { long a12[3]; long a12[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: redefinition of 'a12'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: previous definition is here{{$}}
void f13(void) { long a13[3], a13[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: redefinition of 'a13'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: previous definition is here{{$}}
void f14(void) { long a14[3] = 0, c14 = c14(1), a14[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: called object type 'long' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: redefinition of 'a14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: note: previous definition is here{{$}}
void f15(void) { register long a15[2]; a15(1); a15[0]; *a15; (void)a15; if (a15) ; a15 + 1; a15 == 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: called object type 'long[2]' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:77: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:82: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:82: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:84: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:93: error: address of register variable requested{{$}}
void f16(void) { register struct { int m[2]; } a16; a16.m(1); a16.m[0]; *a16.m; (void)a16.m; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: called object type 'int[2]' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}END{{$}}
