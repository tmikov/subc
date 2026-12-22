// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// Clang's recovery from syntax errors in and around initializers: a ';' missing after one,
// errors inside a brace-enclosed list (the rest of the list skipped to its '}', the declaration
// to the next ',' or ';'), braces after a declarator, a ',' or ':' for a ';'; the declarations
// after them parse as Clang's do (a redeclaration shows what was declared).
// clang-format off
int c0 = 1
int d0;
int d1 = 1 2;
int e1;
int a = 1 int b = 2;
int c int d;
int (*e)(void) int f;
int after;
int a20 = ;
int b20 = 1 +;
int c20 = (1;
int d20;
int a21[] = { 1, 2, + };
int b21[] = { 1 2 };
int c21 = { 1, };
int d21[2] = { [5] = 1 };
int e21;
int c33 = 1,
int d33;
int a34 = 1 { 2 } int b34;
int c34;
int x43 { 1 };
int y43;
int z43 = 1 { };
int w43;
int g1 = {1, 2 int h1;
int g2 = {{1}, int h2;
int g3[] = {[0] = 1, [1] = } int h3;
int g4 = {1}} int h4;
int g5 = {1}; long g5;
int z5[] = {1, 2}, y5 = {3}; long y5;
int a7_20 = ;
int b7_20 = 1 +;
int c7_20 = (1;
int d7_20;
struct S7_20 { int x } s7_20;
struct T7_20 { int y; } t7_20
int e7_20;
int f7_20 = {1, 2}, g7_20 = 3; long g7_20;
int h7_20[] = {1 +}, i7_20 = 4; long i7_20;
struct S7_20 j7_20 = {.x = 1, .y = 2}, k7_20; long k7_20;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:8:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:10:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:12:10: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:13:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:14:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:16:11: error: expected expression
// CHECK-NEXT: {{.*}}.c:17:14: error: expected expression
// CHECK-NEXT: {{.*}}.c:18:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:18:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:21:17: error: expected '}'
// CHECK-NEXT: {{.*}}.c:21:13: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:23:17: error: array designator index (5) exceeds array bounds (2)
// CHECK-NEXT: {{.*}}.c:25:12: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:27:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:29:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected '}'
// CHECK-NEXT: {{.*}}.c:33:10: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:34:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:37:20: error: redefinition of 'g5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:37:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:35: error: redefinition of 'y5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:38:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:13: error: expected expression
// CHECK-NEXT: {{.*}}.c:40:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:41:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:41:13: note: to match this '('
// CHECK-NEXT: {{.*}}.c:43:21: warning: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:44:30: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:46:17: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:46:37: error: redefinition of 'g7_20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:47:38: error: redefinition of 'i7_20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:47:22: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:32: error: field designator 'y' does not refer to any field in type 'struct S7_20'
// CHECK-NEXT: {{.*}}.c:48:52: error: redefinition of 'k7_20' with a different type: 'long' vs 'struct S7_20'
// CHECK-NEXT: {{.*}}.c:48:40: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:10:11: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:12:10: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:13:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:14:15: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:16:11: error: expected expression
// CHECK-NEXT: {{.*}}.c:17:14: error: expected expression
// CHECK-NEXT: {{.*}}.c:18:13: error: expected ')'
// CHECK-NEXT: {{.*}}.c:18:11: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:21:17: error: expected '}'
// CHECK-NEXT: {{.*}}.c:21:13: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:23:17: error: array designator index (5) exceeds array bounds (2)
// CHECK-NEXT: {{.*}}.c:25:12: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:27:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:29:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:31:12: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:33:16: error: expected '}'
// CHECK-NEXT: {{.*}}.c:33:10: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:34:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:37:20: error: redefinition of 'g5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:37:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:35: error: redefinition of 'y5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:38:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:13: error: expected expression
// CHECK-NEXT: {{.*}}.c:40:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:41:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:41:13: note: to match this '('
// CHECK-NEXT: {{.*}}.c:43:21: warning: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:44:30: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:46:17: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:46:37: error: redefinition of 'g7_20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:47:38: error: redefinition of 'i7_20' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:47:22: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:32: error: field designator 'y' does not refer to any field in type 'struct S7_20'
// CHECK-NEXT: {{.*}}.c:48:52: error: redefinition of 'k7_20' with a different type: 'long' vs 'struct S7_20'
// CHECK-NEXT: {{.*}}.c:48:40: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
