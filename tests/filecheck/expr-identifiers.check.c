// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Identifiers in expressions: references to objects, functions and enumeration constants; a
// typedef name or a tag where an expression is expected; an undeclared identifier (`use of
// undeclared identifier`), or one called, declared implicitly as `int ()` with Clang's default
// error (found by the next use) and for a `__builtin_` name `use of unknown builtin`; a builtin
// function not called; a reference to an overload set not called, with a note at each
// candidate; the predefined identifiers outside a function.
// clang-format off
typedef int T; struct S { int m; }; enum E { A }; int f(void);
int x1 = sizeof(T + 1);
int x2 = S;
int x3 = sizeof(struct S + 1);
int x4 = A;
int x5 = sizeof(f);
int x6 = sizeof f;
typedef __typeof__(f) T6;
typedef __typeof__(&f) T7;
typedef __typeof__(*f) T8;
int u1 = sizeof(xyz);
int u2 = sizeof(qwerty + 1);
int u3 = sizeof(undeclared1(1, 2));
typedef __typeof__(undeclared2(1)) U4;
int u5 = sizeof(undeclared1);
int u6 = sizeof(undeclared1(1) + 1);
int u7 = sizeof(__builtin_nonexistent(1));
int u8 = sizeof(__builtin_nonexistent);
int u9 = sizeof(__builtin_other);
int u10 = sizeof(__builtin_expect);
int u11 = sizeof(__builtin_inf);
int u12 = sizeof(&__builtin_inf);
int u13 = sizeof(__builtin_expect(1, 0));
int ov(int) __attribute__((overloadable)); double ov(double) __attribute__((overloadable));
int o1 = sizeof(ov);
int o2 = sizeof(&ov);
int o3 = sizeof(ov(1));
int o4 = sizeof(ov(1.0));
int single(int) __attribute__((overloadable));
int o5 = sizeof(single);
const char *p1 = __func__;
const char *p2 = __FUNCTION__;
int p3[sizeof(__PRETTY_FUNCTION__)];
int p3[1];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:11:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:12:10: error: use of undeclared identifier 'S'
// CHECK-NEXT: {{.*}}.c:13:26: error: expected ')'
// CHECK-NEXT: {{.*}}.c:13:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:17: error: use of undeclared identifier 'xyz'
// CHECK-NEXT: {{.*}}.c:21:17: error: use of undeclared identifier 'qwerty'
// CHECK-NEXT: {{.*}}.c:22:17: error: call to undeclared function 'undeclared1'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:23:20: error: call to undeclared function 'undeclared2'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:26:17: error: use of unknown builtin '__builtin_nonexistent'
// CHECK-NEXT: {{.*}}.c:28:17: error: use of undeclared identifier '__builtin_other'
// CHECK-NEXT: {{.*}}.c:29:17: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:30:17: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:31:19: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:34:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:33:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:33:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:35:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:33:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:33:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:40:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:41:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:42:15: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:43:5: error: redefinition of 'p3' with a different type: 'int[1]' vs 'int[10]'
// CHECK-NEXT: {{.*}}.c:42:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:11:19: error: expected ')'
// CHECK-NEXT: {{.*}}.c:11:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:12:10: error: use of undeclared identifier 'S'
// CHECK-NEXT: {{.*}}.c:13:26: error: expected ')'
// CHECK-NEXT: {{.*}}.c:13:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:15:16: warning: invalid application of 'sizeof' to a function type
// CHECK-NEXT: {{.*}}.c:16:17: warning: invalid application of 'sizeof' to a function type
// CHECK-NEXT: {{.*}}.c:20:17: error: use of undeclared identifier 'xyz'
// CHECK-NEXT: {{.*}}.c:21:17: error: use of undeclared identifier 'qwerty'
// CHECK-NEXT: {{.*}}.c:22:17: error: call to undeclared function 'undeclared1'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:23:20: error: call to undeclared function 'undeclared2'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:24:16: warning: invalid application of 'sizeof' to a function type
// CHECK-NEXT: {{.*}}.c:26:17: error: use of unknown builtin '__builtin_nonexistent'
// CHECK-NEXT: {{.*}}.c:27:16: warning: invalid application of 'sizeof' to a function type
// CHECK-NEXT: {{.*}}.c:28:17: error: use of undeclared identifier '__builtin_other'
// CHECK-NEXT: {{.*}}.c:29:17: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:30:17: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:31:19: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:34:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:33:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:33:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:35:16: error: reference to overloaded function could not be resolved; did you mean to call it?
// CHECK-NEXT: {{.*}}.c:33:51: note: possible target for call
// CHECK-NEXT: {{.*}}.c:33:5: note: possible target for call
// CHECK-NEXT: {{.*}}.c:39:16: warning: invalid application of 'sizeof' to a function type
// CHECK-NEXT: {{.*}}.c:40:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:41:18: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:42:15: warning: predefined identifier is only valid inside function
// CHECK-NEXT: {{.*}}.c:43:5: error: redefinition of 'p3' with a different type: 'int[1]' vs 'int[10]'
// CHECK-NEXT: {{.*}}.c:42:5: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
