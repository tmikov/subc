// RUN: { c() { echo "== $*"; %subc -fsyntax-only "$@" %s 2>&1; echo "status=$?"; }; O=-Xsubc-bit-field-objects; L=--target=x86_64-linux-gnu; echo BEGIN; c $L $O; c --target=arm64-apple-macos $O; c $L $O -DBAD; c $L $O -Xsubc-layout-asserts -DBAD; c $L $O -Xsubc-layout-asserts -DSMALL; c $L $O -DNONE; c $L $O -Xsubc-token-stream -DSMALL; echo END; } | %filecheck %s

// The bit-field objects: for each named bit-field, a constant object with all the bits of the
// field set and one for each of its bits, the comment of the first giving where the field is. A
// field in an array of unnamed records is that of an object of the element's type.

// CHECK: {{^}}BEGIN{{$}}

#if defined(SMALL)
struct Small {
  int a;
  int b : 2;
};
#elif defined(NONE)
struct None {
  int a;
  int : 3;
};
#else
struct Plain {
  int a : 3;
  unsigned b : 5;
  int : 4;
  int : 0;
  _Bool c : 1;
};
struct Nested {
  char k;
  union {
    int u : 7;
    unsigned v : 2;
  };
  struct {
    char pad;
    int x : 6;
  } m;
  struct {
    int e : 4;
    struct {
      int f : 2;
      short g : 9;
    } in[2];
    int h : 4;
  } two[2];
  struct {
    unsigned q : 3;
    struct {
      int r : 5;
    } deep;
  } grid[2][3];
  int last : 3;
};
struct Zero {
  int n;
  struct {
    int z : 5;
  } zero[0];
};
struct Open {
  int n;
  struct {
    int o : 6;
  } open[];
};
typedef struct {
  int t : 2;
} Named;
enum Color { RED, GREEN, BLUE };
struct Colored {
  enum Color color : 2;
};
struct __attribute__((packed)) Packed {
  char low : 3;
  int cross : 10;
};
struct Wide {
  unsigned __int128 w : 70;
};
union Either {
  int i : 3;
  unsigned j : 9;
};
struct Flexible {
  int n : 4;
  int data[];
};
struct NoBitFields {
  int a;
};
#endif

#ifdef BAD
int bad = undeclared;
#endif

// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects{{$}}
// CHECK-NEXT: {{^}}# 1 "subc-bit-fields"{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_0 = {.a = -1}; /* 0 3 struct Plain a: int */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_0 = {.a = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_1 = {.a = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_2 = {.a = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_1 = {.b = -1}; /* 3 5 struct Plain b: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_0 = {.b = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_1 = {.b = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_2 = {.b = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_3 = {.b = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_4 = {.b = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_2 = {.c = -1}; /* 32 1 struct Plain c: _Bool */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_2_0 = {.c = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_3 = {.u = -1}; /* 32 7 struct Nested u: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_0 = {.u = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_1 = {.u = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_2 = {.u = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_3 = {.u = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_4 = {.u = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_5 = {.u = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_6 = {.u = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_4 = {.v = -1}; /* 32 2 struct Nested v: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_4_0 = {.v = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_4_1 = {.v = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_5 = {.m.x = -1}; /* 72 6 struct Nested m.x: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_0 = {.m.x = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_1 = {.m.x = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_2 = {.m.x = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_3 = {.m.x = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_4 = {.m.x = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_5 = {.m.x = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_ones_6 = {.e = -1}; /* 0 4 struct Nested two[0].e: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_0 = {.e = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_1 = {.e = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_2 = {.e = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_3 = {.e = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_ones_7 = {.f = -1}; /* 0 2 struct Nested two[0].in[0].f: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_7_0 = {.f = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_7_1 = {.f = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_ones_8 = {.g = -1}; /* 2 9 struct Nested two[0].in[0].g: short */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_0 = {.g = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_1 = {.g = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_2 = {.g = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_3 = {.g = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_4 = {.g = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_5 = {.g = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_6 = {.g = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_7 = {.g = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_8 = {.g = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_ones_9 = {.h = -1}; /* 96 4 struct Nested two[0].h: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_0 = {.h = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_1 = {.h = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_2 = {.h = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_3 = {.h = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_ones_10 = {.q = -1}; /* 0 3 struct Nested grid[0][0].q: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_0 = {.q = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_1 = {.q = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_2 = {.q = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_ones_11 = {.deep.r = -1}; /* 32 5 struct Nested grid[0][0].deep.r: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_0 = {.deep.r = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_1 = {.deep.r = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_2 = {.deep.r = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_3 = {.deep.r = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_4 = {.deep.r = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_12 = {.last = -1}; /* 736 3 struct Nested last: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_0 = {.last = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_1 = {.last = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_2 = {.last = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_ones_13 = {.z = -1}; /* 0 5 struct Zero zero[0].z: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_0 = {.z = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_1 = {.z = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_2 = {.z = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_3 = {.z = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_4 = {.z = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_ones_14 = {.o = -1}; /* 0 6 struct Open open[0].o: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_0 = {.o = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_1 = {.o = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_2 = {.o = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_3 = {.o = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_4 = {.o = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_5 = {.o = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const Named subc_ones_15 = {.t = -1}; /* 0 2 Named t: int */{{$}}
// CHECK-NEXT: {{^}}const Named subc_bit_15_0 = {.t = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const Named subc_bit_15_1 = {.t = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_ones_16 = {.color = -1}; /* 0 2 struct Colored color: enum Color */{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_bit_16_0 = {.color = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_bit_16_1 = {.color = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_ones_17 = {.low = -1}; /* 0 3 struct Packed low: char */{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_0 = {.low = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_1 = {.low = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_2 = {.low = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_ones_18 = {.cross = -1}; /* 3 10 struct Packed cross: int */{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_0 = {.cross = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_1 = {.cross = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_2 = {.cross = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_3 = {.cross = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_4 = {.cross = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_5 = {.cross = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_6 = {.cross = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_7 = {.cross = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_8 = {.cross = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_9 = {.cross = (unsigned __int128)1 << 9};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_ones_19 = {.w = -1}; /* 0 70 struct Wide w: unsigned __int128 */{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_0 = {.w = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_1 = {.w = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_2 = {.w = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_3 = {.w = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_4 = {.w = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_5 = {.w = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_6 = {.w = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_7 = {.w = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_8 = {.w = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_9 = {.w = (unsigned __int128)1 << 9};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_10 = {.w = (unsigned __int128)1 << 10};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_11 = {.w = (unsigned __int128)1 << 11};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_12 = {.w = (unsigned __int128)1 << 12};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_13 = {.w = (unsigned __int128)1 << 13};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_14 = {.w = (unsigned __int128)1 << 14};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_15 = {.w = (unsigned __int128)1 << 15};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_16 = {.w = (unsigned __int128)1 << 16};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_17 = {.w = (unsigned __int128)1 << 17};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_18 = {.w = (unsigned __int128)1 << 18};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_19 = {.w = (unsigned __int128)1 << 19};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_20 = {.w = (unsigned __int128)1 << 20};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_21 = {.w = (unsigned __int128)1 << 21};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_22 = {.w = (unsigned __int128)1 << 22};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_23 = {.w = (unsigned __int128)1 << 23};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_24 = {.w = (unsigned __int128)1 << 24};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_25 = {.w = (unsigned __int128)1 << 25};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_26 = {.w = (unsigned __int128)1 << 26};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_27 = {.w = (unsigned __int128)1 << 27};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_28 = {.w = (unsigned __int128)1 << 28};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_29 = {.w = (unsigned __int128)1 << 29};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_30 = {.w = (unsigned __int128)1 << 30};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_31 = {.w = (unsigned __int128)1 << 31};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_32 = {.w = (unsigned __int128)1 << 32};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_33 = {.w = (unsigned __int128)1 << 33};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_34 = {.w = (unsigned __int128)1 << 34};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_35 = {.w = (unsigned __int128)1 << 35};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_36 = {.w = (unsigned __int128)1 << 36};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_37 = {.w = (unsigned __int128)1 << 37};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_38 = {.w = (unsigned __int128)1 << 38};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_39 = {.w = (unsigned __int128)1 << 39};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_40 = {.w = (unsigned __int128)1 << 40};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_41 = {.w = (unsigned __int128)1 << 41};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_42 = {.w = (unsigned __int128)1 << 42};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_43 = {.w = (unsigned __int128)1 << 43};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_44 = {.w = (unsigned __int128)1 << 44};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_45 = {.w = (unsigned __int128)1 << 45};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_46 = {.w = (unsigned __int128)1 << 46};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_47 = {.w = (unsigned __int128)1 << 47};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_48 = {.w = (unsigned __int128)1 << 48};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_49 = {.w = (unsigned __int128)1 << 49};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_50 = {.w = (unsigned __int128)1 << 50};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_51 = {.w = (unsigned __int128)1 << 51};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_52 = {.w = (unsigned __int128)1 << 52};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_53 = {.w = (unsigned __int128)1 << 53};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_54 = {.w = (unsigned __int128)1 << 54};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_55 = {.w = (unsigned __int128)1 << 55};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_56 = {.w = (unsigned __int128)1 << 56};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_57 = {.w = (unsigned __int128)1 << 57};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_58 = {.w = (unsigned __int128)1 << 58};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_59 = {.w = (unsigned __int128)1 << 59};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_60 = {.w = (unsigned __int128)1 << 60};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_61 = {.w = (unsigned __int128)1 << 61};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_62 = {.w = (unsigned __int128)1 << 62};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_63 = {.w = (unsigned __int128)1 << 63};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_64 = {.w = (unsigned __int128)1 << 64};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_65 = {.w = (unsigned __int128)1 << 65};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_66 = {.w = (unsigned __int128)1 << 66};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_67 = {.w = (unsigned __int128)1 << 67};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_68 = {.w = (unsigned __int128)1 << 68};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_69 = {.w = (unsigned __int128)1 << 69};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_ones_20 = {.i = -1}; /* 0 3 union Either i: int */{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_0 = {.i = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_1 = {.i = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_2 = {.i = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_ones_21 = {.j = -1}; /* 0 9 union Either j: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_0 = {.j = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_1 = {.j = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_2 = {.j = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_3 = {.j = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_4 = {.j = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_5 = {.j = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_6 = {.j = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_7 = {.j = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_8 = {.j = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_ones_22 = {.n = -1}; /* 0 4 struct Flexible n: int */{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_0 = {.n = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_1 = {.n = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_2 = {.n = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_3 = {.n = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The offsets are the same with the layout rules of macOS.
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -Xsubc-bit-field-objects{{$}}
// CHECK-NEXT: {{^}}# 1 "subc-bit-fields"{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_0 = {.a = -1}; /* 0 3 struct Plain a: int */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_0 = {.a = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_1 = {.a = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_0_2 = {.a = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_1 = {.b = -1}; /* 3 5 struct Plain b: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_0 = {.b = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_1 = {.b = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_2 = {.b = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_3 = {.b = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_1_4 = {.b = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_ones_2 = {.c = -1}; /* 32 1 struct Plain c: _Bool */{{$}}
// CHECK-NEXT: {{^}}const struct Plain subc_bit_2_0 = {.c = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_3 = {.u = -1}; /* 32 7 struct Nested u: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_0 = {.u = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_1 = {.u = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_2 = {.u = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_3 = {.u = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_4 = {.u = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_5 = {.u = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_3_6 = {.u = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_4 = {.v = -1}; /* 32 2 struct Nested v: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_4_0 = {.v = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_4_1 = {.v = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_5 = {.m.x = -1}; /* 72 6 struct Nested m.x: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_0 = {.m.x = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_1 = {.m.x = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_2 = {.m.x = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_3 = {.m.x = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_4 = {.m.x = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_5_5 = {.m.x = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_ones_6 = {.e = -1}; /* 0 4 struct Nested two[0].e: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_0 = {.e = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_1 = {.e = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_2 = {.e = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_6_3 = {.e = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_ones_7 = {.f = -1}; /* 0 2 struct Nested two[0].in[0].f: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_7_0 = {.f = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_7_1 = {.f = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_ones_8 = {.g = -1}; /* 2 9 struct Nested two[0].in[0].g: short */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_0 = {.g = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_1 = {.g = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_2 = {.g = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_3 = {.g = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_4 = {.g = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_5 = {.g = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_6 = {.g = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_7 = {.g = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0].in[0]) subc_bit_8_8 = {.g = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_ones_9 = {.h = -1}; /* 96 4 struct Nested two[0].h: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_0 = {.h = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_1 = {.h = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_2 = {.h = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->two[0]) subc_bit_9_3 = {.h = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_ones_10 = {.q = -1}; /* 0 3 struct Nested grid[0][0].q: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_0 = {.q = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_1 = {.q = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_10_2 = {.q = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_ones_11 = {.deep.r = -1}; /* 32 5 struct Nested grid[0][0].deep.r: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_0 = {.deep.r = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_1 = {.deep.r = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_2 = {.deep.r = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_3 = {.deep.r = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Nested *)0)->grid[0][0]) subc_bit_11_4 = {.deep.r = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_ones_12 = {.last = -1}; /* 736 3 struct Nested last: int */{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_0 = {.last = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_1 = {.last = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Nested subc_bit_12_2 = {.last = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_ones_13 = {.z = -1}; /* 0 5 struct Zero zero[0].z: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_0 = {.z = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_1 = {.z = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_2 = {.z = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_3 = {.z = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Zero *)0)->zero[0]) subc_bit_13_4 = {.z = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_ones_14 = {.o = -1}; /* 0 6 struct Open open[0].o: int */{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_0 = {.o = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_1 = {.o = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_2 = {.o = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_3 = {.o = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_4 = {.o = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const __typeof__(((struct Open *)0)->open[0]) subc_bit_14_5 = {.o = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const Named subc_ones_15 = {.t = -1}; /* 0 2 Named t: int */{{$}}
// CHECK-NEXT: {{^}}const Named subc_bit_15_0 = {.t = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const Named subc_bit_15_1 = {.t = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_ones_16 = {.color = -1}; /* 0 2 struct Colored color: enum Color */{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_bit_16_0 = {.color = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Colored subc_bit_16_1 = {.color = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_ones_17 = {.low = -1}; /* 0 3 struct Packed low: char */{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_0 = {.low = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_1 = {.low = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_17_2 = {.low = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_ones_18 = {.cross = -1}; /* 3 10 struct Packed cross: int */{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_0 = {.cross = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_1 = {.cross = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_2 = {.cross = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_3 = {.cross = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_4 = {.cross = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_5 = {.cross = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_6 = {.cross = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_7 = {.cross = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_8 = {.cross = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Packed subc_bit_18_9 = {.cross = (unsigned __int128)1 << 9};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_ones_19 = {.w = -1}; /* 0 70 struct Wide w: unsigned __int128 */{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_0 = {.w = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_1 = {.w = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_2 = {.w = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_3 = {.w = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_4 = {.w = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_5 = {.w = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_6 = {.w = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_7 = {.w = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_8 = {.w = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_9 = {.w = (unsigned __int128)1 << 9};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_10 = {.w = (unsigned __int128)1 << 10};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_11 = {.w = (unsigned __int128)1 << 11};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_12 = {.w = (unsigned __int128)1 << 12};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_13 = {.w = (unsigned __int128)1 << 13};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_14 = {.w = (unsigned __int128)1 << 14};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_15 = {.w = (unsigned __int128)1 << 15};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_16 = {.w = (unsigned __int128)1 << 16};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_17 = {.w = (unsigned __int128)1 << 17};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_18 = {.w = (unsigned __int128)1 << 18};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_19 = {.w = (unsigned __int128)1 << 19};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_20 = {.w = (unsigned __int128)1 << 20};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_21 = {.w = (unsigned __int128)1 << 21};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_22 = {.w = (unsigned __int128)1 << 22};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_23 = {.w = (unsigned __int128)1 << 23};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_24 = {.w = (unsigned __int128)1 << 24};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_25 = {.w = (unsigned __int128)1 << 25};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_26 = {.w = (unsigned __int128)1 << 26};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_27 = {.w = (unsigned __int128)1 << 27};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_28 = {.w = (unsigned __int128)1 << 28};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_29 = {.w = (unsigned __int128)1 << 29};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_30 = {.w = (unsigned __int128)1 << 30};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_31 = {.w = (unsigned __int128)1 << 31};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_32 = {.w = (unsigned __int128)1 << 32};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_33 = {.w = (unsigned __int128)1 << 33};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_34 = {.w = (unsigned __int128)1 << 34};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_35 = {.w = (unsigned __int128)1 << 35};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_36 = {.w = (unsigned __int128)1 << 36};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_37 = {.w = (unsigned __int128)1 << 37};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_38 = {.w = (unsigned __int128)1 << 38};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_39 = {.w = (unsigned __int128)1 << 39};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_40 = {.w = (unsigned __int128)1 << 40};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_41 = {.w = (unsigned __int128)1 << 41};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_42 = {.w = (unsigned __int128)1 << 42};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_43 = {.w = (unsigned __int128)1 << 43};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_44 = {.w = (unsigned __int128)1 << 44};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_45 = {.w = (unsigned __int128)1 << 45};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_46 = {.w = (unsigned __int128)1 << 46};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_47 = {.w = (unsigned __int128)1 << 47};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_48 = {.w = (unsigned __int128)1 << 48};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_49 = {.w = (unsigned __int128)1 << 49};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_50 = {.w = (unsigned __int128)1 << 50};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_51 = {.w = (unsigned __int128)1 << 51};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_52 = {.w = (unsigned __int128)1 << 52};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_53 = {.w = (unsigned __int128)1 << 53};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_54 = {.w = (unsigned __int128)1 << 54};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_55 = {.w = (unsigned __int128)1 << 55};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_56 = {.w = (unsigned __int128)1 << 56};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_57 = {.w = (unsigned __int128)1 << 57};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_58 = {.w = (unsigned __int128)1 << 58};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_59 = {.w = (unsigned __int128)1 << 59};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_60 = {.w = (unsigned __int128)1 << 60};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_61 = {.w = (unsigned __int128)1 << 61};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_62 = {.w = (unsigned __int128)1 << 62};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_63 = {.w = (unsigned __int128)1 << 63};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_64 = {.w = (unsigned __int128)1 << 64};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_65 = {.w = (unsigned __int128)1 << 65};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_66 = {.w = (unsigned __int128)1 << 66};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_67 = {.w = (unsigned __int128)1 << 67};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_68 = {.w = (unsigned __int128)1 << 68};{{$}}
// CHECK-NEXT: {{^}}const struct Wide subc_bit_19_69 = {.w = (unsigned __int128)1 << 69};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_ones_20 = {.i = -1}; /* 0 3 union Either i: int */{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_0 = {.i = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_1 = {.i = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_20_2 = {.i = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_ones_21 = {.j = -1}; /* 0 9 union Either j: unsigned int */{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_0 = {.j = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_1 = {.j = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_2 = {.j = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_3 = {.j = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_4 = {.j = (unsigned __int128)1 << 4};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_5 = {.j = (unsigned __int128)1 << 5};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_6 = {.j = (unsigned __int128)1 << 6};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_7 = {.j = (unsigned __int128)1 << 7};{{$}}
// CHECK-NEXT: {{^}}const union Either subc_bit_21_8 = {.j = (unsigned __int128)1 << 8};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_ones_22 = {.n = -1}; /* 0 4 struct Flexible n: int */{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_0 = {.n = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_1 = {.n = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_2 = {.n = (unsigned __int128)1 << 2};{{$}}
// CHECK-NEXT: {{^}}const struct Flexible subc_bit_22_3 = {.n = (unsigned __int128)1 << 3};{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// After an error there is no object, nor the marker line.
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects -DBAD{{$}}
// CHECK-NEXT: {{.*}}bit-field-objects.check.c:[[@LINE-396]]:11: error: use of undeclared identifier 'undeclared'{{$}}
// CHECK-NEXT: {{^}}int bad = undeclared;{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects -Xsubc-layout-asserts -DBAD{{$}}
// CHECK-NEXT: {{.*}}bit-field-objects.check.c:[[@LINE-401]]:11: error: use of undeclared identifier 'undeclared'{{$}}
// CHECK-NEXT: {{^}}int bad = undeclared;{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// With both options, the assertions come first.
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects -Xsubc-layout-asserts -DSMALL{{$}}
// CHECK-NEXT: {{^}}# 1 "subc-assertions"{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct Small) == 8, "sizeof struct Small");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(_Alignof(struct Small) == 4, "_Alignof struct Small");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(__builtin_offsetof(struct Small, a) == 0, "offsetof struct Small a");{{$}}
// CHECK-NEXT: {{^}}_Static_assert(__builtin_types_compatible_p(__typeof__(((struct Small *)0)->a), int), "type struct Small a");{{$}}
// CHECK-NEXT: {{^}}# 1 "subc-bit-fields"{{$}}
// CHECK-NEXT: {{^}}const struct Small subc_ones_0 = {.b = -1}; /* 32 2 struct Small b: int */{{$}}
// CHECK-NEXT: {{^}}const struct Small subc_bit_0_0 = {.b = (unsigned __int128)1 << 0};{{$}}
// CHECK-NEXT: {{^}}const struct Small subc_bit_0_1 = {.b = (unsigned __int128)1 << 1};{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Without a named bit-field, the marker line alone.
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects -DNONE{{$}}
// CHECK-NEXT: {{^}}# 1 "subc-bit-fields"{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The token stream alone has no objects.
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -Xsubc-bit-field-objects -Xsubc-token-stream -DSMALL{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}END{{$}}
