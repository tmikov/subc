// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// How the type of a structure, union or enumeration without a tag is written: as the program has
// it, `struct (unnamed struct at ...)`; for a member that is not found and after "aka", `struct
// (unnamed at ...)`, or the typedef name that names it.
// clang-format off
struct { int a; } s; union { int a; } u; const struct { int a; } *p; enum { A = -1 } e;
int m1 = sizeof(s.b), m2 = sizeof(u.b), m3 = sizeof(p->b);
int v1 = s; int v2 = u; int v3 = p; void *v4 = e;
__typeof__(s) t1; int v5 = t1; __typeof__(&s) t2; int v6 = t2; __typeof__(struct { int a; }) t3; int v7 = t3;
typedef struct { int a; } T, T2, *TP; T t; T2 y2; const T ct; TP tp;
int n1 = sizeof(t.b), n2 = sizeof(y2.b), n3 = sizeof(ct.b), n4 = sizeof(tp->b);
int w1 = t; int w2 = y2; int w3 = ct; int w4 = tp;
// Not named by its typedef: a qualified one, and an invalid one.
typedef const struct { int a; } Q; Q q; int w5 = q; int n5 = sizeof(q.b);
typedef struct { int a; int a; } I; I in; int w6 = in; int n6 = sizeof(in.b); I *ip; int w7 = ip;
typedef I I2; I2 in2; int w8 = in2;
int n7 = __builtin_offsetof(T, b); int n8 = __builtin_offsetof(Q, b);
struct { int abcd; } l; int l1 = sizeof(l.abce);
// CHECK: {{^}}{{.*}}:[[@LINE-12]]:19: error: no member named 'b' in 'struct (unnamed at {{.*}}:7:1)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:37: error: no member named 'b' in 'union (unnamed at {{.*}}:7:22)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:56: error: no member named 'b' in 'struct (unnamed at {{.*}}:7:48)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:5: error: initializing 'int' with an expression of incompatible type 'struct (unnamed struct at {{.*}}:7:1)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:17: error: initializing 'int' with an expression of incompatible type 'union (unnamed union at {{.*}}:7:22)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:29: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'const struct (unnamed struct at {{.*}}:7:48) *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:34: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:43: error: incompatible integer to pointer conversion initializing 'void *' with an expression of type 'enum (unnamed enum at {{.*}}:7:70)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:48: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:23: error: initializing 'int' with an expression of incompatible type 'typeof (s)' (aka 'struct (unnamed at {{.*}}:7:1)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:55: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'typeof (&s)' (aka 'struct (unnamed at {{.*}}:7:1) *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:60: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:102: error: initializing 'int' with an expression of incompatible type 'typeof(struct (unnamed struct at {{.*}}:10:75))' (aka 'struct (unnamed at {{.*}}:10:75)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:19: error: no member named 'b' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:38: error: no member named 'b' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:57: error: no member named 'b' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:77: error: no member named 'b' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-24]]:5: error: initializing 'int' with an expression of incompatible type 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:17: error: initializing 'int' with an expression of incompatible type 'T2' (aka 'T'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:30: error: initializing 'int' with an expression of incompatible type 'const T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:43: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'TP' (aka 'T *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:48: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:45: error: initializing 'int' with an expression of incompatible type 'Q' (aka 'const struct (unnamed at {{.*}}:15:15)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:71: error: no member named 'b' in 'struct (unnamed at {{.*}}:15:15)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:29: error: duplicate member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:22: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:47: error: initializing 'int' with an expression of incompatible type 'I' (aka 'struct (unnamed at {{.*}}:16:9)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:75: error: no member named 'b' in 'struct (unnamed at {{.*}}:16:9)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:90: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'I *' (aka 'struct (unnamed at {{.*}}:16:9) *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:95: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:27: error: initializing 'int' with an expression of incompatible type 'I2' (aka 'struct (unnamed at {{.*}}:16:9)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:10: error: no member named 'b' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:45: error: no member named 'b' in 'struct (unnamed at {{.*}}:15:15)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:43: error: no member named 'abce' in 'struct (unnamed at {{.*}}:19:1)'; did you mean 'abcd'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:14: note: 'abcd' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
