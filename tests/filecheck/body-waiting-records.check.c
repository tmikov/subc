// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// In a structure or union defined in a function body the warnings about what the program does do not
// wait for the end of the body, but in an enumeration they do.

extern int i, n, arr[4]; extern void *q; int f1(char);
void f(void) {
  i = 1 / 0; (void)sizeof(struct { int q[(i, 2)]; });
}
// CHECK: {{^}}{{.*}}:[[@LINE-2]]:43: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: division by zero is undefined{{$}}
void f2(void) {
  i = 1 / 0; (void)sizeof(struct { int m : (1, 2); });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
void f3(void) {
  i = 1 / 0; (void)sizeof(struct { _Static_assert((1, 2), ""); int a; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
void f4(void) {
  i = 1 / 0; (void)sizeof(struct { _Alignas(1 ? 8 : (1, 2)) int a; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
void f5(void) {
  i = 1 / 0; (void)sizeof(struct { enum { E5 = (1, 2) } a; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
void f6(void) {
  i = 1 / 0; (void)sizeof(enum { E6 = (1, 2) });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: left operand of comma operator has no effect{{$}}
void f7(void) {
  i = 1 / 0; (void)sizeof(struct { int m : sizeof(int[i / 0]); });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: division by zero is undefined{{$}}
void f8(void) {
  i = 1 / 0; (void)sizeof(struct { struct { int m : (1, 2); } s; int m2 : (1, 2); }); (void)(1, i);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:94: warning: left operand of comma operator has no effect{{$}}
void f9(void) {
  i = 1 / 0; (void)sizeof(struct { int (*m)[sizeof(int[arr[5]])]; int m2: sizeof(int[f1(300)]); int m3 : sizeof((int[]){[0 ... 1] = 5000000000}); int m4 : 1 ? 2 : (char[]){[0 ... 1] = 300}[0]; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: division by zero is undefined{{$}}
void f10(void) {
  i = 1 / 0; (void)sizeof(enum { E10 = sizeof(struct { int m : (1, 2); }) + (0, 0) });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:78: warning: left operand of comma operator has no effect{{$}}
void f11(void) {
  i = 1 / 0; (void)sizeof(int[sizeof(struct { int m : (1, 2); }) + i / 0]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:70: warning: division by zero is undefined{{$}}
void f12(void) {
  i = 1 / 0; (void)sizeof(int[sizeof(struct { int m : sizeof(int[(i, i)]); }) + (i, n)]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:82: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:82: warning: left operand of comma operator has no effect{{$}}
void f13(int (*vp)[n]) {
  i = 1 / 0; (void)sizeof(vp[sizeof(union { int m : (1, 2); }) + i / 0]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: warning: division by zero is undefined{{$}}
void f14(void) {
  i = 1 / 0; (void)sizeof(struct { int a; } __attribute__((aligned((1, 8))))); (void)sizeof(struct __attribute__((aligned((2, 8)))) { int a; });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:123: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:124: warning: left operand of comma operator has no effect{{$}}
void f15(void) {
  i = 1 / 0; (void)sizeof(enum { E15 = 1 } __attribute__((aligned((1, 8))))); (void)sizeof(struct { int a __attribute__((aligned((2, 8)))); });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:131: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:130: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:68: warning: left operand of comma operator has no effect{{$}}
void f16(int (*vp)[n]) {
  i = 1 / 0; (void)sizeof(vp[sizeof(union { enum { E16 = sizeof(int[i / 0]) } a; }) + i / 0]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: warning: division by zero is undefined{{$}}

// An argument of an attribute is a constant expression, wherever it is.
int a1 __attribute__((aligned(1 / 0)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: division by zero{{$}}
int a2 __attribute__((aligned(sizeof(int[i / 0]))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: 'aligned' attribute requires integer constant{{$}}
struct __attribute__((aligned(8 << 40))) A { int a; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: requested alignment is not a power of 2{{$}}
struct A2 { int a __attribute__((aligned(arr[5]))); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: note: cannot refer to element 5 of array of 4 elements in a constant expression{{$}}
void attributes(void) {
  (void)sizeof(struct __attribute__((aligned((2, 8)))) A2 { int a; });
  (void)sizeof(struct __attribute__((aligned(1 / 0))) { int a; });
  (void)sizeof(int __attribute__((aligned((2, 8)))) [n]);
  (void)sizeof(int __attribute__((aligned((1 / 0)))) [n]);
  (void)sizeof(int [n] __attribute__((aligned((1 / 0)))));
  (void)sizeof(int [n] __attribute__((aligned((1, 1)))));
  (void)(int __attribute__((aligned((1, 1)))))1;
  (void)(int __attribute__((aligned((1 / 0)))))1;
  (void)(int __attribute__((aligned(sizeof(int[1 / 0])))))1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:46: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:46: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:48: note: division by zero{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:35: warning: 'aligned' attribute ignored when parsing type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:35: warning: 'aligned' attribute ignored when parsing type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:15: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:15: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:29: warning: 'aligned' attribute ignored when parsing type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:29: warning: 'aligned' attribute ignored when parsing type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:29: warning: 'aligned' attribute ignored when parsing type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:47: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:44: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:38: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:50: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}END{{$}}
