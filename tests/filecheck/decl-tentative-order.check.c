// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// At the end of the translation unit, the tentative definitions left are reported at each
// object's last one, in the order of the objects' first ones, as Clang 18 orders them.
// clang-format off
struct A; struct B;
struct A a;
struct B b;
struct A a;
int c[];
int d[];
int c[];
extern int e[]; int e[]; int e[];
struct C; struct C c1; extern struct C c2; struct C c2; struct C c1;
int g[]; int h[]; int g[3];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:10: error: tentative definition has type 'struct A' that is never completed
// CHECK-NEXT: {{.*}}.c:6:8: note: forward declaration of 'struct A'
// CHECK-NEXT: {{.*}}.c:8:10: error: tentative definition has type 'struct B' that is never completed
// CHECK-NEXT: {{.*}}.c:6:18: note: forward declaration of 'struct B'
// CHECK-NEXT: {{.*}}.c:12:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:11:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:13:30: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:14:66: error: tentative definition has type 'struct C' that is never completed
// CHECK-NEXT: {{.*}}.c:14:8: note: forward declaration of 'struct C'
// CHECK-NEXT: {{.*}}.c:14:53: error: tentative definition has type 'struct C' that is never completed
// CHECK-NEXT: {{.*}}.c:14:8: note: forward declaration of 'struct C'
// CHECK-NEXT: {{.*}}.c:15:14: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}END{{$}}
