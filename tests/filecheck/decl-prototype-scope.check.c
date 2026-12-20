// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// The names declared in the scope of a function's parameters, as Clang 18 reports them: an
// enumeration constant redefining a constant or a parameter, a parameter redefining a constant.
// clang-format off
void f(enum { A, A } x);
void g(int C, enum { C } y);
void h(enum { B } x, int B);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:6:8: warning: declaration of 'enum (unnamed at {{.*}}:6:8)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:6:18: error: redefinition of enumerator 'A'
// CHECK-NEXT: {{.*}}.c:6:15: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:7:15: warning: declaration of 'enum (unnamed at {{.*}}:7:15)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:7:22: error: redefinition of 'C'
// CHECK-NEXT: {{.*}}.c:7:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:8: warning: declaration of 'enum (unnamed at {{.*}}:8:8)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:8:26: error: redefinition of parameter 'B'
// CHECK-NEXT: {{.*}}.c:8:15: note: previous declaration is here
// CHECK-NEXT: {{^}}END{{$}}
