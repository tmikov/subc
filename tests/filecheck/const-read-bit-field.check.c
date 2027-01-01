// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '(warning|error|note):' | grep -v 'expanded from' | %filecheck %s

// Constant expressions read the bit-fields of constant objects and of compound literals: the bits
// of the value that fit, as Clang 18 has them.

struct S {
  unsigned a : 4;
  int b : 4;
  _Bool c : 1;
  unsigned char d : 5;
  int e;
  enum E { E1, E2 = 3 } f : 3;
  int : 3;
  unsigned long g : 40;
};
struct U {
  union {
    unsigned a : 4;
    int b;
  };
};
#define EQ(x, y) _Static_assert((x) == (y), "")

EQ(((struct S){.a = 15}).a, 15);
EQ(((struct S){.a = 31}).a, 15);
// CHECK: :[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 31 to 15
EQ(((struct S){.b = 9}).b, -7);
// CHECK-NEXT: :[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
EQ(((struct S){.c = 7}).c, 1);
EQ(((struct S){.d = 33}).d, 1);
// CHECK-NEXT: :[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 33 to 1
EQ(((struct S){.f = 11}).f, 3);
// CHECK-NEXT: :[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 11 to 3
EQ(((struct S){.g = -1}).g, 0xffffffffff);
EQ(((struct S){.b = {{3}}}).b, 3);
// CHECK-NEXT: :[[@LINE-1]]:22: warning: too many braces around scalar initializer
EQ(((struct S){.e = 5}).b, 0);
EQ(((struct U){.a = 31}).a, 15);
// CHECK-NEXT: :[[@LINE-1]]:21: warning: implicit truncation from 'int' to bit-field changes value from 31 to 15
static const struct S s = {.a = 31, .b = 9, .c = 1, .e = 4}, array[2] = {[1].b = 9};
// CHECK-NEXT: :[[@LINE-1]]:33: warning: implicit truncation from 'int' to bit-field changes value from 31 to 15
// CHECK-NEXT: :[[@LINE-2]]:42: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
// CHECK-NEXT: :[[@LINE-3]]:82: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
EQ(s.a, 15);
EQ(s.b, -7);
EQ(s.e, 4);
EQ(s.f, 0);
EQ(array[1].b, -7);
static int z = ((struct S){.b = 9}).b;
// CHECK-NEXT: :[[@LINE-1]]:33: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
EQ(((struct U){.b = 1}).a, 1);
// CHECK-NEXT: :[[@LINE-1]]:1: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:1: note: read of member 'a' of union with active member 'b' is not allowed in a constant expression

extern int arr[4], g(void);
int f(int n) {
  const struct S local = {31, 9}, copy = local, over = {2147483647 + 1, 1, .e = 6};
// CHECK-NEXT: :[[@LINE-1]]:27: warning: implicit truncation from 'int' to bit-field changes value from 31 to 15
// CHECK-NEXT: :[[@LINE-2]]:31: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
// CHECK-NEXT: :[[@LINE-3]]:57: warning: implicit truncation from 'int' to bit-field changes value from -2147483648 to 0
// CHECK-NEXT: :[[@LINE-4]]:68: warning: overflow in expression; result is -2147483648 with type 'int'
  EQ(local.a, 15);
  EQ(copy.b, -7);
  n = arr[local.a];
  n = arr[copy.b];
  n = arr[((struct S){.a = 15}).a];
  n = arr[((struct S){.a = (g(), 31)}).a];
// CHECK-NEXT: :[[@LINE-1]]:28: warning: implicit truncation from 'int' to bit-field changes value from 31 to 15
  n = arr[over.e];
  n = n << ((struct S){.d = 36}).d << ((struct S){.d = 32 + 31}).d << s.a << ((struct S){.b = 9}).b;
// CHECK-NEXT: :[[@LINE-1]]:29: warning: implicit truncation from 'int' to bit-field changes value from 36 to 4
// CHECK-NEXT: :[[@LINE-2]]:56: warning: implicit truncation from 'int' to bit-field changes value from 63 to 31
// CHECK-NEXT: :[[@LINE-3]]:95: warning: implicit truncation from 'int' to bit-field changes value from 9 to -7
// CHECK-NEXT: :[[@LINE-10]]:7: warning: array index 15 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-20]]:1: note: array 'arr' declared here
// CHECK-NEXT: :[[@LINE-11]]:7: warning: array index -7 is before the beginning of the array
// CHECK-NEXT: :[[@LINE-22]]:1: note: array 'arr' declared here
// CHECK-NEXT: :[[@LINE-12]]:7: warning: array index 15 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-24]]:1: note: array 'arr' declared here
// CHECK-NEXT: :[[@LINE-13]]:7: warning: array index 15 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-26]]:1: note: array 'arr' declared here
// CHECK-NEXT: :[[@LINE-13]]:7: warning: array index 6 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: :[[@LINE-28]]:1: note: array 'arr' declared here
// CHECK-NEXT: :[[@LINE-14]]:75: warning: shift count is negative
  return n;
}

// Clang does not evaluate the initializer of a bit-field of a static object as a constant that is
// required: what depends on a `__builtin_constant_p` of what is not constant is none.
#define P(x) __builtin_constant_p(x)
void statics(int n) {
  static const struct S unknown = {P(n)};
// CHECK-NEXT: :[[@LINE-1]]:36: error: initializer element is not a compile-time constant
  static const struct S other = {.e = P(n)}, known = {P(1), P(n++)}, effect = {(g(), 1)};
// CHECK-NEXT: :[[@LINE-1]]:80: error: initializer element is not a compile-time constant
  static struct S over = {2147483647 + 1}, plain = {.b = {P(n) + 1}};
// CHECK-NEXT: :[[@LINE-1]]:27: warning: implicit truncation from 'int' to bit-field changes value from -2147483648 to 0
// CHECK-NEXT: :[[@LINE-2]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: :[[@LINE-3]]:27: error: initializer element is not a compile-time constant
// CHECK-NEXT: :[[@LINE-4]]:58: warning: braces around scalar initializer
// CHECK-NEXT: :[[@LINE-5]]:58: error: initializer element is not a compile-time constant
  static const struct S literal = (struct S){P(n)};
// CHECK-NEXT: :[[@LINE-1]]:46: error: initializer element is not a compile-time constant
  const struct S automatic = {P(n), 3};
  EQ(automatic.b, 3);
// CHECK-NEXT: :[[@LINE-1]]:3: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:3: note: initializer of 'automatic' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:18: note: declared here
  EQ(other.e + known.a, 1);
}

// Nor does it need a value there: this one has none where it is required, but is accepted.
extern int n0;
#define NO_VALUE (P(__builtin_object_size(arr + P(n0), 0)) ? n0 : 3)
static const struct S asked = {NO_VALUE, {NO_VALUE}, .e = 5};
// CHECK-NEXT: :[[@LINE-1]]:42: warning: braces around scalar initializer
struct S *address = &(struct S){NO_VALUE, .e = 5};
static int inLiteral = (struct S){NO_VALUE, .e = 5}.e;
// CHECK-NEXT: :[[@LINE-1]]:53: error: initializer element is not a compile-time constant
void reads(void) {
  EQ(asked.e, 5);
// CHECK-NEXT: :[[@LINE-1]]:3: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:3: note: initializer of 'asked' is not a constant expression
// CHECK-NEXT: :[[@LINE-9]]:23: note: declared here
  EQ(asked.a, 3);
// CHECK-NEXT: :[[@LINE-1]]:3: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:3: note: initializer of 'asked' is not a constant expression
// CHECK-NEXT: :[[@LINE-13]]:23: note: declared here
  n0 = arr[asked.e];
}
EQ(((struct S){NO_VALUE, .e = 5}).e, 5);
// CHECK-NEXT: :[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NOT: {{.}}
