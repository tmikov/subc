// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Constant initializers of objects of static storage duration through brace-enclosed lists and
// compound literals: each element in order, the first that is not a constant the culprit (a scalar
// in braces at its '{'), bit-fields that must fold to an integer, address constants of compound
// literals; folding of compound literals and constant objects in integer constant expressions;
// the conversion warnings of their elements, in Clang's order (the last first, a range's element
// once per element), not in unevaluated operands.
// clang-format off
int g_1; int arr_1[10]; struct S1 { int a_1; int b[3]; } s_1; void f_1(void); static int sg_1; extern int eg_1;
int *a1_1 = &g_1;
int *a2_1 = &arr_1[3];
int *a3_1 = arr_1 + 3;
int *a4_1 = &s_1.b[1];
char *a5_1 = (char *)&g_1 + 4;
char *a6_1 = "abc" + 1;
void (*a7_1)(void) = f_1;
void (*a8_1)(void) = &f_1;
long a9_1 = (long)&g_1;
long a13_1 = (long)&g_1 + 1;
int *a16_1 = &arr_1[10];
int *a21_1 = &(int){1};
int *a22_1 = (int *)0;
int *a23_1 = (int *)4096;
int *a32_1 = &*&g_1;
int **a33_1 = &a1_1;
int *a37_1 = &sg_1;
int *a38_1 = &eg_1;
int (*a40_1)[10] = &arr_1;
int *a41_1 = arr_1;
long a43_1 = (long)f_1;
int *a44_1 = (int *)&s_1 + 1;
unsigned long a45_1 = (unsigned long)&((struct S1 *)0)->b[1];
int *a46_1 = &((struct S1 *)0)->b[1];
int *a47_1 = arr_1 - 1 + 2;
char *a48_1 = &"abc"[1];
int *a49_1 = &arr_1[1] - 1;
void *a50_1 = &f_1;
int *a51_1 = 1 ? &g_1 : 0;
const char *a52_1 = __func__;
int g_2; int arr_2[10]; struct S2 { int a_2; int b[3]; } s_2; _Thread_local int tg_2; const int k_2 = 5;
int a18_2 = g_2;
int a19_2 = 1 + g_2 * 2;
int a20_2[] = {1, g_2};
struct S2 s2_2 = {1, {2, g_2}};
long a14_2 = (long)&g_2 * 2;
int a29_2 = k_2;
int a30_2 = *&g_2;
int a31_2 = arr_2[1];
int *a39_2 = &tg_2;
int a42_2 = s_2.a_2;
long a15_2 = &arr_2[3] - &arr_2[1];
long a53_2 = &g_2 - &g_2;
double a24_2 = (double)(long)&g_2;
int a54_2 = (1, g_2);
int a55_2 = 0 && g_2;
int a56_2 = 1 || g_2;
int a57_2 = 0 ? g_2 : 1;
int a58_2 = sizeof(g_2) + 1;
struct S2 s3_2 = s_2;
int *a59_2 = &arr_2[g_2];
int a60_2 = g_2 ? 1 : 2;
const int ci_3 = 3; int g_3; int f_3(void); int fa_3(int); struct R3 { char c[5]; } r_3(void);
int b1_3[ci_3];
enum { F1_3 = ci_3 };
int b2_3["abc"[1] - 'a' + 1];
enum { F2_3 = "abc"[1] };
int b3_3[(int){3}];
int b4_3[__builtin_strlen("abc")];
enum { F3_3 = __builtin_strlen("abc") };
int b5_3[sizeof(f_3())];
int b6_3[sizeof(r_3().c)];
int b7_3[sizeof(fa_3(1, 2))];
int b8_3[(long)&g_3];
enum { F4_3 = (long)&g_3 };
int b9_3[&g_3 != 0];
enum { F5_3 = &g_3 != 0 };
int b10_3[__builtin_constant_p(g_3) ? 1 : 2];
int b11_3[(int)1.5 + (int)2.5];
_Static_assert((int)(1.0 + 1.0) == 2, "");
_Static_assert(ci_3 == 3, "");
int b12_3[0 && g_3];
int b13_3[1 || g_3];
char c1_4 = 300;
int s1_4 = sizeof((char){300});
int s2_4 = sizeof(c1_4 = 300);
int s3_4[(char)300 + 300];
int s4_4 = sizeof(((char[1]){300}));
int s5_4[sizeof((char){300})];
int g5;
int a5_1[2] = {1, g5};
int a5_2 = {g5};
int *a5_3[] = {&g5, (int[]){1, 2}, &(int){3}, 0};
struct B5 { int bf : 8; int m; } b5_1 = {(long)&g5, 1};
struct B5 b5_2 = {1, (long)&g5};
struct L5 { long bf : 8; long m; } l5_1 = {(long)&g5, 1};
struct L5 l5_2 = {1, (long)&g5};
char a5_4[2][3] = {{"ab"}, {g5}};
int a5_5[2] = {1.5, 2, 3};
struct S5 { int x; char c; } s5_1 = {1.5, 300, 4};
int a5_6[2] = {g5, 1.5};
int *a5_7[2] = {1, &g5};
char a5_8[2] = {300, "x"};
int a5_9 = {1.5};
int a5_10 = {{1.5}, 2};
int a5_11[3] = {[0 ... 2] = 1.5};
int a5_12[4] = {[0 ... 1] = 1.5, [1] = 2.5};
int a5_13 = sizeof((int[]){1.5, 2147483647 + 1});
int a5_14[] = {2147483647 + 1, (int){2147483647 + 1}};
int a5_15[2] = {[0] = (int){g5}};
struct S_i3a { int a, b; };
struct R_i3a { struct S_i3a s; int c; };
const struct S_i3a cs_i3a = {1, 2};
const struct R_i3a cr_i3a = { .s = cs_i3a, .s.b = 7 };
_Static_assert(cr_i3a.s.b == 7, "");
_Static_assert(cr_i3a.c == 0, "");
_Static_assert(cr_i3a.s.a == 1, "");
enum { E1_i3a = cr_i3a.s.b };
const struct R_i3a cr2_i3a = { cs_i3a, 3 };
_Static_assert(cr2_i3a.s.a == 1, "");
_Static_assert(cr2_i3a.s.b == 2, "");
_Static_assert(cr2_i3a.c == 3, "");
enum { E2_i3a = cr2_i3a.s.a };
const struct R_i3a cr4_i3a = { .s = (struct S_i3a){1, 2}, .c = 5 };
_Static_assert(cr4_i3a.s.a == 1, "");
_Static_assert(cr4_i3a.c == 5, "");
enum { E4_i3a = cr4_i3a.s.b };
int i4_i3a = cr4_i3a.s.b;
int i2_i3a = cr2_i3a.s.b;
int i1_i3a = cr_i3a.c;
struct T_i3b { char s[4]; int n; };
const struct T_i3b t_i3b = { .s = "abc", .s[1] = 'x' };
_Static_assert(t_i3b.s[0] == 'a', "");
_Static_assert(t_i3b.s[1] == 'x', "");
_Static_assert(t_i3b.n == 0, "");
const char cs2_i3b[2][4] = { "abc", [0][2] = 'y' };
_Static_assert(cs2_i3b[0][2] == 'y', "");
_Static_assert(cs2_i3b[0][0] == 'a', "");
struct S_i3c { int a, b; };
struct R_i3c { struct S_i3c s; int c; };
const struct S_i3c cs_i3c = {1, 2};
enum { E1_i3c = ((struct R_i3c){ .s = cs_i3c, .s.b = 7 }).s.b };
enum { E2_i3c = ((struct R_i3c){ .s = cs_i3c, .s.b = 7 }).c };
enum { E3_i3c = ((struct R_i3c){ .s = cs_i3c, .s.b = 7 }).s.a };
enum { E4_i3c = ((const struct R_i3c){ cs_i3c, 4 }).s.a };
int i5_i3c = ((struct R_i3c){ .s = cs_i3c, .s.b = 7 }).s.b;
_Static_assert(((struct R_i3c){ cs_i3c, 4 }).s.b == 2, "");
enum { E6_i3c = ((struct R_i3c){ (struct S_i3c){5, 6}, 4 }).s.b };
_Static_assert(E6_i3c == 6, "");
const struct S_i3c ca_i3c[2] = {{1, 2}, {3, 4}};
const struct R_i3c cr7_i3c = { ca_i3c[1], 9 };
_Static_assert(cr7_i3c.s.b == 4, "");
const struct R_i3c cr8_i3c = { *&ca_i3c[0], 9 };
_Static_assert(cr8_i3c.s.a == 1, "");
const struct S_i3c *const pcs_i3c = &cs_i3c;
const struct R_i3c cr9_i3c = { *pcs_i3c, 9 };
_Static_assert(cr9_i3c.s.a == 1, "");
struct S_i3d { int a, b; };
struct R_i3d { struct S_i3d s; int c; };
union U_i3d { struct S_i3d s; int i; };
const struct S_i3d cs_i3d = {1, 2};
const struct R_i3d cr_i3d = { .s = cs_i3d, .s.b = 7 };
const struct R_i3d c1_i3d = { cr_i3d.s, 1 };
enum { D1_i3d = c1_i3d.s.a };
const struct R_i3d c2_i3d = { cs_i3d, 2 };
const struct R_i3d c3_i3d = { c2_i3d.s, 3 };
const struct R_i3d c4_i3d = { c3_i3d.s, 4 };
enum { D2_i3d = c4_i3d.s.b, D3_i3d = c4_i3d.c };
_Static_assert(D2_i3d == 2 && D3_i3d == 4, "");
const union U_i3d u1_i3d = { .s = cs_i3d };
enum { D4_i3d = u1_i3d.s.b, D5_i3d = u1_i3d.i };
const struct S_i3d arr_i3d[2] = { cs_i3d, {3, 4} };
enum { D6_i3d = arr_i3d[0].b, D7_i3d = arr_i3d[1].a };
struct S_i3d ncs_i3d = {5, 6};
const volatile struct S_i3d vcs_i3d = {1, 2};
const struct R_i3d c5_i3d = { vcs_i3d, 5 };
enum { D8_i3d = c5_i3d.s.a };
const struct R_i3d c6_i3d = { (const struct S_i3d){7, 8}, 6 };
enum { D9_i3d = c6_i3d.s.b };
const struct R_i3d c7_i3d = { (struct S_i3d){ .a = 1, .b = 2 }, 7 };
enum { D10_i3d = c7_i3d.s.a };
extern const struct S_i3d ecs_i3d;
const struct R_i3d c8_i3d = { ecs_i3d, 8 };
enum { D11_i3d = c8_i3d.s.a };
const struct S_i3d ecs_i3d = {9, 9};
enum { D12_i3d = c8_i3d.s.a };
const struct R_i3d c9_i3d = { arr_i3d[1], 9 };
enum { D13_i3d = c9_i3d.s.a };
const struct R_i3d c10_i3d = { arr_i3d[2], 10 };
enum { D14_i3d = c10_i3d.s.a };
int x1_i3d = c4_i3d.s.a;
int x2_i3d = c6_i3d.s.b;
const struct S_i3d *const ps_i3d = &arr_i3d[1];
const struct R_i3d c11_i3d = { *ps_i3d, 11 };
enum { D15_i3d = c11_i3d.s.b };

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:20: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:16:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:40:21: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:42:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:44:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:45:26: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:46:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:48:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:50:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:51:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:54:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:14: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:55:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:18: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:66:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:73:25: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:63:49: note: 'fa_3' declared here
// CHECK-NEXT: {{.*}}.c:74:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:75:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:75:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:76:11: warning: comparison of address of 'g_3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:76:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:77:16: warning: comparison of address of 'g_3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:82:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:83:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:84:13: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:86:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:91:5: error: redefinition of 'a5_1' with a different type: 'int[2]' vs 'char *'
// CHECK-NEXT: {{.*}}.c:15:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:94:42: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:95:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:96:44: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:98:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:99:24: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:99:16: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:100:48: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:100:43: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:100:38: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:101:20: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:101:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:102:17: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:103:22: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:103:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:103:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:104:13: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:105:14: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:105:21: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:105:15: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:107:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:107:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:107:40: warning: implicit conversion from 'double' to 'int' changes value from 2.5 to 2
// CHECK-NEXT: {{.*}}.c:107:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:109:49: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:109:27: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:110:28: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:114:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:114:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:115:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:115:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:116:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:116:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:117:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:117:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:118:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:118:17: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:130:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:132:44: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:132:35: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:133:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:133:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:134:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:134:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:135:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:135:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:136:40: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:136:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:137:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:137:16: note: initializer of 'cs2_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:136:12: note: declared here
// CHECK-NEXT: {{.*}}.c:138:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:138:16: note: initializer of 'cs2_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:136:12: note: declared here
// CHECK-NEXT: {{.*}}.c:142:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:142:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:142:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:143:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:143:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:143:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:144:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:144:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:144:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:146:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:146:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:146:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:162:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:162:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:163:38: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:164:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:164:17: note: initializer of 'c1_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:163:20: note: declared here
// CHECK-NEXT: {{.*}}.c:171:38: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:171:38: note: read of member 'i' of union with active member 's' is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:176:31: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:177:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:177:17: note: initializer of 'c5_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:176:20: note: declared here
// CHECK-NEXT: {{.*}}.c:183:31: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:184:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:184:18: note: initializer of 'c8_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:183:20: note: declared here
// CHECK-NEXT: {{.*}}.c:186:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:186:18: note: initializer of 'c8_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:183:20: note: declared here
// CHECK-NEXT: {{.*}}.c:189:32: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:190:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:190:18: note: initializer of 'c10_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:189:20: note: declared here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:16:20: warning: adding 'int' to a string does not append to the string
// CHECK-NEXT: {{.*}}.c:16:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:38:7: warning: initializing 'void *' with an expression of type 'void (*)(void)' converts between void pointer and function pointer
// CHECK-NEXT: {{.*}}.c:40:21: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:42:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:44:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:45:26: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:46:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:48:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:50:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:51:17: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:54:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:55:14: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:55:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:18: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:65:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:66:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:67:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:68:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:73:25: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:63:49: note: 'fa_3' declared here
// CHECK-NEXT: {{.*}}.c:74:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:75:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:75:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:76:11: warning: comparison of address of 'g_3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:76:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:77:16: warning: comparison of address of 'g_3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:77:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:80:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:81:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:82:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:83:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:84:13: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:86:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:91:5: error: redefinition of 'a5_1' with a different type: 'int[2]' vs 'char *'
// CHECK-NEXT: {{.*}}.c:15:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:94:42: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:95:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:96:44: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:98:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:99:24: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:99:16: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:100:48: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:100:43: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:100:38: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:101:20: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:101:16: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:102:17: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:103:22: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:103:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:103:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:104:13: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:105:14: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:105:21: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:105:15: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:106:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:107:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:107:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:107:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:107:40: warning: implicit conversion from 'double' to 'int' changes value from 2.5 to 2
// CHECK-NEXT: {{.*}}.c:107:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:109:49: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:109:27: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:110:28: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:114:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:114:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:115:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:115:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:116:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:116:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:117:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:117:16: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:118:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:118:17: note: initializer of 'cr_i3a' is not a constant expression
// CHECK-NEXT: {{.*}}.c:114:20: note: declared here
// CHECK-NEXT: {{.*}}.c:120:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:121:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:122:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:123:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:125:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:126:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:127:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:130:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:132:44: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:132:35: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:133:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:133:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:134:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:134:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:135:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:135:16: note: initializer of 't_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:132:20: note: declared here
// CHECK-NEXT: {{.*}}.c:136:40: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:136:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:137:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:137:16: note: initializer of 'cs2_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:136:12: note: declared here
// CHECK-NEXT: {{.*}}.c:138:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:138:16: note: initializer of 'cs2_i3b' is not a constant expression
// CHECK-NEXT: {{.*}}.c:136:12: note: declared here
// CHECK-NEXT: {{.*}}.c:142:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:142:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:142:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:143:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:143:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:143:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:144:49: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:144:39: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:144:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:145:40: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:146:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:146:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:146:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:147:33: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:148:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:152:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:154:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:157:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:162:46: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:162:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:163:38: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:164:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:164:17: note: initializer of 'c1_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:163:20: note: declared here
// CHECK-NEXT: {{.*}}.c:168:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:168:38: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:171:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:171:38: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:171:38: note: read of member 'i' of union with active member 's' is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:173:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:173:40: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:176:31: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:177:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:177:17: note: initializer of 'c5_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:176:20: note: declared here
// CHECK-NEXT: {{.*}}.c:179:17: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:181:18: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:183:31: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:184:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:184:18: note: initializer of 'c8_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:183:20: note: declared here
// CHECK-NEXT: {{.*}}.c:186:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:186:18: note: initializer of 'c8_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:183:20: note: declared here
// CHECK-NEXT: {{.*}}.c:188:18: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:189:32: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:190:18: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:190:18: note: initializer of 'c10_i3d' is not a constant expression
// CHECK-NEXT: {{.*}}.c:189:20: note: declared here
// CHECK-NEXT: {{.*}}.c:195:18: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{^}}END{{$}}
