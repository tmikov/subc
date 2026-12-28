// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A type name of many derivations in the arguments of an attribute, before another attribute of the
// same list that needs the parameters of the function, and before what uses the declarator. The
// expectations are Clang 18's.

typedef int *P;
int f1(int *a, int b) __attribute__((
    aligned(sizeof(char[1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1]
    [1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1])),
    enable_if(b > nope1, "x")));
int f2(int *a, int b) __attribute__((
    aligned(sizeof(char[1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1]
    [1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1])),
    exclusive_locks_required(a, nope2), locks_excluded(b, nope3)));
int (*g(int c))[3] __attribute__((
    aligned(sizeof(char[1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1]
    [1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1])),
    locks_excluded(c, nope4)));
P (*g(int c))[3];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:11:19: error: use of undeclared identifier 'nope1'
// CHECK-NEXT: {{.*}}.c:15:33: error: use of undeclared identifier 'nope2'
// CHECK-NEXT: {{.*}}.c:15:59: error: use of undeclared identifier 'nope3'
// CHECK-NEXT: {{.*}}.c:19:23: error: use of undeclared identifier 'nope4'
// CHECK-NEXT: {{.*}}.c:20:5: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:16:7: note: previous declaration is here
// CHECK-NEXT: {{^}}END{{$}}
