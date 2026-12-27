// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The type in the warnings about a constant that a conversion changes: with its typedef names and
// without its qualifiers. The expectations are what Clang 18 says.
// clang-format off
typedef int I;
typedef const I CI;
typedef unsigned U;
typedef float F;
typedef signed char C;
typedef _Bool B;
typedef struct S {
  int x, y;
} Q;
enum E { X };
enum G { Z = -1 };
I a01 = 1.5; CI b01 = 1.5; _Atomic(I) c01 = 1.5; __typeof__(X) d01 = 1.5; I e01 = 1.0;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: warning: implicit conversion from 'double' to 'typeof (X)' (aka 'int') changes value from 1.5 to 1{{$}}
const I a02 = 1e30; U b02 = -1.5; unsigned c02 = -1.5; I d02 = -1e30f;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: implicit conversion of out of range value from 'double' to 'I' (aka 'int') is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: implicit conversion of out of range value from 'double' to 'U' (aka 'unsigned int') is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: warning: implicit conversion of out of range value from 'float' to 'I' (aka 'int') is undefined{{$}}
F a03 = 2147483647; F b03[1] = {2147483647}; C c03 = 300; C d03[2] = {300, 1.5};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: warning: implicit conversion from 'int' to 'F' (aka 'float') changes value from 2147483647 to 2147483648{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: implicit conversion from 'int' to 'F' (aka 'float') changes value from 2147483647 to 2147483648{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: implicit conversion from 'int' to 'C' (aka 'signed char') changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: warning: implicit conversion from 'double' to 'C' (aka 'signed char') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: warning: implicit conversion from 'int' to 'C' (aka 'signed char') changes value from 300 to 44{{$}}
B a04 = 2.5; _Bool b04 = 0.5; B c04[1] = {{1.5}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: warning: implicit conversion from 'double' to 'B' (aka '_Bool') changes value from 2.5 to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: warning: implicit conversion from 'double' to 'B' (aka '_Bool') changes value from 1.5 to true{{$}}
void f05(I i, I *p) { i = 1.5; *p = 2.5; f05(3.5, p); p[(I)1.5] = i ? 1.5 : 2.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 2.5 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 3.5 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:77: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 2.5 to 2{{$}}
// Nothing for an enumeration.
enum E a06 = 1.5, b06 = 1e30; enum G c06 = 3.7f, d06[2] = {1.5, -1e30};
void f07(enum E e) { e = 1.5; f07(2.5); e = e ? 1.5 : 2.5; }
// The elements of an array.
I a08[2] = {1.5, "a"}; Q b08[2] = {"a", {"b"}}; Q *c08[2] = {1}; I d08[1][1] = {{"a"}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: incompatible pointer to integer conversion initializing 'I' (aka 'int') with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: warning: implicit conversion from 'double' to 'I' (aka 'int') changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: warning: braces around scalar initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:36: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:62: error: incompatible integer to pointer conversion initializing 'Q *' (aka 'struct S *') with an expression of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:82: error: incompatible pointer to integer conversion initializing 'I' (aka 'int') with an expression of type 'char[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:82: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}END{{$}}
