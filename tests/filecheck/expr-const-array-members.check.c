// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Assignments to structures and unions with const-qualified members that are arrays: the qualifiers
// are those of the elements. An array of structures with const-qualified members is not looked into, as
// in Clang; GCC refuses the assignment.
// clang-format off
struct Array { int n; const int a[1]; }; extern struct Array a1, a2, *pa, aa[2];
int array1 = sizeof(a1 = a2);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'a1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: note: data member 'a' declared const here{{$}}
int array2 = sizeof(*pa = a2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot assign to lvalue with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:33: note: data member 'a' declared const here{{$}}
int array3 = sizeof(aa[1] = a2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: cannot assign to lvalue with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:33: note: data member 'a' declared const here{{$}}
int array4 = sizeof((a1) = a2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot assign to lvalue with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:33: note: data member 'a' declared const here{{$}}
int array5 = sizeof(a1 = (struct Array){1, {2}});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'a1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:33: note: data member 'a' declared const here{{$}}
struct Matrix { const int a[2][3]; volatile int b[2]; const volatile char c[1]; }; extern struct Matrix m1, m2;
int matrix = sizeof(m1 = m2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'm1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: note: data member 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: note: data member 'c' declared const here{{$}}
struct U { int a[1]; }; struct Records { const struct U m[1]; }; extern struct Records r1, r2;
int records = sizeof(r1 = r2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot assign to variable 'r1' with const-qualified data member 'm'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: note: data member 'm' declared const here{{$}}
typedef const int CA[2]; struct TypedefConst { CA a; }; extern struct TypedefConst t1, t2;
int typedef1 = sizeof(t1 = t2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot assign to variable 't1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: note: data member 'a' declared const here{{$}}
typedef int A[2]; struct ConstTypedef { const A a; const A b[2]; }; extern struct ConstTypedef t3, t4;
int typedef2 = sizeof(t3 = t4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot assign to variable 't3' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: note: data member 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: note: data member 'b' declared const here{{$}}
typedef const int CI; struct Element { CI a[2]; int *const p[2]; const int *q[2]; }; extern struct Element t5, t6;
int typedef3 = sizeof(t5 = t6);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot assign to variable 't5' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: note: data member 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: note: data member 'p' declared const here{{$}}
struct Outer { int n; struct Array in; }; extern struct Outer o1, o2;
int nested1 = sizeof(o1 = o2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot assign to variable 'o1' with nested const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:33: note: nested data member 'a' declared const here{{$}}
int nested2 = sizeof(o1.in = o2.in);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: cannot assign to non-static data member 'in' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:33: note: data member 'a' declared const here{{$}}
int nested3 = sizeof((o1.in) = o2.in);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: cannot assign to lvalue with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:33: note: data member 'a' declared const here{{$}}
struct Anonymous { struct { const int a[2]; }; union { int x; const char c[4]; }; }; extern struct Anonymous n1, n2;
int nested4 = sizeof(n1 = n2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot assign to variable 'n1' with nested const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: note: nested data member 'a' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: note: nested data member 'c' declared const here{{$}}
union Union { const int a[2]; int n; }; extern union Union u1, u2;
int union1 = sizeof(u1 = u2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'u1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: data member 'a' declared const here{{$}}
struct Flexible { int n; const int a[]; }; extern struct Flexible f1, f2;
int flexible = sizeof(f1 = f2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot assign to variable 'f1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: data member 'a' declared const here{{$}}

struct I { const int x; }; struct Hidden { struct I a[1]; struct Array b[2][2]; union Union c[1]; }; extern struct Hidden h1, h2;
int hidden1 = sizeof(h1 = h2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: expression with side effects has no effect in an unevaluated context{{$}}
int hidden2 = sizeof(h1.a[0] = h2.a[0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: cannot assign to lvalue with const-qualified data member 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: note: data member 'x' declared const here{{$}}
struct Plain { int a[2]; volatile int b[2]; const int *p[2]; const int (*q)[2]; const struct Array *r; }; extern struct Plain p1, p2;
int plain = sizeof(p1 = p2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: END
