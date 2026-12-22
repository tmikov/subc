// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Initializers of arrays: the bound an initializer of an array of unknown bound gives, the
// excess elements, designators (out of bounds, negative, not constant, not an integer), GNU
// ranges (empty ones), overriding initializers (-Winitializer-overrides) with the note at the
// earlier one, multidimensional arrays with braces elided.
// clang-format off
int n;
int a1_1[] = {1, 2, 3};
int a1_2[2] = {1, 2, 3};
int a1_3[] = {};
int a1_4[] = {[5] = 1};
int a1_5[3] = {[1] = 1, 2, 3};
int a1_6[3] = {[3] = 1};
int a1_7[3] = {[-1] = 1};
int a1_8[] = {[1 ... 3] = 5};
int a1_9[] = {[3 ... 1] = 5};
int a1_11[] = {[n] = 1};
int a1_12[] = {[1.0] = 1};
int a1_13[] = {[4] = 1, [1] = 2, 3};
int a1_14[] = {[2 ... 2] = 1};
int a1_15[4] = {[1 ... 5] = 1};
int a2_10[] = {[1] = 1, [1] = 2};
int a2_17[2] = {1, [0] = 2};
int a2_18[] = {[0 ... 3] = 1, [2] = 5};
int a2_19[3] = {[0] = 1, [0] = 1};
int a3_14[2][2] = {1, 2, 3};
int a3_15[][2] = {1, 2, 3};
int a3_16[2][2] = {{1, 2, 3}};
int a3_17[2][2] = {{1}, 2, 3};
int a3_18[][3] = {{1}, [3] = {2}};
int a3_19[2][2] = {[1][1] = 4, [0] = {1}};
int a3_20[2][2] = {0};
int a3_21[2][2] = {{0}};
int a4_1[5] = {[1] = 1, [3] = 3, [1] = 4, 5};
int a4_2[3] = {[0 ... 2] = 1, [1 ... 2] = 2};
int a4_3[] = {[2] = 1, [0] = 2};
int a4_4[][2] = {[1][1] = 1, {2}};
int a4_5[3] = {[1 ... 0] = 1, [4] = 2};
int a4_6[] = {[-1 ... 2] = 1};
int a4_7[] = {[n ... 2] = 1, [n] = 2};
int a4_8[] = {[(long)&n] = 1};
int a4_9[] = {[1.5 ... 2] = 1};
int a4_10[2] = {[1 ? 1 : 0] = 1, [0 && n] = 2};
int a4_11[] = { [5] = {1} };
int a4_12[] = {{1, 2}, {}};
int a4_13[4] = {[0 ... 1] = 1.5, [1] = 2.5};
int a4_14[3][1] = {[0 ... 2] = {1, 2}};
int f_10(void);
int a1_10[2] = {[0] = f_10(), [0] = 1};
struct S_10 { int a; int b; } s1_10 = {{}, {}};
struct S_10 s2_10 = {{1, 2}};
int a2_10[2][2] = {{{1}}};
struct T_10 { struct S_10 s; } t1_10 = {{{1}}};
union U_10 { struct S_10 s; int i; } u1_10 = {{1}, 2};
union U_10 u2_10 = {.s.b = 1, .s.a = 2};
union U_10 u3_10 = {.s = {1}, .s.b = 2};
union U_10 u4_10 = {.i = 1, .s.a = 2};
int a3_10[] = {[0] = 1, [0 ... 2] = 2};
char c1_10[3] = {[0] = 'a', "b"};
char c2_10[2][3] = {[0][0] = 'a', [0] = "bc"};
struct V_10 { char s[4]; } v1_10 = {.s = "ab", .s = "cd"};
struct V_10 v2_10 = {"ab", .s[1] = 'x', .s = {"y"}};
int a4_10[3] = {1, 2, 3, [0] = 4, 5, 6, 7};
struct S_10 s3_10 = {.b = 1, .a = 2, 3};
void *p1_10 = {0};
int (*fp_10)(void) = {f_10};
int *ip_10[] = {&s1_10.a, &s2_10.b, &a2_10[1][1]};
int ih_1[] = {[0x2000000000000000] = 1};
char ih_2[] = {[0x1000000000000000] = 1};
char ih_3[] = {[0x8000000000000000] = 1};
int ih_4[] = {[0x1000000000000000] = 1, 2, [3] = 4, [0x1000000000000000] = 5};
char ih_5[] = {[0x1000000000000000 ... 0x1000000000000002] = 1, [0x1000000000000001] = 2};
struct { int x; int y[]; } ih_6 = {1, {[0x1000000000000000] = 2}};
int ih_7[] = {[1000000] = 1, [0] = 2};
_Static_assert(sizeof(ih_7) == 4000004, "");
const int ih_8[] = {[0x1000000] = 7, [3] = 1};
enum { IH_8 = ih_8[0x1000000] + ih_8[3] + ih_8[4] };
_Static_assert(IH_8 == 8, "");
char r2_d[] = {[0 ... 3] = 1000};
int r2_b[] = {[0 ... 2] = 0x7fffffff + 1};
struct P_r2 { int x, y; };
struct P_r2 r2_e[] = {[0 ... 2] = {1, 2, 3}};
const struct P_r2 r2_g[2000] = {[0 ... 1999].x = 1, [500 ... 1500].y = 2, [700 ... 701] = {5}};
_Static_assert(r2_g[499].y == 0 && r2_g[500].y == 2 && r2_g[700].x == 5 && r2_g[700].y == 0 && r2_g[702].y == 2 && r2_g[1999].x == 1, "");
int r2_h[] = {[0 ... 0xfffff] = 1, [5] = 2, [0x1000 ... 0x1003] = 3};
_Static_assert(sizeof r2_h == 0x100000 * 4, "");
const int r2_c[0x100000] = {[0 ... 0xffffe] = 1, [5] = 2, [0x1000 ... 0x1003] = 3};
_Static_assert(r2_c[4] == 1 && r2_c[5] == 2 && r2_c[6] == 1 && r2_c[0x1002] == 3 && r2_c[0x1004] == 1 && r2_c[0xfffff] == 0, "");
struct S_r2 { int a, b; };
struct Q_r2 { struct S_r2 s; int y; int arr[2]; };
const struct Q_r2 r2_q1[3] = {[0 ... 2].s = {1 + 2, 2}, [1].s.b = 5};
_Static_assert(r2_q1[0].s.a == 3 && r2_q1[1].s.b == 5 && r2_q1[2].s.b == 2, "");
const struct Q_r2 r2_q2[3] = {[0 ... 2].s.a = 1 + 2, [2].s.b = 5};
_Static_assert(r2_q2[1].s.a == 3 && r2_q2[2].s.b == 5 && r2_q2[1].s.b == 0, "");
const struct Q_r2 r2_q3[3] = {[0 ... 2].arr[1] = {1 + 2}, [0].arr[1] = 4};
_Static_assert(r2_q3[0].arr[1] == 4 && r2_q3[2].arr[1] == 3, "");
const struct Q_r2 r2_q4[3] = {[0 ... 2].s = 1 + 2, [1].s = {7}};
_Static_assert(r2_q4[0].s.a == 3 && r2_q4[1].s.a == 7 && r2_q4[2].s.a == 3, "");
int r2o_a1[3] = {[0 ... 2] = 1, [0 ... 2] = 2};
int r2o_a2[4] = {[1] = 1, [2] = 5, [0 ... 3] = 2};
struct P_r2o { int x, y; };
struct P_r2o r2o_a3[3] = {[0 ... 2].x = 1, [0 ... 2].x = 2};
struct P_r2o r2o_a4[3] = {[0 ... 2] = {1, 2}, [0 ... 2].y = 3};
struct P_r2o r2o_a5[3] = {[0 ... 2].x = 1, [0 ... 2] = {3}};
char r2o_a6[3] = {[0 ... 2] = 1000};
struct P_r2o r2o_a7[3] = {[0 ... 2].z = 1};
int r2o_b1[3] = {[0 ... 2] = 0x7fffffff + 1};
int r2o_b2[3][2] = {[0 ... 2] = {1, 2, 3}};
struct P_r2p { int x, y; };
struct P_r2p r2o_b3[3] = {[0 ... 2] = {1, 2, 3}};
char r2o_b4[3][2] = {[0 ... 2] = "abc"};
struct P_r2p r2o_b5[3] = {[0 ... 2].x = 1, [1] = 5};
int r2o_b6[3] = {[0 ... 2] = (char)1000};
int r2_st[6] = {[3] = 9, [0 ... 5] = 1};
char r2_w[] = {[0 ... 69] = 1000};
int r2_v[] = {[0 ... 69] = 0x7fffffff + 1};
// A conversion is checked once for a range, at its first element (Clang replaces the expression
// with its conversion there), a string literal too long warned of once; the warnings about the
// structure of the lists come for each element, those of a long range's runs reported again.
int *r3_e1[3] = {[0 ... 2] = 1};
int *r3_e2[100] = {[0 ... 99] = 1};
int r3_e3[3] = {[0 ... 2] = (int *)0};
char r3_s1[3][3] = {[0 ... 2] = {"abcd"}};
char r3_s2[100][3] = {[0 ... 99] = {"abcd"}};
struct S_r3 { char c[3]; } r3_s3[100] = {[0 ... 99] = {.c = "abcde"}};
struct T_r3 { char c[3]; int d; } r3_s4[3] = {[0 ... 2] = {"abcd", 1}};
char r3_s5[3][3] = {[0 ... 2] = {"abcd", 1}};
struct B_r3 { int b : 2; } r3_b1[3] = {[0 ... 2].b = 5};
struct B_r3 r3_b2[3] = {[0 ... 2] = {5}};
int *r3_p1[] = {[0 ... 69] = {1}};
int *r3_n1[2][3] = {[0 ... 1][0 ... 2] = 1};
int *r3_n2[2][3] = {[0 ... 1] = {[0 ... 2] = 1}};
int r3_o1[] = {[0 ... 69] = 1, [5] = 2, [0 ... 69] = 3};
int r3_l1[4] = {[1] = 1, [3] = 3, [0 ... 3] = {2}};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:22: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:13:28: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:14:17: error: array designator index (3) exceeds array bounds (3)
// CHECK-NEXT: {{.*}}.c:15:17: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:17:18: error: array designator range [3, 1] is empty
// CHECK-NEXT: {{.*}}.c:18:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:19:17: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:22:24: error: array designator index (5) exceeds array bounds (4)
// CHECK-NEXT: {{.*}}.c:23:31: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:23:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:24:26: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:24:17: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:25:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:25:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:26:32: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:26:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:29:27: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:35:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:35:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:36:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:36:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:36:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:36:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:39:19: error: array designator range [1, 0] is empty
// CHECK-NEXT: {{.*}}.c:40:16: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:41:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:31: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:43:16: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:45:23: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:46:20: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:47:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:47:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:47:40: warning: implicit conversion from 'double' to 'int' changes value from 2.5 to 2
// CHECK-NEXT: {{.*}}.c:47:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:50:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:50:23: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:52:26: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:53:5: error: redefinition of 'a2_10' with a different type: 'int[2][2]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:42: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:55:52: warning: excess elements in union initializer
// CHECK-NEXT: {{.*}}.c:58:29: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:58:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:59:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:59:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:60:29: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:60:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:41: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:61:24: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:62:53: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:62:42: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:63:30: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:63:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:63:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:63:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:64:5: error: redefinition of 'a4_10' with a different type: 'int[3]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:44:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:65:27: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:68:46: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:72:76: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:72:38: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:73:88: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:73:62: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:84:91: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:84:91: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:92:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:92:53: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:72: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:96:50: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:98:60: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:98:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:101:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:101:24: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:101:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:101:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:107:37: error: field designator 'z' does not refer to any field in type 'struct P_r2o'
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:112:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:113:50: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:113:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:115:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:115:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:121:30: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:122:33: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:123:29: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:124:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:125:37: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:126:61: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:127:60: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:128:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:131:31: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:132:42: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:133:46: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:134:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:38: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:135:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:135:32: note: previous initialization is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:22: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:11:14: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:11:14: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:13:28: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:14:17: error: array designator index (3) exceeds array bounds (3)
// CHECK-NEXT: {{.*}}.c:15:17: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:16:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:17:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:17:18: error: array designator range [3, 1] is empty
// CHECK-NEXT: {{.*}}.c:18:17: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:19:17: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:21:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:22:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:22:24: error: array designator index (5) exceeds array bounds (4)
// CHECK-NEXT: {{.*}}.c:23:31: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:23:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:24:26: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:24:17: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:25:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:25:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:25:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:26:32: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:26:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:29:27: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:35:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:35:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:36:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:36:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:36:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:36:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:36:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:36:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:39:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:39:19: error: array designator range [1, 0] is empty
// CHECK-NEXT: {{.*}}.c:40:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:40:16: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:41:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:41:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:41:31: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:16: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:42:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:43:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:43:16: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:44:35: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:45:23: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:46:24: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:46:20: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:47:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:47:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:47:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:47:40: warning: implicit conversion from 'double' to 'int' changes value from 2.5 to 2
// CHECK-NEXT: {{.*}}.c:47:29: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:48:23: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:48:36: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:50:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:50:23: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:51:40: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:51:44: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:52:26: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:53:5: error: redefinition of 'a2_10' with a different type: 'int[2][2]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:42: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:55:52: warning: excess elements in union initializer
// CHECK-NEXT: {{.*}}.c:58:29: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:58:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:59:28: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:59:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:59:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:60:29: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:60:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:41: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:61:24: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:62:53: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:62:42: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:63:30: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:63:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:63:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:63:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:64:5: error: redefinition of 'a4_10' with a different type: 'int[3]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:44:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:65:27: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:68:46: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:72:76: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:72:38: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:73:36: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:73:88: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:73:62: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:74:39: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:74:21: note: initialized flexible array member 'y' is here
// CHECK-NEXT: {{.*}}.c:78:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:80:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:80:28: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:81:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:81:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:83:26: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:83:42: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:84:36: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:84:58: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:84:80: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:84:91: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:84:91: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:85:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:86:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:86:53: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:86:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:32: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:88:67: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:88:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:81: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:47: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:89:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:92:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:92:67: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:92:53: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:93:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:94:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:95:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:96:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:96:72: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:96:50: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:97:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:98:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:98:60: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:98:45: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:99:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:100:21: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:100:36: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:100:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:30: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:101:39: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:101:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:101:24: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:101:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:101:33: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:103:47: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:58: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:104:50: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:43: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:105:47: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:106:22: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:106:31: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:107:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:107:37: error: field designator 'z' does not refer to any field in type 'struct P_r2o'
// CHECK-NEXT: {{.*}}.c:108:21: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:108:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:109:24: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:109:40: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:111:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:111:46: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:112:25: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:112:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:113:30: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:113:50: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:113:41: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:114:21: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:115:29: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:115:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:115:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:116:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:116:29: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24
// CHECK-NEXT: {{.*}}.c:117:18: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:117:39: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:121:21: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:121:30: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:122:23: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:122:33: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:123:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:123:29: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:124:24: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:124:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:125:26: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:125:37: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:126:45: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:126:61: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:127:50: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:127:60: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:128:24: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:128:34: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:128:42: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:129:43: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:129:54: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:28: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:130:38: warning: implicit truncation from 'int' to bit-field changes value from 5 to 1
// CHECK-NEXT: {{.*}}.c:131:20: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:131:31: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:131:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:132:24: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:132:33: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:132:42: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:133:24: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:133:37: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:133:46: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}.c:134:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:134:44: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:134:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:38: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:134:54: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:135:38: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:135:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:135:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:135:32: note: previous initialization is here
// CHECK-NEXT: {{^}}END{{$}}
