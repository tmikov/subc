// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1; } | %filecheck %s

// A read through a hole of an initializer goes on along the rest of its path in the zeroed
// object: each union there has its first member active (an unnamed bit-field skipped), and a
// read of another member is Clang's note, as for an explicitly initialized union. Holes of
// structures, of arrays and of unions, nested unions; the note at the read.
// clang-format off
union U { int a; int b; };
union V { struct { int p, q; } s; union U u; int z; };
union B { int : 3; int a; int b; };
union A { struct { int p; }; int q; };
const struct S { int x; union U u; union B bu; union A au; } s = {0};
_Static_assert(s.u.b == 0, "1");
_Static_assert(s.u.a == 0, "2");
const struct S s2 = {0, {.b = 1}};
_Static_assert(s2.u.b == 1, "3");
_Static_assert(s2.u.a == 0, "4");
const struct T { int k; union V v; } t = {1};
_Static_assert(t.v.u.a == 0, "5");
_Static_assert(t.v.s.q == 0, "6");
_Static_assert(t.v.z == 0, "7");
const union V v1 = {.u = {.b = 2}};
_Static_assert(v1.u.a == 0, "8");
_Static_assert(v1.u.b == 2, "9");
const struct S arr[4] = {[0].x = 1};
_Static_assert(arr[2].u.b == 0, "10");
_Static_assert(arr[2].u.a == 0, "11");
const union U ua[3] = {[2] = {.b = 1}};
_Static_assert(ua[1].b == 0, "12");
_Static_assert(ua[1].a == 0, "13");
const struct W { union V v[2]; } w = {0};
_Static_assert(w.v[1].u.b == 0, "14");
_Static_assert(w.v[1].s.p == 0, "15");
const union X { union U u; int c; } x = {};
_Static_assert(x.u.b == 0, "16");
_Static_assert(s.bu.a == 0, "17");
_Static_assert(s.bu.b == 0, "18");
_Static_assert(s.au.p == 0, "19");
const struct S sa[2][3] = {{{1}}};
_Static_assert(sa[1][2].u.b == 0, "20");
_Static_assert((&s.u)->b == 0, "21");
enum { E1 = s.u.b };
int sz = sizeof(char[s.u.b + 1]);

// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:13:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:13:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:17:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:17:16: note: read of member 'a' of union with active member 'b' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:19:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:19:16: note: read of member 'u' of union with active member 's' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:21:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:21:16: note: read of member 'z' of union with active member 's' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:23:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:23:16: note: read of member 'a' of union with active member 'b' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:26:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:26:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:29:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:29:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:32:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:32:16: note: read of member 'u' of union with active member 's' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:35:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:35:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:37:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:37:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:40:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:40:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:41:16: error: static assertion expression is not an integral constant expression
// CHECK: {{.*}}.c:41:16: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:42:13: error: expression is not an integer constant expression
// CHECK: {{.*}}.c:42:13: note: read of member 'b' of union with active member 'a' is not allowed in a constant expression
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
// CHECK: {{.*}}.c:43:10: error: initializer element is not a compile-time constant
// CHECK-NOT: :{{[0-9]+}}:{{[0-9]+}}: {{error|note}}
