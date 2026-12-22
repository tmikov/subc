// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Address constants in static initializers: the addresses of objects with static storage
// duration, of functions and of string literals plus offsets through members and elements,
// pointer arithmetic (out of bounds too), conversions between pointers and to integers of the
// width of a pointer (`(long)&g + 1` stays an address), comparisons and differences Clang
// decides; the narrowing conversions, the arithmetic on addresses converted to integers, the
// comparisons Clang cannot decide and the addresses of thread-local objects are not constants,
// with the error at the culprit.
// clang-format off
int g, h; int arr[10]; struct S { int a; int b[3]; } s; void f(void); static int sg; extern int eg;
struct In { char c; int x; }; struct T { char a; struct { short p; int q; }; struct In ins[4]; } t;
_Thread_local int tg;
int *a1 = &g;
int *a2 = &arr[3];
int *a3 = arr + 3;
int *a4 = &s.b[1];
char *a5 = (char *)&g + 4;
char *a6 = "abc" + 1;
void (*a7)(void) = f;
void (*a8)(void) = &f;
long a9 = (long)&g;
long a13 = (long)&g + 1;
int *a16 = &arr[10];
int *a22 = (int *)0;
int *a23 = (int *)4096;
int *a32 = &*&g;
int **a33 = &a1;
int *a37 = &sg;
int *a38 = &eg;
int (*a40)[10] = &arr;
int *a41 = arr;
long a43 = (long)f;
int *a44 = (int *)&s + 1;
unsigned long a45 = (unsigned long)&((struct S *)0)->b[1];
int *a46 = &((struct S *)0)->b[1];
int *a47 = arr - 1 + 2;
char *a48 = &"abc"[1];
int *a49 = &arr[1] - 1;
int *a51 = 1 ? &g : 0;
short *a53 = &t.p;
int *a54 = &t.q;
int *a55 = &t.ins[2].x;
char *a56 = &t.ins[3].c + 1;
int *p1 = &arr[11];
int *p2 = &s.b[5];
int *p3 = arr - 20;
int *p4 = &g + 2;
int *p5 = (int *)&g + 5;
int *p6 = (int *)(void *)&g;
int *p7 = &tg;
long c1 = (int)&g;
char c2 = (char)&g;
_Bool c3 = (_Bool)&g;
unsigned long c4 = (unsigned long)f;
int c5 = (int)f;
int *c6 = (int *)1234;
int *c7 = (int *)(char)1;
int *c8 = (int *)(long)&g;
long c9 = (long)&g * 2;
short c10 = (short)(long)&g;
long c11 = (long)(int)(long)&g;
__int128 c12 = (__int128)&g;
unsigned long long c13 = (unsigned long long)&g;
long c14 = 1 + (long)&g;
long c15 = (long)&g - 1;
long c16 = -(long)&g;
int c17 = !(long)&g;
long c18 = (long)&g == 0;
long c19 = (long)&g - (long)&g;
long c20 = (long)&arr[4] - (long)&arr[0];
double c21 = (double)(long)&g;
int c22 = (long)&g ? 1 : 2;
int c23 = (int)(_Bool)&g;
int i2 = &g;
long l2 = &g;
int d1 = &g == &g;
int d2 = &g == 0;
int d3 = &g != &h;
int d4 = &arr[1] < &arr[2];
int d5 = f == 0;
int d6 = !&g;
int d7 = &g ? 1 : 2;
long d8 = (char *)&arr[4] - (char *)arr;
_Bool d9 = &g;
int d10 = &g < &h;
int d11 = &g == (int *)4;
int d12 = &arr[10] == &g;
int d13 = (int *)4 == (int *)4;
int d14 = (int *)4 < (int *)8;
int d15 = &arr[2] - &arr[0];
int d16 = &g - &h;
long d17 = (char *)&s.b[1] - (char *)&s;
int d18 = &s.b[2] - &s.a;
int d19 = (int *)8 - (int *)4;
int d20 = (struct S *)0 == 0;
int d21 = (int *)0 + 1 == 0;
int d22 = (char *)&arr[1] - (char *)&g;
int d23 = "abc" + 1 == "abc" + 1;
int d24 = &g > 0;
int d25 = &t.ins[1].x < &t.ins[2].c;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:19:18: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:19:18: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:45:12: warning: array index 11 is past the end of the array (that has type 'int[10]')
// CHECK-NEXT: {{.*}}.c:11:11: note: array 'arr' declared here
// CHECK-NEXT: {{.*}}.c:51:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:52:11: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:52:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:53:11: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:53:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:10: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:56:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:63:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:67:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:69:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:70:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:26: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:72:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:75:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove &
// CHECK-NEXT: {{.*}}.c:75:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:76:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:78:11: warning: comparison of address of 'g' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:81:10: warning: comparison of function 'f' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:81:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:82:12: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:83:11: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:85:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:86:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:87:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:88:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:92:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:98:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:99:17: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:99:17: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:99:30: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:99:30: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:99:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:100:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:101:23: warning: comparison of distinct pointer types ('int *' and 'char *')
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:19:18: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:19:18: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:45:12: warning: array index 11 is past the end of the array (that has type 'int[10]')
// CHECK-NEXT: {{.*}}.c:11:11: note: array 'arr' declared here
// CHECK-NEXT: {{.*}}.c:51:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:52:11: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:52:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:53:11: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:53:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:10: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:56:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:63:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:67:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:69:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:70:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:26: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:72:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:75:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove &
// CHECK-NEXT: {{.*}}.c:75:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:76:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:78:11: warning: comparison of address of 'g' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:81:10: warning: comparison of function 'f' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:81:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:82:12: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:83:11: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:85:13: warning: address of 'g' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:86:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:87:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:88:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:92:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:98:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:99:17: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:99:17: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:99:30: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:99:30: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:99:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:100:14: warning: ordered comparison between pointer and zero ('int *' and 'int') is an extension
// CHECK-NEXT: {{.*}}.c:100:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:101:23: warning: comparison of distinct pointer types ('int *' and 'char *')
// CHECK-NEXT: {{^}}END{{$}}
