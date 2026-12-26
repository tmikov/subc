// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The type of a member of a qualified structure: the member's type as written when it has the qualifiers
// of the structure already, else with those of the two. In the `aka` of member7 Clang writes `volatile`
// twice.
// clang-format off
typedef const int CI; typedef const int CA[2]; typedef volatile int VA[2]; typedef CI CIA[2]; struct Q;
struct S { CI m; const int n; int p; CI a[2]; CA c; volatile CI w; VA v; int *q; struct { CI in; struct { CA deep; }; }; }; extern const struct S s; extern volatile struct S vs; extern struct S t;
int member1 = _Generic(&s.m, struct Q *: 1);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'CI *' (aka 'const int *') not compatible with any generic association type{{$}}
int member2 = _Generic(&s.n, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'const int *' not compatible with any generic association type{{$}}
int member3 = _Generic(&s.p, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'const int *' not compatible with any generic association type{{$}}
int member4 = _Generic(&s.a, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'CI (*)[2]' (aka 'const int (*)[2]') not compatible with any generic association type{{$}}
int member5 = _Generic(&s.c, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'CA *' (aka 'const int (*)[2]') not compatible with any generic association type{{$}}
int member6 = _Generic(&s.w, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'volatile CI *' (aka 'const volatile int *') not compatible with any generic association type{{$}}
int member7 = _Generic(&s.v, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'const volatile VA *' (aka 'const volatile int (*)[2]') not compatible with any generic association type{{$}}
int member8 = _Generic(&s.q, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'int *const *' not compatible with any generic association type{{$}}
int member9 = _Generic(&s.in, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: controlling expression type 'CI *' (aka 'const int *') not compatible with any generic association type{{$}}
int member10 = _Generic(&s.deep, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: controlling expression type 'CA *' (aka 'const int (*)[2]') not compatible with any generic association type{{$}}
int member11 = _Generic(&vs.m, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: controlling expression type 'const volatile CI *' (aka 'const volatile int *') not compatible with any generic association type{{$}}
int member12 = _Generic(&vs.v, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: controlling expression type 'VA *' (aka 'volatile int (*)[2]') not compatible with any generic association type{{$}}
int member13 = _Generic(&vs.w, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: controlling expression type 'volatile CI *' (aka 'const volatile int *') not compatible with any generic association type{{$}}
int member14 = _Generic(&t.c, struct Q *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: controlling expression type 'CA *' (aka 'const int (*)[2]') not compatible with any generic association type{{$}}
// CHECK-NEXT: END
