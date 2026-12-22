// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Initializers of structures and unions: positional, designated (unknown names, with Clang's
// typo correction; designators of the wrong kind), excess elements, GNU old-style designators,
// nested records with braces elided and designator chains, overrides, unions and their one
// member, flexible array members (a GNU extension at file scope, an error elsewhere), anonymous
// members, bit-fields (unnamed ones skipped, truncated constants warned about), records from
// expressions.
// clang-format off
struct P1 { int x, y; };
struct P1 p1_1 = {1, 2};
struct P1 p1_2 = {.y = 2};
struct P1 p1_3 = {.z = 1};
struct P1 p1_4 = {1, 2, 3};
struct P1 p1_5 = {[0] = 1};
int arr1[2] = {.x = 1};
struct P1 p1_6 = {.y = 1, 2};
struct P1 p1_7 = {.x = 1, .y = 2, };
struct P1 p1_8 = {.xx = 1};
struct P1 p1_9 = {.x.y = 1};
struct P1 p1_10 = {.y = 1, .x = 2};
struct P1 p1_11 = { y: 1 };
struct P1 p1_12 = {1, .x = 2};
struct P2 { int x, y; };
struct Q2 { struct P2 p; int a[2]; };
struct Q2 q2_1 = {1, 2, 3, 4};
struct Q2 q2_2 = {.p.y = 1, .a[1] = 2};
struct Q2 q2_3 = {.p = {1, 2}, .p.x = 5};
struct Q2 q2_4 = {{1}, {2}};
struct Q2 q2_5 = {.p.x = 1, .p = {2}};
struct Q2 q2_6 = {{1, 2, 3}};
struct Q2 q2_7 = {.a = {1}, .a[1] = 2};
struct P2 ps2_[] = {[1].y = 3, [0] = {1, 2}};
struct P2 ps2_2[] = {1, 2, 3};
struct P2 ps2_3[2] = {{1, 2}, {3, 4}, {5, 6}};
union U3 { int i; float f; char c[4]; };
union U3 u3_1 = {1.5};
union U3 u3_2 = {.f = 1.5};
union U3 u3_3 = {1, 2};
union U3 u3_4 = {.i = 1, .f = 2};
union U3 u3_5 = {.c = "abc"};
union U3 u3_6 = {.c[2] = 1};
union U3 u3_7 = {};
union U3 u3_8 = {{1}};
union U3 u3_9 = {.f = 1, .f = 2};
union V3 { struct { int a, b; } s; int i; } v3_1 = {.s.a = 1, .s.b = 2};
union V3 v3_2 = {.s.a = 1, .i = 2};
struct F4 { int n; int d[]; };
struct F4 f4_1 = {1, {2, 3}};
struct F4 f4_2 = {1};
struct F4 f4_3 = {.d = {1}};
struct F4 f4_4 = {1, 2, 3};
struct F4 f4_5[2] = {{1, {2}}};
struct F4 f4_6 = {1, {}};
struct F4 f4_7 = {.n = 1, .d[2] = 5};
struct A4 { int x; struct { int y; }; union { int z; float w; }; } a4_1 = {1, 2, 3};
struct A4 a4_2 = {.y = 2, .w = 1.0f};
struct B4 { int a : 3; unsigned b : 1; int c : 1; } b4_1 = {4, 2, 1};
struct N4 { char name[4]; int k; } n4_1 = {"abcd", 1};
struct N4 n4_2 = {"abcde", 1};
struct N4 n4_3 = {'a', 'b', 'c', 'd', 5};
struct N4 n4_4 = {{"ab"}, 1};
struct G4 { struct F4 f; } g4_1 = {{1, {2}}};
struct S5 { int a; int b; } s5_0;
const struct S5 cs5 = {1, 2};
struct S5 s5_1 = {};
struct S5 s5_2 = {0};
struct S5 s5_3 = 0;
struct S5 s5_4 = s5_0;
struct S5 s5_5 = cs5;
struct S5 s5_6 = {s5_0.a};
struct S5 s5_7 = {.a = 1};
struct T6 { int abcd; int b; } t6_1 = {.abcdX = 1};
struct T6 t6_2 = {.aXYd = 1, .bb = 2};
struct T6 t6_3 = {.abcdX = 1.5, .abcdX = 2};
struct T7 { struct { int inner; }; } t7_1 = {.innerr = 1};
struct P8 { int x, y; };
struct Q8 { struct P8 p; int a[2]; };
union U8 { int i; float f; char c[4]; };
struct P8 a1[3] = {[0 ... 2] = {1, 2}, [1].y = 5};
struct P8 a2[2] = {[0] = (struct P8){1, 2}, [0].y = 3};
struct Q8 q1 = {.p = (struct P8){1, 2}, .p.x = 7, .p.y = 8};
struct Q8 q2 = {{1}, .p.y = 2, 3, 4};
struct Q8 q3 = {.a[1] = 1, .a = {2}};
struct Q8 q4 = {.a = {1, 2}, .a[0] = 3};
union U8 u1 = {.c = "ab", .c[1] = 'x'};
union U8 u2 = {.c[1] = 'x', .i = 3};
union U8 u3 = {.i = 1, .c[0] = 2};
struct P8 a3[2] = {1, 2, [0].x = 3, 4, 5};
int b1_8[5] = {[1] = 1, [3] = 3, [1] = 4, 5};
int b2_8[3] = {[0 ... 2] = 1, [1 ... 2] = 2};
struct R8 { int a; struct P8 p; int b; } r1 = {.p.y = 1, 2, 3};
struct R8 r2 = {1, .p = {2}, .p.y = 9, 10};
char s1_8[2][3] = {"ab", [0][1] = 'c'};
struct N8 { char n[4]; int k; } n1 = {.n = "abc", .n[0] = 'z'};
struct N8 n2 = {"abc", 1, .n[3] = 'd'};
struct A8 { int x; struct { int y; int z; }; union { int w; float v; }; } x1 = {.z = 1, 2, .v = 3, .w = 4};
struct A8 x2 = {1, {2, 3}, {4}};
struct A8 x3 = {.y = 1, .x = 2, 3};
int c1_8[] = {[2] = 1, [0] = 2};
int c2_8[][2] = {[1][1] = 1, {2}};
struct F9 { int n; int d[]; };
struct F9 f1_9 = {.d = {1, 2}, .n = 3};
struct F9 f2_9 = {1, .d = "x"};
struct F9 f3_9 = {1, .d = 5};
struct F9 f4_9 = {1, .d[0] = 5};
struct F9 f5_9 = {1, {}};
struct F9 f6_9[1] = {{1}};
struct F9 f7_9 = (struct F9){1, {2}};
struct CF9 { int n; char c[]; } cf1_9 = {1, "abc"};
struct CF9 cf2_9 = {1, {"abc"}};
struct E9 {} e1_9 = {};
struct X9 { struct E9 e; int a; } x1_9 = {1, 2};
struct X9 x2_9 = {{}, 2};
struct Y9 { int a[0]; int b; } y1_9 = {1, 2};
int z0_9[0] = {};
int z1_9[0] = {1};
struct B9 { int a : 3; int : 4; int c; } b1_9 = {1, 2, 3};
struct B9 b2_9 = {.c = 1, 2};
_Complex double cd1_9 = {1.5, 2.5, 3.5};
_Complex double cd2_9 = {{1}};
_Complex int ci_9 = {1, 2};
double _Complex cd3_9 = {.x = 1};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:20: error: field designator 'z' does not refer to any field in type 'struct P1'
// CHECK-NEXT: {{.*}}.c:14:25: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:15:19: error: array designator cannot initialize non-array type 'struct P1'
// CHECK-NEXT: {{.*}}.c:16:16: error: field designator cannot initialize a non-struct, non-union type 'int[2]'
// CHECK-NEXT: {{.*}}.c:17:27: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:19:20: error: field designator 'xx' does not refer to any field in type 'struct P1'
// CHECK-NEXT: {{.*}}.c:20:21: error: field designator cannot initialize a non-struct, non-union type 'int'
// CHECK-NEXT: {{.*}}.c:22:21: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:23:28: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:23:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:28:39: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:28:25: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:30:34: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:30:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:31:26: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:35:39: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:37:18: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:39:21: warning: excess elements in union initializer
// CHECK-NEXT: {{.*}}.c:40:26: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:40:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:44:18: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:45:31: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:45:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:47:28: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:47:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:53:26: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:55:29: error: designator into flexible array member subobject
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:55:35: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:58:61: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:58:64: warning: implicit truncation from 'int' to bit-field changes value from 2 to 0
// CHECK-NEXT: {{.*}}.c:58:67: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:60:19: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:63:40: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:68:11: error: initializing 'struct S5' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:69:18: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:73:41: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:74:20: error: field designator 'aXYd' does not refer to any field in type 'struct T6'
// CHECK-NEXT: {{.*}}.c:74:31: error: field designator 'bb' does not refer to any field in type 'struct T6'
// CHECK-NEXT: {{.*}}.c:75:20: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:75:34: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:75:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:75:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:76:47: error: field designator 'innerr' does not refer to any field in type 'struct T7'
// CHECK-NEXT: {{.*}}.c:80:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:80:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:81:48: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:81:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:82:43: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:82:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:82:53: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:82:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:84:33: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:19: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:85:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:85:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:87:29: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:87:18: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:24: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:89:34: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:89:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:89:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:89:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:90:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:90:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:91:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:91:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:91:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:91:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:92:61: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:94:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:94:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:95:53: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:95:44: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:96:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:96:17: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:97:92: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:97:89: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:97:100: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:97:97: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:99:33: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:99:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:104:27: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:104:27: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:105:27: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:106:24: error: designator into flexible array member subobject
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:106:30: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:109:33: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:113:43: error: initializer for aggregate with no elements requires explicit braces
// CHECK-NEXT: {{.*}}.c:115:40: error: initializer for aggregate with no elements requires explicit braces
// CHECK-NEXT: {{.*}}.c:117:16: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:118:56: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:119:27: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:120:36: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:121:26: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:123:17: error: initialization of non-aggregate type '_Complex double' with a designated initializer list
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:13:20: error: field designator 'z' does not refer to any field in type 'struct P1'
// CHECK-NEXT: {{.*}}.c:14:25: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:15:19: error: array designator cannot initialize non-array type 'struct P1'
// CHECK-NEXT: {{.*}}.c:16:16: error: field designator cannot initialize a non-struct, non-union type 'int[2]'
// CHECK-NEXT: {{.*}}.c:17:27: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:19:20: error: field designator 'xx' does not refer to any field in type 'struct P1'
// CHECK-NEXT: {{.*}}.c:20:21: error: field designator cannot initialize a non-struct, non-union type 'int'
// CHECK-NEXT: {{.*}}.c:22:21: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:23:28: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:23:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:28:39: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:28:25: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:30:34: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:30:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:31:26: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:35:39: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:37:18: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1
// CHECK-NEXT: {{.*}}.c:39:21: warning: excess elements in union initializer
// CHECK-NEXT: {{.*}}.c:40:26: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:40:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:43:17: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:44:18: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:45:31: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:45:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:47:28: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:47:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:49:22: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:51:24: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:52:22: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:53:15: warning: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:53:26: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:54:22: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:54:22: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:54:22: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:55:29: error: designator into flexible array member subobject
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:55:35: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:58:61: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4
// CHECK-NEXT: {{.*}}.c:58:64: warning: implicit truncation from 'int' to bit-field changes value from 2 to 0
// CHECK-NEXT: {{.*}}.c:58:67: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1
// CHECK-NEXT: {{.*}}.c:60:19: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:63:23: warning: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:63:40: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:48:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:66:18: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:68:11: error: initializing 'struct S5' with an expression of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:69:18: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:73:41: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:74:20: error: field designator 'aXYd' does not refer to any field in type 'struct T6'
// CHECK-NEXT: {{.*}}.c:74:31: error: field designator 'bb' does not refer to any field in type 'struct T6'
// CHECK-NEXT: {{.*}}.c:75:20: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:75:34: error: field designator 'abcdX' does not refer to any field in type 'struct T6'; did you mean 'abcd'?
// CHECK-NEXT: {{.*}}.c:73:17: note: 'abcd' declared here
// CHECK-NEXT: {{.*}}.c:75:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:75:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:76:47: error: field designator 'innerr' does not refer to any field in type 'struct T7'
// CHECK-NEXT: {{.*}}.c:80:23: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:80:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:80:36: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:81:48: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:81:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:82:43: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:82:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:82:53: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:82:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:84:33: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:84:19: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:85:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:85:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:86:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:86:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:87:29: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:87:18: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:88:24: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:88:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:89:34: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:89:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:89:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:89:23: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:90:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:90:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:91:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:91:34: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:91:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:91:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:91:43: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:91:28: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:92:61: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:94:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:94:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:95:53: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:95:44: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:96:29: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:96:17: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:97:92: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:97:89: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:97:100: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:97:97: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:99:33: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:99:22: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:103:24: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:104:27: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:104:27: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[2]'
// CHECK-NEXT: {{.*}}.c:104:27: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:105:27: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:106:24: error: designator into flexible array member subobject
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:106:30: error: flexible array requires brace-enclosed initializer
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:107:22: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:107:22: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:107:22: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:108:15: warning: 'struct F9' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:109:33: error: initialization of flexible array member is not allowed
// CHECK-NEXT: {{.*}}.c:102:24: note: initialized flexible array member 'd' is here
// CHECK-NEXT: {{.*}}.c:110:45: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:110:26: note: initialized flexible array member 'c' is here
// CHECK-NEXT: {{.*}}.c:111:24: warning: flexible array initialization is a GNU extension
// CHECK-NEXT: {{.*}}.c:110:26: note: initialized flexible array member 'c' is here
// CHECK-NEXT: {{.*}}.c:112:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:112:21: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:113:43: error: initializer for aggregate with no elements requires explicit braces
// CHECK-NEXT: {{.*}}.c:114:19: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:115:19: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:115:40: error: initializer for aggregate with no elements requires explicit braces
// CHECK-NEXT: {{.*}}.c:116:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:116:15: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:117:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:117:16: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:118:56: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:119:27: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}.c:120:25: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:120:36: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:121:26: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:122:10: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:122:21: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}.c:123:17: error: initialization of non-aggregate type '_Complex double' with a designated initializer list
// CHECK-NEXT: {{^}}END{{$}}
