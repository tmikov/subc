// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The GNU expression builtins: `__builtin_offsetof` with an undeclared identifier in an index
// (Clang's delayed typo: reported after the operator is checked, or at the end of the
// translation unit when the operator fails first), the record of an anonymous structure in its
// diagnostics; `__builtin_va_arg` of a const `va_list` (modified, it must be a modifiable
// lvalue where `va_list` is not an array), `__builtin_choose_expr`.
// clang-format off
struct S { int m; int a[3]; struct { int x; } in; } s;
const __builtin_va_list cap; __builtin_va_list ap; int *ip; int i, j;
int o1 = __builtin_offsetof(struct S, m[undeclared1]);
int o2 = __builtin_offsetof(struct S, a[undeclared2]);
int o3 = __builtin_offsetof(struct S, a[undeclared3].q);
int o4 = __builtin_offsetof(struct S, in.y[undeclared4]);
int o5 = __builtin_offsetof(struct S, nope[undeclared5]);
int o6 = undeclared6;
int v1 = sizeof(__builtin_va_arg(cap, int));
int v2 = sizeof(__builtin_va_arg(ap, int));
int v3 = sizeof(__builtin_va_arg(ip, int));
int v4 = sizeof(__builtin_va_arg(1, int));
int h1 = __builtin_choose_expr(i, 1, 2);
int h2 = __builtin_choose_expr(1, 1, (struct S *)0 + 1.0);
int h3 = sizeof(__builtin_choose_expr(1, i, j) = 1);
int h4 = sizeof(__builtin_choose_expr(0, i++, j));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:52: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:12:41: error: use of undeclared identifier 'undeclared2'
// CHECK-NEXT: {{.*}}.c:13:54: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:14:10: error: no member named 'y' in 'struct (unnamed at {{.*}}.c:9:29)'
// CHECK-NEXT: {{.*}}.c:15:10: error: no member named 'nope' in 'S'
// CHECK-NEXT: {{.*}}.c:16:10: error: use of undeclared identifier 'undeclared6'
// CHECK-NEXT: {{.*}}.c:17:34: error: first argument to 'va_arg' is of type 'const __builtin_va_list' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:18:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:19:34: error: first argument to 'va_arg' is of type 'int *' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:20:34: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:21:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:22:52: error: invalid operands to binary expression ('struct S *' and 'double')
// CHECK-NEXT: {{.*}}.c:23:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:11:41: error: use of undeclared identifier 'undeclared1'
// CHECK-NEXT: {{.*}}.c:13:41: error: use of undeclared identifier 'undeclared3'
// CHECK-NEXT: {{.*}}.c:14:44: error: use of undeclared identifier 'undeclared4'
// CHECK-NEXT: {{.*}}.c:15:44: error: use of undeclared identifier 'undeclared5'
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:52: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:12:41: error: use of undeclared identifier 'undeclared2'
// CHECK-NEXT: {{.*}}.c:13:54: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:14:10: error: no member named 'y' in 'struct (unnamed at {{.*}}.c:9:29)'
// CHECK-NEXT: {{.*}}.c:15:10: error: no member named 'nope' in 'S'
// CHECK-NEXT: {{.*}}.c:16:10: error: use of undeclared identifier 'undeclared6'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot assign to variable 'cap' with const-qualified type 'const __builtin_va_list'
// CHECK-NEXT: {{.*}}.c:10:25: note: variable 'cap' declared const here
// CHECK-NEXT: {{.*}}.c:18:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:19:34: error: first argument to 'va_arg' is of type 'int *' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:20:17: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:21:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:22:52: error: invalid operands to binary expression ('struct S *' and 'double')
// CHECK-NEXT: {{.*}}.c:23:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:11:41: error: use of undeclared identifier 'undeclared1'
// CHECK-NEXT: {{.*}}.c:13:41: error: use of undeclared identifier 'undeclared3'
// CHECK-NEXT: {{.*}}.c:14:44: error: use of undeclared identifier 'undeclared4'
// CHECK-NEXT: {{.*}}.c:15:44: error: use of undeclared identifier 'undeclared5'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:52: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:12:41: error: use of undeclared identifier 'undeclared2'
// CHECK-NEXT: {{.*}}.c:13:54: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:14:10: error: no member named 'y' in 'struct (unnamed at {{.*}}.c:9:29)'
// CHECK-NEXT: {{.*}}.c:15:10: error: no member named 'nope' in 'S'
// CHECK-NEXT: {{.*}}.c:16:10: error: use of undeclared identifier 'undeclared6'
// CHECK-NEXT: {{.*}}.c:17:17: error: cannot assign to variable 'cap' with const-qualified type 'const __builtin_va_list'
// CHECK-NEXT: {{.*}}.c:10:25: note: variable 'cap' declared const here
// CHECK-NEXT: {{.*}}.c:18:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:19:34: error: first argument to 'va_arg' is of type 'int *' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:20:17: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:21:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:22:52: error: invalid operands to binary expression ('struct S *' and 'double')
// CHECK-NEXT: {{.*}}.c:23:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:11:41: error: use of undeclared identifier 'undeclared1'
// CHECK-NEXT: {{.*}}.c:13:41: error: use of undeclared identifier 'undeclared3'
// CHECK-NEXT: {{.*}}.c:14:44: error: use of undeclared identifier 'undeclared4'
// CHECK-NEXT: {{.*}}.c:15:44: error: use of undeclared identifier 'undeclared5'
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:11:52: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:12:41: error: use of undeclared identifier 'undeclared2'
// CHECK-NEXT: {{.*}}.c:13:54: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:14:10: error: no member named 'y' in 'struct (unnamed at {{.*}}.c:9:29)'
// CHECK-NEXT: {{.*}}.c:15:10: error: no member named 'nope' in 'S'
// CHECK-NEXT: {{.*}}.c:16:10: error: use of undeclared identifier 'undeclared6'
// CHECK-NEXT: {{.*}}.c:17:34: error: first argument to 'va_arg' is of type 'const __builtin_va_list' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:18:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:19:34: error: first argument to 'va_arg' is of type 'int *' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:20:34: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:21:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:22:52: error: invalid operands to binary expression ('struct S *' and 'double')
// CHECK-NEXT: {{.*}}.c:23:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:11:41: error: use of undeclared identifier 'undeclared1'
// CHECK-NEXT: {{.*}}.c:13:41: error: use of undeclared identifier 'undeclared3'
// CHECK-NEXT: {{.*}}.c:14:44: error: use of undeclared identifier 'undeclared4'
// CHECK-NEXT: {{.*}}.c:15:44: error: use of undeclared identifier 'undeclared5'
// CHECK-NEXT: {{^}}END{{$}}
