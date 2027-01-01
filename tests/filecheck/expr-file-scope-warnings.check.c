// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The warnings about what the expressions of initializers and types at file scope do: those of the
// same expressions in a function body, but given at once, as nothing runs later.
// clang-format off
struct S { int a[2]; int m : 3; } s, *ps; _Atomic(struct { int m; }) as;
struct T { signed char c; short h; };
extern int i, n, arr[4], mat[2][3], *p;
int f1(int), f2(int, int), fvar(int, ...);
extern char c; extern signed char sc; extern long l; extern short h;

// The operands of an operator are checked after the operator, those of a call too.
int a01 = arr[5] / 0;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: error: initializer element is not a compile-time constant{{$}}
int a02 = (0, arr[5]) << 40;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:23: error: initializer element is not a compile-time constant{{$}}
int a03 = arr[5] + arr[6];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: error: initializer element is not a compile-time constant{{$}}
int a04 = arr[5]++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: initializer element is not a compile-time constant{{$}}
int a05 = -arr[6] % 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: initializer element is not a compile-time constant{{$}}
int a06 = i = arr[5];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: initializer element is not a compile-time constant{{$}}
int a07 = (arr[5] <<= 32);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: initializer element is not a compile-time constant{{$}}
int a08 = f1(arr[5]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int a09 = f2(1, arr[6]) + fvar(1, arr[7], arr[8]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:25: error: initializer element is not a compile-time constant{{$}}
int a10 = f1(&arr[5] - &arr[4]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-54]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int a11 = !arr[5] || arr[6] < 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: error: initializer element is not a compile-time constant{{$}}
int *a12 = &arr[5];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:1: note: array 'arr' declared here{{$}}
int *a13 = &arr[4];
int a14 = i ? arr[9] : arr[10];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: array index 10 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}

// What `_Generic` and `__builtin_choose_expr` select, and `__extension__`, looked through.
int b01 = (_Generic(1, int: arr))[5];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int b02 = (__extension__ arr)[6];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int b03 = (__builtin_choose_expr(1, arr, p))[7];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
char b04 = _Generic(1, int: 300);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
char b05 = __extension__ 301;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}
int b06 = (_Generic(1, int: i + 1), 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: initializer element is not a compile-time constant{{$}}
int b07 = (__builtin_choose_expr(1, i + 1, i), 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: initializer element is not a compile-time constant{{$}}
int b08 = (_Generic(1, int: (void)i), 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer element is not a compile-time constant{{$}}
_Bool b09 = _Generic(1, int: arr);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: address of array 'arr' will always evaluate to 'true'{{$}}

// A constant converted in braces, to a character type and to another.
char c01[2] = {200};
char c02 = 200;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: implicit conversion from 'int' to 'char' changes value from 200 to -56{{$}}
char c03 = {200};
signed char c04[2] = {200, 256};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: implicit conversion from 'int' to 'signed char' changes value from 256 to 0{{$}}
struct T c05 = {200, 40000};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: implicit conversion from 'int' to 'short' changes value from 40000 to -25536{{$}}
struct T c06 = {.c = 200, .h = 40000};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: implicit conversion from 'int' to 'short' changes value from 40000 to -25536{{$}}
struct T c07[2] = {{200}, {[0].c = 200}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: array designator cannot initialize non-array type 'struct T'{{$}}
int c08 = (signed char){200};
int c09 = (signed char[2]){200, 256}[0];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: implicit conversion from 'int' to 'signed char' changes value from 256 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
unsigned char c10[2] = {[1] = -1, 255};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: excess elements in array initializer{{$}}
signed char c11[2][2] = {200, 201, 202, 203};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: implicit conversion from 'int' to 'signed char' changes value from 203 to -53{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: implicit conversion from 'int' to 'signed char' changes value from 202 to -54{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: implicit conversion from 'int' to 'signed char' changes value from 201 to -55{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56{{$}}
signed char c12 = (signed char)200;
signed char c13[1] = {1 ? 200 : 1};
int c14 = (sc = 200);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}

// The width of a compound shift is that of the object.
int d01 = (c <<= 9);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int d02 = (c <<= 8);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int d03 = (c <<= 7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int d04 = (h >>= 16);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
long d05 = (l <<= 63);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: initializer element is not a compile-time constant{{$}}
long d06 = (l <<= 64);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: initializer element is not a compile-time constant{{$}}
int d07 = sizeof(int[c <<= 9]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}

// An assignment is an operator for the overflows in it.
int e01 = i = 2147483647 + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int e02 = i += 2147483647 + 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int e03 = i = arr[0] = 2147483647 + 4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: overflow in expression; result is -2147483645 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int e04 = 1 + (i = 2147483647 + 5);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int e05 = ((i = 2147483647 + 6), 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483643 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: initializer element is not a compile-time constant{{$}}
int e06 = f1(i = 2147483647 + 7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: overflow in expression; result is -2147483642 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}

// The bounds of a sizeof run if its type is variably modified; no other bound does, nor a constant
// expression.
int g01 = sizeof(int[(i, i)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int g02 = sizeof(int[i / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int g03 = sizeof(int[1 ? 3 : 1 / 0]);
int g04 = sizeof(int[i / 0][i << 40]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int g05 = sizeof(int[(i, i / 0)][3][(i, i << 41)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:11: error: initializer element is not a compile-time constant{{$}}
int g06 = sizeof(int (*(*)[i << 40])[i / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: shift count >= width of type{{$}}
int g07 = sizeof(int[i = 5000000000]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int g08 = sizeof(int[i = 1.5]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int g09 = _Alignof(int[i / 0]);
int g10 = sizeof(int[as.m]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int g11 = sizeof(int[2147483647 + 1 + i]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int g12 = sizeof(int[i][arr[5]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-211]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int g13 = sizeof(struct { int m : 1 ? 2 : 1 << 33; });
int *g14 = (int (*)[1 ? 3 : 1 / 0])0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'int (*)[3]'{{$}}
int g15 = sizeof(int[i / 0]) / 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int g16 = sizeof(sizeof(int[i / 0]));
int g17 = sizeof(int[i / 0 + (2147483647 + 1)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int g18 = sizeof(int[i / 0 + (2147483647 + 1)][i << 32]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: initializer element is not a compile-time constant{{$}}

// The operand of a sizeof runs if its type is that of an array of variable length.
void h01(int n, int (*v)[n], int a[sizeof(v[i++])]);
void h02(int n, int (*v)[n], int a[sizeof(v[i / 0])]);
void h03(int n, int (*v)[3][n], int a[_Alignof(v[i++])]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int h04 = sizeof(i / 0);
int h05 = sizeof((i, 1));
int h06 = sizeof(((int (*)[i])arr)[i / 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int h07 = sizeof(((int (*)[i])arr)[(i, i << 32)]) + i % 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: initializer element is not a compile-time constant{{$}}
int h08 = sizeof(((int (*)[3])arr)[i / 0]);
int h09 = sizeof(((int (*)[i])arr)[i++]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int h10 = _Alignof(((int (*)[i])arr)[i++]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int h11 = sizeof(((int (*)[3])arr)[i++]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: expression with side effects has no effect in an unevaluated context{{$}}
int h12 = sizeof(((int (*)[i])arr)[0][i / 0]);

// One sizeof in another: what is in the inner one waits for the outer one.
int k01 = sizeof(int[(i, 2) + sizeof(int[3])][i % 0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: initializer element is not a compile-time constant{{$}}
int k02 = sizeof(int[sizeof(((int (*)[i])arr)[i / 0])]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int k03 = sizeof(sizeof(int[(i, i)]));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: left operand of comma operator has no effect{{$}}
int k04 = sizeof(int[(i, i)]) + sizeof(int[(n, n)]) / 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:11: error: initializer element is not a compile-time constant{{$}}
int k05 = sizeof(int[(n, n)][sizeof(((int (*)[i])arr)[0])]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}

// With an error in or after the bound.
int l01 = sizeof(int[(i, i) + nothing]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'nothing'{{$}}
int l02 = sizeof(int[i / 0 + nothing]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nothing'{{$}}
int l03 = sizeof(int[(i, i)][nothing]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'nothing'{{$}}
int l04 = sizeof(int[(i, i)][s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: size of array has non-integer type 'struct S'{{$}}
int l05 = i / 0 + sizeof(int[i % 0][nothing]) + n / 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: use of undeclared identifier 'nothing'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: warning: division by zero is undefined{{$}}

// The other constant expressions in an initializer do not run either.
int m01[3] = {[1 ? 0 : 1 / 0] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: division by zero is undefined{{$}}
int m02 = sizeof(enum { M02 = 1 ? 1 : 1 / 0 });
int m03 = __builtin_choose_expr(1 ? 1 : 1 / 0, 2, 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: division by zero is undefined{{$}}
int m04 = sizeof(struct { _Alignas(1 ? 8 : 1 << 33) int m; });
int m05 = sizeof(struct { _Static_assert(1 ? 1 : 1 % 0, ""); int m; });
int m06 = __builtin_offsetof(struct T, h) + (1 ? 1 : 1 / 0);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: division by zero is undefined{{$}}
int m07[2] = {[0 ... 1] = sizeof(int[1 ? 2 : 1 / 0]) + (i = 2147483647 + 8)};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: multiple unsequenced modifications to 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: warning: overflow in expression; result is -2147483641 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: overflow in expression; result is -2147483641 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: initializer element is not a compile-time constant{{$}}
int m08[2] = {[0 ... 1] = sizeof(int[(i, i / 0)])};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: initializer element is not a compile-time constant{{$}}
void *m09 = (enum { M09 = 1 ? 1 : 1 / 0 } *)0;
void *m10 = (struct { int m : 1 ? 2 : 1 << 33; } *)0;

// A subscript is pointed at where its array or pointer is written, also in the brackets.
enum E1 { E10 } e1[2]; enum E2 { E20 } e2; struct { enum E1 e[2]; } es;
int n01 = (e2 = e1[1], 1), n02 = (e2 = 1[e1], 1), n03 = (e2 = 1[es.e], 1), n04 = (e2 = 1[(e1)], 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: implicit conversion from enumeration type 'enum E1' to different enumeration type 'enum E2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: implicit conversion from enumeration type 'enum E1' to different enumeration type 'enum E2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:65: warning: implicit conversion from enumeration type 'enum E1' to different enumeration type 'enum E2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:90: warning: implicit conversion from enumeration type 'enum E1' to different enumeration type 'enum E2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:95: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}END{{$}}
