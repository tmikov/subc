// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A constant bound of an array of arrays of variable length is greater than zero as any other (C11
// 6.7.6.2p1). Clang 18 does not look at it; GCC rejects the negative ones too.
// clang-format off
void f(int n, void *q) {
  int a1[-1][n]; int a2[n][-1]; int a3[-1][2][n]; int a4[-1][-2][n];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:10: error: 'a1' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: 'a2' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: 'a3' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: 'a4' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: error: 'a4' declared as an array with a negative size{{$}}
  int (*p1)[-1][n]; int (*p2)[n][-1][n]; q = (int (*)[-3][n])q;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: 'p1' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: 'p2' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: array size is negative{{$}}
  extern int g(int a[-1][n]); static int (*p3)[-1][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: 'a' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: 'p3' declared as an array with a negative size{{$}}
  int z = sizeof(int[-1][n]); typedef int V[n]; V a5[-1]; typedef V W[-1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: 'a5' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: 'W' declared as an array with a negative size{{$}}
  int a6[0][n]; int a7[1][n]; int a8[1u - 2][n]; int a9[1.0 < 2.0][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: warning: zero size arrays are an extension{{$}}
  int b1[1L << 62][n]; int b2[~0ul][n]; int b3[1L << 60][n]; char b4[1L << 60][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: array is too large (4611686018427387904 elements){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: array is too large (18446744073709551615 elements){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: array is too large (1152921504606846976 elements){{$}}
  char b5[1L << 60][16][n]; char b6[2][1L << 61][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: array is too large (2305843009213693952 elements){{$}}
  enum { NEG = -1 }; int c1[NEG][n]; const int neg = -1; int c2[neg][n];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: 'c1' declared as an array with a negative size{{$}}
}
void g(int n, int a[-1][n], int b[2][n][-1], int c[][-1][n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: 'a' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: 'b' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: 'c' declared as an array with a negative size{{$}}
void h(int n, int a[-1][n], int b[2][n][-1], int c[][-1][n]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: 'a' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: 'b' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: 'c' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}END{{$}}
