// RUN: { echo BEGIN; %subc -fsyntax-only --target=x86_64-linux-gnu %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The items after a GNU range whose designators go on past the range: the last element of the
// range goes on after the subobject they designate, as in Clang and GCC (`[0 ... 1].a = 1, 2`
// puts 2 in the `b` of element 1), then the walk goes on after the range. The values are
// checked by constant objects folded in static assertions. The last two objects are GCC's: the
// items that the elided braces of the value take land in the last element (Clang repeats them
// in each, and its static assertions on them fail).
// clang-format off
struct S { int a, b; };
struct T { struct S s; int c; };
union U { int i; struct S s; };
static const struct S x[4] = {[0 ... 1].a = 1, 2, 3};
_Static_assert(x[0].a == 1 && x[0].b == 0 && x[1].a == 1 && x[1].b == 2, "");
_Static_assert(x[2].a == 3 && x[2].b == 0 && x[3].a == 0, "");
static const int q[3][2] = {[0 ... 1][0] = 1, 2, 3};
_Static_assert(q[0][0] == 1 && q[0][1] == 0 && q[1][0] == 1 && q[1][1] == 2, "");
_Static_assert(q[2][0] == 3 && q[2][1] == 0, "");
static const int q2[3][3] = {[0 ... 1][0 ... 1] = 1, 2, 3};
_Static_assert(q2[0][0] == 1 && q2[0][1] == 1 && q2[0][2] == 0, "");
_Static_assert(q2[1][0] == 1 && q2[1][1] == 1 && q2[1][2] == 2, "");
_Static_assert(q2[2][0] == 3 && q2[2][1] == 0, "");
static const struct T tt[3] = {[0 ... 1].s.a = 1, 2, 3, 4};
_Static_assert(tt[0].s.a == 1 && tt[0].s.b == 0 && tt[0].c == 0, "");
_Static_assert(tt[1].s.a == 1 && tt[1].s.b == 2 && tt[1].c == 3, "");
_Static_assert(tt[2].s.a == 4 && tt[2].s.b == 0, "");
static const struct T tu[3] = {[0 ... 1].s = {1}, 3, 4};
_Static_assert(tu[0].s.a == 1 && tu[0].c == 0 && tu[1].s.a == 1 && tu[1].c == 3, "");
_Static_assert(tu[2].s.a == 4 && tu[2].c == 0, "");
static const int n[2][2][2] = {[0 ... 1][0 ... 1][0] = 7, 8, 9};
_Static_assert(n[0][0][0] == 7 && n[0][0][1] == 0 && n[0][1][0] == 7 && n[0][1][1] == 0, "");
_Static_assert(n[1][0][0] == 7 && n[1][0][1] == 0 && n[1][1][0] == 7 && n[1][1][1] == 8, "");
static const union U uu[3] = {[0 ... 1].s.a = 1, 2, 3};
_Static_assert(uu[0].s.a == 1 && uu[0].s.b == 0 && uu[1].s.a == 1 && uu[1].s.b == 2, "");
_Static_assert(uu[2].i == 3, "");
static const int y[6] = {[0 ... 2] = 1, 2, [1] = 5};
_Static_assert(y[0] == 1 && y[1] == 5 && y[2] == 1 && y[3] == 2 && y[4] == 0, "");
static const int z[3][2] = {[0 ... 1] = {1, 2}, 3};
_Static_assert(z[0][0] == 1 && z[1][1] == 2 && z[2][0] == 3 && z[2][1] == 0, "");
static const struct S xr[4] = {[1 ... 2] = {1, 2}, [0 ... 1].b = 9};
_Static_assert(xr[0].b == 9 && xr[0].a == 0 && xr[1].a == 1 && xr[1].b == 9 && xr[2].a == 1 && xr[2].b == 2, "");
static const struct S xs[] = {[1 ... 2] = {1, 2}, [2 ... 3].a = 9, 7};
_Static_assert(sizeof(xs)/sizeof(xs[0]) == 4 && xs[2].a == 9 && xs[2].b == 2 && xs[3].a == 9 && xs[3].b == 7, "");
static const struct T tv[3] = {[0 ... 1].s = 1, 2, 3, 4};
_Static_assert(tv[0].s.a == 1 && tv[0].s.b == 0 && tv[0].c == 0, "");
_Static_assert(tv[1].s.a == 1 && tv[1].s.b == 2 && tv[1].c == 3, "");
_Static_assert(tv[2].s.a == 4 && tv[2].s.b == 0 && tv[2].c == 0, "");
static const int w[3][2] = {[0 ... 1] = 1, 2, 3};
_Static_assert(w[0][0] == 1 && w[0][1] == 0 && w[1][0] == 1 && w[1][1] == 2 && w[2][0] == 3, "");
// clang-format on

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:30:62: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:36:50: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:36:38: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:40:66: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:40:48: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:42:65: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:42:44: note: previous initialization is here
// CHECK-NEXT: {{^}}END{{$}}
