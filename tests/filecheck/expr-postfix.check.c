// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// The postfix operators and `&`, `*`: subscripts in both orders and their errors, calls of
// what is not a function, member access and its errors (an unknown member, `.` on a pointer,
// `->` on a structure, on what is not a structure or union, an incomplete structure), `&` of a
// bit-field, of an rvalue, of a `register` parameter in a prototype, `*` of what is not a
// pointer.
// clang-format off
struct B { int bf : 3; int m; } b; int i; int a[3]; struct B g(void); int *p;
int u1 = sizeof(&b.bf);
int u2 = sizeof(&1);
int u3 = sizeof(&(i + 1));
int u4 = sizeof(&g().m);
int u5 = sizeof(&(int)i);
int u6 = sizeof(&p++);
int u7 = sizeof(&(i ? i : i));
int u8 = sizeof(&g());
int u9 = sizeof(&"abc");
int u10 = sizeof(&(i, i));
int u11 = sizeof(&a);
void h(register int r, int (*q)[sizeof(&r)]);
void *v; struct I *ip; struct S2 { int m; } s; double d; const void *cv;
int k1 = sizeof(*v);
int k2 = sizeof(*i);
int k3 = sizeof(*ip);
int k4 = sizeof(*s);
int k5 = sizeof(*d);
int k6 = sizeof(&*v);
int k7 = sizeof(*cv);
int k8 = sizeof(*0);
struct S { int a; int bar; } st, *ps; union U { int x; } u;
int m1 = sizeof(st.b);
int m3 = sizeof(ps.a);
int m4 = sizeof(st->a);
int m5 = sizeof(i.a);
int m6 = sizeof(i->a);
int m7 = sizeof(ip->a);
int m8 = sizeof(p->a);
int m9 = sizeof(u.y);
int m11 = sizeof((*ps).a.b);
int m12 = sizeof(ps->);
int a4[4]; void (*fp)(void); char c;
typedef __typeof__(a4[1]) T1; typedef struct Z T1;
typedef __typeof__(1[a4]) T2; typedef struct Z T2;
typedef __typeof__(p[i]) T3; typedef struct Z T3;
int s1 = sizeof(i[1]);
int s2 = sizeof(a4[p]);
int s3 = sizeof(a4[1.0]);
int s4 = sizeof(p[p]);
int s5 = sizeof(s[0]);
int s7 = sizeof(fp[0]);
int s8 = sizeof(ip[0]);
int s9 = sizeof(a4[c]);
int s10 = sizeof(d[a4]);
int s11 = sizeof(a4[s]);
int s12 = sizeof("abc"[1]);
int s13 = sizeof(1["abc"]);
int s14 = sizeof(a4[1);
int c8 = sizeof(i());
int c9 = sizeof(p(1));
int c10 = sizeof(fp(1,));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:17: error: address of bit-field requested
// CHECK-NEXT: {{.*}}.c:11:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:12:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:13:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:14:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:15:17: error: cannot take the address of an rvalue of type 'int *'
// CHECK-NEXT: {{.*}}.c:16:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot take the address of an rvalue of type 'struct B'
// CHECK-NEXT: {{.*}}.c:19:18: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:40: error: address of register variable requested
// CHECK-NEXT: {{.*}}.c:24:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:25:16: error: invalid application of 'sizeof' to an incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:22:17: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:26:17: error: indirection requires pointer operand ('struct S2' invalid)
// CHECK-NEXT: {{.*}}.c:27:17: error: indirection requires pointer operand ('double' invalid)
// CHECK-NEXT: {{.*}}.c:30:17: error: indirection requires pointer operand ('int' invalid)
// CHECK-NEXT: {{.*}}.c:32:20: error: no member named 'b' in 'struct S'
// CHECK-NEXT: {{.*}}.c:33:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?
// CHECK-NEXT: {{.*}}.c:34:19: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?
// CHECK-NEXT: {{.*}}.c:35:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:36:20: error: member reference type 'int' is not a pointer
// CHECK-NEXT: {{.*}}.c:37:19: error: incomplete definition of type 'struct I'
// CHECK-NEXT: {{.*}}.c:22:17: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:38:18: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:39:19: error: no member named 'y' in 'union U'
// CHECK-NEXT: {{.*}}.c:40:25: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:41:22: error: expected identifier
// CHECK-NEXT: {{.*}}.c:43:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (a4[1])' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:43:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (1[a4])' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:44:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (p[i])' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:45:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:46:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:47:19: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:48:19: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:49:18: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:50:18: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:51:17: error: subscript of pointer to function type 'void (void)'
// CHECK-NEXT: {{.*}}.c:52:19: error: subscript of pointer to incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:22:17: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:54:19: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:55:20: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:58:22: error: expected ']'
// CHECK-NEXT: {{.*}}.c:58:20: note: to match this '['
// CHECK-NEXT: {{.*}}.c:59:18: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:60:18: error: called object type 'int *' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:61:23: error: expected expression
// CHECK-NEXT: {{^}}END{{$}}
