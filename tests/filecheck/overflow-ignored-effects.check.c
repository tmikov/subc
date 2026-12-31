// RUN: { ! %subc -ferror-limit=0 -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep "overflow in expression" | %filecheck %s
//
// Clang's warning about an overflow. An expression is evaluated for its sake alone: side effects and
// operands without a value before the one that decides are ignored, both arms of a `?:` are looked
// at if its condition has no value, and `__builtin_constant_p` of what is no constant has none. A
// compound literal that initializes an array is looked at too.
// clang-format off

struct S { int a[3]; } s; int *gp; extern int ei; double d; _Complex double cd;
void h(int n, int *p, _Bool b) {
 int a1 = 2147483647 + (n || 1);
// CHECK: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int a2 = 2147483647 + (n && 0) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
 int a3 = (n++, 2147483647) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:29: warning: overflow in expression; result is -2147483648 with type 'int'
 int a4 = (n, 2147483647) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: overflow in expression; result is -2147483648 with type 'int'
 int a5 = 2147483647 + (n || 0);
 int a6 = (n || 1) + (2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'
 int a7 = (n + 1) * (2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
 int a8 = n && (2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
 int a9 = 0 && (2147483647 + 1);
 int b1 = 1 || (2147483647 + 1);
 int b2 = n || (2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
 int b3 = (n = 2147483647 + 1) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: overflow in expression; result is -2147483648 with type 'int'
 int b4 = -(-2147483647 - 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: warning: overflow in expression; result is -2147483648 with type 'int'
 int b5 = 2147483647 + !p;
 int b6 = 2147483647 + !&n;
 int b7 = 2147483647 + (&n == 0) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'
 int b8 = 2147483647 + (p == 0 || 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int b9 = 2147483647 + (*p && 0) + 2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483647 with type 'int'
 int c1 = 2147483647 + (p[2147483647 + 1] || 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int c2 = 2147483647 + ((int)1.5);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int c3 = 2147483647 + (n++ ? 1 : 1);
 int c4 = 2147483647 + (n ?: 1);
 int c5 = 2147483647 + (h(n, p, b), 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int c6 = 1 + ((void)(2147483647 + 1), 2147483647);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:13: warning: overflow in expression; result is -2147483648 with type 'int'
 long c7 = 1 + (1/0 , 2147483647);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:14: warning: overflow in expression; result is -2147483648 with type 'int'
 int c8 = 2147483647 + (1/0 || 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int c9 = 2147483647 + (d && 0) + 3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483646 with type 'int'
 int d1 = ~(2147483647 + 1) + (n, 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:24: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:46: warning: overflow in expression; result is -2147483647 with type 'int'
 n += 2147483647 + (n || 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:18: warning: overflow in expression; result is -2147483648 with type 'int'
 n = n || (2147483647 + (n || 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: warning: overflow in expression; result is -2147483648 with type 'int'
 int d2 = (gp == (int *)0 || 1) + 2147483647;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
 int d3 = (b, b, 1) + 2147483647;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: warning: overflow in expression; result is -2147483648 with type 'int'
 int d4 = ((int *)(long)(n || 1) == 0) + (2147483647 + 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: warning: overflow in expression; result is -2147483646 with type 'int'
}
void conditions(int n, int *p) {
 int a1 = 1 + (n ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:48: warning: overflow in expression; result is -2147483647 with type 'int'
 int a2 = 1 + (n ? (n ? 2147483647 + 1 : 3) : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:58: warning: overflow in expression; result is -2147483647 with type 'int'
 int a3 = 1 + (n ?: 2147483647 + 2);
 int a4 = 2147483647 + (n ? 1 : 1);
 int a5 = 1 + (0 ? 2147483647 + 1 : 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: warning: overflow in expression; result is -2147483647 with type 'int'
 int a6 = 1 + (n ? 2147483647 + 1 : (1/0));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
 n = 1 + (n ? 2147483647 + 1 : 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: warning: overflow in expression; result is -2147483648 with type 'int'
 int a7 = 1 + (n || (n ? 2147483647 + 1 : 3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:37: warning: overflow in expression; result is -2147483648 with type 'int'
 int a8 = 1 + (n + (n ? 2147483647 + 1 : 3));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: warning: overflow in expression; result is -2147483648 with type 'int'
 int a9 = *(n ? p + (2147483647 + 1) : p) + 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:33: warning: overflow in expression; result is -2147483648 with type 'int'
 int b1 = 1 + (n / 0 ? 2147483647 + 1 : 3);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: warning: overflow in expression; result is -2147483648 with type 'int'
 int b2 = 1 + (int)(n ? 1.0 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: warning: overflow in expression; result is -2147483648 with type 'int'
 int b3 = 1 + ((2147483647 + 1) ?: 2147483647 + 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
 int b4 = !(n ? 2147483647 + 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: warning: overflow in expression; result is -2147483648 with type 'int'
}
int g1[] = (int[]){2147483647 + 1, 2147483647 + 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: warning: overflow in expression; result is -2147483647 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
int g2[] = _Generic(0, int: (int[]){[0 ... 1] = 2147483647 + 1});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:60: warning: overflow in expression; result is -2147483648 with type 'int'
void literals(int n) {
 int x[] = (int[]){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
 int x2[1] = (int[1]){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'
 static int x3[] = __extension__ (int[]){2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:53: warning: overflow in expression; result is -2147483648 with type 'int'
 const int x4[] = (const int[]){n, 2147483647 + 1};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:47: warning: overflow in expression; result is -2147483648 with type 'int'
 int x5[] = (int[]){n++, 2147483647 + 1};
 int x6[] = (int[]){undecl, 2147483647 + 1};
 int x7[2] = (int[1]){2147483647 + 1};
 char x8[] = (char[]){300 + 2147483647};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: warning: overflow in expression; result is -2147483349 with type 'int'
 int x9[][1] = (int[][1]){{2147483647 + 1}};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:39: warning: overflow in expression; result is -2147483648 with type 'int'
}
void constant_p(int n) {
 int y = 2147483647 + (__builtin_constant_p(n) ? 1 : 2);
 int y1 = 2147483647 + (__builtin_constant_p(n) ? 2 : 1);
 int y2 = 2147483647 + (__builtin_constant_p(3) ? 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int y3 = 2147483647 + !__builtin_constant_p(n);
 int y5 = 2147483647 + (!__builtin_constant_p(n) ? 1 : 2);
 int y6 = 2147483647 + (__builtin_constant_p(n++) ? 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483647 with type 'int'
 int y7 = __builtin_constant_p(n) ? 2147483647 + 1 : 2147483647 + 2;
 n = 2147483647 + (__builtin_constant_p(n) ? 1 : 2);
 (void)(2147483647 + (__builtin_constant_p(n) ? 1 : 2));
 if (2147483647 + (__builtin_constant_p(n) ? 1 : 2)) ;
 static int s = 2147483647 + (__builtin_constant_p(n) ? 1 : 2);
 int a[(2147483647 + (__builtin_constant_p(n) ? 1 : 2)) ? 1 : 1];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: overflow in expression; result is -2147483647 with type 'int'
}
int gg; int gs = 2147483647 + (__builtin_constant_p(gg) ? 1 : 2);
void constant_p_again(int n) {
 int z = 1 + (__builtin_constant_p(n) ? 2147483647 + 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:52: warning: overflow in expression; result is -2147483648 with type 'int'
 int z1 = 1 + (n ? 2147483647 + 1 : 2);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: overflow in expression; result is -2147483648 with type 'int'
 int z2 = 1 + (__builtin_constant_p(3) ? 2147483647 + 1 : 2147483647 + 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:53: warning: overflow in expression; result is -2147483648 with type 'int'
 int z3 = 2147483647 + (__builtin_constant_p(n) || 1);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: warning: overflow in expression; result is -2147483648 with type 'int'
 int z4 = 2147483647 + (__builtin_constant_p(n) + 1);
}
// CHECK-NOT: overflow in
