// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The value of a constant object initialized by `{}`: the zero of its type, a null pointer for a
// pointer, which later constant expressions read.

int *const p = {};
_Static_assert(p == 0, "a null pointer");
_Static_assert(!p, "false");
int *q = p;
const long l = (long)p;
_Static_assert(l == 0, "converted to an integer");
int (*const f)(void) = {};
_Static_assert(!f, "to a function");
int *const array[2] = {{}, {}};
_Static_assert(!array[1], "in an array");
const struct { int *p; } s = {};
_Static_assert(!s.p, "in a structure");
const _Bool b = {};
const double d = {};
const _Complex double z = {};
const enum E { A = 1 } e = {};
_Static_assert(!b && d == 0 && z == 0 && e == 0, "numbers");
_Static_assert(p, "no object");
const int w = p;
_Static_assert(w == 0, "converted without a cast");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:23:16: error: static assertion failed due to requirement 'p': no object
// CHECK-NEXT: {{.*}}.c:24:11: error: incompatible pointer to integer conversion initializing 'const int' with an expression of type 'int *const'; dereference with *
// CHECK-NEXT: {{^}}END{{$}}
