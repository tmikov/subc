// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Where the parameters of a function are in scope in the arguments of `diagnose_if`, which Clang
// parses after the declaration only behind its first declarator, and of `enable_if`, which it
// parses at once behind any declarator of a function: of a parameter and a member too. The
// expectations are Clang 18's.

int a1(int q) __attribute__((diagnose_if(q, "x", "error")));
int a2(int q), a3(int r) __attribute__((diagnose_if(r, "x", "error")));
int (*a4)(int q) __attribute__((diagnose_if(q, "x", "error")));
int a5(int q) __asm__("z") __attribute__((diagnose_if(q, "x", "error")));
int a6(int q) __attribute__((diagnose_if(sizeof(a6(1)) > q, "x", "error")));
static int a7(int q) __attribute__((diagnose_if(q, "x", "error"))) { return q; }
void a8(void) { int b1(int q) __attribute__((diagnose_if(q, "x", "error"))); b1(0);
  int b2(int), b3(int q) __attribute__((diagnose_if(q, "x", "error")));
  b3(0); }
int a9(int q) __attribute__((unused)) __attribute__((diagnose_if(q, "x", "error")));
int *a10(int q) __attribute__((diagnose_if(sizeof(struct T {int a;}) > q, "x", "error")));
struct T t;
int f(int g(int q) __attribute__((enable_if(q > 0, "x"))));
struct S { int g(int q) __attribute__((enable_if(q, "x")));
  int (*h)(int q) __attribute__((enable_if(q, "x")));
  int b : 3 __attribute__((guarded_by(b))); };
void h(int (*g)(int q) __attribute__((enable_if(q, "x"))));
int k(g, a) int g(int q) __attribute__((enable_if(q, "x"))); int a; { return 0; }
int l(int g(int q) __attribute__((exclusive_locks_required(q))));
int m(int g(int q) __attribute__((diagnose_if(q, "x", "error"), enable_if(nope, "x"))));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:9:53: error: use of undeclared identifier 'r'
// CHECK-NEXT: {{.*}}.c:10:45: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:11:55: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:15:53: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:20:35: warning: 'enable_if' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:21:40: warning: 'enable_if' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:22:44: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:23:39: error: use of undeclared identifier 'b'
// CHECK-NEXT: {{.*}}.c:21:16: error: field 'g' declared as a function
// CHECK-NEXT: {{.*}}.c:24:49: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:25:41: warning: 'enable_if' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:25:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:26:60: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:27:47: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:27:75: error: use of undeclared identifier 'nope'
// CHECK-NEXT: {{.*}}.c:19:10: error: tentative definition has type 'struct T' that is never completed
// CHECK-NEXT: {{.*}}.c:19:8: note: forward declaration of 'struct T'
// CHECK-NEXT: {{^}}END{{$}}
