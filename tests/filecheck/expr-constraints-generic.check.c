// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// _Generic: the type names of its associations (incomplete, not an object type, compatible with
// an earlier one's, or never selected after the controlling expression's conversions), its
// controlling expression (side effects, a type as a Clang extension), its selection.
// clang-format off
int i; struct I; const int ci; int a[3];
int e1 = _Generic(1.0f, int: 1);
int e2 = _Generic(i, int: 1, int: 2);
int e3 = _Generic(i, int: 1, signed: 2);
int e4 = _Generic(i, void: 1, default: 2);
int e5 = _Generic(i, int(void): 1, default: 2);
int e6 = _Generic(i, struct I: 1, default: 2);
int e7 = _Generic(i, int[]: 1, default: 2);
int e8 = _Generic(i, long: 1, unsigned: 2);
int e9 = _Generic(i, char: 1, signed char: 2, unsigned char: 3, int: 4);
int w1 = _Generic(i, const int: 1, default: 2);
int w2 = _Generic(i, int[3]: 1, default: 2);
int w3 = _Generic(i, volatile int: 1, int: 2);
int w4 = _Generic(i, int *const: 1, default: 2);
int w5 = _Generic(i, int const: 1, default: 2);
int w6 = _Generic(int, const int: 1, struct I: 2, int(void): 3, default: 4);
int s1 = _Generic(i++, int: 1);
int s2 = _Generic(i = 1, int: 1);
int s3[_Generic(ci, int: 1, const int: 2, default: 3)];
int s4[_Generic(a, int *: 1, default: 2)];
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:8:19: error: controlling expression type 'float' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:9:30: error: type 'int' in generic association compatible with previously specified type 'int'
// CHECK-NEXT: {{.*}}.c:9:22: note: compatible type 'int' specified here
// CHECK-NEXT: {{.*}}.c:10:30: error: type 'int' in generic association compatible with previously specified type 'int'
// CHECK-NEXT: {{.*}}.c:10:22: note: compatible type 'int' specified here
// CHECK-NEXT: {{.*}}.c:11:22: error: type 'void' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:12:22: error: type 'int (void)' in generic association not an object type
// CHECK-NEXT: {{.*}}.c:13:22: error: type 'struct I' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:14:22: error: type 'int[]' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:15:19: error: controlling expression type 'int' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:17:28: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:18:22: warning: due to lvalue conversion of the controlling expression, association of type 'int[3]' will never be selected because it is of array type
// CHECK-NEXT: {{.*}}.c:19:31: warning: due to lvalue conversion of the controlling expression, association of type 'volatile int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:20:22: warning: due to lvalue conversion of the controlling expression, association of type 'int *const' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:21:22: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:23:20: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:24:21: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:25:35: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:19: error: controlling expression type 'float' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:9:30: error: type 'int' in generic association compatible with previously specified type 'int'
// CHECK-NEXT: {{.*}}.c:9:22: note: compatible type 'int' specified here
// CHECK-NEXT: {{.*}}.c:10:30: error: type 'int' in generic association compatible with previously specified type 'int'
// CHECK-NEXT: {{.*}}.c:10:22: note: compatible type 'int' specified here
// CHECK-NEXT: {{.*}}.c:11:22: error: type 'void' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:12:22: error: type 'int (void)' in generic association not an object type
// CHECK-NEXT: {{.*}}.c:13:22: error: type 'struct I' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:14:22: error: type 'int[]' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:15:19: error: controlling expression type 'int' not compatible with any generic association type
// CHECK-NEXT: {{.*}}.c:17:28: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:18:22: warning: due to lvalue conversion of the controlling expression, association of type 'int[3]' will never be selected because it is of array type
// CHECK-NEXT: {{.*}}.c:19:31: warning: due to lvalue conversion of the controlling expression, association of type 'volatile int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:20:22: warning: due to lvalue conversion of the controlling expression, association of type 'int *const' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:21:22: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:22:19: warning: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:23:20: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:24:21: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:25:35: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified
// CHECK-NEXT: {{^}}END{{$}}
