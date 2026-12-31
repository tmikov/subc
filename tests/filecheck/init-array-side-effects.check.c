// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// An array is not initialized from a compound literal that may have side effects, as in Clang, which
// are also those of an initializer that another one overrides: a call, but not to a function that is
// `const` or `pure`, or a builtin that is, a read of a volatile object, what is in another literal.
// clang-format off

int fn(void);
int constant(int) __attribute__((const));
int pure(int) __attribute__((pure));
volatile int vol;
void arrays(int n) {
  int a1[] = (int[]){fn(), 2};
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a2[] = (int[]){n++, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a3[] = (int[]){vol, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a4[] = __extension__(int[]){n = 1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a5[] = _Generic(0, int: (int[]){fn(), 2});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a6[] = (int[]){(int){fn()}, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a7[] = (int[]){1, __builtin_strlen("a")};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
  int a8[] = (int[]){1, __builtin_abs(n)};
  int a9[] = (int[]){constant(1), pure(2), n};
  int a10[] = (int[]){sizeof fn(), _Generic(fn(), int: 3)};
  int a11[] = (int[]){(&constant)(1), (*pure)(2), constant(n++)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[3]'
  static int a12[] = (int[]){fn(), n};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
}
void overridden(int n) {
  struct { int i, *p; } b;
  __typeof__(b) b1 = {.i = (int){fn()}, .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization with side effects is here (side effects will not occur at run time)
  __typeof__(b) b2 = {.p = (int[]){n++}, .p = 0};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization with side effects is here (side effects will not occur at run time)
  __typeof__(b) b3 = {.i = __builtin_strlen("a"), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization with side effects is here (side effects will not occur at run time)
  __typeof__(b) b4 = {.i = __builtin_abs(3), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:51: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization is here
  __typeof__(b) b5 = {.i = constant(3), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization is here
  __typeof__(b) b6 = {.i = (*pure)(3), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization is here
  __typeof__(b) b7 = {.i = (*fn)(), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:28: note: previous initialization with side effects is here (side effects will not occur at run time)
}
// CHECK-NOT: {{error|warning|note}}:
