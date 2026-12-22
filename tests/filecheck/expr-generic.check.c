// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// `_Generic`: the association compatible with the type of the controlling expression after its
// lvalue conversion, `default` otherwise (shown by redeclaring arrays sized by the result);
// the type and value category of the selected expression; a type name as the controlling operand
// (a Clang extension); no association matching; a second `default`; its syntax errors.
// clang-format off
int i; const int ci; int a[3]; void f(void); char c; struct S { int m; } s;
int g1[_Generic(i, int: 1, default: 2)];
int g3[_Generic(a, int *: 1, default: 2)];
int g4[_Generic(f, void (*)(void): 1, default: 2)];
int g5[_Generic('a', char: 1, int: 2)];
int g6[_Generic(c + 0, char: 1, int: 2)];
int g7[_Generic(s, struct S: 1)];
int g8[_Generic(1.0f, float: 1, double: 2)];
int g9[_Generic(c, default: 3, char: 1)];
int g10[_Generic(const int, const int: 1, int: 2)];
int g11[_Generic(int[3], int *: 1, int[3]: 2)];
int g1[2]; int g3[2]; int g4[2]; int g5[1]; int g6[1]; int g7[2]; int g8[2]; int g9[2]; int g10[2];
int g11[1];
typedef __typeof__(_Generic(1, int: 2L, default: 'c')) T1; typedef struct Z T1;
int g12 = sizeof(_Generic(i, int: 1, default: 0) = 1);
int e1 = _Generic(1.0f, int: 1);
int e2 = _Generic(i, double: 1);
int e3 = _Generic(i, default: 1, default: 2);
int e4 = _Generic;
int e5 = _Generic(1, int: 2;
int e6 = _Generic(i, int: 1 +);
int e7 = _Generic(i, : 1);
int e8 = _Generic(i);
int e9 = _Generic(i, int 1);
int e10 = _Generic(undeclared, int: 1);
int e11 = _Generic(int, int: undeclared, default: 2);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:19:5: error: redefinition of 'g1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:16: error: redefinition of 'g3' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:27: error: redefinition of 'g4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:11:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:38: error: redefinition of 'g5' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:49: error: redefinition of 'g6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:60: error: redefinition of 'g7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:71: error: redefinition of 'g8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:82: error: redefinition of 'g9' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:93: error: redefinition of 'g10' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:5: error: redefinition of 'g11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:77: error: typedef redefinition with different types ('struct Z' vs 'typeof (_Generic(1, int: 2L, default: 'c'))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:21:56: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:50: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:23:19: error: controlling expression type 'float' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:24:19: error: controlling expression type 'int' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:25:34: error: duplicate default generic association
// CHECK-NEXT: {{.*}}.c:25:22: note: previous default generic association is here
// CHECK-NEXT: {{.*}}.c:26:18: error: expected '('
// CHECK-NEXT: {{.*}}.c:27:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:27:18: note: to match this '('
// CHECK-NEXT: {{.*}}.c:28:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:29:22: error: expected a type
// CHECK-NEXT: {{.*}}.c:30:20: error: expected ','
// CHECK-NEXT: {{.*}}.c:31:25: error: expected ':'
// CHECK-NEXT: {{.*}}.c:32:20: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:33:30: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:17:24: warning: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:18:18: warning: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:19:5: error: redefinition of 'g1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:16: error: redefinition of 'g3' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:27: error: redefinition of 'g4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:11:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:38: error: redefinition of 'g5' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:49: error: redefinition of 'g6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:60: error: redefinition of 'g7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:71: error: redefinition of 'g8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:82: error: redefinition of 'g9' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:93: error: redefinition of 'g10' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:5: error: redefinition of 'g11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:77: error: typedef redefinition with different types ('struct Z' vs 'typeof (_Generic(1, int: 2L, default: 'c'))' (aka 'long'))
// CHECK-NEXT: {{.*}}.c:21:56: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:50: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:23:19: error: controlling expression type 'float' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:24:19: error: controlling expression type 'int' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:25:34: error: duplicate default generic association
// CHECK-NEXT: {{.*}}.c:25:22: note: previous default generic association is here
// CHECK-NEXT: {{.*}}.c:26:18: error: expected '('
// CHECK-NEXT: {{.*}}.c:27:28: error: expected ')'
// CHECK-NEXT: {{.*}}.c:27:18: note: to match this '('
// CHECK-NEXT: {{.*}}.c:28:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:29:22: error: expected a type
// CHECK-NEXT: {{.*}}.c:30:20: error: expected ','
// CHECK-NEXT: {{.*}}.c:31:25: error: expected ':'
// CHECK-NEXT: {{.*}}.c:32:20: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:33:20: warning: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:33:30: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{^}}END{{$}}
