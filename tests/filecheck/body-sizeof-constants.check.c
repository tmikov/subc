// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// More of what is built again in `sizeof`: what stays a constant expression, and what is in no
// operand that runs.

extern int i, n, arr[4];
extern void *q;
extern volatile int v;
extern int *u(int);

// The body of a structure in the operand is not built again.
void definitions(void) {
  (void)sizeof(struct { int m : 1 ? 2 : (3, 4); }[n]);
  (void)sizeof(enum { E1 = 1 ? 2 : (3, 4) }[n]);
}
// CHECK: {{^}}{{.*}}:[[@LINE-3]]:42: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: left operand of comma operator has no effect{{$}}

// The bounds of constant length are constant expressions the second time too.
void constant_bounds(void) {
  (void)sizeof(int (*[1 ? 2 : (3, 4)])[n]);
  (void)sizeof(int (*[1 ? 2 : (3, 4)])[4]);
  (void)sizeof(int (*[1 ? 2 : 2147483647 + 1])[n]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: left operand of comma operator has no effect{{$}}

// An index out of bounds is that of the whole bound, which is in the context of the type name.
void indices(void) {
  (void)(int (*)[sizeof(int[arr[5]])])q;
  (void)sizeof(int[arr[5]]);
  (void)sizeof(int[sizeof(int[arr[5]])]);
  (void)sizeof(int[arr[5]][n]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:31: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:1: note: array 'arr' declared here{{$}}

// Not evaluated either time, but checked for overflows.
void overflows(void) {
  (void)_Alignof(int[n + (2147483647 + 1)]);
  (void)sizeof(int[n + _Alignof(int[n + (2147483647 + 2)])]);
  (void)sizeof(int[n + _Alignof(int[n + arr[5]])]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:1: note: array 'arr' declared here{{$}}

// The other warnings about unused values.
void unused(void) {
  (void)sizeof(int[(v, n)]);
  (void)(int (*)[sizeof(int[(v, n)])])q;
  (void)sizeof((v, n));
  (void)sizeof(int[(u(n), n)]);
  (void)sizeof(int[(i < 1, n)]);
  (void)(int (*)[sizeof(int[(i < 1, n)])])q;
  (void)sizeof((i < 1, n));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: relational comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:32: warning: relational comparison result unused{{$}}

// Elements of a range, whose warnings are kept once.
void ranges(int (*vp)[n]) {
  (void)sizeof(((int[]){[0 ... 1] = 1 / 0})[0]);
  (void)sizeof(vp[((int[]){[0 ... 1] = 1 / 0})[0]]);
  (void)(int (*)[sizeof(vp[((int[]){[0 ... 1] = 1 / 0})[0]])])q;
  (void)sizeof(((int[]){[0 ... 1] = 5000000000})[0]);
  (void)sizeof(int[((int[]){[0 ... 1] = 5000000001})[0] + n]);
  (void)(int (*)[sizeof(int[((int[]){[0 ... 1] = 5000000002})[0] + n])])q;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: warning: implicit conversion from 'long' to 'int' changes value from 5000000001 to 705032705{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: warning: implicit conversion from 'long' to 'int' changes value from 5000000001 to 705032705{{$}}

// A type name with an error runs nothing.
void errors(int (*vp)[n]) {
  (void)sizeof(int (*(*)[i / 0])[-1]);
  (void)sizeof(int[none][i / 0]);
  (void)sizeof(int[i / 0][none]);
  (void)sizeof(int[none + 5000000000][n]);
  (void)sizeof(struct none[i / 0]);
  (void)sizeof(int (*(*)(int [i / 0], struct none[2]))[n]);
  (void)sizeof(vp[(long)(int (*(*)[i / 0])[-1])q]);
  (void)sizeof(vp[(long)(int (*(*)[(i, 1)])[-1])q]);
  (void)sizeof(int[none][(i, 1)]);
  (void)sizeof(vp[(long)(int (*(*)(int [i / 0], none))[4])q]);
  (void)sizeof(vp[(long)(int (*(*)(none, int [i / 0]))[4])q]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:34: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:20: error: use of undeclared identifier 'none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:27: error: use of undeclared identifier 'none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:20: error: use of undeclared identifier 'none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:27: error: array has incomplete element type 'struct none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:23: note: forward declaration of 'struct none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:50: error: array has incomplete element type 'struct none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:23: note: forward declaration of 'struct none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:44: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:45: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:20: error: use of undeclared identifier 'none'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:49: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:42: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:33: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:37: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:27: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:43: warning: division by zero is undefined{{$}}

// A type under pointers, arrays and functions; what `typeof` gives in parameters.
void derived(int (*vp)[n]) {
  (void)sizeof(int (*(*[2])(void))[i / 0]);
  (void)sizeof(int (*(*)(__typeof__(vp[i / 0]) *))[n]);
  (void)sizeof(int (*(*)(__typeof__(vp[(i, 0)]) *))[n]);
  (void)(int (*)[sizeof(int (*(*)(int [i / 0]))[n])])q;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: warning: division by zero is undefined{{$}}

// The value of the bound of an array of arrays of variable length counts for its compatibility.
void rows(int (*a)[3][3]);
void compatible(void) {
  rows((int (*)[3][n])q);
  rows((int (*)[2][n])q);
  rows((int (*)[0][n])q);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: warning: incompatible pointer types passing 'int (*)[2][n]' to parameter of type 'int (*)[3][3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:17: note: passing argument to parameter 'a' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: warning: incompatible pointer types passing 'int (*)[0][n]' to parameter of type 'int (*)[3][3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:17: note: passing argument to parameter 'a' here{{$}}

// A type name that does not run is built again in the context around its operator, with the operand
// that is around that; an expression is not evaluated then either.
extern int j;
extern int f1(char);
void around(int (*vp)[n]) {
  (void)sizeof(vp[_Alignof(int[arr[5]])]);
  (void)sizeof(vp[_Alignof(int (*[2])[arr[5]])]);
  (void)sizeof(vp[_Alignof(int (*[(i , 1)])[arr[5]])]);
  (void)sizeof(vp[((int[2]){1, _Alignof(int (*)[arr[5]])})[0]]);
  (void)sizeof(int[((int[2]){1, _Alignof(int (*)[arr[5]])})[0]]);
  (void)sizeof(int[((int[2]){1, _Alignof(int [arr[5]])})[0]]);
  (void)sizeof(int[f1(_Alignof(int [arr[5]]))]);
  (void)sizeof(int[((int[2]){1, _Alignof(int [arr[5]])})[i]]);
  (void)sizeof(vp[sizeof(int (*)(int [arr[5]]))]);
  (void)sizeof(vp[_Alignof(vp[arr[5]])]);
  (void)sizeof(vp[_Alignof(sizeof(vp[arr[5]]))]);
  (void)_Alignof(int[_Alignof(int[arr[5]])]);
  (void)_Alignof(int[sizeof(int[_Alignof(int[arr[5]])])]);
  (void)sizeof(int[_Alignof(int[(i, i / 0)])]);
  (void)sizeof(int[_Alignof(sizeof(int[(i, i / 0)]))]);
  (void)sizeof(vp[sizeof(int (*)(int [2147483647 + 1]))]);
  (void)sizeof(vp[_Generic((int (*)[arr[5]])0, default: 1)]);
  (void)sizeof(vp[_Alignof(int[sizeof(int[arr[5]])])]);
  (void)sizeof(vp[_Alignof(__typeof__(int[arr[5]]))]);
  (void)sizeof(vp[_Alignof(__typeof__(vp[arr[5]]))]);
  (void)sizeof(vp[_Alignof(__typeof__((*vp)[arr[5]]))]);
  (void)sizeof(vp[_Alignof(__typeof__((int (*)[arr[5]])q))]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:19: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:19: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:20: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:50: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:39: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:32: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-165]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:39: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-167]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:36: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:45: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-170]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:36: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:49: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-173]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:50: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-175]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:47: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-177]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:37: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-179]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:47: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-181]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:39: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-183]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:34: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:41: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:37: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-187]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:43: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-189]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:43: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-191]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:48: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-193]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
