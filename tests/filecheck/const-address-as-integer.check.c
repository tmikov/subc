// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The address of an object given as an integer, `(long)&i`, where a number is needed: not a
// constant. `__builtin_expect` gives it back.

int i;
struct S { int a, b[9]; };
unsigned long offset = __builtin_offsetof(struct S, b[(long)&i]);
_Static_assert(__builtin_offsetof(struct S, b[(long)&i]) == 4, "an index");
int sized[__builtin_offsetof(struct S, b[(long)&i])];
int aligned = __builtin_is_aligned(16, (long)&i);
enum { ALIGNMENT = __builtin_is_aligned(16, (long)&i) };
enum { ALIGNMENT_OF_POINTER = __builtin_is_aligned(&i, (long)&i) };
enum { ALIGNED = __builtin_is_aligned((long)&i, 4) };
long up = __builtin_align_up((long)&i, 4);
enum { BITS = __builtin_popcountl((long)&i) };
_Complex long parts = {(long)&i, 0};
const _Complex long imaginary = {0, (long)&i};
const _Complex long copy = imaginary;
_Complex long braced = {{(long)&i}, 0};

const long expected = __builtin_expect((long)&i, 1);
_Static_assert((int *)expected == &i, "the address");
_Static_assert((int *)(__builtin_expect((long)&i, 1) + 4) == &i + 1, "");
_Static_assert(__builtin_expect((long)&i, 1), "true");
_Static_assert(expected == 1, "no number");
enum { EXPECTED = __builtin_expect((long)&i, 1) };
int expectedSize[__builtin_expect((long)&i, 1)];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:8:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:9:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:10:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:11:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:12:45: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:13:56: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:14:39: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:15:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:35: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:17:23: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:33: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:28: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:25: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:20:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:25: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:27:19: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:27:36: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:28:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{^}}END{{$}}
