// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Arrays of variable length where C11 is followed and Clang 18 is not. For Clang `int[3][n]` is of
// variable length itself, so that its 3 is lost or is not compared. The composite type has the
// constant bounds of either type (6.2.7p3), and arrays of different constant sizes are not
// compatible (6.7.6.2p6), which GCC says of each of these programs too, but for the atomic builtin,
// whose argument it does not look at.
// clang-format off
char *cp; double d; int i;
// The composite type has the constant bounds of both: `int[3][2]` of `int[3][n]` and `int[n][2]`.
void c01(int n, int (*a)[n][2], int (*b)[3][n]) { cp = n ? a : b; cp = n ? b : a; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:54: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][2]'{{$}}
void c02(int n, int (*a)[][2], int (*b)[3][n]) { cp = n ? a : b; cp = n ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][2]'{{$}}
void c03(int n, int (*a)[n][n], int (*b)[3][n]) { cp = n ? a : b; cp = n ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][n]'{{$}}
void c04(int n, int (*a)[n][n], int (*b)[][2]) { cp = n ? a : b; cp = n ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: incompatible pointer types assigning to 'char *' from 'int (*)[n][2]'{{$}}
void c05(int n, int (*a)[3][n][n], int (*b)[n][n][2]) { cp = n ? a : b; cp = n ? b : a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][n][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: warning: incompatible pointer types assigning to 'char *' from 'int (*)[3][n][2]'{{$}}
void c06(int n, int k, int (*p)[3][n], int (*q)[n][2]) { static int x = sizeof *(k ? p : q); }
void c07(int k, int (*p)[3][k], int (*q)[k][2]) { _Static_assert(sizeof *(k ? p : q) == 24, ""); }
void c08(int n, int k, int (*p)[3][n], int (*q)[n][2], int (*)[(sizeof *(k ? p : q) == 24) - 1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: zero size arrays are an extension{{$}}
void merged(int n, int (*p)[3][n]);
void merged(int n, int (*q)[n][2]);
void merged(int n, int (*q)[3][2]);
void merged(int n, int (*q)[4][2]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'merged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: previous declaration is here{{$}}
void merged(int n, int (*q)[3][4]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'merged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:6: note: previous declaration is here{{$}}
// Clang says nothing of these two.
void c14(int n, int (*a)[2][n]); void c14(int n, int (*a)[3][n]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: conflicting types for 'c14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous declaration is here{{$}}
void c15(int n, int (*a)[2][n]); void c15(int n, int (*a)[3][4]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: conflicting types for 'c15'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: previous declaration is here{{$}}
// An argument: `[*]` only for the bounds that are not constant (6.5.2.2p2). Clang has `[*][*]`, and
// says nothing where a constant bound is not that of the argument.
void c16(int n, int (*p)[2][n]); void d16(void) { int y[5][3]; c16(3, &y); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: incompatible pointer types passing 'int (*)[5][3]' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: passing argument to parameter 'p' here{{$}}
void c17(int n, int (*p)[2][n]); void d17(void) { int y[2][3]; c17(3, &y); }
void c18(int n, int (*p)[2][n], int (*q)[3][n]) { c18(n, q, p); c18(n, p, q); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: incompatible pointer types passing 'int (*)[3][n]' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: passing argument to parameter 'p' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: warning: incompatible pointer types passing 'int (*)[2][n]' to parameter of type 'int (*)[3][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: note: passing argument to parameter 'q' here{{$}}
void c19(int n, int (*p)[2][n], int (*q)[n][n]) { c19(n, q, p); }
void c20(int n, int (*a)[2][n]) { c20(1, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: passing argument to parameter 'a' here{{$}}
void c21(int (*a)[2][*], int (*b)[*][2]); void d21(int (*a)[3][3]) { c21(a, a); c21(&d, &d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: warning: incompatible pointer types passing 'int (*)[3][3]' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: warning: incompatible pointer types passing 'int (*)[3][3]' to parameter of type 'int (*)[*][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: passing argument to parameter 'b' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:16: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:89: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[*][2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:32: note: passing argument to parameter 'b' here{{$}}
void c22(int n) { typedef int V[n]; void e22(V (*b)[2]); e22(&d); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: incompatible pointer types passing 'double *' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: note: passing argument to parameter 'b' here{{$}}
void c23(int n, int (*q)[2][n], int (*r)[3][3]) { __atomic_store_n(&q, r, 0); q = r; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: incompatible pointer types passing 'int (*)[3][3]' to parameter of type 'int (*)[2][*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:81: warning: incompatible pointer types assigning to 'int (*)[2][n]' from 'int (*)[3][3]'{{$}}
// The type of a parameter `int a[n]` is `int *` (6.7.6.3p7), so that these are valid. Clang takes
// `__typeof__(a)` for variably modified and rejects each.
void c24(int n, int a[n]) { extern __typeof__(a) shared; cp = shared; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: incompatible pointer types assigning to 'char *' from 'typeof (a)' (aka 'int *'){{$}}
void c25(int n, int a[n]) { struct S { __typeof__(a) m; } s; cp = s.m; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: incompatible pointer types assigning to 'char *' from 'typeof (a)' (aka 'int *'){{$}}
void c26(int n, int a[n]) { __typeof__(&a) e26(void); cp = e26(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: incompatible pointer types assigning to 'char *' from 'typeof (&a)' (aka 'int **'){{$}}
// CHECK-NEXT: {{^}}END{{$}}
