// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | grep -v 'does not allow indirection\|GNU extension\|left operand of comma\|result unused'; echo END; } | %filecheck %s

// The `*` and the subscript of a `void *` are values, but Clang classifies them as lvalues, in
// parentheses, after `__extension__` and selected too: an assignment to one is to an incomplete
// type, and its address may be taken, that of a subscript with a warning. A suggestion needs a real
// lvalue: none for these. The other operands under `__extension__` or a selection are what `&`
// finds there: a `*`, a bit-field, a `register` object.
// clang-format off
struct D { void **m; }; struct B { int bf : 3; int m; };
void take(void *); void take2(int *);
int ints[4];
// CHECK: BEGIN
void assigned(void *vp, void **pp, struct D *d, const void *cvp, int k) {
  *vp = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: incomplete type 'void' is not assignable{{$}}
  (*vp) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incomplete type 'void' is not assignable{{$}}
  vp[0] = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incomplete type 'void' is not assignable{{$}}
  (vp[0]) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: incomplete type 'void' is not assignable{{$}}
  **pp = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: incomplete type 'void' is not assignable{{$}}
  **d->m = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: incomplete type 'void' is not assignable{{$}}
  __extension__ *vp = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: error: incomplete type 'void' is not assignable{{$}}
  __extension__ vp[0] = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: incomplete type 'void' is not assignable{{$}}
  _Generic(1, int: *vp) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: incomplete type 'void' is not assignable{{$}}
  _Generic(1, int: vp[0]) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:27: error: incomplete type 'void' is not assignable{{$}}
  __builtin_choose_expr(1, *vp, 0) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:36: error: incomplete type 'void' is not assignable{{$}}
  __builtin_choose_expr(1, vp[0], 0) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: error: incomplete type 'void' is not assignable{{$}}
  *cvp = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: read-only variable is not assignable{{$}}
  (0, *vp) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: error: expression is not assignable{{$}}
  (k ? vp[0] : vp[0]) = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:23: error: expression is not assignable{{$}}
  (int)ints[0] = 1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: assignment to cast is illegal, lvalue casts are not supported{{$}}
}
void addresses(void *vp, const void *cvp, int k) {
  take(&*vp);
  take(&(*vp));
  take(&(__extension__ *vp));
  take(&_Generic(1, int: *vp));
  take(&__builtin_choose_expr(1, *vp, 0));
  take(&vp[0]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
  take(&(vp[0]));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
  take(&(__extension__ vp[0]));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
  take(&_Generic(1, int: vp[0]));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
  take(&__builtin_choose_expr(1, vp[0], 0));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
  take(&(k ? *vp : *vp));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: cannot take the address of an rvalue of type 'void'{{$}}
  take(&(0, vp[0]));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: cannot take the address of an rvalue of type 'void'{{$}}
}
void others(struct B *b) {
  register int r;
  take(&(__extension__ r));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: address of register variable requested{{$}}
  take(&_Generic(1, int: r));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: address of register variable requested{{$}}
  take(&_Generic(1, int: b->bf));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: address of bit-field requested{{$}}
  take(&(__extension__ 1));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: cannot take the address of an rvalue of type 'int'{{$}}
}
void passed(void *vp, void **pp, int *ip) {
  take(*vp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: passing 'void' to parameter of incompatible type 'void *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: note: passing argument to parameter here{{$}}
  take((*vp));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: passing 'void' to parameter of incompatible type 'void *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: note: passing argument to parameter here{{$}}
  take(vp[0]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: passing 'void' to parameter of incompatible type 'void *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: note: passing argument to parameter here{{$}}
  take((vp[0]));
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: passing 'void' to parameter of incompatible type 'void *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: note: passing argument to parameter here{{$}}
  take(__extension__ *vp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: passing 'void' to parameter of incompatible type 'void *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: note: passing argument to parameter here{{$}}
  take2(**pp);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: passing 'void' to parameter of incompatible type 'int *'{{$}}
// CHECK-NEXT: {{.*}}.c:10:36: note: passing argument to parameter here{{$}}
  take2(*ip);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; remove *{{$}}
// CHECK-NEXT: {{.*}}.c:10:36: note: passing argument to parameter here{{$}}
  take2(ip[0]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with &{{$}}
// CHECK-NEXT: {{.*}}.c:10:36: note: passing argument to parameter here{{$}}
  void *q = *vp;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: initializing 'void *' with an expression of incompatible type 'void'{{$}}
  q = vp[1];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: assigning to 'void *' from incompatible type 'void'{{$}}
}
// The addresses are constants.
void *c1 = &(__extension__ ((void *)&ints)[1]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
void *c2 = &(__extension__ *((void *)&ints));
void *c3 = &_Generic(1, int: ((void *)&ints)[1]);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: warning: ISO C forbids taking the address of an expression of type 'void'{{$}}
void *c4 = &_Generic(1, int: *((void *)&ints));
// CHECK-NEXT: END
