// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// A compound literal that initializes a static object: in a function it is automatic, and what is in
// it must be constant all the same, as in Clang. One of the file scope is reported once.
// clang-format off

typedef struct P { int x, y; } P;
typedef struct Q { P p; int z; } Q;
struct Bits { int a : 3; int b; };
int g;
int file_array[] = (int[]){1, g};
// CHECK: {{.*}}.c:[[@LINE-1]]:31: error: initializer element is not a compile-time constant
P file_structure = (P){1, g};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: initializer element is not a compile-time constant
Q file_member = {(P){1, g}, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: initializer element is not a compile-time constant
void arrays(int n) {
  static int a1[] = (int[]){1, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: initializer element is not a compile-time constant
  static int a2[] = __extension__(int[]){1, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: initializer element is not a compile-time constant
  static int a3[2] = _Generic(0, int: (int[2]){n});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: error: initializer element is not a compile-time constant
  static int a4[2] = __builtin_choose_expr(1, (int[2]){n}, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:56: error: initializer element is not a compile-time constant
  static int a5[] = ((int[]){1, 2});
  static int a6[2] = (int[2]){[0 ... 1] = n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: initializer element is not a compile-time constant
  static const int a7[] = (const int[]){1, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: initializer element is not a compile-time constant
  static int *a8[] = (int *[]){&g, &n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: error: initializer element is not a compile-time constant
  static char a9[] = (char[]){"abc"};
  static P a10[] = (P[]){{1, 2}, (P){3, n}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: error: initializer element is not a compile-time constant
  static int *a11 = (int[]){1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: error: initializer element is not a compile-time constant
}
void structures(int n, P pp) {
  static P b1 = (P){1, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: error: initializer element is not a compile-time constant
  static P b2 = ((P){n, 1});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: initializer element is not a compile-time constant
  static P b3 = (P){1, 2};
  static P b4 = {(int){n}, 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: initializer element is not a compile-time constant
  static Q b5 = (Q){(P){1, n}, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: initializer element is not a compile-time constant
  static Q b6 = (Q){(P){1, 2}, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: initializer element is not a compile-time constant
  static Q b7 = {(P){1, 2}, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: error: initializer element is not a compile-time constant
  static Q b8 = (Q){.p = pp, .p.x = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:26: error: initializer element is not a compile-time constant
  static Q b9 = (Q){.p = (P){1, 2}, .p.x = n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: initializer partially overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:26: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:44: error: initializer element is not a compile-time constant
  static Q b10 = {.p = (P){1, n}, .p = 1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:24: note: previous initialization is here
  static struct Bits b11 = (struct Bits){(int)(long)&g, 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: initializer element is not a compile-time constant
  static union { P p; int i; } b12 = {.p = (P){n}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: error: initializer element is not a compile-time constant
}
void scalars(int n) {
  static int c1 = (int){n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: error: initializer element is not a compile-time constant
  static int c2 = (int){1};
  static int c3 = (int){{n}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:24: error: initializer element is not a compile-time constant
  static _Complex double c4 = (_Complex double){1, n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: error: initializer element is not a compile-time constant
  static _Atomic int c5 = (int){n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: initializer element is not a compile-time constant
  int c6[] = (int[]){1, n};
}
// CHECK-NOT: {{error|warning|note}}:
