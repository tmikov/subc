// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Compound literals: at file scope of static storage, their initializers constants (the culprit
// at its location, the literal then an error); arrays of unknown bound completed by them; their
// addresses as address constants (with offsets of members and elements); reads of their
// subobjects in constant expressions (not of an array that is not const, with Clang's notes);
// invalid types; their spelling in 'typeof' (the type completed, the initializer as written);
// reads of the members and elements of constant objects of aggregate types (unions: the active
// member only).
// clang-format off
int n_5;
int *p1_5 = (int[]){1, 2, 3};
int *p2_5 = &(int){5};
int x1_5 = (int){5};
struct S5 { int a, b; } s1_5 = (struct S5){1, 2};
int y1_5 = ((int[]){1, 2})[1];
int *p3_5 = (int[]){n_5};
const char *p4_5 = (const char[]){"abc"};
int x2_5 = ((struct S5){1, 2}).b;
int *p5_5 = (int[2]){1, 2, 3};
int arr_5[] = (int[]){1, 2};
int x3_5[((int[]){1, 2})[1]];
typedef __typeof__((int[]){1, 2, 3}) T1_5;
typedef __typeof__((const int){1}) T2_5;
int n_6;
int z1_6 = sizeof((int[n_6]){0});
int z2_6 = sizeof((void){0});
int z3_6 = sizeof((int(void)){0});
int z4_6 = sizeof((struct I){0});
int z5_6 = sizeof((int[]){});
int z6_6 = sizeof((int){});
int *z7_6 = (int[]){1};
int g_4; int arr_4[10]; struct S4 { int a; int b[3]; } s_4;
int *a1_4 = (int[]){1, 2, 3};
int *a2_4 = &(int){5};
int *a3_4 = &((int[]){1, 2, 3})[1];
int *a4_4 = ((int[]){1, 2, 3}) + 4;
struct S4 *a5_4 = &(struct S4){1, {2, 3}};
int *a6_4 = &(struct S4){1, {2, 3}}.b[2];
int x1_4 = (int){g_4};
int x2_4 = ((struct S4){1, {2}}).b[1];
int x3_4 = ((const int[]){1, 2})[1];
int x4_4 = ((int[]){1, 2})[1];
const struct S4 cs_4 = {1, {2, 3}};
int x5_4 = cs_4.b[1];
int x6_4 = cs_4.b[2];
struct S4 s7_4 = cs_4;
int x8_4 = ((const struct S4){1}).b[0];
enum { E1_4 = cs_4.b[1], E2_4 = ((struct S4){1, {2, 3}}).b[2], E3_4 = (int){4} };
int k_4[cs_4.b[0]];
const char str_4[] = "abc";
enum { E4_4 = str_4[1], E5_4 = str_4[3] };
const int ka_4[3] = {[2] = 7};
enum { E6_4 = ka_4[2], E7_4 = ka_4[0] };
int arr2_4[ka_4[2]];
const union { int i; char c; } cu_4 = {.c = 1};
enum { E8_4 = cu_4.c, E9_4 = cu_4.i };
struct S4 *p9_4 = &(struct S4){.a = g_4};
_Static_assert(((struct S4){1, {2, 3}}).b[1] == 3, "");
_Static_assert(ka_4[1] == 0, "");
struct P2 { int x, y; };
__typeof__((int[]){1, [3] = 2, [4 ... 5] = 7}) *q2_1 = 1.0;
__typeof__((struct P2){.y = 1, 2}) *q2_2 = 1.0;
__typeof__((struct P2){ x: 1, }) *q2_3 = 1.0;
__typeof__((int[][2]){{1}, {}}) *q2_4 = 1.0;
__typeof__((char[]){"ab"}) *q2_5 = 1.0;
__typeof__((char[]){("ab")}) *q2_6 = 1.0;
__typeof__((int){}) *q2_7 = 1.0;
__typeof__((struct P2){.x = 1.5}.y) *q2_8 = 1.0;
__typeof__((struct P2){[0] = 1}) *q2_9 = 1.0;
__typeof__((int[]){[1] 2}) *q2_10 = 1.0;
__typeof__((int[]){1, [3] = 2, [4 ... 5] = 7}) *q7_1 = 1.0;
__typeof__((int[]){[0 ... 1] = 2, [1] = 3}) *q7_11 = 1.0;
__typeof__((struct P2){.x = (int){1}, {}}) *q7_12 = 1.0;
__typeof__(__extension__ (int[]){[0 ... 1] = 2}) *q7_13 = 1.0;
__extension__ int q7_14[] = {[0 ... 1] = 2, 3};
__extension__ struct P2 q7_15 = { y: 1 };
__typeof__(int){1} q7_16 = 1.0;
_Static_assert(((int[]){1, 2})[0] == 2, "");
_Static_assert((int){3} == 2, "");
int g_9;
struct S9 { int a; int b[3]; };
enum { E1_9 = &((int[]){1, 2})[1] < &g_9 };
enum { E2_9 = &((struct S9){1, {2, 3}}).b[2] != 0 };
enum { E3_9 = (long)&((struct S9){1}).b[1] };
enum { E4_9 = &(int){1} == &(int){1} };
int *p5_9 = &((int[]){1, 2})[1];
long d6_9 = &((int[]){1, 2, 3})[2] - &((int[]){1, 2, 3})[0];
int *p7_9 = (int[3]){1} + 3;
int *p8_9 = (int[3]){1} + 4;
enum { E9_9 = ((int[]){1, 2}) + 5 != 0 };
_Static_assert(&((int[]){1,2})[1] - &((int[]){1,2})[0] == 1, "");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:28: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:22:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:26:19: error: variable-sized object may not be initialized
// CHECK-NEXT: {{.*}}.c:27:19: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:28:30: error: illegal initializer type 'int (void)'
// CHECK-NEXT: {{.*}}.c:29:19: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:29:27: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:40:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:50:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:55:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:57:30: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:57:30: note: read of member 'i' of union with active member 'c' is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:58:37: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:49: error: initializing 'typeof ((int[6]){1, [3] = 2, [4 ... 5] = 7}) *' (aka 'int (*)[6]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:63:32: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:63:37: error: initializing 'typeof ((struct P2){.y = 1, 2}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:64:25: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:64:35: error: initializing 'typeof ((struct P2){x: 1}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:65:34: error: initializing 'typeof ((int[2][2]){{[{][{]}}1}, {{{[}][}]}}) *' (aka 'int (*)[2][2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:66:29: error: initializing 'typeof ((char[3]){"ab"}) *' (aka 'char (*)[3]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:67:31: error: initializing 'typeof ((char[3]){("ab")}) *' (aka 'char (*)[3]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:68:22: error: initializing 'typeof ((int){}) *' (aka 'int *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:69:38: error: initializing 'typeof ((struct P2){.x = 1.5}.y) *' (aka 'int *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:70:24: error: array designator cannot initialize non-array type 'struct P2'
// CHECK-NEXT: {{.*}}.c:71:24: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:71:29: error: initializing 'typeof ((int[2]){[1] = 2}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:72:49: error: initializing 'typeof ((int[6]){1, [3] = 2, [4 ... 5] = 7}) *' (aka 'int (*)[6]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:73:41: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:73:32: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:73:46: error: initializing 'typeof ((int[2]){[0 ... 1] = 2, [1] = 3}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:74:45: error: initializing 'typeof ((struct P2){.x = (int){1}, {{{[}][}]}}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:75:51: error: initializing 'typeof (__extension__ (int[2]){[0 ... 1] = 2}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:77:35: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:79:17: note: declared here
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion failed due to requirement '(int){3} == 2': 
// CHECK-NEXT: {{.*}}.c:80:25: note: expression evaluates to '3 == 2'
// CHECK-NEXT: {{.*}}.c:83:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:83:35: note: comparison between '&(int[2]){1, 2}[1]' and '&g_9' has unspecified value
// CHECK-NEXT: {{.*}}.c:85:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:85:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:86:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:86:25: note: comparison of addresses of literals has unspecified value
// CHECK-NEXT: {{.*}}.c:88:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:92:35: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:16:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:28: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:21:5: warning: initialization of an array of type 'int[]' from a compound literal of type 'int[2]' is a GNU extension
// CHECK-NEXT: {{.*}}.c:22:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:26:19: error: variable-sized object may not be initialized
// CHECK-NEXT: {{.*}}.c:27:19: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:28:30: error: illegal initializer type 'int (void)'
// CHECK-NEXT: {{.*}}.c:29:19: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:29:27: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:30:26: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:30:26: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:31:24: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:40:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:49:33: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:49:71: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:50:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:52:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:52:32: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:54:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:54:31: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:55:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:57:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:57:30: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:57:30: note: read of member 'i' of union with active member 'c' is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:58:37: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:59:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:60:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:62:35: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:62:49: error: initializing 'typeof ((int[6]){1, [3] = 2, [4 ... 5] = 7}) *' (aka 'int (*)[6]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:63:32: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:63:37: error: initializing 'typeof ((struct P2){.y = 1, 2}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:64:25: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:64:35: error: initializing 'typeof ((struct P2){x: 1}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:65:28: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:65:34: error: initializing 'typeof ((int[2][2]){{[{][{]}}1}, {{{[}][}]}}) *' (aka 'int (*)[2][2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:66:29: error: initializing 'typeof ((char[3]){"ab"}) *' (aka 'char (*)[3]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:67:31: error: initializing 'typeof ((char[3]){("ab")}) *' (aka 'char (*)[3]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:68:17: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:68:22: error: initializing 'typeof ((int){}) *' (aka 'int *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:69:38: error: initializing 'typeof ((struct P2){.x = 1.5}.y) *' (aka 'int *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:70:24: error: array designator cannot initialize non-array type 'struct P2'
// CHECK-NEXT: {{.*}}.c:71:24: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:71:29: error: initializing 'typeof ((int[2]){[1] = 2}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:72:35: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:72:49: error: initializing 'typeof ((int[6]){1, [3] = 2, [4 ... 5] = 7}) *' (aka 'int (*)[6]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:73:23: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:73:41: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:73:32: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:73:46: error: initializing 'typeof ((int[2]){[0 ... 1] = 2, [1] = 3}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:74:39: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:74:45: error: initializing 'typeof ((struct P2){.x = (int){1}, {{{[}][}]}}) *' (aka 'struct P2 *') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:75:51: error: initializing 'typeof (__extension__ (int[2]){[0 ... 1] = 2}) *' (aka 'int (*)[2]') with an expression of incompatible type 'double'
// CHECK-NEXT: {{.*}}.c:77:35: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:79:16: note: subexpression not valid in a constant expression
// CHECK-NEXT: {{.*}}.c:79:17: note: declared here
// CHECK-NEXT: {{.*}}.c:80:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:80:16: error: static assertion failed due to requirement '(int){3} == 2': 
// CHECK-NEXT: {{.*}}.c:80:25: note: expression evaluates to '3 == 2'
// CHECK-NEXT: {{.*}}.c:83:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:83:35: note: comparison between '&(int[2]){1, 2}[1]' and '&g_9' has unspecified value
// CHECK-NEXT: {{.*}}.c:84:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:85:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:85:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:86:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:86:25: note: comparison of addresses of literals has unspecified value
// CHECK-NEXT: {{.*}}.c:88:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:91:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:91:31: note: cannot refer to element 5 of array of 2 elements in a constant expression
// CHECK-NEXT: {{.*}}.c:92:35: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{^}}END{{$}}
