// RUN: { ! %subc --target=x86_64-linux-gnu -w -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// The elements of nested GNU ranges share the nodes of the initializer: 3^36 paths lead to a few
// nodes per level. Neither the check of the designators, nor the look for what is left of a
// replaced expression, nor the reads of a constant object go along each path: the test ends
// within the runner's time limit. (Clang goes along each: 1.4 s at a depth
// of 12, 3 times that per level.)
// clang-format off
typedef struct { int y; } V0;
#define TYPE(n, m) typedef struct { V##m v[3]; int y; } V##n;
TYPE(1, 0) TYPE(2, 1) TYPE(3, 2)
TYPE(4, 3) TYPE(5, 4) TYPE(6, 5)
TYPE(7, 6) TYPE(8, 7) TYPE(9, 8)
TYPE(10, 9) TYPE(11, 10) TYPE(12, 11)
TYPE(13, 12) TYPE(14, 13) TYPE(15, 14)
TYPE(16, 15) TYPE(17, 16) TYPE(18, 17)
TYPE(19, 18) TYPE(20, 19) TYPE(21, 20)
TYPE(22, 21) TYPE(23, 22) TYPE(24, 23)
TYPE(25, 24) TYPE(26, 25) TYPE(27, 26)
TYPE(28, 27) TYPE(29, 28) TYPE(30, 29)
TYPE(31, 30) TYPE(32, 31) TYPE(33, 32)
TYPE(34, 33) TYPE(35, 34) TYPE(36, 35)

// Pn: the ranges that lead to the elements n levels deep.
#define P0
#define P1 P0.v[0 ... 2]
#define P2 P1.v[0 ... 2]
#define P3 P2.v[0 ... 2]
#define P4 P3.v[0 ... 2]
#define P5 P4.v[0 ... 2]
#define P6 P5.v[0 ... 2]
#define P7 P6.v[0 ... 2]
#define P8 P7.v[0 ... 2]
#define P9 P8.v[0 ... 2]
#define P10 P9.v[0 ... 2]
#define P11 P10.v[0 ... 2]
#define P12 P11.v[0 ... 2]
#define P13 P12.v[0 ... 2]
#define P14 P13.v[0 ... 2]
#define P15 P14.v[0 ... 2]
#define P16 P15.v[0 ... 2]
#define P17 P16.v[0 ... 2]
#define P18 P17.v[0 ... 2]
#define P19 P18.v[0 ... 2]
#define P20 P19.v[0 ... 2]
#define P21 P20.v[0 ... 2]
#define P22 P21.v[0 ... 2]
#define P23 P22.v[0 ... 2]
#define P24 P23.v[0 ... 2]
#define P25 P24.v[0 ... 2]
#define P26 P25.v[0 ... 2]
#define P27 P26.v[0 ... 2]
#define P28 P27.v[0 ... 2]
#define P29 P28.v[0 ... 2]
#define P30 P29.v[0 ... 2]
#define P31 P30.v[0 ... 2]
#define P32 P31.v[0 ... 2]
#define P33 P32.v[0 ... 2]
#define P34 P33.v[0 ... 2]
#define P35 P34.v[0 ... 2]
#define P36 P35.v[0 ... 2]

// M(n) for each level, from the deepest one up, or down to it.
#define EACH35(M) \
  M(35) M(34) M(33) M(32) M(31) M(30) M(29) M(28) M(27) M(26) M(25) M(24) \
  M(23) M(22) M(21) M(20) M(19) M(18) M(17) M(16) M(15) M(14) M(13) M(12) \
  M(11) M(10) M(9) M(8) M(7) M(6) M(5) M(4) M(3) M(2) M(1) M(0)
#define EACH34(M) \
  M(34) M(33) M(32) M(31) M(30) M(29) M(28) M(27) M(26) M(25) M(24) M(23) \
  M(22) M(21) M(20) M(19) M(18) M(17) M(16) M(15) M(14) M(13) M(12) M(11) \
  M(10) M(9) M(8) M(7) M(6) M(5) M(4) M(3) M(2) M(1) M(0)
#define UP35(M) \
  M(0) M(1) M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) \
  M(12) M(13) M(14) M(15) M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) \
  M(24) M(25) M(26) M(27) M(28) M(29) M(30) M(31) M(32) M(33) M(34) M(35)
// The y of all at level n, of elements 1 of the next level, of elements 2.
#define ALL(n) .q P##n.y = 1,
#define ONE(n) .q P##n.v[1].y = 2,
#define TWO(n) .q P##n.v[2].y = 3,

struct S { V36 q; };
extern V36 x;
// Every path has a change; or but one level of elements 2 has.
struct S full1 = {.q = x, .q = 1, .q P36.y = 1, EACH35(ALL) EACH35(ONE)};
struct S hole1 = {.q = x, .q = 1, .q P35.v[0 ... 1].y = 1, EACH35(ALL) EACH35(ONE)};
struct S full2 = {.q = x, .q = 1, .q P36.y = 1, EACH35(ALL) UP35(ONE)};
struct S hole2 = {.q = x, .q = 1, .q P35.v[0 ... 1].y = 1, EACH35(ALL) UP35(ONE)};
// Changes with elided braces over those of designators.
struct S full3 = {.q = x, .q P36.y = 1, EACH35(ALL) EACH35(ONE) .q = 1, EACH35(TWO)};
struct S hole3 = {.q = x, .q P35.v[0 ... 1].y = 1, EACH35(ALL) EACH35(ONE) .q = 1, EACH35(ONE)};
// No update.
struct S list = {.q P36.y = 1, EACH35(ALL) EACH35(ONE) EACH35(TWO)};

// Constant objects, read: of the expression nothing is left, or, of a constant one, some.
#define E(i) .v[i].v[i].v[i].v[i].v[i].v[i]
#define DEEP(i) E(i) E(i) E(i) E(i) E(i) E(i)
const struct S read1 = {.q = x, .q P36.y = 1, EACH35(ALL) EACH35(ONE) .q = 4, EACH35(TWO)};
_Static_assert(read1.q DEEP(0).y == 4, "");
// The y of the first level is the only one the changes leave.
const V36 five = {.y = 5};
#define ALL35(n) .q.v[0 ... 2] P##n.y = 1,
const struct S read2 = {.q = five, .q = 4, .q.v[0 ... 2] P35.y = 1, EACH34(ALL35) .q = 6};
_Static_assert(read2.q.y == 5 && read2.q DEEP(0).y == 6 && read2.q DEEP(2).y == 1, "");
_Static_assert(read1.q DEEP(1).y != 2, ""); // It is 2: the compiler gets here.

// CHECK: {{.*}}.c:85:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:87:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:90:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:104:16: error: static assertion failed due to requirement
// CHECK-NEXT: {{.*}}.c:104:34: note: expression evaluates to '2 != 2'{{$}}
