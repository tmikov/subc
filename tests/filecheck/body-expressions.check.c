// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Expressions in a function: what file scope refuses because it is no constant, the values of
// constant objects of file scope, the bounds of arrays, and the elements of a GNU range, each of
// which warns.
// clang-format off
struct S { int a; int b[3]; signed char z; int m : 3; int t[2]; } s, *ps;
const struct S cs = {5, {6, 7}};
extern int arr[4], g, *p;
const int ci = 8, ca[2] = {9, 10}, cn = -2; const double cd = 11.5;
int f1(int); void fv(void); enum E { EA, EB = 40 } e; _Atomic struct S as;
#define SHIFT(x, n) ((x) << (n))
#define INDEX arr[12]

// Any value, any effect.
void a01(int i) {
  i; i = i + g; i++, --g; p = &i; *p = f1(i) + arr[i]; ps->b[i] = i ? 1 : f1(2); fv(); (void)0;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:3: warning: expression result unused{{$}}
int a02(int i, struct S t) { s = t; t = *ps; i += t.a; i = (i, i++), f1(i); return i && f1(i); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:61: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: warning: multiple unsequenced modifications to 'i'{{$}}

// The objects and enumeration constants that a constant expression reads, read here too.
void b01(int i) {
  arr[ci]; arr[ca[1]]; arr[cs.a]; arr[cs.b[1]]; arr[cn]; arr[EB]; arr[(int)cd]; arr[*&ci];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:12: warning: array index 10 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:32: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:24: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:46: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:35: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:55: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:49: warning: array index -2 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:64: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:58: warning: array index 40 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:78: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:67: warning: array index 11 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:89: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:81: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:1: note: array 'arr' declared here{{$}}
void b02(int i) { i << EB; i / cs.b[2]; i % (cn + 2); i << cn; cn << 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: warning: remainder by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:57: warning: shift count is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:57: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:67: warning: shifting a negative signed value is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:67: warning: expression result unused{{$}}
void b03(const int k) { arr[k]; arr[g]; k << ci * 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: expression result unused{{$}}

// The bounds: not of the last member of a structure, and one past the end only under &.
void c01(int i) {
  s.b[3]; ps->b[-1]; s.t[5]; &s.b[3]; &s.b[4]; &*&s.b[3]; *&s.b[3]; 4[arr]; "abc"[4]; "abc"[5];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: warning: array index 3 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:19: note: array 'b' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:19: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:11: warning: array index -1 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:19: note: array 'b' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:27: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:30: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:39: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:40: warning: array index 4 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:19: note: array 'b' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:48: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:59: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:61: warning: array index 3 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:19: note: array 'b' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:74: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:71: warning: array index 4 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-81]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:84: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:77: warning: array index 4 is past the end of the array (that has type 'char[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:94: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:87: warning: array index 5 is past the end of the array (that has type 'char[4]'){{$}}
void c02(int i) { ((char *)arr)[15]; ((long *)arr)[2]; ((struct S *)arr)[1]; (&arr)[1][5]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:89: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:78: warning: array index 5 is past the end of the array (that has type 'int[4]'){{$}}

// Wrong operands leave no warning of their own, and lose none of what they have.
void d01(int i) { (i << 40) + s; arr[5] + s; f1(i / 0, 1); f1(); arr[4] = s; s.nope[i / 0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-96]]:5: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:63: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:5: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:73: error: assigning to 'int' from incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:80: error: no member named 'nope' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:22: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:51: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:87: warning: division by zero is undefined{{$}}
void d02(int i) { nope(i / 0); f1(nope, i / 0); (nope, i / 0); -s; i = i << 40 +; i = i / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: call to undeclared function 'nope'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-107]]:5: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:26: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:43: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:58: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:50: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:58: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:89: warning: division by zero is undefined{{$}}

// Each element of a range, and of a range in a range, but what is said of the operators at once.
void e01(int i) { (void)(signed char[4]){[0 ... 2] = 300, 301}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
void e02(int i) { (void)(signed char[2][3]){[0 ... 1] = {[0 ... 1] = 300, 301}}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:75: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
void e03(int i) {
  (void)(signed char[4]){[0 ... 1] = 300, [2 ... 3] = 1.5}; i = 300;
  (void)(signed char[4]){[0 ... 1] = 1000};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: implicit conversion from 'double' to 'signed char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: warning: implicit conversion from 'double' to 'signed char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: warning: implicit conversion from 'int' to 'signed char' changes value from 1000 to -24{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:38: warning: implicit conversion from 'int' to 'signed char' changes value from 1000 to -24{{$}}
void e04(int i) {
  (void)(int[4]){[0 ... 2] = i / 0};
  (void)(struct S[2]){[0 ... 1] = {1, {2147483647 + 1}, 300, 9}};
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:32: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:57: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:57: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44{{$}}

// The place decides what is told of the macro.
void m01(int i) { i = SHIFT(i, 40); i = SHIFT(i, nope); INDEX; i = i << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-155]]:26: note: expanded from macro 'SHIFT'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: warning: array index 12 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-156]]:15: note: expanded from macro 'INDEX'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-161]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:70: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
