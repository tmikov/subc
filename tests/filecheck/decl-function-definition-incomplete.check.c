// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// A function definition with a result or a parameter of incomplete type (C11 6.9.1p3, p7), as
// Clang 18 reports it: the result at the name, which makes the function invalid (a later
// declaration is then silent, and an invalid definition is not checked); each parameter before
// its other checks, which leaves the function valid. `void` is not incomplete there.
// clang-format off
struct S;
struct S f(void) {}
void g(struct S s) {}
void h(struct S) {}
struct S k(struct S a, int, struct S b) {}
union U m(void) {}
enum E n(enum E e) {}
const void q(void) {}
void r(struct S s[]) {}
struct S t(void);
struct S t(void) {}
typedef struct S TS; TS u(TS x) {}
struct S v(struct S s, int n[*]) {}
struct S w1(void) {}
int w1(void);
void g12(struct S s) {}
int g12(struct S s);
void g14(struct S s) {}
void g14(struct S s) {}
struct S w12(void) {}
struct S w12(void) {}
register void x6(struct S s) {}
register struct S x7(void) {}
void x8(struct S s, int) {}
struct S x9(int) {}

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:10:17: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:11:16: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:11:16: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:12:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:12:21: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:12:27: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:12:38: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:13:9: error: incomplete result type 'union U' in function definition
// CHECK-NEXT: {{.*}}.c:13:7: note: forward declaration of 'union U'
// CHECK-NEXT: {{.*}}.c:14:8: error: incomplete result type 'enum E' in function definition
// CHECK-NEXT: {{.*}}.c:14:6: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:17: error: variable has incomplete type 'enum E'
// CHECK-NEXT: {{.*}}.c:14:6: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:15:13: warning: function cannot return qualified void type 'const void'
// CHECK-NEXT: {{.*}}.c:16:18: error: array has incomplete element type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:18:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:19:25: error: incomplete result type 'TS' (aka 'struct S') in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:19:30: error: variable has incomplete type 'TS' (aka 'struct S')
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:20:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:20:21: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:20:28: error: variable length array must be bound in function definition
// CHECK-NEXT: {{.*}}.c:21:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:23:19: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:24:5: error: conflicting types for 'g12'
// CHECK-NEXT: {{.*}}.c:23:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:19: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:26:6: error: redefinition of 'g14'
// CHECK-NEXT: {{.*}}.c:25:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:19: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:27:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:29:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:29:27: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:30:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:31:18: error: variable has incomplete type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:31:24: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:32:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:8:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:32:16: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{^}}END{{$}}
