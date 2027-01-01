// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What Clang's evaluator knows of the address of an array of variable length, whose size is zero
// for it and whose alignment is that of a large array: whether it is that of another object is not
// known, and that it is aligned to 16 bytes is, on x86-64. The diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
int a01(int n) { char b[n], c[4]; if (b == c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: warning: non-void function does not return a value in all control paths{{$}}
int a02(int n) { char b[n], c[4]; if (b != c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: array comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: warning: non-void function does not return a value in all control paths{{$}}
int a03(int n) { char b[n], c[4]; if (b == c + 1) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: non-void function does not return a value in all control paths{{$}}
int a04(int n) { char b[n], c[4]; if (b + 1 == c + 1) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: non-void function does not return a value in all control paths{{$}}
int a05(int n) { char b[n], c[n]; if (b != c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: array comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: warning: non-void function does not return a value in all control paths{{$}}
int a06(int n) { char b[3][n], c[4]; if (b == (void *)c) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: warning: non-void function does not return a value in all control paths{{$}}
int a07(int n) { char b[n]; if (b == (void *)0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: comparison of array 'b' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: warning: non-void function does not return a value{{$}}
int a08(int n) { char b[n]; if (&b[1] == b) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: non-void function does not return a value{{$}}

int b01(int n) { char b[n]; if (__builtin_is_aligned(b, 16)) return 1; }
int b02(int n) { char b[n]; if (__builtin_is_aligned(b, 32)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: non-void function does not return a value in all control paths{{$}}
int b03(int n) { char b[3][n]; if (__builtin_is_aligned(b, 16)) return 1; }
int b04(int n) { char b[n][3]; if (__builtin_is_aligned(b, 16)) return 1; }
int b05(void) { char b[16]; if (__builtin_is_aligned(b, 16)) return 1; }
int b06(void) { char b[15]; if (__builtin_is_aligned(b, 16)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: non-void function does not return a value in all control paths{{$}}
// CHECK-NEXT: END
