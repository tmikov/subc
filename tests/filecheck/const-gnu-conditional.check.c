// The value of GNU `a ?: b` is the condition's, converted to the type of the result, as Clang
// gives it: an integer to a pointer, whether the condition is true or not; nothing to `void`; the
// address of an object given as an integer only to a pointer or an integer of its width.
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
int dropped = ((1.0 ?: (void)0), 3);
_Static_assert(((&x ?: (void)0), ((long)&x ?: (void)0), (0 ?: (void)0), 4) == 4, "void results");
double toDouble = (long)&x ?: 2.5;
__int128 toWider = (long)&x ?: (__int128)1;
_Complex double toComplex = (long)&x ?: (_Complex double)1;
enum { TO_DOUBLE = (int)((long)&x ?: 2.5) };
const unsigned long sameWidth = (long)&x ?: 2ul;
_Static_assert((int *)sameWidth == &x, "the address");

// CHECK: BEGIN
// CHECK-NEXT: {{.*}}.c:11:16: error: static assertion failed due to requirement '(5 ?: p) == (int *)6': another pointer
// CHECK-NEXT: {{.*}}.c:14:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:14: error: incompatible operand types ('double' and 'int *')
// CHECK-NEXT: {{.*}}.c:22:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:20: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:26: error: expression is not an integer constant expression
// CHECK-NEXT: END
