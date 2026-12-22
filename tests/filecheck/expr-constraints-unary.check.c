// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// Unary `&` and `*`, member access and subscripts: their constraints (a bit-field, an rvalue, a
// `register` object or a part of one reached through `.` and the subscripts of an array, not
// through `->` or a pointer, a non-pointer, a non-record, an unknown member, an incomplete
// type) and the types and value categories of their results (shown by redeclaring typedefs of
// them); `void` through a pointer (a subscript of `void *` is a value, but its address may be
// taken, as in Clang), and which of them may be assigned to.
// clang-format off
struct B { int bf : 3; int m; } b; int i; int a[3]; struct B g(void); int *p; void *v;
const void *cv; struct I *ip; double d; int (*pa)[3]; void f(void); const int ci;
struct S { int a; int bar; struct { int x; }; } s, *ps; union U { int x; } u;
struct C { int m[2]; } cs;
int u1 = sizeof(&b.bf);
int u2 = sizeof(&1);
int u3 = sizeof(&(i + 1));
int u4 = sizeof(&g().m);
int u5 = sizeof(&(int)i);
int u6 = sizeof(&p++);
int u7 = sizeof(&(i ? i : i));
int u8 = sizeof(&g());
int u9 = sizeof(&(i, i));
void h(register int r, int (*q)[sizeof(&r)]);
struct R { int m; int a[3]; struct B t; struct B *p; int *q; struct B ta[2]; };
void h1(register struct R r, int (*q)[sizeof(&r.m)], int (*q2)[sizeof(&r.a[1])]);
void h2(register struct R r, int (*q)[sizeof(&r.t.m)], int (*q2)[sizeof(&(r).m)]);
void h3(register struct R r, int (*q)[sizeof(&r.a)], int (*q2)[sizeof(&1[r.a])]);
void h4(register struct R r, int (*q)[sizeof(&(__extension__ r).m)]);
void h5(register struct R r, int (*q)[sizeof(&r.ta[1].m)], int (*q2)[sizeof(&((r.a))[1])]);
void h6(register struct R r, int (*q)[sizeof(&r.p->m)], int (*q2)[sizeof(&r.q[1])]);
void h7(register struct R r, int (*q)[sizeof(&*r.a)], int (*q2)[sizeof(&r.ta->m)]);
void h8(register int ra[3], int (*q)[sizeof(&ra[1])], register struct R *rp,
        int (*q2)[sizeof(&rp->m)]);
int k1 = sizeof(*v);
int k2 = sizeof(*i);
int k3 = sizeof(*ip);
int k4 = sizeof(*d);
int k5 = sizeof(*0);
int k6 = sizeof(v[0]);
int k7 = sizeof(&v[0]);
int k8 = sizeof(&*v);
int k9 = sizeof(*cv);
int k10 = sizeof(v[0] = 1);
int k11 = sizeof(*v = 1);
int k12 = sizeof(cv[0] = 1);
typedef __typeof__(&a) T1; typedef struct Z T1;
typedef __typeof__(*pa) T2; typedef struct Z T2;
typedef __typeof__(*f) T3; typedef struct Z T3;
typedef __typeof__(**f) T4; typedef struct Z T4;
typedef __typeof__(&*v) T5; typedef struct Z T5;
typedef __typeof__(&ci) T6; typedef struct Z T6;
typedef __typeof__(&cs.m) T7; typedef struct Z T7;
typedef __typeof__(*"ab") T8; typedef struct Z T8;
typedef __typeof__(&v[1]) T9; typedef struct Z T9;
int m1 = sizeof(s.b);
int m2 = sizeof(ps.a);
int m3 = sizeof(s->a);
int m4 = sizeof(i.a);
int m5 = sizeof(i->a);
int m6 = sizeof(ip->a);
int m7 = sizeof(p->a);
int m8 = sizeof(u.y);
int m9 = sizeof((*ps).a.b);
int s1 = sizeof(i[1]);
int s2 = sizeof(a[p]);
int s3 = sizeof(a[1.0]);
int s4 = sizeof(s[0]);
int s5 = sizeof(f[0]);
int s6 = sizeof(ip[0]);
int s7 = sizeof(1["abc"]);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:14:17: error: address of bit-field requested
// CHECK-NEXT: {{.*}}.c:15:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:18:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:19:17: error: cannot take the address of an rvalue of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:17: error: cannot take the address of an rvalue of type 'struct B'
// CHECK-NEXT: {{.*}}.c:22:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:23:40: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:73: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:28:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:77: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:35:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:36:16: error: invalid application of 'sizeof' to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:37:17: error: indirection requires pointer operand ('double' invalid)
// CHECK-NEXT: {{.*}}.c:38:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:43:23: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:44:21: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:45:24: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:46:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:46:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (*pa)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:47:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (*f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:48:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (**f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:50:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&ci)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:51:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&cs.m)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:52:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"ab")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:53:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&v[1])' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:54:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:19: error: no member named 'b' in 'struct S'
// CHECK-NEXT: {{.*}}.c:56:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?
// CHECK-NEXT: {{.*}}.c:57:18: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?
// CHECK-NEXT: {{.*}}.c:58:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:59:20: error: member reference type 'int' is not a pointer
// CHECK-NEXT: {{.*}}.c:60:19: error: incomplete definition of type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:61:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:62:19: error: no member named 'y' in 'union U'
// CHECK-NEXT: {{.*}}.c:63:24: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:64:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:65:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:66:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:67:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:68:17: error: subscript of pointer to function type 'void (void)'
// CHECK-NEXT: {{.*}}.c:69:19: error: subscript of pointer to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:14:17: error: address of bit-field requested
// CHECK-NEXT: {{.*}}.c:15:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:18:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:19:17: error: cannot take the address of an rvalue of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:17: error: cannot take the address of an rvalue of type 'struct B'
// CHECK-NEXT: {{.*}}.c:22:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:23:40: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:73: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:28:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:77: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:34:16: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:35:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:36:16: error: invalid application of 'sizeof' to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:37:17: error: indirection requires pointer operand ('double' invalid)
// CHECK-NEXT: {{.*}}.c:38:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:39:18: warning: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:16: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:40:19: warning: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:17: warning: ISO C forbids taking the address of an expression of type 'void'
// CHECK-NEXT: {{.*}}.c:42:16: warning: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:43:19: warning: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:23: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:44:21: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:45:20: warning: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:45:24: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:46:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:46:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (*pa)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:47:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (*f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:48:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (**f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:50:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&ci)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:51:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&cs.m)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:52:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"ab")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:53:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:22: warning: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:54:20: warning: ISO C forbids taking the address of an expression of type 'void'
// CHECK-NEXT: {{.*}}.c:54:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&v[1])' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:54:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:19: error: no member named 'b' in 'struct S'
// CHECK-NEXT: {{.*}}.c:56:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?
// CHECK-NEXT: {{.*}}.c:57:18: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?
// CHECK-NEXT: {{.*}}.c:58:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:59:20: error: member reference type 'int' is not a pointer
// CHECK-NEXT: {{.*}}.c:60:19: error: incomplete definition of type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:61:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:62:19: error: no member named 'y' in 'union U'
// CHECK-NEXT: {{.*}}.c:63:24: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:64:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:65:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:66:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:67:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:68:17: error: subscript of pointer to function type 'void (void)'
// CHECK-NEXT: {{.*}}.c:69:19: error: subscript of pointer to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:14:17: error: address of bit-field requested
// CHECK-NEXT: {{.*}}.c:15:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:18:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:19:17: error: cannot take the address of an rvalue of type 'int *'
// CHECK-NEXT: {{.*}}.c:20:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:17: error: cannot take the address of an rvalue of type 'struct B'
// CHECK-NEXT: {{.*}}.c:22:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:23:40: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:25:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:26:73: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:27:71: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:28:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:46: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:29:77: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:34:16: error: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:35:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:36:16: error: invalid application of 'sizeof' to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:37:17: error: indirection requires pointer operand ('double' invalid)
// CHECK-NEXT: {{.*}}.c:38:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:39:18: error: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:16: error: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:40:19: error: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:17: error: ISO C forbids taking the address of an expression of type 'void'
// CHECK-NEXT: {{.*}}.c:42:16: error: invalid application of 'sizeof' to a void type
// CHECK-NEXT: {{.*}}.c:43:19: error: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:23: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:44:21: error: incomplete type 'void' is not assignable
// CHECK-NEXT: {{.*}}.c:45:20: error: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:45:24: error: read-only variable is not assignable
// CHECK-NEXT: {{.*}}.c:46:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (&a)' (aka 'int (*)[3]'))
// CHECK-NEXT: {{.*}}.c:46:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (*pa)' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:47:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:45: error: typedef redefinition with different types ('struct Z' vs 'typeof (*f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:48:24: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (**f)' (aka 'void (void)'))
// CHECK-NEXT: {{.*}}.c:49:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&*v)' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:50:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:51:46: error: typedef redefinition with different types ('struct Z' vs 'typeof (&ci)' (aka 'const int *'))
// CHECK-NEXT: {{.*}}.c:51:25: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&cs.m)' (aka 'int (*)[2]'))
// CHECK-NEXT: {{.*}}.c:52:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"ab")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:53:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:22: error: subscript of a pointer to void is a GNU extension
// CHECK-NEXT: {{.*}}.c:54:20: error: ISO C forbids taking the address of an expression of type 'void'
// CHECK-NEXT: {{.*}}.c:54:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (&v[1])' (aka 'void *'))
// CHECK-NEXT: {{.*}}.c:54:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:19: error: no member named 'b' in 'struct S'
// CHECK-NEXT: {{.*}}.c:56:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?
// CHECK-NEXT: {{.*}}.c:57:18: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?
// CHECK-NEXT: {{.*}}.c:58:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:59:20: error: member reference type 'int' is not a pointer
// CHECK-NEXT: {{.*}}.c:60:19: error: incomplete definition of type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:61:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:62:19: error: no member named 'y' in 'union U'
// CHECK-NEXT: {{.*}}.c:63:24: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:64:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:65:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:66:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:67:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:68:17: error: subscript of pointer to function type 'void (void)'
// CHECK-NEXT: {{.*}}.c:69:19: error: subscript of pointer to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:11:24: note: forward declaration of 'struct I'
// CHECK-NEXT: {{^}}END{{$}}
