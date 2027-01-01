// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The warnings about what a function does when it runs wait for its closing brace: they come after
// every other diagnostic of the body, in the order they arose, with their notes. An error, in the
// function or before it, changes nothing of that.
// clang-format off
struct S { int a[2]; int m : 3; } s, *ps; _Atomic(struct { int m; }) as;
extern int arr[4], mat[2][3], *p;
int f1(int), f2(int, int), fvar(int, ...), old();
long l; char c; float fl; unsigned u; _Bool b;

// Each of them, before what is given at once.
void a01(int i) { i = i << 40; i = 1.5; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:36: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: shift count >= width of type{{$}}
void a02(int i) { i = i >> -1; i = 3 << 31; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: signed shift result (0x180000000) requires 34 bits to represent, but 'int' only has 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: shift count is negative{{$}}
void a03(int i) { i = -1 << 1; i = 2147483647 + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: shifting a negative signed value is undefined{{$}}
void a04(int i) { i = i / 0; s.m = 9; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: division by zero is undefined{{$}}
void a05(int i) { i %= 0; b = &i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: address of 'i' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: remainder by zero is undefined{{$}}
void a06(int i) { i = arr[5]; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:1: note: array 'arr' declared here{{$}}
void a07(int i) { arr[-1] = i; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: array index -1 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:1: note: array 'arr' declared here{{$}}
void a08(int i) { c = 300; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
void a09(int i) { fl = 16777217; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216{{$}}
void a10(int i) { i, i = 1; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: left operand of comma operator has no effect{{$}}
void a11(int i) { i = __atomic_load_n((int *)0, 0); i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: null passed to a callee that requires a non-null argument{{$}}
void a12(int i, __builtin_va_list ap) { __builtin_va_arg(ap, char); i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: warning: second argument to 'va_arg' is of promotable type 'char'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
int a13(int i) { i = 1 << 33; return 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: shift count >= width of type{{$}}

// The order they arose in, and the notes with them.
void b01(int i) {
  i = i << 40;
  arr[4] = mat[2][3];
  if (i / 0) { i = s.a[2]; } else { c = 1000; }
  while (i) i, i = i % 0;
  i = 1.5;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:3: warning: array index 4 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:12: warning: array index 3 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:1: note: array 'mat' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:12: warning: array index 2 is past the end of the array (that has type 'int[2][3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-62]]:1: note: array 'mat' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:20: warning: array index 2 is past the end of the array (that has type 'int[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:12: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:41: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:22: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:13: warning: left operand of comma operator has no effect{{$}}
int b02(int i) { return i, arr[7]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-72]]:1: note: array 'arr' declared here{{$}}
void b03(int i) { return i, (void)0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: left operand of comma operator has no effect{{$}}
void b04(int i) { return arr[5], (void)0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:1: note: array 'arr' declared here{{$}}

// The operands of an operator are checked after the operator, those of a call too.
void c01(int i) { i = arr[5] / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:1: note: array 'arr' declared here{{$}}
void c02(int i) { i = (0, arr[5]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:1: note: array 'arr' declared here{{$}}
void c03(int i) { arr[5] <<= 32; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:1: note: array 'arr' declared here{{$}}
void c04(int i) { arr[5]++; --mat[2][0]; -arr[6]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: array index 2 is past the end of the array (that has type 'int[2][3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-97]]:1: note: array 'mat' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-99]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:42: warning: expression result unused{{$}}
void c05(int i) { f1(arr[5]); f2(1, arr[6]); fvar(1, arr[7], arr[8]); f1(&arr[5] - &arr[4]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-103]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-105]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:54: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-107]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:62: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-109]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:75: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-111]]:1: note: array 'arr' declared here{{$}}
void c06(int i) { f1(1 << 40), f1(5000000000); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
void c07(int i) { p = &arr[4]; p = &arr[5]; p = arr + 5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-117]]:1: note: array 'arr' declared here{{$}}
void c08(int i) { i = (i ? arr : p)[9]; i = i ? arr[9] : arr[10]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-120]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: warning: array index 10 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-122]]:1: note: array 'arr' declared here{{$}}
void c09(int i) { i = _Generic(1, int: arr[9], long: arr[10]); i = __extension__ arr[11]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-125]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:82: warning: array index 11 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-127]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:82: warning: array index 11 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-129]]:1: note: array 'arr' declared here{{$}}

// The width of a compound shift is that of the object.
void d01(int i) { c <<= 9; c <<= 8; c <<= 7; c >>= 31; l <<= 63; l <<= 64; i <<= 32; i <<= -1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:78: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:88: warning: shift count is negative{{$}}

// An assignment is an operator for the overflows in it.
void e01(int i) { i = 2147483647 + 1; l = 65536 * 65536; i += 2147483647 + 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: overflow in expression; result is 0 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
void e02(int i) { i = arr[0] = 2147483647 + 4; p = p + (2147483647 + 5); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: overflow in expression; result is -2147483645 with type 'int'{{$}}
void e03(int i, double d) {
  i = 1 + (i = 2147483647 + 1); d = 2147483647 + 2; i += d + (2147483647 + 3);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: warning: multiple unsequenced modifications to 'i'{{$}}

// A constant converted in braces, to a character type and to another.
void g01(int i) {
  i = (signed char){255}; i = (signed char[2]){255, 256}[0];
  i = (struct { unsigned char c; }){256}.c;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: implicit conversion from 'int' to 'signed char' changes value from 256 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: implicit conversion from 'int' to 'unsigned char' changes value from 256 to 0{{$}}
void g02(int i) {
  i = (int){5000000000}; i = (int[2]){[0 ... 1] = 5000000000}[0];
  i = (int[3]){[0 ... 2] = i / 0}[0]; p = (int[4]){[0 ... 2] = 5000000000};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:64: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:64: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
void g03(int i) {
  (signed char){200}; i = f1(1), (signed char){200}; (signed char *[1]){(signed char[1]){200}};
  i = *(short[1]){40000};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:54: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: implicit conversion from 'int' to 'short' changes value from 40000 to -25536{{$}}

// Not where nothing runs, and in the bounds of a sizeof, which do.
void h01(int i) { sizeof(i / 0); _Generic(i / 0, int: 1); (void)_Alignof(int[i / 0]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: warning: expression result unused{{$}}
void h02(int i) {
  (void)sizeof(int[i / 0]); (void)sizeof(int[3 / 0]); (void)sizeof(int (*)[i << 40]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:78: warning: shift count >= width of type{{$}}
void h03(int i) {
  (void)sizeof(int[1 << 33 ? 2 : 3]); (void)(int (*)[i / 0])p; (void)sizeof(sizeof(int[i / 0]));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
void h04(int i) {
  (void)sizeof(int[(i, i)]); (void)_Alignof(int[(i, i)]); (void)sizeof(int[(1, 2)]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:77: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:77: warning: left operand of comma operator has no effect{{$}}
void h05(int i) {
  (void)sizeof(int[i = 5000000000]); (void)sizeof(int[i = 1.5]);
  (void)_Alignof(int[i = 5000000000]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
void h06(int i) {
  (void)sizeof(struct { int m : 1 << 33 ? 2 : 3; }); (void)sizeof(enum { A = 1 << 33 ? 1 : 2 });
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
void h07(int i) {
  (void)sizeof(int[i][3 / 0]); (void)sizeof(int (*[2])[arr[9]]); i = sizeof(int[i / 0]) / 0;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-218]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:83: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:89: warning: division by zero is undefined{{$}}
void h08(int i) {
  (void)(struct { int m : 1 ? 2 : 1 << 33; } *)0; (void)(enum { A = 1 ? 1 : 1 / 0 })0;
}
void h09(int i) {
  (void)sizeof(int[i / 0][i << 40]); (void)sizeof(int[(i, i / 0)][3][(i, i << 41)]);
  (void)sizeof(int (*(*)[i << 40])[i / 0]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:71: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:76: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:71: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:61: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:56: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:38: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:28: warning: shift count >= width of type{{$}}
void h10(int i) { (void)sizeof(int[as.m]); as.m; (void)sizeof(int[as.m + (as.m, i / 0)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:78: warning: left operand of comma operator has no effect{{$}}
void h11(int i) {
  i = (_Generic(1, int: (void)i), 2); i = (__builtin_choose_expr(1, (void)i, i), 2);
  i = (_Generic(1, int: i + 1), 2); i = (__builtin_choose_expr(1, i + 1, i), 2);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: left operand of comma operator has no effect{{$}}
void h12(int i) { (void)__builtin_types_compatible_p(int[1 << 33 ? 2 : 3], int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}

// The operand of a sizeof runs if its type is that of an array of variable length, or an array of
// such arrays: known only after it.
void i01(int i, int n, int (*v)[n]) {
  (void)sizeof(v[i / 0]); (void)sizeof(v[(i, 5)]); (void)sizeof *(v + i % 0); (void)sizeof(v[i++]);
  (void)sizeof(v[i = 5000000000]); (void)sizeof(v[as.m]); (void)sizeof(v[arr[5] + 1]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:73: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:74: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-263]]:1: note: array 'arr' declared here{{$}}
void i02(int i, int n, int (*v)[n]) {
  (void)sizeof(v[f2(arr[6], 1 << 40)]); (void)sizeof(v[-1 << 2]); (void)sizeof(v[1 << 31]);
  (void)sizeof((v[i / 0], 0)); (void)_Alignof(v[i / 0]); (void)_Alignof(v[i++]);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:31: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: array index 6 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-272]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:59: warning: shifting a negative signed value is undefined{{$}}
void i03(int i, int n, int (*v)[n]) {
  (void)sizeof(v[sizeof(i / 0)]); (void)sizeof(v[_Generic(1, int: i / 0)]);
  (void)sizeof(v[sizeof(int[i])] + i / 0); (void)sizeof(v[sizeof(int[sizeof i]) + i / 0]);
  i = i / 0 + sizeof(v[i / 0]) + sizeof(i / 0) + arr[7];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:26: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:50: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-285]]:1: note: array 'arr' declared here{{$}}
void i04(int i, int n, int (*v)[3][n], int (*(*w)[3])[n], int (*x)[n][3], int (*(*y)[n])[3]) {
  (void)sizeof(v[i / 0]); (void)sizeof(v[i++]); (void)sizeof(w[i / 0]); (void)sizeof(w[i++]);
  (void)sizeof(*w[i / 0][0]); (void)sizeof(x[i / 0]); (void)sizeof(x[i / 0][0]);
  (void)sizeof((i == 1, 0)); (void)sizeof((*(volatile void *)p, 1)); (void)sizeof(y[i / 0]);
  (void)sizeof(y[0][i / 0]); (void)sizeof(*(i++, &v[i / 0]));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:48: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:87: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:55: warning: division by zero is undefined{{$}}
void i05(int i) {
  (void)sizeof((i, sizeof(int[(i, 2)])) + i / 0); (void)sizeof(sizeof(int[(i, i)]));
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: left operand of comma operator has no effect{{$}}
void i06(int i) { (void)(int (*)[sizeof(i)])p; (void)_Alignof(i / 0); _Generic(i / 0, int: 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:92: warning: expression result unused{{$}}

// An error after them, and between them.
void k01(int i) { i = i << 40; i = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: shift count >= width of type{{$}}
void k02(int i) { i = i << 40; i = nope; i = arr[5]; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-316]]:1: note: array 'arr' declared here{{$}}
void k03(int i) { i = i / 0 }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: division by zero is undefined{{$}}
void k04(int i) { i = i / 0; ) i = arr[5]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: division by zero is undefined{{$}}
void k05(int i) { i = arr[5] + s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
nope k06(int i) { i = i / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: division by zero is undefined{{$}}
// And in a function after the errors.
void k07(int i) { i = i << 40; c = i, 1.5; i = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: expression result unused{{$}}
int k08(int i) { i = i / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}END{{$}}
