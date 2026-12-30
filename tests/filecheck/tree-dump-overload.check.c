// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | sed -n '/CompoundStmt/,$p' | %filecheck --match-full-lines %s
//
// The parentheses and the `&` round the name of an overload set stay when a call or a target type
// chooses the function, as in Clang. The tabs are shown as `|`.
#line 1 "t.c"

__attribute__((overloadable)) int over(int);
__attribute__((overloadable)) float over(float);
typedef int (*Pointer)(int);
void body(void) {
  (over)(2);
  ((over))(2.0f);
  Pointer p = ((over));
  p = &over;
  p = (&(over));
}
// CHECK: 1|CompoundStmt
// CHECK-NEXT: 2|CallExpr|type=int|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=int (*)(int)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 4|ParenExpr|type=int (int)|category=prvalue
// CHECK-NEXT: 5|DeclRefExpr|type=int (int)|category=prvalue|decl=1|declkind=FunctionDecl|name=over|decltype=int (int)
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|CallExpr|type=float|category=prvalue
// CHECK-NEXT: 3|ImplicitCastExpr|type=float (*)(float)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 4|ParenExpr|type=float (float)|category=prvalue
// CHECK-NEXT: 5|ParenExpr|type=float (float)|category=prvalue
// CHECK-NEXT: 6|DeclRefExpr|type=float (float)|category=prvalue|decl=2|declkind=FunctionDecl|name=over|decltype=float (float)
// CHECK-NEXT: 3|FloatingLiteral|type=float|category=prvalue|bits=40000000
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=p|type=Pointer|desugared=int (*)(int)|decl=3
// CHECK-NEXT: 4|ImplicitCastExpr|type=int (*)(int)|category=prvalue|cast=FunctionToPointerDecay
// CHECK-NEXT: 5|ParenExpr|type=int (int)|category=prvalue
// CHECK-NEXT: 6|ParenExpr|type=int (int)|category=prvalue
// CHECK-NEXT: 7|DeclRefExpr|type=int (int)|category=prvalue|decl=1|declkind=FunctionDecl|name=over|decltype=int (int)
// CHECK-NEXT: 2|BinaryOperator|type=Pointer|desugared=int (*)(int)|category=prvalue|op==
// CHECK-NEXT: 3|DeclRefExpr|type=Pointer|desugared=int (*)(int)|category=lvalue|decl=3|declkind=VarDecl|name=p|decltype=Pointer
// CHECK-NEXT: 3|UnaryOperator|type=int (*)(int)|category=prvalue|op=&
// CHECK-NEXT: 4|DeclRefExpr|type=int (int)|category=prvalue|decl=1|declkind=FunctionDecl|name=over|decltype=int (int)
// CHECK-NEXT: 2|BinaryOperator|type=Pointer|desugared=int (*)(int)|category=prvalue|op==
// CHECK-NEXT: 3|DeclRefExpr|type=Pointer|desugared=int (*)(int)|category=lvalue|decl=3|declkind=VarDecl|name=p|decltype=Pointer
// CHECK-NEXT: 3|ParenExpr|type=int (*)(int)|category=prvalue
// CHECK-NEXT: 4|UnaryOperator|type=int (*)(int)|category=prvalue|op=&
// CHECK-NEXT: 5|ParenExpr|type=int (int)|category=prvalue
// CHECK-NEXT: 6|DeclRefExpr|type=int (int)|category=prvalue|decl=1|declkind=FunctionDecl|name=over|decltype=int (int)
