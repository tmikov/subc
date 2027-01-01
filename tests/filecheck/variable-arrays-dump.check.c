// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -w -Xsubc-dump-decls %s | %filecheck %s

// What the variably modified types of declarations evaluate where these are reached, in the dump
// (see DeclDump.h): the bounds of their arrays and the operands of `__typeof__`, numbered in the
// order in which the code that Clang 18 generates evaluates them.
// clang-format off
int e(int);
// CHECK: {{^}}function e 'int (int)' external {{[0-9]+}}:5{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
void a01(int n, int a[e(1)], int b[static e(2)][e(3)], int (*c)[3][e(4)], int d[2][e(5)]) {
  int v[e(6)][e(7)][2], w[2][e(8)], (*u[4])[e(9)];
}
// CHECK-NEXT: {{^}}function a01 'void (int, int *, int (*)[e(3)], int (*)[3][e(4)], int (*)[e(5)])' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  param a 'int *'{{$}}
// CHECK-NEXT: {{^}}    bound e(1){{$}}
// CHECK-NEXT: {{^}}  param b 'int (*)[e(3)]'{{$}}
// CHECK-NEXT: {{^}}    bound e(2){{$}}
// CHECK-NEXT: {{^}}    bound e(3){{$}}
// CHECK-NEXT: {{^}}  param c 'int (*)[3][e(4)]'{{$}}
// CHECK-NEXT: {{^}}    bound e(4){{$}}
// CHECK-NEXT: {{^}}  param d 'int (*)[e(5)]'{{$}}
// CHECK-NEXT: {{^}}    bound e(5){{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var v 'int[e(6)][e(7)][2]' none definition {{[0-9]+}}:7{{$}}
// CHECK-NEXT: {{^}}        bound e(6){{$}}
// CHECK-NEXT: {{^}}        bound e(7){{$}}
// CHECK-NEXT: {{^}}      var w 'int[2][e(8)]' none definition {{[0-9]+}}:25{{$}}
// CHECK-NEXT: {{^}}        bound e(8){{$}}
// CHECK-NEXT: {{^}}      var u 'int (*[4])[e(9)]' none definition {{[0-9]+}}:39 size=32 align=8{{$}}
// CHECK-NEXT: {{^}}        bound e(9){{$}}
void a02(int n, int (*f)(int k, int z[e(1)]), int (*g(int, int a[e(2)]))[3]) {
  int (*(*fr)(int))[e(3)];
  static int (*sp)[e(4)];
  extern int h(int a[e(5)]);
}
// CHECK-NEXT: {{^}}function a02 'void (int, int (*)(int, int *), int (*(*)(int, int *))[3])' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  param f 'int (*)(int, int *)'{{$}}
// CHECK-NEXT: {{^}}  param g 'int (*(*)(int, int *))[3]'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var fr 'int (*(*)(int))[e(3)]' none definition {{[0-9]+}}:11 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        bound e(3){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var sp 'int (*)[e(4)]' static none definition {{[0-9]+}}:16 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        bound e(4){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      function h 'int (int *)' extern external {{[0-9]+}}:14{{$}}
// CHECK-NEXT: {{^}}        param a 'int *'{{$}}
void a03(int n) {
  typedef int T[e(1)];
  T t, u[e(2)], *p;
  typedef T *P;
  P q;
  for (int(*r)[e(3)] = 0;;)
    ;
}
// CHECK-NEXT: {{^}}function a03 'void (int)' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      typedef T 'int[e(1)]' none {{[0-9]+}}:15{{$}}
// CHECK-NEXT: {{^}}        bound e(1){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var t 'T' (aka 'int[e(1)]') none definition {{[0-9]+}}:5{{$}}
// CHECK-NEXT: {{^}}      var u 'T[e(2)]' (aka 'int[e(2)][e(1)]') none definition {{[0-9]+}}:8{{$}}
// CHECK-NEXT: {{^}}        bound e(2){{$}}
// CHECK-NEXT: {{^}}      var p 'T *' (aka 'int (*)[e(1)]') none definition {{[0-9]+}}:18 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      typedef P 'T *' (aka 'int (*)[e(1)]') none {{[0-9]+}}:14 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var q 'P' (aka 'int (*)[e(1)]') none definition {{[0-9]+}}:5 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init{{$}}
// CHECK-NEXT: {{^}}        var r 'int (*)[e(3)]' none definition {{[0-9]+}}:13 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}          bound e(3){{$}}
// CHECK-NEXT: {{^}}          init 0{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a04(int n, int (*q)[n]) {
  __typeof__(*(e(1), q)) x;
  __typeof__(e(2)) y;
  __typeof__(int[e(3)]) z;
  __typeof__((int(*)[e(4)])0) c;
  __typeof__(int(*)[3]) d;
  _Atomic(__typeof__((e(5), q))) o = 0;
  const __typeof__(x) *m[e(6)];
}
// CHECK-NEXT: {{^}}function a04 'void (int, int (*)[n])' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  param q 'int (*)[n]'{{$}}
// CHECK-NEXT: {{^}}    bound n{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'typeof (*(e(1) , q))' (aka 'int[n]') none definition {{[0-9]+}}:26{{$}}
// CHECK-NEXT: {{^}}        typeof (*(e(1) , q)){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var y 'typeof (e(2))' (aka 'int') none definition {{[0-9]+}}:20 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var z 'typeof(int[e(3)])' (aka 'int[e(3)]') none definition {{[0-9]+}}:25{{$}}
// CHECK-NEXT: {{^}}        bound e(3){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var c 'typeof ((int (*)[e(4)])0)' (aka 'int (*)[e(4)]') none definition {{[0-9]+}}:31 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        typeof ((int (*)[e(4)])0){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var d 'typeof(int (*)[3])' (aka 'int (*)[3]') none definition {{[0-9]+}}:25 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var o '_Atomic(typeof ((e(5) , q)))' none definition {{[0-9]+}}:34 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        typeof ((e(5) , q)){{$}}
// CHECK-NEXT: {{^}}        init 0{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var m 'const typeof (x) *[e(6)]' (aka 'const int (*[e(6)])[n]') none definition {{[0-9]+}}:24{{$}}
// CHECK-NEXT: {{^}}        bound e(6){{$}}
// CHECK-NEXT: {{^}}        typeof (x){{$}}
void a05(int n) {
  int i = sizeof(int[e(1)]);
  int(*p)[e(2)] = (int(*)[e(3)])0;
}
// CHECK-NEXT: {{^}}function a05 'void (int)' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var i 'int' none definition {{[0-9]+}}:7 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init sizeof(int[e(1)]){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var p 'int (*)[e(2)]' none definition {{[0-9]+}}:8 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        bound e(2){{$}}
// CHECK-NEXT: {{^}}        init (int (*)[e(3)])0{{$}}
void a06(int a[e(1)]);
// CHECK-NEXT: {{^}}function a06 'void (int *)' external {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param a 'int *'{{$}}
void a07(int, int a[e(1)], ...) {}
// CHECK-NEXT: {{^}}function a07 'void (int, int *, ...)' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param (unnamed) 'int'{{$}}
// CHECK-NEXT: {{^}}  param a 'int *'{{$}}
// CHECK-NEXT: {{^}}    bound e(1){{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
void a08(int n) {
  // A qualifier added to that of an `aligned` name makes another type of it.
  typedef const int T[e(1)] __attribute__((aligned(8)));
  T *p;
  volatile __typeof__(*(e(2), p)) x;
}
// CHECK-NEXT: {{^}}function a08 'void (int)' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      typedef T 'const int[e(1)]' none aligned=8 {{[0-9]+}}:21{{$}}
// CHECK-NEXT: {{^}}        bound e(1){{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var p 'T *' (aka 'const int (*)[e(1)]') none definition {{[0-9]+}}:6 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'volatile typeof (*(e(2) , p))' (aka 'const volatile int[e(1)]') none definition {{[0-9]+}}:35{{$}}
// CHECK-NEXT: {{^}}        typeof (*(e(2) , p)){{$}}
// A bound that is a constant for Clang and not computed is there as any other.
void a09(int n) { int v[__builtin_bitreverse8(1)][n]; }
// CHECK-NEXT: {{^}}function a09 'void (int)' external definition {{[0-9]+}}:6{{$}}
// CHECK-NEXT: {{^}}  param n 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var v 'int[__builtin_bitreverse8(1)][n]' none definition {{[0-9]+}}:23{{$}}
// CHECK-NEXT: {{^}}        bound __builtin_bitreverse8(1){{$}}
// CHECK-NEXT: {{^}}        bound n{{$}}
