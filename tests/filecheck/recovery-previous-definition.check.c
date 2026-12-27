// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A redeclaration after an object whose initializer has an error: the object is still `previous
// definition`, whatever was left of the initializer. The diagnostics are Clang 18's.

int i[2];

int *a1 = 1 +; int a1;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a1' with a different type: 'int' vs 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: previous definition is here{{$}}
int a2 = i[1]; double a2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a2' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a3 = i[1]; int a3 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a4 = i[1]; int a4(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a4' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a5 = i[1]; typedef int a5;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: redefinition of 'a5' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a6 = i[1]; enum { a6 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a7 = i[1]; static int a7;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: static declaration of 'a7' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
static int a8 = i[1]; int a8;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: non-static declaration of 'a8' follows static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: previous definition is here{{$}}
static int a9 = 1 +; int a9;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: non-static declaration of 'a9' follows static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: previous definition is here{{$}}
int b1 = 1 +; static int b1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: static declaration of 'b1' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int b2 = 1 +; _Thread_local int b2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: thread-local declaration of 'b2' follows non-thread-local declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int b3 = 1 +; int b3[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: redefinition of 'b3' with a different type: 'int[2]' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int b4 = {1 +}; double b4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'b4' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int b5[] = 1 +; double b5;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'b5' with a different type: 'double' vs 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
struct Inc b6 = 1 +; double b6;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: variable has incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct Inc'{{$}}
int b7 = ; double b7;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: redefinition of 'b7' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}

// Of a redefinition too.
int c1 = 1; int c1 = 2; static int c1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: redefinition of 'c1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: static declaration of 'c1' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: note: previous definition is here{{$}}
int c2 = 1; int c2 = 1 +; double c2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: redefinition of 'c2' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous definition is here{{$}}
int c3 = 1; int c3 = 2; int c3 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: redefinition of 'c3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of 'c3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}

// With `extern` it is one only if it has an initializer.
extern int d1 = 1 +; double d1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: redefinition of 'd1' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: previous declaration is here{{$}}
extern int d2 = i[1]; double d2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: 'extern' variable has an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: redefinition of 'd2' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:12: note: previous definition is here{{$}}
extern int d3 = (1 = 2); extern double d3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: 'extern' variable has an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: redeclaration of 'd3' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:12: note: previous definition is here{{$}}
extern int d4 = 3; static int d4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: 'extern' variable has an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: static declaration of 'd4' follows non-static declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: previous definition is here{{$}}
extern int d5; double d5;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: redefinition of 'd5' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: note: previous declaration is here{{$}}

// Not a definition.
int e1(void) = 1; int e1(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: illegal initializer (only variables can be initialized){{$}}
typedef int e2 = 1; double e2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: illegal initializer (only variables can be initialized){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: redefinition of 'e2' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: previous definition is here{{$}}
int e3 = 1 +; int e3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
