// The value of GNU `a ?: b` whose condition is an integer and whose other operand is a pointer:
// the integer converted to the pointer, as Clang gives it, whether the condition is true or not.
//
// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: error: ' | %filecheck %s

extern int *p;
extern int w __attribute__((weak));
int x;
_Static_assert((5 ?: p) == (int *)5, "the integer as a pointer");
_Static_assert((5 ?: p) == (int *)6, "another pointer");
_Static_assert((long)(-1 ?: p) == -1, "all the bits");
int *a = 5 ?: p;
int *b = 0 ?: p;
int *c = 0 ?: (int *)8;
int *d = (long)&x ?: p;
int *e = (long)&w ?: p;
int *f = 1 / 0 ?: p;
int *g = 2.5 ?: p;

// CHECK: BEGIN
// CHECK-NEXT: {{.*}}.c:10:16: error: static assertion failed due to requirement '(5 ?: p) == (int *)6': another pointer
// CHECK-NEXT: {{.*}}.c:13:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:14: error: incompatible operand types ('double' and 'int *')
// CHECK-NEXT: END
