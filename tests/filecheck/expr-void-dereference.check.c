// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | grep error:; echo END; } | %filecheck %s

// The `*` of a `void *` is a value, but the checks of an assignment and of `&` take it for an
// lvalue, in parentheses, after `__extension__` and selected too: an assignment to it is one to an
// incomplete type, and its address may be taken.
// clang-format off
struct D { void **m; };
void take(void *);
// CHECK: BEGIN
void assigned(void *vp, void **pp, struct D *d) {
  *vp = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:7: error: incomplete type 'void' is not assignable
  (*vp) = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:9: error: incomplete type 'void' is not assignable
  **pp = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:8: error: incomplete type 'void' is not assignable
  **d->m = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:10: error: incomplete type 'void' is not assignable
  __extension__ *vp = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:21: error: incomplete type 'void' is not assignable
  _Generic(1, int: *vp) = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:25: error: incomplete type 'void' is not assignable
  __builtin_choose_expr(1, *vp, 0) = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:36: error: incomplete type 'void' is not assignable
  *(const void *)vp = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:21: error: read-only variable is not assignable
  (0, *vp) = 1; // CHECK-NEXT: {{.*}}.c:[[@LINE]]:12: error: expression is not assignable
}
void *addresses(void *vp, int k) {
  // Nothing is said of these without -pedantic.
  void *p = &*vp;
  p = &(*vp);
  p = &(__extension__ *vp);
  p = &_Generic(1, int: *vp);
  p = &__builtin_choose_expr(1, *vp, 0);
  p = &(k ? *vp : *vp); // CHECK-NEXT: {{.*}}.c:[[@LINE]]:7: error: cannot take the address of an rvalue of type 'void'
  return p;
}
void passed(void *vp) {
  // Clang suggests nothing here.
  take(*vp); // CHECK-NEXT: {{.*}}.c:[[@LINE]]:8: error: passing 'void' to parameter of incompatible type 'void *'; remove *
}
// CHECK-NEXT: END
