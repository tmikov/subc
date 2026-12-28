// RUN: o() { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; { echo BEGIN; o -DOBJECTS; test "$(o -DOBJECTS -DLITERALS)" = "$(o -DOBJECTS)" && echo SAME; %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null | sed -n '/^var FIRST/,$p' | sed 's/ external .*//'; echo END; } | %filecheck %s

// Items whose braces around a subobject are elided, after an initializer of the whole of it: they
// update it, and what they do not initialize keeps its value (C11 6.7.9p19), whatever gave it: an
// expression, a string literal, an update, a list. Written braces and an expression of the
// subobject's type replace all of it.
//
// The bytes in the comments are those of each object, GCC's where it has static storage duration.
// For an object with automatic storage duration GCC drops the rest of the value of an expression,
// even under a designator. Clang 18 has a new list where the braces are elided and the rest is
// zero: its bytes are given where they differ. Its diagnostics are the same ones, as if the
// earlier value were gone.
//
// With LITERALS, each object is initialized with a compound literal that has its initializer.
// clang-format off
typedef struct S { char a, b, c, d; } S;
typedef struct Q { S s; char y; } Q;
typedef struct R { Q q; char z; } R;
typedef struct W { char v[3]; } W;
typedef struct T { char t[4]; char n; } T;
typedef union U { S s; int i; } U;
typedef union V { char c; int i; } V;
typedef struct P { V v; char n; } P;
typedef struct B { unsigned p : 4, q : 4, r : 8; } B;
struct A { W w; char e; };
struct TT { T t; char m; };
struct X { U u; int k; };
struct X2 { P p; char k; };
struct Q2 { S s1; S s2; };
struct BB { B b; char x; };
struct N { char h; struct { char p; S r; } an; };
struct NA { char h; struct { char p; S r; }; };
#ifdef LITERALS
#define AS(...) (const __VA_ARGS__)
#else
#define AS(...)
#endif
#define IS_S(o, A, B, C, D) _Static_assert(o.a == A && o.b == B && o.c == C && o.d == D, "")
#define IS_Q(o, A, B, C, D, Y) IS_S(o.s, A, B, C, D); _Static_assert(o.y == Y, "")
#define IS_3(o, A, B, C) _Static_assert(o[0] == A && o[1] == B && o[2] == C, "")
#define IS_4(o, A, B, C, D) _Static_assert(o[0] == A && o[1] == B && o[2] == C && o[3] == D, "")

#ifdef OBJECTS
// Braces written, or an expression of the whole: nothing is kept.
// 0900000000
const Q written1 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = {9}};
IS_Q(written1, 9, 0, 0, 0, 0);
// 0506000000
const Q written2 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = (S){5, 6}};
IS_Q(written2, 5, 6, 0, 0, 0);
// 060708090000
const R written3 = AS(R) {.q = (Q){{1, 2, 3, 4}, 5}, .q = {(S){6, 7, 8, 9}}};
IS_Q(written3.q, 6, 7, 8, 9, 0);
// 0905000000
const Q written4 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = {.b = 5}, .s = 9};
IS_Q(written4, 9, 5, 0, 0, 0);
// Over a list, and over items.
// 0902030400
const Q list1 = AS(Q) {.s = {1, 2, 3, 4}, .s = 9};
IS_Q(list1, 9, 2, 3, 4, 0);
// 0902030400
const Q list2 = AS(Q) {1, 2, 3, 4, .s = 9};
IS_Q(list2, 9, 2, 3, 4, 0);
// Over an expression.
// 0902030400; Clang 0900000000
const Q one = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9};
IS_Q(one, 9, 2, 3, 4, 0);
// 0908030400; Clang 0908000000
const Q two = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9, 8};
IS_Q(two, 9, 8, 3, 4, 0);
// 0908070605
const Q all = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9, 8, 7, 6, 5};
IS_Q(all, 9, 8, 7, 6, 5);
// 090203040500; Clang 090000000000
const R up1 = AS(R) {.q = (Q){{1, 2, 3, 4}, 5}, .q = 9};
IS_Q(up1.q, 9, 2, 3, 4, 5);
// 060708090500; Clang 060708090000
const R up2 = AS(R) {.q = (Q){{1, 2, 3, 4}, 5}, .q = (S){6, 7, 8, 9}};
IS_Q(up2.q, 6, 7, 8, 9, 5);
// 0902030405; Clang 0900000000
const Q element1[1] = AS(Q[1]) {[0] = (Q){{1, 2, 3, 4}, 5}, [0] = 9};
IS_Q(element1[0], 9, 2, 3, 4, 5);
// 090203040506 | 000000000000; Clang 090000000000 | 000000000000
const R element2[2] = AS(R[2]) {[0] = (R){{{1, 2, 3, 4}, 5}, 6}, [0] = 9};
IS_Q(element2[0].q, 9, 2, 3, 4, 5); IS_Q(element2[1].q, 0, 0, 0, 0, 0);
// 00000000 | 00000000 | 09020304 | 00000000; Clang 00000000 | 00000000 | 09000000 | 00000000
const S element3[2][2] = AS(S[2][2]) {[1][0] = (S){1, 2, 3, 4}, [1] = 9};
IS_S(element3[1][0], 9, 2, 3, 4); IS_S(element3[1][1], 0, 0, 0, 0);
// 09020300; Clang 09000000
const struct A array = AS(struct A) {.w = (W){{1, 2, 3}}, .w = 9};
IS_3(array.w.v, 9, 2, 3);
// 2503000000000000; Clang 0500000000000000
const struct BB bits = AS(struct BB) {.b = (B){1, 2, 3}, .b = 5};
// 000109040506; Clang 000109000000
const struct N anonymous1 = AS(struct N) {.an = 1, 2, .an.r = (S){3, 4, 5, 6}, .an.r = 9};
IS_S(anonymous1.an.r, 9, 4, 5, 6);
// 000009020304; Clang 000009000000
const struct NA anonymous2 = AS(struct NA) {.r = (S){1, 2, 3, 4}, .r = 9};
IS_S(anonymous2.r, 9, 2, 3, 4);
// Items that run on into the next subobject.
// 0506070809020304; Clang 0506070809000000
const struct Q2 runOn = AS(struct Q2) {.s2 = (S){1, 2, 3, 4}, .s1 = {5, 6, 7, 8}, 9};
IS_S(runOn.s2, 9, 2, 3, 4);
// Over a string literal: its characters.
// 7862630000; Clang 7800000000
const T string1 = AS(T) {.t = "abc", .t = 'x'};
IS_4(string1.t, 'x', 'b', 'c', 0);
// 7800000000
const T string2 = AS(T) {.t = "abc", .t = {'x'}};
IS_4(string2.t, 'x', 0, 0, 0);
// 78626300 | 00000000; Clang 78000000 | 00000000
const char string3[2][4] = AS(char[2][4]) {[0] = "abc", [0] = 'x'};
IS_4(string3[0], 'x', 'b', 'c', 0); IS_4(string3[1], 0, 0, 0, 0);
// 786263000500; Clang 780000000000
const struct TT string4 = AS(struct TT) {.t = (T){"abc", 5}, .t = 'x'};
IS_4(string4.t.t, 'x', 'b', 'c', 0); _Static_assert(string4.t.n == 5, "");
// Several updates, each over what the ones before left.
// 0802030400; Clang 0800000000
const Q again1 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9, .s = 8};
IS_Q(again1, 8, 2, 3, 4, 0);
// 0708030400; Clang 0708000000
const Q again2 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9, 8, .s = 7};
IS_Q(again2, 7, 8, 3, 4, 0);
// 0902070400; Clang 0900000000
const Q again3 = AS(Q) {.s = (S){1, 2, 3, 4}, .s.c = 7, .s = 9};
IS_Q(again3, 9, 2, 7, 4, 0);
// 0902070400; Clang 0900070000
const Q again4 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9, .s.c = 7};
IS_Q(again4, 9, 2, 7, 4, 0);
// 0802060500; Clang 0800060500
const Q again5 = AS(Q) {.s = (S){1, 2, 3, 4}, .s.c = 7, .s = 9, .s.c = 6, .s.d = 5, .s = 8};
IS_Q(again5, 8, 2, 6, 5, 0);
// 0201070809; Clang 0200000000
const Q again6[1] = AS(Q[1]) {[0] = (Q){{5, 6, 7, 8}, 9}, [0].s.b = 1, [0] = 2};
IS_Q(again6[0], 2, 1, 7, 8, 9);
// 080203090506 | 000000000000; Clang 080000000000 | 000000000000
const R again7[2] = AS(R[2]) {[0] = (R){{{1, 2, 3, 4}, 5}, 6}, [0].q.s.d = 9, [0] = 8};
IS_Q(again7[0].q, 8, 2, 3, 9, 5); _Static_assert(again7[0].z == 6, "");
// 08090300; Clang 08000000
const struct A again8 = AS(struct A) {.w = (W){{1, 2, 3}}, .w.v[1] = 9, .w = 8};
IS_3(again8.w.v, 8, 9, 3);
// A value that replaced another is what is updated, not the other.
// 010708090500; Clang 010000000000
const R replaced = AS(R) {.q = (Q){{1, 2, 3, 4}, 5}, .q.s = (S){6, 7, 8, 9}, .q = 1};
IS_Q(replaced.q, 1, 7, 8, 9, 5);
// Unions: elided braces initialize the first member. Where the union has it, the rest of it is
// kept; where it has another, all is gone, but not what is beside the union.
// 0902030400000000; Clang 0900000000000000
const struct X union1 = AS(struct X) {.u = (U){.s = {1, 2, 3, 4}}, .u = 9};
IS_S(union1.u.s, 9, 2, 3, 4);
// 0900000000000000
const struct X union2 = AS(struct X) {.u = (U){.i = 0x04030201}, .u = 9};
IS_S(union2.u.s, 9, 0, 0, 0);
// 0902030400000000; Clang 0900000000000000
const struct X union3 = AS(struct X) {.u.s = (S){1, 2, 3, 4}, .u.s = 9};
IS_S(union3.u.s, 9, 2, 3, 4);
// 0902030400000000; Clang 0900000000000000
const struct X union4 = AS(struct X) {.u.s = (S){1, 2, 3, 4}, .u = 9};
IS_S(union4.u.s, 9, 2, 3, 4);
// 0900000000000000
const struct X union5 = AS(struct X) {.u.i = 0x04030201, .u = 9};
IS_S(union5.u.s, 9, 0, 0, 0);
// 090000000500000000000000; Clang 090000000000000000000000
const struct X2 union6 = AS(struct X2) {.p = (P){{.i = 0x04030201}, 5}, .p = 9};
_Static_assert(union6.p.v.c == 9 && union6.p.n == 5, "");
// 0907000000000000; Clang 0900000000000000
const struct X union7 = AS(struct X) {.u = (U){.s = {1, 2, 3, 4}}, .u.i = 6, .u.s.b = 7, .u = 9};
IS_S(union7.u.s, 9, 7, 0, 0);
// GNU ranges: the elements keep each its own rest; the items after the first go to the last
// element.
// 0102030405 | 0902030405 | 0102030405; Clang 0102030405 | 0900000000 | 0102030405
const Q range1[3] = AS(Q[3]) {[0 ... 2] = (Q){{1, 2, 3, 4}, 5}, [1] = 9};
IS_Q(range1[0], 1, 2, 3, 4, 5); IS_Q(range1[1], 9, 2, 3, 4, 5); IS_Q(range1[2], 1, 2, 3, 4, 5);
// 0902030405 | 0902030405 | 0102030405; Clang 0900000000 | 0900000000 | 0102030405
const Q range2[3] = AS(Q[3]) {[0 ... 2] = (Q){{1, 2, 3, 4}, 5}, [0 ... 1] = 9};
IS_Q(range2[0], 9, 2, 3, 4, 5); IS_Q(range2[1], 9, 2, 3, 4, 5); IS_Q(range2[2], 1, 2, 3, 4, 5);
// 0900000000 | 0902030405 | 0900000000; Clang 0900000000 | 0900000000 | 0900000000
const Q range3[3] = AS(Q[3]) {[1] = (Q){{1, 2, 3, 4}, 5}, [0 ... 2] = 9};
IS_Q(range3[0], 9, 0, 0, 0, 0); IS_Q(range3[1], 9, 2, 3, 4, 5); IS_Q(range3[2], 9, 0, 0, 0, 0);
// 0902030405 | 0908030405 | 0102030405; Clang 0908000000 | 0908000000 | 0102030405
const Q range4[3] = AS(Q[3]) {[0 ... 2] = (Q){{1, 2, 3, 4}, 5}, [0 ... 1] = 9, 8};
IS_Q(range4[0], 9, 2, 3, 4, 5); IS_Q(range4[1], 9, 8, 3, 4, 5); IS_Q(range4[2], 1, 2, 3, 4, 5);
// 0900000000 | 0908000000 | 0000000000; Clang 0908000000 | 0908000000 | 0000000000
const Q range5[3] = AS(Q[3]) {[0 ... 1] = 9, 8};
IS_Q(range5[0], 9, 0, 0, 0, 0); IS_Q(range5[1], 9, 8, 0, 0, 0);
// 0702030405 | 0708030405 | 0902030405; Clang 0700000000 | 0708000000 | 0900000000
const Q range6[3] = AS(Q[3])
    {[0 ... 2] = (Q){{1, 2, 3, 4}, 5}, [0 ... 2] = 9, [1].s.b = 8, [0 ... 1] = 7};
IS_Q(range6[0], 7, 2, 3, 4, 5); IS_Q(range6[1], 7, 8, 3, 4, 5); IS_Q(range6[2], 9, 2, 3, 4, 5);
#endif

// Where the last update is a designator's, Clang does not read the object in a constant
// expression, and here it is not read either: the trees.
int FIRST;
// 0902030400
const Q designator1 = AS(Q) {.s = (S){1, 2, 3, 4}, .s.a = 9};
// 090203040500
const R designator2 = AS(R) {.q = (Q){{1, 2, 3, 4}, 5}, .q.s = 9};
// 09020300
const struct A designator3 = AS(struct A) {.w = (W){{1, 2, 3}}, .w.v = 9};
// 6178630000
const T designator4 = AS(T) {.t = "abc", .t[1] = 'x'};
// 0902030400000000
const struct X designator5 = AS(struct X) {.u = (U){.s = {1, 2, 3, 4}}, .u.s = 9};
// 0900000000000000
const struct X designator6 = AS(struct X) {.u = (U){.s = {1, 2, 3, 4}}, .u.i = 9};
// 0900000000000000; Clang cannot compile it
const struct X designator7 = AS(struct X) {.u = (U){.i = 0x04030201}, .u.s = 9};
// 090000000500000000000000; Clang cannot compile it
const struct X2 designator8 = AS(struct X2) {.p = (P){{.i = 0x04030201}, 5}, .p.v.c = 9};
// Trees of elided braces.
// 0902030400; Clang 0900000000
const Q tree1 = AS(Q) {.s = (S){1, 2, 3, 4}, .s = 9};
// 0902070400; Clang 0900000000
const Q tree2 = AS(Q) {.s = (S){1, 2, 3, 4}, .s.c = 7, .s = 9};
// 7862630000; Clang 7800000000
const T tree3 = AS(T) {.t = "abc", .t = 'x'};
// 0900000000000000
const struct X tree4 = AS(struct X) {.u = (U){.i = 0x04030201}, .u = 9};
// 0907000000000000; Clang 0900000000000000
const struct X tree5 = AS(struct X) {.u = (U){.s = {1, 2, 3, 4}}, .u.i = 6, .u.s.b = 7, .u = 9};
// 0902030405 | 0908030405 | 0102030405; Clang 0908000000 | 0908000000 | 0102030405
const Q tree6[3] = AS(Q[3]) {[0 ... 2] = (Q){{1, 2, 3, 4}, 5}, [0 ... 1] = 9, 8};

// The diagnostics: Clang's.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:46:54: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:46:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:54: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:52:59: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:52:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:55:54: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:55:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:59:48: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:59:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:62:41: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:62:24: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:49: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:49: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:72:49: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:72:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:54: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:78:54: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:78:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:67: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:39: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:84:72: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:84:39: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:87:71: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:87:48: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:90:64: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:90:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:93:63: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:93:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:95:63: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:95:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:95:88: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:95:63: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:98:72: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:98:50: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:83: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:106:43: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:106:31: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:109:43: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:109:31: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:112:63: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:112:50: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:115:67: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:115:47: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:119:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:119:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:119:60: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:119:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:122:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:122:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:122:63: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:122:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:125:49: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:125:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:125:62: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:125:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:128:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:128:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:49: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:62: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:30: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:90: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:131:62: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:62: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:78: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:137:67: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:137:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:137:85: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:137:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:140:62: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:140:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:140:78: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:140:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:144:56: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:144:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:144:83: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:144:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:149:73: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:149:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:152:71: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:152:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:155:70: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:155:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:158:68: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:158:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:161:63: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:161:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:164:78: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:164:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:70: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:80: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:80: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:75: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:95: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:167:44: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:172:71: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:172:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:175:77: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:175:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:175:77: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:175:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:178:71: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:178:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:181:77: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:181:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:181:77: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:181:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:18: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:18: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:18: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:80: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:80: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:188:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:196:54: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:196:35: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:198:59: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:198:35: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:200:67: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:200:49: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:202:44: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:202:35: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:204:75: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:204:49: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:206:75: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:206:49: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:208:73: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:208:49: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:210:80: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:210:51: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:213:51: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:213:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:215:48: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:215:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:215:61: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:215:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:217:41: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:217:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:219:70: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:219:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:69: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:79: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:79: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:74: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:94: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:221:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:223:76: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:223:42: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:223:76: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:223:42: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{^}}SAME{{$}}
// CHECK-NEXT: {{^}}var FIRST 'int'{{$}}
// CHECK-NEXT: {{^}}var designator1 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}    .s update{{$}}
// CHECK-NEXT: {{^}}      init (S){1, 2, 3, 4}{{$}}
// CHECK-NEXT: {{^}}      init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var designator2 'const R' (aka 'const struct R'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const R' (aka 'const struct R'){{$}}
// CHECK-NEXT: {{^}}    .q update{{$}}
// CHECK-NEXT: {{^}}      init (Q){{[{][{]}}1, 2, 3, 4}, 5}{{$}}
// CHECK-NEXT: {{^}}      init-list 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .a init 9{{$}}
// CHECK-NEXT: {{^}}var designator3 'const struct A'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct A'{{$}}
// CHECK-NEXT: {{^}}    .w update{{$}}
// CHECK-NEXT: {{^}}      init (W){{[{][{]}}1, 2, 3}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'W' (aka 'struct W'){{$}}
// CHECK-NEXT: {{^}}        .v init-list 'char[3]'{{$}}
// CHECK-NEXT: {{^}}          [0] init 9{{$}}
// CHECK-NEXT: {{^}}var designator4 'const T' (aka 'const struct T'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const T' (aka 'const struct T'){{$}}
// CHECK-NEXT: {{^}}    .t update{{$}}
// CHECK-NEXT: {{^}}      string "abc" length=4{{$}}
// CHECK-NEXT: {{^}}      init-list 'char[4]'{{$}}
// CHECK-NEXT: {{^}}        [1] init 'x'{{$}}
// CHECK-NEXT: {{^}}var designator5 'const struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X'{{$}}
// CHECK-NEXT: {{^}}    .u update{{$}}
// CHECK-NEXT: {{^}}      init (U){.s = {1, 2, 3, 4}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .a init 9{{$}}
// CHECK-NEXT: {{^}}var designator6 'const struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X'{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}      .i init 9{{$}}
// CHECK-NEXT: {{^}}var designator7 'const struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X'{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}      .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var designator8 'const struct X2'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X2'{{$}}
// CHECK-NEXT: {{^}}    .p update{{$}}
// CHECK-NEXT: {{^}}      init (P){{[{][{]}}.i = 67305985}, 5}{{$}}
// CHECK-NEXT: {{^}}      init-list 'P' (aka 'struct P'){{$}}
// CHECK-NEXT: {{^}}        .v init-list 'V' (aka 'union V') from zero{{$}}
// CHECK-NEXT: {{^}}          .c init 9{{$}}
// CHECK-NEXT: {{^}}var tree1 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}    .s update elided{{$}}
// CHECK-NEXT: {{^}}      init (S){1, 2, 3, 4}{{$}}
// CHECK-NEXT: {{^}}      init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var tree2 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}    .s update elided{{$}}
// CHECK-NEXT: {{^}}      update{{$}}
// CHECK-NEXT: {{^}}        init (S){1, 2, 3, 4}{{$}}
// CHECK-NEXT: {{^}}        init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}      init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var tree3 'const T' (aka 'const struct T'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const T' (aka 'const struct T'){{$}}
// CHECK-NEXT: {{^}}    .t update elided{{$}}
// CHECK-NEXT: {{^}}      string "abc" length=4{{$}}
// CHECK-NEXT: {{^}}      init-list 'char[4]'{{$}}
// CHECK-NEXT: {{^}}        [0] init 'x'{{$}}
// CHECK-NEXT: {{^}}var tree4 'const struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X'{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}      .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var tree5 'const struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct X'{{$}}
// CHECK-NEXT: {{^}}    .u update elided{{$}}
// CHECK-NEXT: {{^}}      init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .b init 7{{$}}
// CHECK-NEXT: {{^}}      init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .a init 9{{$}}
// CHECK-NEXT: {{^}}var tree6 'const Q[3]' (aka 'const struct Q[3]'){{$}}
// CHECK-NEXT: {{^}}  init-list 'const Q[3]' (aka 'const struct Q[3]'){{$}}
// CHECK-NEXT: {{^}}    [0] update elided{{$}}
// CHECK-NEXT: {{^}}      init (Q){{[{][{]}}1, 2, 3, 4}, 5} #1{{$}}
// CHECK-NEXT: {{^}}      init-list 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S') #2{{$}}
// CHECK-NEXT: {{^}}          .a init 9 #3{{$}}
// CHECK-NEXT: {{^}}    [1] update elided{{$}}
// CHECK-NEXT: {{^}}      -> #1{{$}}
// CHECK-NEXT: {{^}}      init-list 'const Q' (aka 'const struct Q'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S') #4{{$}}
// CHECK-NEXT: {{^}}          .a -> #3{{$}}
// CHECK-NEXT: {{^}}          .b init 8{{$}}
// CHECK-NEXT: {{^}}    [2] -> #1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
