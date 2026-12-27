// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -w -fsyntax-only -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Items with elided braces over an expression that is not a constant: a static initializer is an
// error exactly when something of the expression is left in the value, once. Each object with
// nothing left (`full`) stands beside the same one with a hole. Clang 18 has no such error but in
// element 0 of hole7 (nor elided braces in an atomic object), GCC has one for all.
// clang-format off
typedef struct { int v; } One;
typedef struct { char a, b, c, d; } S;
typedef struct { S s; char y; } Q;
typedef struct { Q q; int z; } R;
typedef union { S s; int i; } U;
extern One one; extern S es; extern Q eq; extern R er; extern U eu;
int f(void);

// One member; the last items; a designator after them, or before them.
struct H { One o; int k; };
struct H one1 = {.o = one, .o = 9};
Q full1 = {.s = es, .s = 1, 2, 3, 4};
Q hole1 = {.s = es, .s = 1, 2, 3};
Q full2 = {.s = es, .s = 1, 2, 3, .s.d = 4};
Q hole2 = {.s = es, .s = 1, 2, .s.d = 4};
Q full3 = {.s = es, .s.d = 4, .s = 1, 2, 3};
Q hole3 = {.s = es, .s.d = 4, .s = 1, 2};
// What a designator had changed, changed again.
const S cs = {5, 6, 7, 8};
Q full4 = {.s = cs, .s.a = f(), .s = 1};
Q hole4 = {.s = cs, .s.b = f(), .s = 1};
Q full5 = {.s = cs, .s.b = f(), .s = 1, 2};
// Ranges: an element with nothing left beside others that have the whole expression.
Q full6[3] = {[0 ... 2].s = es, [0 ... 2] = 1, 2, 3, 4, [0].s.b = 2, [0].s.c = 3, [0].s.d = 4,
              [1] = {{1}}};
Q hole6[3] = {[0 ... 2].s = es, [0 ... 2] = 1, 2, 3, 4};
struct H full7[2] = {[0 ... 1].o = one, [0 ... 1] = 9};
struct H hole7[2] = {[0 ... 1].o = one, [1] = 9};
struct { int m[8]; int n; } ew; extern __typeof__(ew) em;
struct { __typeof__(ew) w; } full8 = {.w = em, .w.m[2 ... 7] = 3, .w.n = 1, .w = 1, 2};
struct { __typeof__(ew) w; } hole8 = {.w = em, .w.m[3 ... 7] = 3, .w.n = 1, .w = 1, 2};
struct Long { int m[0x40000000]; }; extern struct Long el;
struct { struct Long w; } full9 = {.w = el, .w.m[1 ... 0x3fffffff] = 3, .w = 1};
struct { struct Long w; } hole9 = {.w = el, .w.m[2 ... 0x3fffffff] = 3, .w = 1};
// Through a nested structure, and an update in the changes.
struct { R r; } full10 = {.r = er, .r = 1, 2, 3, 4, 5, 6};
struct { R r; } hole10 = {.r = er, .r = 1, 2, 3, 4, .r.z = 6};
struct { R r; } full11 = {.r = er, .r.q = eq, .r.z = 6, .r = 1, 2, 3, 4, 5};
struct { R r; } hole11 = {.r = er, .r.q = eq, .r.z = 6, .r = 1, 2, 3, 4};
struct { R r; } hole12 = {.r = er, .r.q.s = es, .r.q.s = 1, 2, 3, 4, .r.z = 6, .r = 5};
struct { R r; } full12 = {.r = er, .r.q.s = es, .r.q.s = 1, 2, 3, 4, .r.z = 6, .r.q.y = 7, .r = 5};
// Unions: only the member the changes have counts.
struct { U u; } full13 = {.u = eu, .u = 1, 2, 3, 4};
struct { U u; } hole13 = {.u = eu, .u = 1, 2, 3};
struct { struct { U u; char q; } in; int n; } full14 = {.in.u = eu, .in.u.i = 5, .in = 1, 2, 3, 4};
union B { char c; int i; }; extern union B eb; struct { union B u; } full15 = {.u = eb, .u = 1};
// The list a union was left with, whose rest is zero.
struct { U u; } full16 = {.u = (U){.i = 1}, .u.s.b = f(), .u = 1, 2};
struct { U u; } hole16 = {.u = (U){.i = 1}, .u.s.b = f(), .u = 1};
// Unnamed bit-fields, empty structures and arrays are nothing; members of anonymous ones are.
typedef struct { int : 5; } Padding;
typedef struct {
  int b : 3; int : 4; struct {} e; Padding p[2]; int z[0]; struct { int m; union { int n; }; };
  int : 0;
} Bits;
extern Bits ebits;
struct { Bits b; } full17 = {.b = ebits, .b = 1, .b.m = 2, .b.n = 3};
struct { Bits b; } hole17 = {.b = ebits, .b = 1, .b.m = 2};
typedef struct {} Empty; Empty fe(void); typedef struct { int a; Empty e; int b; } Around;
const Around ca = {1};
struct { Around r; } full21 = {.r = ca, .r.e = fe(), .r = 1};
// A bit-field changed after it had no integer value.
struct Bit { int x : 3, y : 4; }; const struct Bit cbit = {1, 2};
struct { struct Bit b; } full18 = {.b = cbit, .b.x = f(), .b = 1};
struct { struct Bit b; } hole18 = {.b = cbit, .b.y = f(), .b = 1};
struct Long40 { int x; long y : 40; }; const struct Long40 c40 = {1, 2};
struct { struct Long40 b; } hole23 = {.b = c40, .b.y = (long)&full1, .b = 1};
// Atomic objects; a string.
extern _Atomic S eat;
struct { _Atomic S s; } full19 = {.s = eat, .s = 1, 2, 3, 4};
struct { _Atomic S s; } hole19 = {.s = eat, .s = 1, 2, 3};
struct { char t[4]; int n; } string = {.t = "abc", .t = 'x', .n = 1};
// A flexible array member of the expression has no elements.
typedef struct { int n; char m; char t[]; } Flex; extern Flex ef;
struct { Flex f; } full22 = {.f = ef, .f = 1, 2};
struct { Flex f; } hole26 = {.f = ef, .f = 1};
// The braced list of a complex number.
struct Complex { int k; _Complex double c; }; const struct Complex cc = {1, 2};
struct { struct Complex z; } full20 = {.z = cc, .z.c = {f(), 2}, .z = 1, 3};
struct { struct Complex z; } hole20 = {.z = cc, .z.c = {f(), 2}, .z = 1};
// Two expressions left: one error, at the first in the object.
Q hole21 = {.s = es, .s.b = f(), .s = 1};
Q hole22[2] = {[1].s = es, [0].s = es, [0] = 1, [1] = 1};
// The second of two updates; and what an update within the changes had changed, far apart.
struct { struct H h; Q q; } hole24 = {.h.o = one, .h = 9, .q.s = es, .q = 1};
struct Far { int a; struct { int m[0x1000000]; } q; }; const struct Far cfar = {1};
struct { struct Far r; } hole25 = {.r = cfar, .r.q = cfar.q, .r.q.m[0x100000] = 5, .r.q = 1,
                                   .r.q.m[100] = f(), .r = 9};
// What designators changed, then elided braces: parts with a gap between them, and braces, which
// leave nothing of the expression.
typedef struct { int a; char b; } P; typedef struct { P s[3]; int k; } Row; extern Row er3;
struct { Row r; } full24 = {.r = er3, .r.s[1] = {1, 2}, .r.k = 3, .r = 4, 5, .r.s[2] = {6, 7}};
struct { Row r; } hole27 = {.r = er3, .r.s[1] = {1, 2}, .r.k = 3, .r = 4, .r.s[2] = {6, 7}};
struct { Row r; } full25 = {.r = er3, .r.s = {{1}}, .r.k = 2, .r = 3};
struct { Row r; } hole28 = {.r = er3, .r.s = {{1}}, .r = 3};
struct { Row r; } hole29 = {.r = er3, .r.k = 1, .r = 2, .r.s[0 ... 2].b = 3};
// Elements of ranges, once with the expression under them and once without.
Row full26[3] = {[2] = er3, [0 ... 2].s[0 ... 2] = 1, 2, [0 ... 2] = 3, 4, 5, 6, 7, 8,
                 [2].s[0 ... 1] = {4, 5}, [0 ... 2].k = 9};
Row hole30[3] = {[2] = er3, [0 ... 2].s[0 ... 2] = 1, [0 ... 2] = 2, [0 ... 2].k = 3};

// The objects are constants, or not, for what reads them.
const struct H readOne = {.o = one, .o = 9};
_Static_assert(readOne.o.v == 9 && readOne.k == 0, "");
const Q readFull = {.s = es, .s.d = 4, .s = 1, 2, 3, 5};
_Static_assert(readFull.s.a == 1, "");
const Q readItems = {.s = es, .s = 1, 2, 3, 4, 5};
_Static_assert(readItems.s.a == 1 && readItems.s.d == 4 && readItems.y == 5, "");
const Q readHole = {.s = es, .s = 1, 2, 3};
_Static_assert(readHole.s.a == 1, "");
const Q readRange[2] = {[0 ... 1].s = es, [0 ... 1] = 1, 2, 3, 4, [0] = {{1}}};
_Static_assert(readRange[1].s.d == 4 && readRange[0].s.a == 1, "");
const struct { struct Complex z; } readComplex = {.z = cc, .z.c = {2, 3}, .z = 1};
_Static_assert(readComplex.z.k == 1, "");
// The elements 1 of s: in element 0 under the changes, in element 1 among them.
const P cp = {8, 9}; const Row crow = {{{1, 2}, {3, 4}, {5, 6}}, 7};
const Row readUnder[2] = {[0 ... 1] = crow, [0 ... 1].s[1] = cp, [0] = 10,
                          [0 ... 1].s[0 ... 2].b = 11, [1] = 12};
_Static_assert(readUnder[0].s[1].a == 8 && readUnder[1].s[1].a == 8, "");
_Static_assert(readUnder[0].s[1].b == 11 && readUnder[1].s[1].b == 11, "");
_Static_assert(readUnder[0].s[0].a == 10 && readUnder[1].s[0].a == 12, "");
_Static_assert(readUnder[0].s[2].a == 5 && readUnder[1].k == 7, "");
int literal = sizeof(&(const Q){.s = es, .s = 1, 2, 3, 4});
_Static_assert(((const Q){.s = es, .s = 1, 2, 3, 4}).s.d == 4, "");
const Q *hole = &(const Q){.s = es, .s = 1, 2, 3};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:20:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:22:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:24:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:28:28: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:33:29: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:35:36: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:38:44: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:41:41: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:44:32: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:46:43: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:47:32: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:51:32: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:56:54: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:65:35: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:72:54: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:74:56: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:78:40: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:83:35: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:87:56: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:89:29: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:90:36: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:92:66: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:95:50: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:100:34: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:102:34: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:103:34: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:107:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:116:26: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:117:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:117:16: note: initializer of 'readHole' is not a constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:116:9: note: declared here{{$}}
// CHECK-NEXT: {{.*}}.c:132:33: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}END{{$}}
