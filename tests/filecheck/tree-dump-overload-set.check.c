// RUN: %subc -fsyntax-only -Xsubc-dump-trees --target=x86_64-linux-gnu %s | tr '\t' '|' | %filecheck %s
//
// A set of overloads among the variables of a `__sync_*` barrier has no type, and so has what is
// over it.
// clang-format off

__attribute__((overloadable)) int ov(int);
__attribute__((overloadable)) int ov(long);
void f(int *p) { __sync_lock_release(p, (ov), &ov, (&ov), __extension__ ov, &(__extension__ ov)); }
// CHECK: 4|DeclRefExpr|type=int *|category=lvalue
// CHECK-NEXT: 3|ParenExpr|type=<overloaded function type>|category=lvalue
// CHECK-NEXT: 4|UnresolvedLookupExpr|name=ov
// CHECK-NEXT: 3|UnaryOperator|type=<overloaded function type>|category=prvalue|op=&
// CHECK-NEXT: 4|UnresolvedLookupExpr|name=ov
// CHECK-NEXT: 3|ParenExpr|type=<overloaded function type>|category=prvalue
// CHECK-NEXT: 4|UnaryOperator|type=<overloaded function type>|category=prvalue|op=&
// CHECK-NEXT: 5|UnresolvedLookupExpr|name=ov
// CHECK-NEXT: 3|UnaryOperator|type=<overloaded function type>|category=lvalue|op=__extension__
// CHECK-NEXT: 4|UnresolvedLookupExpr|name=ov
// CHECK-NEXT: 3|UnaryOperator|type=<overloaded function type>|category=prvalue|op=&
// CHECK-NEXT: 4|ParenExpr|type=<overloaded function type>|category=lvalue
// CHECK-NEXT: 5|UnaryOperator|type=<overloaded function type>|category=lvalue|op=__extension__
// CHECK-NEXT: 6|UnresolvedLookupExpr|name=ov
// CHECK-NEXT: end|
