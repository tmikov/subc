// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The value of a constant whose computation overflows is the one that wraps, for the warnings about
// indexes and converted values; a static bit-field needs one that does not.

extern int i, arr[4];
extern char c;
extern float fl;
struct B { int m : 3; };
extern struct B b;
int f1(char);
extern _Bool bo;
extern unsigned u;
extern short sh;
void f(void) {
  i = arr[300 * 16777217];
  i = arr[2147483647 + 9];
  i = arr[-2147483647 - 9];
  i = arr[2147483647 * 2];
  i = arr[1 << 33];
  i = arr[1 / 0];
  i = arr[-(-2147483647 - 1)];
  c = 2147483647 + 5;
  c = 1 << 34;
  c = 1 << 9;
  b.m = 2147483647 + 5;
  b.m = 1 << 31;
  fl = 2147483647 + 5;
  bo = 2147483647 + 5;
  u = 2147483647 + 5;
  i = 1 / (2147483647 * 2 + 2);
  i = 1 << (2147483647 + 5);
  i = 1 << (2147483647 * 2);
  i = i << (2147483647 * 2 + 40);
  sh = 5000000000 * 5000000000;
  i = 9223372036854775807 + 1;
  i = (int)1e30;
  c = (int)1e30;
  i = !(2147483647 + 5);
  c = -(-2147483647 - 1);
}
// CHECK: {{^}}{{.*}}:[[@LINE-26]]:15: warning: overflow in expression; result is 738197804 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:22: warning: overflow in expression; result is -2147483640 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:23: warning: overflow in expression; result is 2147483640 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:22: warning: overflow in expression; result is -2 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:11: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:18: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:7: warning: implicit truncation from 'int' to bit-field changes value from -2147483644 to -4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:20: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:7: warning: implicit truncation from 'int' to bit-field changes value from -2147483648 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:19: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:18: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:23: warning: overflow in expression; result is -2 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:24: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:24: warning: overflow in expression; result is -2 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:24: warning: overflow in expression; result is -2 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:19: warning: overflow in expression; result is 6553255926290448384 with type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:27: warning: overflow in expression; result is -9223372036854775808 with type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:20: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:7: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:7: warning: array index 738197804 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:7: warning: array index -2147483640 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-47]]:7: warning: array index 2147483640 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:7: warning: array index -2 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-62]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:13: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:7: warning: array index -2147483648 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:13: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:7: warning: array index -2147483648 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:18: warning: implicit conversion from 'int' to 'char' changes value from -2147483644 to 4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:9: warning: implicit conversion from 'int' to 'char' changes value from -2147483648 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:9: warning: implicit conversion from 'int' to 'char' changes value from 512 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:19: warning: implicit conversion from 'int' to 'float' changes value from -2147483644 to -2147483648{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:19: warning: implicit conversion from 'long' to 'short' changes value from 6553255926290448384 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:27: warning: implicit conversion from 'long' to 'int' changes value from -9223372036854775808 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:7: warning: implicit conversion from 'int' to 'char' changes value from 2147483647 to -1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-43]]:7: warning: implicit conversion from 'int' to 'char' changes value from -2147483648 to 0{{$}}

struct B2 { int m : 3; int k; };
struct B2 b1 = {2147483647 + 5}; char c1 = 2147483647 + 5; float f1 = 2147483647 + 5; int i1 = 5000000000 * 5000000000; _Bool bb = 2147483647 + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: implicit truncation from 'int' to bit-field changes value from -2147483644 to -4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: warning: implicit conversion from 'int' to 'char' changes value from -2147483644 to 4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: warning: overflow in expression; result is -2147483644 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: error: redefinition of 'f1' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:107: warning: implicit conversion from 'long' to 'int' changes value from 6553255926290448384 to 1489240064{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:107: warning: overflow in expression; result is 6553255926290448384 with type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:143: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
struct B2 b2 = {5000000000 * 5000000000}; struct B2 b3 = {.k = 5000000000 * 5000000000};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: implicit truncation from 'long' to bit-field changes value from 6553255926290448384 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: implicit conversion from 'long' to 'int' changes value from 6553255926290448384 to 1489240064{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: overflow in expression; result is 6553255926290448384 with type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:75: warning: implicit conversion from 'long' to 'int' changes value from 6553255926290448384 to 1489240064{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:75: warning: overflow in expression; result is 6553255926290448384 with type 'long'{{$}}
struct { unsigned m : 1; int n : 1; long l : 33; } b4 = {2147483647 + 1, 2147483647 + 2, 9223372036854775807 + 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: implicit truncation from 'int' to bit-field changes value from -2147483648 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: warning: implicit truncation from 'int' to bit-field changes value from -2147483647 to -1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:90: warning: implicit truncation from 'long' to bit-field changes value from -9223372036854775807 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:110: warning: overflow in expression; result is -9223372036854775807 with type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:85: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:69: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:58: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}END{{$}}
