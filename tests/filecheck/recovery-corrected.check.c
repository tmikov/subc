// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// After the wrong one of `.` and `->`, the access is made with the other, and the expression is
// checked with what it gives. The diagnostics are Clang 18's.

struct T { int x; };
struct S {
  int a;
  int arr[2];
  int bits : 3;
  const int k;
  struct T t;
  struct S *next;
  struct {
    int anon;
    union { int in; double real; };
  };
  int long_name;
} s, *ps, **pps, as[2], *aps[2];
union U { int a; double d; } u, *pu;
const struct S cs, *pcs;
volatile struct S *const vps;
_Atomic(struct S) ats, *pats;
struct S *_Atomic atp;
struct Inc *pi;
extern struct Inc inc;
int i, *p, f1(int);
struct S fs(void), fs1(int), hs(), *fps(void), *gs(), (*pf)(void), *(*pfp)(void);
struct Inc fi(void);
void fv(void);
int fn(void);

// A member of the value of `s`, or of what `ps` points to.
int a1 = s->a;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int a2 = ps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int a3[s->a];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: variable length array declaration not allowed at file scope{{$}}
int a4 = sizeof(ps.a) * "a";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: invalid operands to binary expression ('unsigned long' and 'char[2]'){{$}}
int a5 = s->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a6 = (ps.a) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a7 = u->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'union U' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int a8 = pu.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'union U *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
double a9 = pu.d + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference type 'union U *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: invalid operands to binary expression ('double' and 'struct S'){{$}}
int *b1 = &s->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: cannot take the address of an rvalue of type 'int'{{$}}
int *b2 = &ps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int *b3 = s->arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int *b4 = ps.arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int b5 = s->a = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expression is not assignable{{$}}
int b6 = ps.a = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: initializer element is not a compile-time constant{{$}}
int b7 = s->a++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: expression is not assignable{{$}}
int b8 = --ps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: initializer element is not a compile-time constant{{$}}
int b9 = ps.k = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: cannot assign to non-static data member 'k' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:13: note: non-static data member 'k' declared const here{{$}}
int c1 = sizeof(s->bits);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int c2 = sizeof(ps.bits);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: invalid application of 'sizeof' to bit-field{{$}}
int *c3 = &ps.bits;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: address of bit-field requested{{$}}
int c4 = cs->a = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expression is not assignable{{$}}
int c5 = pcs.a = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'const struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: cannot assign to variable 'pcs' with const-qualified type 'const struct S *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:21: note: variable 'pcs' declared const here{{$}}
int *c6 = &pcs.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference type 'const struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: initializing 'int *' with an expression of type 'const int *' discards qualifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int *c7 = &vps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference type 'volatile struct S *const' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: initializing 'int *' with an expression of type 'volatile int *' discards qualifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: error: initializer element is not a compile-time constant{{$}}
int d1 = s->anon + s->in;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: initializer element is not a compile-time constant{{$}}
double d2 = ps.real + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: invalid operands to binary expression ('double' and 'struct S'){{$}}
int d3 = s->t->x;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: member reference type 'struct T' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: error: initializer element is not a compile-time constant{{$}}
int d4 = ps.t->x;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: member reference type 'struct T' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: error: initializer element is not a compile-time constant{{$}}
int d5 = ps.next.next.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: initializer element is not a compile-time constant{{$}}
int d6 = as->a + as[1]->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: initializer element is not a compile-time constant{{$}}
int d7 = aps[1].a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int d8 = as.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference base type 'struct S[2]' is not a structure or union{{$}}
int d9 = aps->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'struct S *' is not a structure or union{{$}}
int e1 = pps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'struct S **' is not a structure or union{{$}}
int e2 = pps->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'struct S *' is not a structure or union{{$}}
int e3 = (*pps).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int e4 = ats->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: initializer element is not a compile-time constant{{$}}
int e5 = pats.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: member reference base type '_Atomic(struct S) *' is not a structure or union{{$}}
int e6 = atp.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: error: initializer element is not a compile-time constant{{$}}
int e7 = i->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'int' is not a pointer{{$}}
int e8 = p->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference base type 'int' is not a structure or union{{$}}
int e9 = p.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference base type 'int *' is not a structure or union{{$}}

// No such member, a member meant, an incomplete type.
int g1 = s->nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'nope' in 'struct S'{{$}}
int g2 = ps.nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'nope' in 'struct S'{{$}}
int g3 = ps.nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'nope' in 'struct S'{{$}}
int g4 = ps.long_nam;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'long_nam' in 'struct S'; did you mean 'long_name'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-160]]:7: note: 'long_name' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: error: initializer element is not a compile-time constant{{$}}
int g5 = s->long_nam;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'long_nam' in 'struct S'; did you mean 'long_name'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-165]]:7: note: 'long_name' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: error: initializer element is not a compile-time constant{{$}}
int g6 = pi.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct Inc *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: incomplete definition of type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-163]]:8: note: forward declaration of 'struct Inc'{{$}}
int g7 = inc->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference type 'struct Inc' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: incomplete definition of type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-167]]:8: note: forward declaration of 'struct Inc'{{$}}

// An operand with an error of its own.
int h1 = (1 = 2)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
int h2 = (s = (1 = 2))->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int h3 = (ps = (1 = 2)).a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}

// The value of a constant.
struct T k1 = (struct S){.t = {1}}->t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int k2 = (struct S){1}->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int k3 = (struct S){1, {2, 3}}->arr[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int *k4 = (struct S){1, {2, 3}}->arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}
int k5 = (struct S){1, {2, i}}->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: initializer element is not a compile-time constant{{$}}
int k6 = (volatile struct S){1}->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: initializer element is not a compile-time constant{{$}}
_Static_assert((struct S){.t = {4}}->t.x == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
_Static_assert((struct S){.t = {4}}->t.x == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion failed due to requirement '(struct S){.t = {4}}.t.x == 5': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: note: expression evaluates to '4 == 5'{{$}}
enum { k7 = (struct S){1, {2, 3}}->arr[1] };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
int k8[k7 == 3 ? 1 : -1];
struct T k0 = s->t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: initializer element is not a compile-time constant{{$}}
struct T j1 = cs->t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: initializer element is not a compile-time constant{{$}}
const struct T k9 = (struct S){.t = {4}}->t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
_Static_assert(k9.x == 4, "");
_Static_assert(k9.x == 5, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement 'k9.x == 5': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: expression evaluates to '4 == 5'{{$}}
_Static_assert((volatile struct S){1}->a, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// One that cannot be read is reported at the member's name.
struct V {
  volatile int a;
  union W { int i; float f; } u;
};
const struct V cv = {1, {2}};
const union W cu = {2};
int kv = cv->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: initializer element is not a compile-time constant{{$}}
int ku = cu->f;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'union W' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: initializer element is not a compile-time constant{{$}}
_Static_assert(cv->a == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(cu->i == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: member reference type 'union W' is not a pointer; did you mean to use '.'?{{$}}
_Static_assert(cu->f == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: member reference type 'union W' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
_Static_assert(cv->u.f == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: member reference type 'struct V' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}
_Static_assert((1 + cu->f) == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: member reference type 'union W' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: read of member 'f' of union with active member 'i' is not allowed in a constant expression{{$}}

// The operand of a cast is reported at the member's name.
int l1 = (int)s->t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: operand of type 'struct T' where arithmetic or pointer type is required{{$}}
int l2 = (int)ps.t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: operand of type 'struct T' where arithmetic or pointer type is required{{$}}
int l3 = (int)fs().t;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: operand of type 'struct T' where arithmetic or pointer type is required{{$}}

// A function meant to be called.
int m1 = fs.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int m2 = fps->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: initializer element is not a compile-time constant{{$}}
int m3 = fps.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'struct S *(void)' is not a structure or union{{$}}
int m4 = fs->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference base type 'struct S (void)' is not a structure or union{{$}}
int m5 = fs1.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'struct S (int)' is not a structure or union{{$}}
int m6 = pf.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int m7 = (*pf).a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int m8 = pfp->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: initializer element is not a compile-time constant{{$}}
int m9 = (&fs).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: initializer element is not a compile-time constant{{$}}
int n1 = hs.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int n2 = (gs)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: initializer element is not a compile-time constant{{$}}
int n3 = (*gs)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference base type 'struct S *()' is not a structure or union{{$}}
int n4 = fs.nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: no member named 'nope' in 'struct S'{{$}}
int n5 = fi.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: error: calling 'fi' with incomplete return type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-294]]:12: note: 'fi' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-299]]:8: note: forward declaration of 'struct Inc'{{$}}
int n6 = fv.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference base type 'void (void)' is not a structure or union{{$}}
int n7 = fn.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference base type 'int (void)' is not a structure or union{{$}}
int *n8 = &fs.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: cannot take the address of an rvalue of type 'int'{{$}}
int *n9 = &fps->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: base of member reference is a function; perhaps you meant to call it with no arguments?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: initializer element is not a compile-time constant{{$}}

// An expression without its `)` is the one inside, for the place of what is said of it.
int o1[(-1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: error: 'o1' declared as an array with a negative size{{$}}
int o2 = (&s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'struct S *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: error: initializer element is not a compile-time constant{{$}}
_Static_assert((i, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ','{{$}}
int o3 = ((((s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:12: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:11: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:5: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
