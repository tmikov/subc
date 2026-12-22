// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Clang's warnings on by default at the implicit conversions of an evaluated expression: a
// floating literal to an integer (changing its value, or out of range), an integer constant to a
// narrower type (also of the same width from a non-negative value, unless written with a leading
// 0) or to a floating type that cannot hold it, between enumeration types, an address or a
// function as a truth value, a constant assigned to a bit-field; in initializers, assignments,
// arguments, the operands of the operators and the condition of `_Static_assert`, on the four
// targets (`char` is unsigned on AArch64 Linux). None in `sizeof`.
// clang-format off
int a = 1.5;
int b = 1e10;
char c = 300;
unsigned char uc = -1;
unsigned u = -1;
signed char sc = 200;
short s = 70000;
_Bool bo = 2;
_Bool bp = 0.5;
float f = 16777217;
float f2 = 1e40;
float f3 = 0.1;
int z = 2147483648;
unsigned uu = 4294967296;
int neg = -2147483649;
unsigned short us = -1;
char cc = 255;
char cc2 = 128;
char cc3 = -1;
float f4 = 16777216;
long long ll = 9007199254740993.0;
double d2 = 9007199254740993LL;
int a2 = -1.5;
unsigned ua = -1.5;
int a3 = 2.0;
_Bool bq = 1.0;
int hx = 0xFFFFFFFF;
signed char sh = 0xFF;
char pc = (300);
enum E { A } e; enum F { B } fe; int g; int arr[2]; void fn(void);
enum F e1 = A;
enum F e2 = 0;
_Bool b2 = fn;
_Bool b3 = &g;
_Bool b4 = arr;
int b5 = !fn;
int b6 = fn && 1;
int b7 = (_Bool)fn;
_Bool b8 = 1 << 3;
_Bool b9 = 1 ? 2 : 3;
int s1 = sizeof(c = 300);
int s2 = sizeof((char)300);
int s3[(char)300 + 300];
int i; float fl; struct BF { int a : 3; int one : 1; unsigned u : 2; } bf;
int w1 = sizeof(i = 1.5);
int x1 = sizeof(fl = 16777217);
_Static_assert(0.5, "");
_Static_assert(1 ? 2 : 3, "");
int k1 = (int)1.5;
char k2 = 1 ? 300 : 1;
int fc(char); int fs(short);
int k3 = sizeof(fc(300));
struct BF2 { int a : 3; int one : 1; unsigned u : 2; } bf2;
_Static_assert((bf2.a = 4, 1), "");
_Static_assert((bf2.one = 1, 1), "");
_Static_assert((bf2.u = 5, 1), "");
_Static_assert((bf2.a = 3, 1), "");
_Static_assert((bf2.u = -1, 1), "");
_Static_assert((bf2.a = -5, 1), "");
_Static_assert(fc(300), "");
_Static_assert((c = 300, 1), "");
_Static_assert((bf2.one = 0, 1), "");
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:12:9: warning: implicit conversion of out of range value from 'double' to 'int' is undefined
// CHECK-NEXT: {{.*}}.c:13:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:16:18: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56
// CHECK-NEXT: {{.*}}.c:17:11: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:19:12: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:20:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
// CHECK-NEXT: {{.*}}.c:23:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648
// CHECK-NEXT: {{.*}}.c:24:15: warning: implicit conversion from 'long' to 'unsigned int' changes value from 4294967296 to 0
// CHECK-NEXT: {{.*}}.c:25:11: warning: implicit conversion from 'long' to 'int' changes value from -2147483649 to 2147483647
// CHECK-NEXT: {{.*}}.c:27:11: warning: implicit conversion from 'int' to 'char' changes value from 255 to -1
// CHECK-NEXT: {{.*}}.c:28:12: warning: implicit conversion from 'int' to 'char' changes value from 128 to -128
// CHECK-NEXT: {{.*}}.c:32:13: warning: implicit conversion from 'long long' to 'double' changes value from 9007199254740993 to 9007199254740992
// CHECK-NEXT: {{.*}}.c:33:10: warning: implicit conversion from 'double' to 'int' changes value from -1.5 to -1
// CHECK-NEXT: {{.*}}.c:34:15: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined
// CHECK-NEXT: {{.*}}.c:39:12: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:41:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F'
// CHECK-NEXT: {{.*}}.c:43:12: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:43:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:44:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:45:12: warning: address of array 'arr' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:47:10: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:47:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:49:14: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{.*}}.c:50:12: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:16: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:58:16: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:60:15: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:64:23: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:64:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:65:25: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:65:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:66:23: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:66:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:67:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:68:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:69:23: warning: implicit truncation from 'int' to bit-field changes value from -5 to 3
// CHECK-NEXT: {{.*}}.c:69:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:19: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:12:9: warning: implicit conversion of out of range value from 'double' to 'int' is undefined
// CHECK-NEXT: {{.*}}.c:13:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:16:18: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56
// CHECK-NEXT: {{.*}}.c:17:11: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:19:12: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:20:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
// CHECK-NEXT: {{.*}}.c:23:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648
// CHECK-NEXT: {{.*}}.c:24:15: warning: implicit conversion from 'long' to 'unsigned int' changes value from 4294967296 to 0
// CHECK-NEXT: {{.*}}.c:25:11: warning: implicit conversion from 'long' to 'int' changes value from -2147483649 to 2147483647
// CHECK-NEXT: {{.*}}.c:32:13: warning: implicit conversion from 'long long' to 'double' changes value from 9007199254740993 to 9007199254740992
// CHECK-NEXT: {{.*}}.c:33:10: warning: implicit conversion from 'double' to 'int' changes value from -1.5 to -1
// CHECK-NEXT: {{.*}}.c:34:15: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined
// CHECK-NEXT: {{.*}}.c:39:12: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:41:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F'
// CHECK-NEXT: {{.*}}.c:43:12: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:43:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:44:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:45:12: warning: address of array 'arr' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:47:10: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:47:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:49:14: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{.*}}.c:50:12: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:16: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:58:16: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:60:15: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:64:23: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:64:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:65:25: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:65:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:66:23: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:66:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:67:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:68:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:69:23: warning: implicit truncation from 'int' to bit-field changes value from -5 to 3
// CHECK-NEXT: {{.*}}.c:69:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:19: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:12:9: warning: implicit conversion of out of range value from 'double' to 'int' is undefined
// CHECK-NEXT: {{.*}}.c:13:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:16:18: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56
// CHECK-NEXT: {{.*}}.c:17:11: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:19:12: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:20:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
// CHECK-NEXT: {{.*}}.c:23:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648
// CHECK-NEXT: {{.*}}.c:24:15: warning: implicit conversion from 'long' to 'unsigned int' changes value from 4294967296 to 0
// CHECK-NEXT: {{.*}}.c:25:11: warning: implicit conversion from 'long' to 'int' changes value from -2147483649 to 2147483647
// CHECK-NEXT: {{.*}}.c:27:11: warning: implicit conversion from 'int' to 'char' changes value from 255 to -1
// CHECK-NEXT: {{.*}}.c:28:12: warning: implicit conversion from 'int' to 'char' changes value from 128 to -128
// CHECK-NEXT: {{.*}}.c:32:13: warning: implicit conversion from 'long long' to 'double' changes value from 9007199254740993 to 9007199254740992
// CHECK-NEXT: {{.*}}.c:33:10: warning: implicit conversion from 'double' to 'int' changes value from -1.5 to -1
// CHECK-NEXT: {{.*}}.c:34:15: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined
// CHECK-NEXT: {{.*}}.c:39:12: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:41:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F'
// CHECK-NEXT: {{.*}}.c:43:12: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:43:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:44:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:45:12: warning: address of array 'arr' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:47:10: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:47:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:49:14: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{.*}}.c:50:12: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:16: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:58:16: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:60:15: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:64:23: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:64:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:65:25: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:65:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:66:23: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:66:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:67:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:68:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:69:23: warning: implicit truncation from 'int' to bit-field changes value from -5 to 3
// CHECK-NEXT: {{.*}}.c:69:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:19: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:12:9: warning: implicit conversion of out of range value from 'double' to 'int' is undefined
// CHECK-NEXT: {{.*}}.c:13:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:16:18: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56
// CHECK-NEXT: {{.*}}.c:17:11: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:19:12: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:20:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216
// CHECK-NEXT: {{.*}}.c:23:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648
// CHECK-NEXT: {{.*}}.c:24:15: warning: implicit conversion from 'long' to 'unsigned int' changes value from 4294967296 to 0
// CHECK-NEXT: {{.*}}.c:25:11: warning: implicit conversion from 'long' to 'int' changes value from -2147483649 to 2147483647
// CHECK-NEXT: {{.*}}.c:27:11: warning: implicit conversion from 'int' to 'char' changes value from 255 to -1
// CHECK-NEXT: {{.*}}.c:28:12: warning: implicit conversion from 'int' to 'char' changes value from 128 to -128
// CHECK-NEXT: {{.*}}.c:32:13: warning: implicit conversion from 'long long' to 'double' changes value from 9007199254740993 to 9007199254740992
// CHECK-NEXT: {{.*}}.c:33:10: warning: implicit conversion from 'double' to 'int' changes value from -1.5 to -1
// CHECK-NEXT: {{.*}}.c:34:15: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined
// CHECK-NEXT: {{.*}}.c:39:12: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:41:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F'
// CHECK-NEXT: {{.*}}.c:43:12: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:43:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:44:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:45:12: warning: address of array 'arr' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:46:11: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:47:10: warning: address of function 'fn' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:47:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:49:14: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{.*}}.c:50:12: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:16: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true
// CHECK-NEXT: {{.*}}.c:58:16: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
// CHECK-NEXT: {{.*}}.c:60:15: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:64:23: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:64:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:65:25: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:65:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:66:23: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:66:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:67:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:68:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:69:23: warning: implicit truncation from 'int' to bit-field changes value from -5 to 3
// CHECK-NEXT: {{.*}}.c:69:23: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:71:19: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:72:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}END{{$}}
