// RUN: { echo BEGIN; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s
// The parts of a complex object's initializer may be in braces of their own, at any depth: later
// constant expressions read the same value as without them, as Clang has it. An empty pair is zero.
// A part that is not a constant is an error at the `{` of the whole list.

static const _Complex double both = {{1}, {2}};
_Static_assert(both == (_Complex double){1, 2}, "");
static const _Complex double real = {{1}, 2};
_Static_assert(real == (_Complex double){1, 2}, "");
static const _Complex double imag = {1, {2}};
_Static_assert(imag == (_Complex double){1, 2}, "");
static const _Complex double deep = {{{1}}, {{{2}}}};
_Static_assert(deep == (_Complex double){1, 2}, "");
static const _Complex double hole = {{}, {2}};
_Static_assert(hole == (_Complex double){0, 2}, "");
static const _Complex int integer = {{3}, {4}};
_Static_assert(integer == (_Complex int){3, 4}, "");
static const _Complex double array[2] = {{{1}, {2}}, {{3}}};
_Complex double element = array[1];
struct S { _Complex double z; };
static const struct S s = {{{5}, {6}}};
_Complex double member = s.z;
_Complex double literal = -(_Complex double){{1}, {2}};
static const _Complex double whole = {{(_Complex double){1, 2}}};
_Complex double copy = whole;
static const _Complex double excess = {{1, 2}};
_Static_assert(excess == 1, "");
_Static_assert((double)both == 2, "");

double variable;
double f(void);
_Complex double call = {{f()}, 2};
_Complex double second = {1, {f()}};
_Complex double read = {{{variable}}, 2};
_Complex double nested[2] = {{1, 2}, {{1}, {variable}}};
struct M { int i; _Complex int z; } object = {1, {{2}, {f()}}};
_Complex double overflow = {{1 / 0}, 2};
_Complex double fine = {{1}, {2}};
static const _Complex double notConstant = {{1}, {variable}};
_Complex double next = notConstant;
void *pointer = {{&variable}};
_Complex double addressed = {{(long)&variable}, 1};
_Complex double plain = {(long)&variable, 1};

// CHECK: BEGIN
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:6:38: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:6:43: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:8:38: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:10:41: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:12:39: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:12:46: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:12:47: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:14:42: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:16:38: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:16:43: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:18:43: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:18:48: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:18:55: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:21:29: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:21:34: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:23:46: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:23:51: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:24:39: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:26:40: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:28:16: error: static assertion failed due to requirement '(double)both == 2':
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:28:29: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:32:25: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:32:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:33:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:33:26: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:34:26: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:34:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:35:39: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:35:44: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:35:38: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:36:51: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:36:56: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:36:50: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:37:32: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:37:29: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:37:28: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:38:25: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:38:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:39:45: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:39:50: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:39:44: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:40:24: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:41:18: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:42:30: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:42:29: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}const-complex-braced-part.check.c:43:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: END
