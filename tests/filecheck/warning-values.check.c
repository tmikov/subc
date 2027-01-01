// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1; } | grep -E '(warning|error):' | grep -v 'left operand of comma' | sort -s -t: -k2,2n -k3,3n | %filecheck %s

// What the warnings about the value of an expression take for its value, as Clang 18 does.

extern int arr[4], g(void);
struct Bits {
  int b : 3;
} bits;
#define MAX 2147483647

// `__builtin_constant_p` of what is not constant: nothing is known of it before optimization.
void unknown(int n, float f) {
  n = n / __builtin_constant_p(n);
  n = n % __builtin_constant_p(n);
  n = n << (__builtin_constant_p(n) - 1);
  n = n << (__builtin_constant_p(n) ? 1 : 40);
  n = 1 << (31 + !__builtin_constant_p(n));
  n = n >> (40 + __builtin_constant_p(n));
  n = (__builtin_constant_p(n) - 1) << 2;
  n = (5 + __builtin_constant_p(n)) << 30;
  n = n << (__builtin_constant_p(__builtin_constant_p(n)) * 40);
  n = arr[__builtin_constant_p(n) ? 1 : 7];
  n = arr[__builtin_constant_p(n) - 1];
  signed char c = 300 + __builtin_constant_p(n);
  bits.b = 9 + __builtin_constant_p(n);
  f = 16777217 + __builtin_constant_p(n);
// CHECK: :[[@LINE-1]]:16: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
  n = n && __builtin_constant_p(n) + 7;
  if ((__builtin_constant_p(n) ? 3 : 4) << 2)
    n = 1;
}

// With side effects in the operand it is 0, and 1 of a constant.
void known(int n, float f) {
  n = n / __builtin_constant_p(n++);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: division by zero is undefined
  n = n % !__builtin_constant_p(1);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: remainder by zero is undefined
  n = n << (__builtin_constant_p(n++) - 1);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count is negative
  n = n << (__builtin_constant_p(n++) ? 1 : 40);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = 1 << (31 + !__builtin_constant_p(n++));
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = n >> (40 + __builtin_constant_p(g()));
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = (__builtin_constant_p(n++) - 1) << 2;
// CHECK-NEXT: :[[@LINE-1]]:39: warning: shifting a negative signed value is undefined
  n = (5 + __builtin_constant_p(n++)) << 30;
// CHECK-NEXT: :[[@LINE-1]]:39: warning: signed shift result (0x140000000) requires 34 bits to represent, but 'int' only has 32 bits
  n = n << (__builtin_constant_p(__builtin_constant_p(n++)) * 40);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = arr[__builtin_constant_p(n++) ? 1 : 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[__builtin_constant_p(n++) - 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -1 is before the beginning of the array
  signed char c = 300 + __builtin_constant_p(n++);
// CHECK-NEXT: :[[@LINE-1]]:23: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
  bits.b = 9 + __builtin_constant_p(n++);
// CHECK-NEXT: :[[@LINE-1]]:10: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1
  f = 16777217 + __builtin_constant_p(n++);
// CHECK-NEXT: :[[@LINE-1]]:16: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
  n = n && __builtin_constant_p(n++) + 7;
// CHECK-NEXT: :[[@LINE-1]]:9: warning: use of logical '&&' with constant operand
}

// Side effects are passed over by the warnings about what is stored and about indexes; there is
// no value for the other ones after them, nor is a `__builtin_constant_p` 1.
void passed(int n, float f) {
  n = n / (g(), 0);
  n = n % (g(), 0);
  n = n << (g(), 40);
  n = n >> (g(), -1);
  n = (g(), -1) << 2;
  n = (g(), 5) << 30;
  n = 5 << (g(), 30);
  n = n && (g(), 7);
  n = arr[(g(), 7)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(n, -1)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -1 is before the beginning of the array
  n = arr[(n && 0) + 9];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 9 is past the end of the array (that has type 'int[4]')
  signed char c = (g(), 300);
// CHECK-NEXT: :[[@LINE-1]]:23: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
  c = (n, 300);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
  c = (n || 1) + 299;
// CHECK-NEXT: :[[@LINE-1]]:16: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
  bits.b = (g(), 9);
// CHECK-NEXT: :[[@LINE-1]]:10: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1
  f = (g(), 16777217);
  c = (g(), 300.5);
  c = (g(), __builtin_constant_p(1) << 9);
  c = __builtin_constant_p(1) << 9;
// CHECK-NEXT: :[[@LINE-1]]:31: warning: implicit conversion from 'int' to 'signed char' changes value from 512 to 0
  c = (__builtin_constant_p(n++) ? 1 : 300, 301);
// CHECK-NEXT: :[[@LINE-1]]:43: warning: implicit conversion from 'int' to 'signed char' changes value from 301 to 45
}

// An overflow leaves no value for the strict ones, and the value it wraps to for the others.
void undefined(int n) {
  n = n << ((MAX + 1) | 63);
// CHECK-NEXT: :[[@LINE-1]]:18: warning: overflow in expression; result is -2147483648 with type 'int'
  n = n / ((MAX + 1) * 0);
// CHECK-NEXT: :[[@LINE-1]]:17: warning: overflow in expression; result is -2147483648 with type 'int'
  n = (MAX + 2) << 30;
// CHECK-NEXT: :[[@LINE-1]]:12: warning: overflow in expression; result is -2147483647 with type 'int'
  n = n && (MAX + 1);
// CHECK-NEXT: :[[@LINE-1]]:17: warning: overflow in expression; result is -2147483648 with type 'int'
  n = arr[MAX + 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -2147483648 is before the beginning of the array
// CHECK-NEXT: :[[@LINE-2]]:15: warning: overflow in expression; result is -2147483648 with type 'int'
  signed char c = (MAX + 1) | 300;
// CHECK-NEXT: :[[@LINE-1]]:24: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: :[[@LINE-2]]:29: warning: implicit conversion from 'int' to 'signed char' changes value from -2147483348 to 44
  bits.b = (MAX + 1) | 9;
// CHECK-NEXT: :[[@LINE-1]]:10: warning: implicit truncation from 'int' to bit-field changes value from -2147483639 to 1
// CHECK-NEXT: :[[@LINE-2]]:17: warning: overflow in expression; result is -2147483648 with type 'int'
  // A shift by too much is none.
  n = n && (1 << 33) + 7;
// CHECK-NEXT: :[[@LINE-1]]:9: warning: use of logical '&&' with constant operand
// CHECK-NEXT: :[[@LINE-2]]:15: warning: shift count >= width of type
  n = arr[(1 << 33) + 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index -2147483641 is before the beginning of the array
// CHECK-NEXT: :[[@LINE-2]]:14: warning: shift count >= width of type
  c = (1 << 33) + 300;
// CHECK-NEXT: :[[@LINE-1]]:10: warning: shift count >= width of type
// CHECK-NEXT: :[[@LINE-2]]:17: warning: implicit conversion from 'int' to 'signed char' changes value from -2147483348 to 44
}

void sizes(int n, int *p) {
  n = n / (int)(__builtin_object_size(arr, 0) - 16);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: division by zero is undefined
  n = n << (__builtin_object_size(arr, 0) + 24);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = arr[__builtin_object_size(arr, 0)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 16 is past the end of the array (that has type 'int[4]')
  signed char c = __builtin_object_size(arr, 0) + 284;
// CHECK-NEXT: :[[@LINE-1]]:49: warning: implicit conversion from 'unsigned long' to 'signed char' changes value from 300 to 44
  c = __builtin_object_size(p, 0) + 284;
  c = __builtin_object_size(p++, 2) + 300;
// CHECK-NEXT: :[[@LINE-1]]:37: warning: implicit conversion from 'unsigned long' to 'signed char' changes value from 300 to 44
  n = n / (int)__builtin_object_size(p++, 2);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: division by zero is undefined
  if (__builtin_object_size(arr, 0) != 16)
    n = n << 40;
  c = __builtin_object_size(&arr[(n, 7)], 0) + 300;
// CHECK-NEXT: :[[@LINE-1]]:30: warning: array index 7 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-2]]:46: warning: implicit conversion from 'unsigned long' to 'signed char' changes value from 300 to 44
}

// A `switch` on an enumeration with a `case` for each constant goes on after it only if what it
// selects by is known.
enum E { A, B };
int coveredUnknown(int n) {
  switch ((enum E)__builtin_constant_p(n)) {
  case A:
    return 1;
  case B:
    return 2;
  }
}
int coveredKnown(void) {
  switch ((g(), (enum E)5)) {
// CHECK-NEXT: :[[@LINE-1]]:11: warning: no case matching constant switch condition '5'
  case A:
    return 1;
  case B:
    return 2;
  }
}
// CHECK-NEXT: :[[@LINE-1]]:1: warning: non-void function does not return a value

// In `__builtin_constant_p(x) ? a : b` no side effect is passed over, but in a comma that is no
// operand of an operator of integers.
void choices(int n, int m) {
  n = arr[7 + (__builtin_constant_p(1) ? (n, 1) : 1)];
  n = arr[7 + (__builtin_constant_p(n++) ? 1 : (n && 0))];
  n = arr[7 + ((n, 1) ? 1 : 2)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[7 + (__builtin_constant_p(1) ? 1 : (n, 1))];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[(n, 7) + (__builtin_constant_p(n++) ? 1 : 0)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[7 + (__builtin_constant_p(1) ? (int)(m, 5.5) : 1)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 12 is past the end of the array (that has type 'int[4]')
  n = arr[7 + (__builtin_constant_p(1) ? (m, 5.5) != 1.0 : 1)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[7 + (__builtin_constant_p(1) ? ((m, 5.5) && 1) : 1)];
  n = arr[7 + (__builtin_constant_p(1) ? (((m, 5.5), 5.5) && 1) : 1)];
  n = arr[__builtin_object_size((n, arr), 0)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 16 is past the end of the array (that has type 'int[4]')
  n = arr[__builtin_constant_p(1) ? __builtin_object_size((n, arr), 0) : 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 16 is past the end of the array (that has type 'int[4]')
  n = arr[__builtin_constant_p(1) ? __builtin_object_size(&arr[(n, 1)], 0) : 1];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 12 is past the end of the array (that has type 'int[4]')
}

// The side effects that the initializer of a compound literal passes over are those of a read.
void literals(int n) {
  n = arr[(int){(n, 1)} + 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[(int){(n, 1)} + 7 + __builtin_constant_p(1)];
  n = arr[__builtin_constant_p((int){1}) + 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]')
  n = arr[__builtin_constant_p((int){(n, 1)}) + 7];
  n = arr[__builtin_constant_p((int){(n++, 1)}) + 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
  n = arr[(1 ? 5 : (int){(n, 1)}) + __builtin_constant_p(1)];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
  // So is an overflow in it, also after a division by zero, whose value is an infinity.
  n = n << (int){1e10};
// CHECK-NEXT: :[[@LINE-1]]:18: warning: implicit conversion of out of range value from 'double' to 'int' is undefined
  n = n << (int){1e10 / 0.0};
  n = n << (int){1e10 / 0.0 + __builtin_constant_p(1)};
  n = n << (0 ? (int){1e10 / 0.0} : 40);
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = n << (int){1.0 / 0.0 > 1 ? 40 : 1};
// CHECK-NEXT: :[[@LINE-1]]:9: warning: shift count >= width of type
  n = arr[(int){1e10 / 0.0}];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 2147483647 is past the end of the array (that has type 'int[4]')
  n = arr[(int){__builtin_constant_p(n)} + 7];
  n = arr[(int){__builtin_constant_p(n++)} + 7];
// CHECK-NEXT: :[[@LINE-1]]:7: warning: array index 7 is past the end of the array (that has type 'int[4]')
}

// Where a constant is required, a `__builtin_constant_p` of what is none is 0.
extern int x;
static int bound[__builtin_constant_p(x) ? 1 : 2];
_Static_assert(sizeof bound == 2 * sizeof(int), "");
_Static_assert(!__builtin_constant_p(x), "");
_Static_assert(__builtin_object_size(arr + __builtin_constant_p(x), 0) == 16, "");
_Static_assert(__builtin_object_size((g(), arr + __builtin_constant_p(1)), 0) == 16, "");
_Static_assert(__builtin_object_size(arr + __builtin_constant_p(1), 0) == 12, "");
enum { ZERO = __builtin_constant_p(x) };
_Static_assert(ZERO == 0, "");
int initialized = __builtin_constant_p(x) + 1;
int useBound(int n) {
  switch (n) {
  case 0:
    return bound[0];
  case __builtin_constant_p(n): // the same
// CHECK-NEXT: :[[@LINE-1]]:8: error: duplicate case value '0'
    return 1;
  }
  int folded[__builtin_constant_p(n) ? 1 : 2] = {1, 2};
  return folded[1];
}

// The initializer of an object of file scope is no constant expression for its warnings.
int element = arr[(x, 7)];
// CHECK-NEXT: :[[@LINE-1]]:15: warning: array index 7 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-2]]:15: error: initializer element is not a compile-time constant
signed char stored = (x, 300);
// CHECK-NEXT: :[[@LINE-1]]:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: :[[@LINE-2]]:24: warning: implicit conversion from 'int' to 'signed char' changes value from 300 to 44
int divided = 1 / (g(), 0);
// CHECK-NEXT: :[[@LINE-1]]:17: error: initializer element is not a compile-time constant
// CHECK-NOT: {{.}}
