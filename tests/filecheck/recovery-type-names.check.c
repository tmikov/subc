// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A name that is no type where only a type name can be: in `_Generic`, `__builtin_offsetof`,
// `__builtin_va_arg` and `__builtin_types_compatible_p`, as in declarations.
// clang-format off
struct S { int m; } s, *q; union U { int m; }; enum E { E1 }; int i;
int o1 = __builtin_offsetof(S, m); int o2 = __builtin_offsetof(nope, m);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:29: error: must use 'struct' tag to refer to type 'S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: unknown type name 'nope'{{$}}
int o3 = __builtin_offsetof(i, m); int o4 = __builtin_offsetof(3, m); int o5 = __builtin_offsetof(, m);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: unknown type name 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:99: error: expected a type{{$}}
int g1 = _Generic(1, S: 1, default: 2); int g2 = _Generic(1, nope *: 1, default: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: must use 'struct' tag to refer to type 'S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: unknown type name 'nope'{{$}}
int g3 = _Generic(1, 1: 1, default: 2); int g4 = _Generic(1, const: 1, default: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expected a type{{$}}
int t1 = __builtin_types_compatible_p(U, int); int t2 = __builtin_types_compatible_p(struct S, E);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: must use 'union' tag to refer to type 'U'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:96: error: must use 'enum' tag to refer to type 'E'{{$}}
int t3 = __builtin_types_compatible_p(int, nope); int t4 = __builtin_types_compatible_p(int, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: unknown type name 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:94: error: expected a type{{$}}
void f(int n, ...) {
  __builtin_va_list l;
  s = __builtin_va_arg(l, S); q = __builtin_va_arg(l, S *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: must use 'struct' tag to refer to type 'S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: must use 'struct' tag to refer to type 'S'{{$}}
  __builtin_va_arg(l, nope); __builtin_va_arg(l, nope *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unknown type name 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: unknown type name 'nope'{{$}}
  __builtin_va_arg(l, i); __builtin_va_arg(l, 1); __builtin_va_arg(l, );
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unknown type name 'i'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: error: expected a type{{$}}
  __builtin_va_arg(l 3); __builtin_va_arg(l;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:44: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: error: expected ')'{{$}}
}
// The `(` is missing where something else stands.
int p1 = __builtin_offsetof   struct S, m); int p2 = __builtin_choose_expr
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected '(' after '__builtin_offsetof'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: extraneous ')' before ';'{{$}}
   1, 2, 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:4: error: expected '(' after '__builtin_choose_expr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:7: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
