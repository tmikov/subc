// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warning about the size of a parameter written as an array. The expectations are what
// Clang 18 says.
// clang-format off
int i, arr[3];
typedef int T[3];
void s01(int n, int a[3]) { i = sizeof a; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:40: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s02(int n, int a[n]) { i = sizeof (a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s03(int n, int a[]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s04(int n, int (a)[*]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variable length array must be bound in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[*]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: declared here{{$}}
void s05(int n, const int a[const 3]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: sizeof on array function parameter will return size of 'const int *const' instead of 'const int[const 3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: note: declared here{{$}}
void s06(int n, T a) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: sizeof on array function parameter will return size of 'int *' instead of 'T' (aka 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: declared here{{$}}
void s07(int n, const T a, T b[2]) { i = sizeof a + sizeof b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: sizeof on array function parameter will return size of 'const int *' instead of 'const T' (aka 'const int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: sizeof on array function parameter will return size of 'T *' (aka 'int (*)[3]') instead of 'T[2]' (aka 'int[2][3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: note: declared here{{$}}
void s08(int n, int *a, int g(void)) { i = sizeof a + sizeof g; }
void s09(int n, int a[3]) { i = sizeof *a + sizeof a[0] + _Alignof(a) + sizeof(+a) + sizeof &a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:80: error: invalid argument type 'int *' to unary expression{{$}}
void s10(int n, int a[3]) { i = sizeof(__extension__ a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s11(int n, int a[3]) { i = sizeof(int[sizeof a]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s12(int n, int a[3]) { i = sizeof(sizeof a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s13(int n, int a[3], int b[sizeof a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s14(int n, int a[3]) { if (0) i = sizeof a; i = 0 && sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: use of logical '&&' with constant operand{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:56: note: use '&' for a bitwise operation{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:56: note: remove constant to silence this warning{{$}}
void s15(int n, int a[3]) { i = _Generic(sizeof a, default: 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s16(int n, int a[3]) { static int x = sizeof a; enum { E = sizeof a }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: declared here{{$}}
void s17(int n, int a[3]) { struct { int m : sizeof a; } s; int y[] = { [sizeof a] = 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: declared here{{$}}
void s18(int n, int a[-1]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: 'a' declared as an array with a negative size{{$}}
void s19(int n, int a[nope]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
void s20(int n, int a[3], int *a) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: note: declared here{{$}}
void s21(int n, _Atomic int a[3], int b[_Atomic 3]) { i = sizeof a; i = sizeof b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: warning: sizeof on array function parameter will return size of '_Atomic(int) *' instead of '_Atomic(int)[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: note: declared here{{$}}
void s22(int n, int a[1 = 2]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
void s23(int n, int a[n][3], int b[3][n]) { i = sizeof a; i = sizeof b; i = sizeof a[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: sizeof on array function parameter will return size of 'int (*)[3]' instead of 'int[n][3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: sizeof on array function parameter will return size of 'int (*)[n]' instead of 'int[3][n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: note: declared here{{$}}
void s24(int n, int a[n]) { int b[sizeof a]; static int c[sizeof a]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: note: declared here{{$}}
void s25(int n, int a[3]) { i = sizeof(__extension__ (arr + 1)); i = sizeof(_Generic(1, int: a)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: note: declared here{{$}}
void s26(int n, int a[3]) { i = sizeof(__builtin_choose_expr(0, 1, arr + 1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]'{{$}}
void s27(int n, int a[const]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: sizeof on array function parameter will return size of 'int *const' instead of 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s28(int n, int a[static 3]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: sizeof on array function parameter will return size of 'int *' instead of 'int[static 3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s29(int n, int a[static const volatile 3]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: sizeof on array function parameter will return size of 'int *const volatile' instead of 'int[const volatile static 3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s30(int n, int a[restrict static n]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: sizeof on array function parameter will return size of 'int *restrict' instead of 'int[restrict static n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s31(int n, int a[const n]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: sizeof on array function parameter will return size of 'int *const' instead of 'int[const n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
void s32(int n, int a[const *]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: variable length array must be bound in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: sizeof on array function parameter will return size of 'int *const' instead of 'int[const *]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: note: declared here{{$}}
void s33(int n, T a[const n]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: sizeof on array function parameter will return size of 'T *const' (aka 'int (*const)[3]') instead of 'T[const n]' (aka 'int[const n][3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: declared here{{$}}
void s34(int n, __typeof__(n+1) (*a[static n])[4]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: sizeof on array function parameter will return size of 'typeof (n + 1) (**)[4]' (aka 'int (**)[4]') instead of 'typeof (n + 1) (*[static n])[4]' (aka 'int (*[static n])[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: note: declared here{{$}}
void s35(int n, int (*a[const 3])(int b[const 4])) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: sizeof on array function parameter will return size of 'int (**const)(int *const)' instead of 'int (*[const 3])(int *const)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: declared here{{$}}
void s36(int n, int a[const _Atomic 3]) { i = sizeof a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: sizeof on array function parameter will return size of 'int *const' instead of 'int[const 3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
