// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Redeclarations of the functions declared where they were called without a declaration, and of
// builtins declared where they were first used, with Clang's notes: `previous implicit
// declaration is here` at the call, `previous definition is here` after another kind of symbol,
// `'f' is a builtin with type 'T'`; no warning about a prototype for a declaration made by a call.
// clang-format off
int a1 = sizeof(f(1)); void f(void);
int a2 = sizeof(g(1)); static int g(int);
int a3 = sizeof(h(1)); int h;
int a4 = sizeof(k(1)); int k(int, ...);
int a5 = sizeof(__builtin_expect(1, 2)); int __builtin_expect;
int a6 = sizeof(m(1)); int m(int);
int a7 = sizeof(n(1)); int n();
int a8 = sizeof(q(1)); typedef int q;
int a9 = sizeof(r(1)); long r(void);
int a10 = sizeof(__builtin_inf()); double __builtin_inf(void);
int a11 = sizeof(t(1)); int t(int); int t2 = sizeof(t(2));
int a12 = sizeof(u(1)); int u(int) { return 0; }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:8:17: error: call to undeclared function 'f'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:8:29: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:8:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:9:17: error: call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:9:35: error: static declaration of 'g' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:9:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:10:17: error: call to undeclared function 'h'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:10:28: error: redefinition of 'h' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:10:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:17: error: call to undeclared function 'k'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:11:28: error: conflicting types for 'k'
// CHECK-NEXT: {{.*}}.c:11:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:12:46: error: redefinition of '__builtin_expect' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:12:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:17: error: call to undeclared function 'm'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:14:17: error: call to undeclared function 'n'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:15:17: error: call to undeclared function 'q'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:15:36: error: redefinition of 'q' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:15:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:17: error: call to undeclared function 'r'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:16:29: error: conflicting types for 'r'
// CHECK-NEXT: {{.*}}.c:16:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:18:18: error: call to undeclared function 't'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:19:18: error: call to undeclared function 'u'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:19:34: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:17: error: call to undeclared function 'f'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:8:29: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:8:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:9:17: error: call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:9:35: error: static declaration of 'g' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:9:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:10:17: error: call to undeclared function 'h'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:10:28: error: redefinition of 'h' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:10:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:17: error: call to undeclared function 'k'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:11:28: error: conflicting types for 'k'
// CHECK-NEXT: {{.*}}.c:11:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:12:46: error: redefinition of '__builtin_expect' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:12:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:17: error: call to undeclared function 'm'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:14:17: error: call to undeclared function 'n'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:14:29: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:15:17: error: call to undeclared function 'q'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:15:36: error: redefinition of 'q' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:15:17: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:17: error: call to undeclared function 'r'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:16:29: error: conflicting types for 'r'
// CHECK-NEXT: {{.*}}.c:16:17: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:18:18: error: call to undeclared function 't'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:19:18: error: call to undeclared function 'u'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:19:34: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{^}}END{{$}}
