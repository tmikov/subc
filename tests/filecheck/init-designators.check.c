// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// The syntax of brace-enclosed initializers and their designators, with Clang's errors and
// recovery: a designator without its '=' (GNU after one array designator), without a name
// after its '.', an index that is not an integer constant expression (folded with Clang's
// extension), negative, out of bounds, an empty range; items with errors; GNU old-style
// designators; an item that is a list where a scalar is.
// clang-format off
struct P { int x, y; };
struct P p1 = {.x = 1 .y = 2};
struct P p2 = {.};
struct P p3 = {.x 1};
struct P p4 = {[0 ... ] = 1};
int a1[] = {[1 + ] = 1};
int a2[] = {[1] 2, [2] = 3};
int a3[] = {[0][1] 2};
struct P p5 = {x: 1, y: 2};
struct P p6 = {.x.y = 1};
int a4[] = {1, 2,, 3};
int a5[] = {1 2, 3};
int a6[] = {1, (2, 3};
int a7[3] = {[1 ... 0] = 1, [4] = 2};
int a8[] = {[-1 ... 2] = 1};
int g;
int a9[] = {[g ... 2] = 1, [g] = 2};
int a10[] = {[(long)&g] = 1};
int a11[] = {[1.5 ... 2] = 1};
int a12[2] = {[1 ? 1 : 0] = 1, [0 && g] = 2};
struct P p7 = {{1, 2}, .z = 3};
int a13[] = { [5] = {1} };
int a14[] = {{1, 2}, {}};
int after;
struct S_c1 { int a; };
struct T_c1 { int x[4]; };
const int b_c1[4][4] = { [1][ (struct S_c1){.a = 2}.a ] = 5 };
_Static_assert(b_c1[1][2] == 5, "");
_Static_assert(b_c1[2][0] == 0, "");
struct T_c1 t_c1 = { .x[(struct S_c1){.a = 1}.a] = 2 };
int c_c1[3][3] = { [sizeof((int[]){[2] = 1})/sizeof(int) - 2][(struct S_c1){.a = 2}.a] = 7, [0][(struct S_c1){1}.a] = 8 };

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:23: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:11:17: error: expected a field designator, such as '.field = 4'
// CHECK-NEXT: {{.*}}.c:12:19: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:13:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:14:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:15:17: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:16:20: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:17:16: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:17:22: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:18:18: error: field designator cannot initialize a non-struct, non-union type 'int'
// CHECK-NEXT: {{.*}}.c:19:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:20:15: error: expected '}'
// CHECK-NEXT: {{.*}}.c:20:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:21:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:21:21: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:22:17: error: array designator range [1, 0] is empty
// CHECK-NEXT: {{.*}}.c:23:14: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:25:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:25:29: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:27:15: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:29:20: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:29:25: error: field designator 'z' does not refer to any field in type 'struct P'
// CHECK-NEXT: {{.*}}.c:30:21: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:31:18: warning: excess elements in scalar initializer
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:23: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:11:17: error: expected a field designator, such as '.field = 4'
// CHECK-NEXT: {{.*}}.c:12:19: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:13:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:13:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:14:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:15:17: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:16:20: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:17:16: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:17:22: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:18:18: error: field designator cannot initialize a non-struct, non-union type 'int'
// CHECK-NEXT: {{.*}}.c:19:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:20:15: error: expected '}'
// CHECK-NEXT: {{.*}}.c:20:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:21:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:21:21: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:22:17: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:22:17: error: array designator range [1, 0] is empty
// CHECK-NEXT: {{.*}}.c:23:17: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:23:14: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:25:16: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:25:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:25:29: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:27:19: warning: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:27:15: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:28:33: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:20: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:29:25: error: field designator 'z' does not refer to any field in type 'struct P'
// CHECK-NEXT: {{.*}}.c:30:21: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:31:22: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:31:18: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:35:31: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:36:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:37:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:25: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:63: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:97: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:10:23: error: member reference base type 'int' is not a structure or union
// CHECK-NEXT: {{.*}}.c:11:17: error: expected a field designator, such as '.field = 4'
// CHECK-NEXT: {{.*}}.c:12:19: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:13:19: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:13:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:14:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:15:17: error: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:16:20: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:17:16: error: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:17:22: error: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}.c:18:18: error: field designator cannot initialize a non-struct, non-union type 'int'
// CHECK-NEXT: {{.*}}.c:19:18: error: expected expression
// CHECK-NEXT: {{.*}}.c:20:15: error: expected '}'
// CHECK-NEXT: {{.*}}.c:20:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:21:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:21:21: error: expected ')'
// CHECK-NEXT: {{.*}}.c:21:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:22:17: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:22:17: error: array designator range [1, 0] is empty
// CHECK-NEXT: {{.*}}.c:23:17: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:23:14: error: array designator value '-1' is negative
// CHECK-NEXT: {{.*}}.c:25:16: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:25:14: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:25:29: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:26:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}.c:27:19: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:27:15: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:28:33: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:20: error: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:29:25: error: field designator 'z' does not refer to any field in type 'struct P'
// CHECK-NEXT: {{.*}}.c:30:21: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:31:22: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:31:18: error: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:35:31: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:36:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:37:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:25: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:63: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:97: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{^}}END{{$}}
