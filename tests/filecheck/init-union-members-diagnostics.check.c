// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// The diagnostics of a union whose items initialize one member, then another: Clang's, although
// the values are not Clang's where an expression initialized the union before (see
// init-union-members.check.c): it goes on being overridden "partially" when nothing of it is left,
// its side effects and its not being a constant are reported, an overflow in it is not, and the
// object is not one a constant expression reads.
// clang-format off
struct T { char a, b, c; };
union U { struct T s; int i; char z; short h[2]; };
struct O { char x; union U u; };
union V { int i; float f; };
union U f(void);
int g;

// The member changes and changes back, in an update and in a list.
const union U a1[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0].s.c = 7, [0].s.c = 5};
const struct O a2[1] = {[0] = (struct O){9, {{1, 2, 3}}}, [0].u.i = 4, [0].u.s.a = 7, [0] = {}};
const union U a3[1] = {[0] = {{1, 2, 3}}, [0].i = 4, [0].s.c = 7};
const union U a4[2] = {[0 ... 1] = (union U){{1, 2, 3}}, [0 ... 1].i = 4, [0 ... 1].z = 5};
// What replaces the union, the note at the expression.
const union U b1[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0] = (union U){{5}}};
const union U b2[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0] = {{5}}};
const union U b3[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0] = 5};
// Its side effects, an overflow, an expression that is not a constant.
int c1 = sizeof((union U[1]){[0] = f(), [0].s.a = 1, [0].i = 2, [0] = {{3}}});
const union U c2[1] = {[0] = (union U){.i = 0x7fffffff + 1}, [0].z = 4};
union U c3[1] = {[0] = f(), [0].s.a = 1, [0].i = 2};
struct P { int a, b; } c4[1] = {[0] = (struct P){0x7fffffff + 1}, [0].b = 4};
// The braces of the union elided, over a member that is a scalar, a list or an expression.
const union U d1[1] = {[0].i = 4, [0] = 5, [0].i = 6};
const union U d2[1] = {[0].h = {4, 5}, [0] = 6, [0].h[1] = 7};
const union V d3[1] = {[0].f = 1, [0] = 2};
const struct { union V v; int n; } d4[1] = {[0].v.f = 1, [0] = 2, 3};
const struct { union { struct T t; int i; struct T s; } u; } d5[1] = {
    [0].u.s = (struct T){1, 2}, [0].u = 3};
// Reads of the members, of one that is zero again, and of another member than the last.
_Static_assert(a3[0].s.a == 0 && a3[0].s.b == 0 && a3[0].s.c == 7, "");
_Static_assert(d1[0].i == 6 && d2[0].h[0] == 0 && d2[0].h[1] == 7, "");
_Static_assert(d3[0].i == 2 && d4[0].v.i == 2 && d4[0].n == 3, "");
_Static_assert(d5[0].u.t.a == 3 && d5[0].u.t.b == 0, "");
_Static_assert(a3[0].i == 4, "");
_Static_assert(d3[0].f == 1, "");
// Not of an object whose union an expression initialized, as in Clang.
_Static_assert(a1[0].s.c == 5, "");
_Static_assert(((const union U[1]){[0] = (union U){.i = 1}, [0].s.a = 7})[0].s.a == 7, "");
_Static_assert(((struct O){.u = (union U){.i = 1}, .u.s.a = 7}).u.s.a == 7, "");

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:17:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:17:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:17:66: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:17:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:17:66: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:17:60: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:17:79: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:17:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:17:86: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:17:73: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:18:62: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:18:31: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:18:75: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:18:31: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:18:77: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:18:69: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:18:93: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:18:31: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:19:46: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:19:31: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:19:57: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:19:51: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:67: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:67: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:84: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:84: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:72: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:84: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:20:84: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:20:72: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:22:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:22:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:22:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:22:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:23:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:23:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:23:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:23:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:24:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:24:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:24:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:24:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:26:44: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:26:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:26:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:26:36: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:26:57: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:26:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:26:71: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:26:36: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{.*}}.c:27:65: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:27:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:28:32: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:28:24: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:28:45: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:28:24: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:28:45: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:28:34: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:28:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{.*}}.c:29:70: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:29:39: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:31:41: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:31:32: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:31:47: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:31:41: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:32:46: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:32:33: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:32:52: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:32:32: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:33:41: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:33:32: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:34:64: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:34:55: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:36:41: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:36:15: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:42:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:42:16: note: read of member 'i' of union with active member 's' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:43:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:43:16: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:45:16: note: initializer of 'a1' is not a constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:17:15: note: declared here{{$}}
// CHECK-NEXT: {{.*}}.c:46:64: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:46:42: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:46:42: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{.*}}.c:47:54: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{.*}}.c:47:33: note: previous initialization is here{{$}}
// CHECK-NEXT: {{.*}}.c:47:33: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
