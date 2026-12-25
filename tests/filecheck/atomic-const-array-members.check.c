// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Assignments to atomic structures and unions with const-qualified members that are arrays, which Clang
// accepts (see diagnoseConstFields()), and to structures with const-qualified arrays of atomic elements.
// An array of structures with const-qualified members is not looked into, atomic or not.
// clang-format off
struct Array { int n; const int a[1]; }; struct Outer { int n; struct Array in; }; typedef const int CA[2];
struct I { const int x; }; struct Hidden { struct I a[1]; }; struct U { int a[1]; }; union Union { const char c[2][2]; int n; };
struct Records { const struct U m[1]; }; struct Typedef { CA a; };
struct AtomicConst { const _Atomic int a[2]; }; extern struct AtomicConst c1, c2; int c = sizeof(c1 = c2);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:101: error: cannot assign to variable 'c1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: data member 'a' declared const here{{$}}
struct AtomicHidden { _Atomic(struct I) a[2]; }; extern struct AtomicHidden h1, h2; int h = sizeof(h1 = h2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:99: warning: expression with side effects has no effect in an unevaluated context{{$}}
struct AtomicMember { _Atomic(struct Array) a; }; extern struct AtomicMember m1, m2; int m = sizeof(m1 = m2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:104: error: cannot assign to variable 'm1' with nested const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:33: note: nested data member 'a' declared const here{{$}}
extern _Atomic(struct Array) a1; extern struct Array a2; int a = sizeof(a1 = a2); int b = sizeof(a2 = a1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: error: cannot assign to variable 'a1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:33: note: data member 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:101: error: cannot assign to variable 'a2' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:33: note: data member 'a' declared const here{{$}}
extern _Atomic(struct Outer) *o1; extern struct Outer o2; int o = sizeof(*o1 = o2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: error: cannot assign to lvalue with nested const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:33: note: nested data member 'a' declared const here{{$}}
extern _Atomic(struct Records) r1; extern struct Records r2; int r = sizeof(r1 = r2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: error: cannot assign to variable 'r1' with const-qualified data member 'm'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:33: note: data member 'm' declared const here{{$}}
extern _Atomic(struct Typedef) t1; extern struct Typedef t2; int t = sizeof(t1 = t2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: error: cannot assign to variable 't1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:62: note: data member 'a' declared const here{{$}}
extern _Atomic(union Union) u1; extern union Union u2; int u = sizeof(u1 = u2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: error: cannot assign to variable 'u1' with const-qualified data member 'c'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:111: note: data member 'c' declared const here{{$}}
extern _Atomic(struct Hidden) d1; extern struct Hidden d2; int d = sizeof(d1 = d2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: END
