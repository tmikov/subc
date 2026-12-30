// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E "error:|warning:|note:" | %filecheck %s
//
// A call has no side effects of its own if what it calls is declared `const` or `pure`: a function,
// a pointer to one, a parameter or a member, seen through `*`, `&`, parentheses and selections, as
// Clang's getCalleeDecl() does. Any other expression, or a type with the attribute, does not count.
// clang-format off

int plain(int);
int c1(int) __attribute__((const));
int p1(int) __attribute__((pure));
int (*fpc)(int) __attribute__((const));
int (*fpp)(int) __attribute__((__pure__));
int (*both)(int) __attribute__((const, pure));
int (*fp)(int);
extern int (*later)(int) __attribute__((const));
int (*later)(int);
typedef int (*Const)(int) __attribute__((const));
Const typed;
struct F {
  int (*c)(int) __attribute__((const));
  int (*p)(int) __attribute__((pure));
  int (*n)(int);
} fs;
union U { int (*c)(int) __attribute__((const)); int (*n)(int); } us;
struct A { struct { int (*c)(int) __attribute__((const)); }; } as;
int (*table[2])(int) __attribute__((const));

void silent(int n, struct F *q, int (*param)(int) __attribute__((const))) {
  int (*local)(int) __attribute__((pure));
  static int (*sl)(int) __attribute__((const));
  int a1[] = (int[]){fpc(1)};
  int a2[] = (int[]){fpp(n)};
  int a3[] = (int[]){both(n)};
  int a4[] = (int[]){later(n)};
  int a5[] = (int[]){fs.c(1), fs.p(1)};
  int a6[] = (int[]){q->c(1), q->p(1)};
  int a7[] = (int[]){us.c(1)};
  int a8[] = (int[]){as.c(1)};
  int a9[] = (int[]){param(1)};
  int a10[] = (int[]){local(1), sl(1)};
  int a11[] = (int[]){(*fpc)(1), (**fpc)(1), (*&fpc)(1)};
  int a12[] = (int[]){(*c1)(1), (**c1)(1), (*&p1)(1), (&*&p1)(1)};
  int a13[] = (int[]){(__extension__ c1)(1), (__extension__ fpc)(1), (__extension__(*c1))(1)};
  int a14[] = (int[]){(_Generic(0, int: c1))(1), (_Generic(0, int: fpc))(1),
                     (*_Generic(0, int: &c1))(1)};
  int a15[] = (int[]){(__builtin_choose_expr(1, c1, 0))(1), (__builtin_choose_expr(0, 0, fs.p))(1)};
  int a16[] = (int[]){(*q).c(1), (*q->c)(1), (*(__extension__(q->p)))(1)};
  int a17[] = (int[]){((fpc))(1), (*(&(fpc)))(1)};
}
void effects(int n, struct F *q, int (*param)(int)) {
  int a1[] = (int[]){fp(1)};
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a2[] = (int[]){fs.n(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a3[] = (int[]){q->n(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a4[] = (int[]){us.n(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a5[] = (int[]){param(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a6[] = (int[]){typed(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a7[] = (int[]){(**plain)(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a8[] = (int[]){((void)n, fpc)(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a9[] = (int[]){(n ? fpc : fpc)(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a10[] = (int[]){((int (*)(int))fpc)(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a11[] = (int[]){table[0](1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a12[] = (int[]){(_Generic(0, int: plain, long: c1))(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a13[] = (int[]){(__builtin_choose_expr(0, c1, plain))(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
  int a14[] = (int[]){fpc(n++)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[1]'
}
void constants(int n) {
  static int a1[] = (int[]){1, fpc(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: initializer element is not a compile-time constant
  static int a2[] = (int[]){1, (*fs.c)(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:32: error: initializer element is not a compile-time constant
  static int a3[] = (int[]){1, fp(1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: error: cannot initialize array of type 'int[]' with non-constant array of type 'int[2]'
}
struct I { int i; };
void overridden(int n, struct F *q, int (*param)(int) __attribute__((const))) {
  struct I i1 = {.i = fpc(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i2 = {.i = (*fpp)(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i3 = {.i = q->c(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i4 = {.i = us.c(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i5 = {.i = param(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i6 = {.i = (**c1)(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i7 = {.i = (_Generic(0, int: c1))(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i8 = {.i = (__extension__ p1)(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:51: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i9 = {.i = (__builtin_choose_expr(1, c1, 0))(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:66: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:23: note: previous initialization is here
  struct I i10 = {.i = q->n(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:24: note: previous initialization with side effects is here (side effects will not occur at run time)
  struct I i11 = {.i = typed(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:24: note: previous initialization with side effects is here (side effects will not occur at run time)
  struct I i12 = {.i = ((void)n, fpc)(1), .i = 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:24: note: previous initialization with side effects is here (side effects will not occur at run time)
}
// CHECK-NOT: {{error|warning|note}}:
