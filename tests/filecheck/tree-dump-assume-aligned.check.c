// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The pointer of `__builtin_assume_aligned` is not converted to `const void *`, nor the alignment
// to `size_t`; the offset is. The tabs are shown as `|`.
#line 1 "t.c"
void *f(char *p) { return __builtin_assume_aligned(p, 16, 4); }
// CHECK: trees
// CHECK-NEXT: 0|FunctionDecl|name=f|file=t.c|type=void *(char *)|decl=3
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=char *|decl=2
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|CallExpr|type=void *|category=prvalue
// CHECK-NEXT: 4|ImplicitCastExpr|type=void *(*)(const void *, unsigned long, ...)|category=prvalue|cast=BuiltinFnToFnPtr
// CHECK-NEXT: 5|DeclRefExpr|type=void *(const void *, unsigned long, ...)|category=prvalue|decl=1|declkind=FunctionDecl|name=__builtin_assume_aligned|decltype=void *(const void *, unsigned long, ...)
// CHECK-NEXT: 4|ImplicitCastExpr|type=char *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|DeclRefExpr|type=char *|category=lvalue|decl=2|declkind=ParmVarDecl|name=p|decltype=char *
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=16
// CHECK-NEXT: 4|ImplicitCastExpr|type=unsigned long|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=4
// CHECK-NEXT: end|functions=1|declarations=1|nodes=12
