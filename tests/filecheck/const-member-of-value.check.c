// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Members of structures and unions that are values, not objects: what `,`, `?:`, `_Generic` and
// `__builtin_choose_expr` give of a constant object is read as the object is.
// clang-format off
struct S { char a, b, c; };
struct V { volatile int a; int b; int arr[2]; struct S s; struct { volatile int q; } in; _Atomic int at; };
union X { int i; float f; struct S s; };
struct W { int k; union X x; struct S s; struct V va[2]; };
const struct V cs = {1, 2, {3, 4}, {5, 6, 7}, {8}, 9};
const struct W cw = {1, {.i = 5}, {1, 2}, {{1}, {1, 2, {3}}}};
volatile const struct V cvs = {1, 2};
extern const struct V es;
struct V s;

int a1 = (__extension__ (_Generic(1, int: cs))).b;
int a2 = __builtin_choose_expr(1, cs, 0).b;
int a3 = (1 ? cs : s).b;
int a4 = (0 ? s : cs).arr[1];
int a5 = (1 ? cs : cs).s.c;
_Static_assert(_Generic(1, int: cs).b == 2, "");
_Static_assert((1 ? cs : cs).b == 2, "");
_Static_assert((1 ? cs : cs).b == 3, "");
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement '(1 ? cs : cs).b == 3': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: expression evaluates to '2 == 3'{{$}}
_Static_assert((1, cs).arr[1] == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
_Static_assert((1, (1 ? cw : cw).va[1]).arr[0] == 3, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
_Static_assert((1, cw).x.i == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
_Static_assert((1, (struct S){1, 2}).b == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
enum { E1 = (1 ? cs : cs).b };
int a6[E1 == 2 ? 1 : -1];
int a7[(1 ? cs : cs).b];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: variable length array folded to constant array as an extension{{$}}
struct { int b : (1 ? cs : cs).b; } a8;

// What cannot be read is reported where it is.
int b1 = (1 ? s : cs).b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: initializer element is not a compile-time constant{{$}}
int b2 = (1 ? cs : cs).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: initializer element is not a compile-time constant{{$}}
int b3 = (1 ? cs : cs).in.q;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: initializer element is not a compile-time constant{{$}}
int b4 = (1 ? cvs : cvs).b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: initializer element is not a compile-time constant{{$}}
int b5 = (1 ? es : es).b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: initializer element is not a compile-time constant{{$}}
int b6 = (1 ? cs : cs).arr[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: warning: array index 2 is past the end of the array (that has type 'int[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:35: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int b7 = (1 ? cs : cs).at + 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: initializer element is not a compile-time constant{{$}}
int *b8 = (1 ? cs : cs).arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int *b9 = &(1 ? cs : cs).arr[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
_Static_assert((1 ? s : s).b == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert((1 ? cw : cw).x.f == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
_Static_assert((cs, 1), "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
_Static_assert((s, 1), "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(((void)cs, 1), "");

// The members of a copy are those of the object copied.
const struct V c1 = (1, cs);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: left operand of comma operator has no effect{{$}}
_Static_assert(c1.b == 2, "");
const struct { struct V v; union X x; struct S s; } c2 = {(1, cs), (1, cw).x, (1 ? cs : cs).s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: left operand of comma operator has no effect{{$}}
_Static_assert(c2.v.arr[1] == 4, "");
_Static_assert((1, c2).v.arr[1] == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
_Static_assert(c2.x.i == 5, "");
_Static_assert(c2.x.f == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
_Static_assert((1, c2).x.f == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
_Static_assert(c2.s.c == 7, "");
const struct { struct V v; union X x; } c3 = {(1, cw).va[1], cw.x};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: left operand of comma operator has no effect{{$}}
_Static_assert(c3.v.arr[0] == 3, "");
_Static_assert(c3.x.f == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
enum { E2 = ((const struct W){1, {2}, (1, cs).s}).s.b };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: left operand of comma operator has no effect{{$}}
enum { E3 = ((const struct W){1, {2}, cs.s}).s.b };

// After the error of `->` too.
int d1 = (1 ? cs : cs)->b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
int d2 = (1, cs)->arr[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
_Static_assert((1 ? cs : cs)->b == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
_Static_assert((1 ? cs : cs)->b == 3, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion failed due to requirement '(1 ? cs : cs).b == 3': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: note: expression evaluates to '2 == 3'{{$}}
enum { E4 = (1 ? cs : cs)->b };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}END{{$}}
