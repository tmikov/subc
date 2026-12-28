// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The operand of a `sizeof` that runs, at file scope: see body-sizeof-operands.check.c.

extern int i, n, *p;
extern void *q;

int x1 = sizeof(int[1 ? 2 : 1 / 0][i]);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:31: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: initializer element is not a compile-time constant{{$}}
int x2 = sizeof(__typeof__(int[i])[1 ? 2 : 1 / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: initializer element is not a compile-time constant{{$}}
int x3 = sizeof(int[i][1 ? 2 : 1 / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
int x4 = sizeof(__typeof__(p[i / 0]));
int x5 = sizeof(int[i][sizeof(int[_Generic(i / 0, int: 1)])]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: initializer element is not a compile-time constant{{$}}
int x6 = sizeof(int[(1, 2)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int x7 = _Alignof(int[(1, 2)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: left operand of comma operator has no effect{{$}}
int x8 = _Alignof(int[sizeof(int[(i, n / 0)])]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: left operand of comma operator has no effect{{$}}
int x9 = sizeof(int (*(*)(int [i << 40]))[i / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: shift count >= width of type{{$}}
enum { E1 = sizeof(int[i / 0]) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: expression is not an integer constant expression{{$}}
struct S1 { int m : sizeof(int[i / 0]); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expression is not an integer constant expression{{$}}
int a1[sizeof(int[i / 0])];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: variable length array declaration not allowed at file scope{{$}}

// The value of the bound of an array of arrays of variable length is checked as any other, not by
// Clang.
int b1[-3][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: 'b1' declared as an array with a negative size{{$}}
int b2[sizeof(int[-3][n])];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: array size is negative{{$}}
int b3[0][(int)2.5];
int b4[-3][(int)2.5];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: 'b4' declared as an array with a negative size{{$}}
struct S2 { int m[-3][n]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'm' declared as an array with a negative size{{$}}
void f(int m[4][-3][n], int o[-3][n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: 'm' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: 'o' declared as an array with a negative size{{$}}

// A constant bound stays a constant expression when it is built again.
extern int arr[4];
int c1 = sizeof(int (*[sizeof(int[4]) + (1 ? 2 : sizeof(int[arr[5]]))])[n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int c2 = sizeof(int (*[sizeof(int[4]) + (1 ? 2 : (5, sizeof(int[i / 0])))])[n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:10: error: initializer element is not a compile-time constant{{$}}
int c3 = sizeof(int (*[1 ? 2 : (3, 4)])[n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}END{{$}}
