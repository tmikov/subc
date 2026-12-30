// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep "overflow in expression" | %filecheck %s
//
// Clang's warning about an overflow in a compound literal: at file scope in the elements of its own
// list alone, not in a list or a literal under one; in a function body in all of them, also for a
// `static` object.
// clang-format off

struct S { int a, b; };
struct A { int a[2]; };
struct T { struct A a; int z; };
union U { int i; struct S s; int a[2]; };
int f1(int);
int d1[2] = (int[2]){2147483647 + 1};
// CHECK: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
int d2[][2] = (int[][2]){{2147483647 + 1}, {2}};
int d3[1][2] = (int[1][2]){2147483647 + 1};
struct S d4[1] = (struct S[1]){{2147483647 + 1, 1}};
struct A d5 = (struct A){{2147483647 + 1}};
int d6[] = (int[]){(int)(2147483647 + 2), 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483647 with type 'int'
int d7[] = (int[]){1 ? 2147483647 + 2 : 1, 1};
int x1[] = (int[]){(int){2147483647 + 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483648 with type 'int'
int x2[] = (int[]){(int){(int){2147483647 + 1}}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: overflow in expression; result is -2147483648 with type 'int'
int x3[1][1] = (int[1][1]){{(int){2147483647 + 1}}};
int x4[] = (int[]){[1] = 2147483647 + 2, [0] = 2147483647 + 3};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483647 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:59: warning: overflow in expression; result is -2147483646 with type 'int'
int x5[4] = (int[4]){[0 ... 2] = 2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:45: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:45: warning: overflow in expression; result is -2147483648 with type 'int'
int x6[sizeof((int[]){2147483647 + 1})];
int x7[(int){2147483647 + 1} ? 1 : 1];
int *x8 = (int[]){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: warning: overflow in expression; result is -2147483648 with type 'int'
struct A *x9 = &(struct A){{2147483647 + 1}};
struct A *y1 = (struct A[]){{{2147483647 + 1}}};
struct A y2 = (struct A){.a = {1, 2}, .a[1] = 2147483647 + 1};
struct T y3 = (struct T){.a = (struct A){{1}}, .a.a[1] = 1, 2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:72: warning: overflow in expression; result is -2147483648 with type 'int'
int y4 = f1((int){2147483647 + 1});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: warning: overflow in expression; result is -2147483648 with type 'int'
int y5 = f1((struct A){{2147483647 + 1}}.a[0]);
int y6 = f1((int[]){1, 2}[2147483647 + 1]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
int y7 = f1((int[]){2147483647 + 1, 2}[0]);
union U u1 = (union U){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: warning: overflow in expression; result is -2147483648 with type 'int'
union U u2 = (union U){.i = 2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: overflow in expression; result is -2147483648 with type 'int'
union U u3 = (union U){.s = {2147483647 + 1}};
union U u4 = (union U){.s.a = 2147483647 + 1};
// The list of an object is no literal.
struct A l1 = {{2147483647 + 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
struct S l2 = {.a = (int){2147483647 + 1}, 2147483647 + 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: warning: overflow in expression; result is -2147483647 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
// What a literal holds is evaluated as what reads it: a `__builtin_constant_p` of what is no
// constant has no value.
int ng;
int c1[2] = (int[2]){(int){__builtin_constant_p(ng)} + (2147483647 + __builtin_constant_p(3))};
int c2[1] = {(int){__builtin_constant_p(ng)} + 2147483647 + 1};
int c3 = (int){__builtin_constant_p(ng)} + 2147483647 + 1;
int c4[] = (int[]){1 + ((int){(int){__builtin_constant_p(ng)}} ? 1 : 2147483647 + 1)};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:81: warning: overflow in expression; result is -2147483648 with type 'int'
int c5 = (int){__builtin_constant_p(3)} + 2147483647;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: overflow in expression; result is -2147483648 with type 'int'
int c6 = f1((struct S){__builtin_constant_p(ng), 1}.b + 2147483647);
int c7 = f1((struct S){__builtin_constant_p(3), 1}.b + 2147483647);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: warning: overflow in expression; result is -2147483648 with type 'int'
void parameters(int n, int a[f1((struct A){{2147483647 + 1}}.a[0])]);
void body(int n) {
  int d2[][2] = (int[][2]){{2147483647 + 1}, {2}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: warning: overflow in expression; result is -2147483648 with type 'int'
  int d3[1][2] = (int[1][2]){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: overflow in expression; result is -2147483648 with type 'int'
  static struct A d5 = (struct A){{2147483647 + 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: warning: overflow in expression; result is -2147483648 with type 'int'
  static int d8[][2] = (int[][2]){{2147483647 + 1}, {2}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: warning: overflow in expression; result is -2147483648 with type 'int'
  int x3[1][1] = (int[1][1]){{(int){2147483647 + 1}}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: overflow in expression; result is -2147483648 with type 'int'
  struct A y2 = {{(struct A){{2147483647 + 1}}.a[0]}};
  union U u3 = (union U){.s = {2147483647 + 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: warning: overflow in expression; result is -2147483648 with type 'int'
  f1((struct A){{2147483647 + 1}}.a[0]);
}
// CHECK-NOT: overflow in
