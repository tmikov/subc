// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The indexes of `__builtin_offsetof`, whose conversions are checked as those of any operand, and its
// value as an index.

extern int i, arr[4];
extern char c;
int f1(char);
struct S { int a; int d[4]; struct S2 { int x[3]; } e[2]; char k; };

void offsets(void) {
  i = (char[]){1, 2}[__builtin_offsetof(struct S, d[-8])];
  i = arr[__builtin_offsetof(struct S, d[-1])];
  i = arr[__builtin_offsetof(struct S, d[-9])];
  i = arr[__builtin_offsetof(struct S, d[4])];
  i = __builtin_offsetof(struct S, d[f1(1.5)]);
  i = __builtin_offsetof(struct S, d[c = 300]);
  i = __builtin_offsetof(struct S, d[f1(300)]);
  i = __builtin_offsetof(struct S, d[1 / 0]);
  i = __builtin_offsetof(struct S, d[1 << 40]);
  i = __builtin_offsetof(struct S, d[(1, 2)]);
  i = __builtin_offsetof(struct S, d[arr[7]]);
  i = __builtin_offsetof(struct S, d[2147483647 + 1]);
  i = __builtin_offsetof(struct S, e[f1(300)].x[f1(301)]);
  i = __builtin_offsetof(struct S, d[f1(1.5)]) + f1(2.5);
  c = __builtin_offsetof(struct S, d[-8]);
  c = __builtin_offsetof(struct S, d[100]);
  i = 1 + __builtin_offsetof(struct S, d[f1(302)]);
  i = f1(__builtin_offsetof(struct S, d[f1(303)]));
  (void)sizeof(__builtin_offsetof(struct S, d[f1(304)]));
  (void)sizeof(int[__builtin_offsetof(struct S, d[f1(305)])]);
  i = 1 << __builtin_offsetof(struct S, d[-8]);
  i = __builtin_offsetof(struct S, d[f1(__builtin_offsetof(struct S, d[f1(306)]))]);
}
// CHECK: {{^}}{{.*}}:[[@LINE-19]]:41: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:49: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:53: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:41: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:7: warning: array index -28 is past the end of the array (that has type 'char[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:7: warning: array index -32 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:7: warning: array index 20 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:42: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:41: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:40: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:40: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:7: warning: implicit conversion from 'unsigned long' to 'int' changes value from 18446744065119617028 to 4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:39: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:7: warning: implicit conversion from 'unsigned long' to 'int' changes value from 18446744065119617028 to 4{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:52: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:41: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:7: warning: implicit conversion from 'unsigned long' to 'char' changes value from 18446744073709551588 to -28{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:7: warning: implicit conversion from 'unsigned long' to 'char' changes value from 404 to -108{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:45: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:44: warning: implicit conversion from 'int' to 'char' changes value from 303 to 47{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:54: warning: implicit conversion from 'int' to 'char' changes value from 305 to 49{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:9: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:75: warning: implicit conversion from 'int' to 'char' changes value from 306 to 50{{$}}
int g1 = __builtin_offsetof(struct S, d[f1(307)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: implicit conversion from 'int' to 'char' changes value from 307 to 51{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: initializer element is not a compile-time constant{{$}}
int g2 = __builtin_offsetof(struct S, d[1.5]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: array subscript is not an integer{{$}}
enum { E1 = __builtin_offsetof(struct S, d[1 / 0]), E2 = __builtin_offsetof(struct S, d[-8]) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: division by zero{{$}}
_Static_assert(__builtin_offsetof(struct S, d[-8]) == 0, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, d[-8]) == 0': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: note: expression evaluates to '18446744073709551588 == 0'{{$}}
_Static_assert(__builtin_offsetof(struct S, d[-8]) > 0, "");
int a[__builtin_offsetof(struct S, d[-8])];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:7: error: array is too large (18446744073709551588 elements){{$}}
int a2[__builtin_offsetof(struct S, d[-8]) + 100];

// Printed as a signed number.
void indexes(void) {
  i = arr[18446744073709551615u];
  i = arr[~0ul];
  i = arr[4294967295u];
  i = arr[~0u];
  i = arr[9223372036854775808u];
  i = arr[9223372036854775807];
  i = arr[(unsigned __int128)-1];
  i = arr[(__int128)-1];
  i = arr[(unsigned __int128)1 << 64];
  i = arr[(__int128)1 << 100];
  i = arr[(unsigned char)255];
  i = arr[(_Bool)5 + 7];
  i = arr[0x8000000000000000];
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:7: warning: array index -1 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:7: warning: array index -1 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:7: warning: array index 4294967295 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:7: warning: array index 4294967295 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:7: warning: array index -9223372036854775808 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:7: warning: array index 9223372036854775807 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-97]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:7: warning: array index -1 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-99]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:7: warning: array index -1 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-101]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:7: warning: array index 18446744073709551616 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-103]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:7: warning: array index 1267650600228229401496703205376 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-105]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:7: warning: array index 255 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-107]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:7: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-109]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:7: warning: array index -9223372036854775808 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-111]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
