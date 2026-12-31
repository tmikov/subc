// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The initializer of an array is all that is written around the string literal or the compound
// literal, with the type of the array at the outermost node. The tabs are shown as `|`.
#line 1 "t.c"
char text[8] = _Generic(0, int: __extension__("abc"));
int numbers[2] = __builtin_choose_expr(1, (int[2]){1}, 0);
// CHECK: trees
// CHECK-NEXT: 0|VarDecl|name=text|file=t.c|type=char[8]|decl=1
// CHECK-NEXT: 1|GenericSelectionExpr|type=char[4]|category=lvalue|init=char[8]
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=0
// CHECK-NEXT: 2|Association|type=int|selected=1
// CHECK-NEXT: 3|UnaryOperator|type=char[4]|category=lvalue|op=__extension__
// CHECK-NEXT: 4|ParenExpr|type=char[4]|category=lvalue
// CHECK-NEXT: 5|StringLiteral|type=char[4]|category=lvalue|units=61 62 63
// CHECK-NEXT: 0|VarDecl|name=numbers|file=t.c|type=int[2]|decl=2
// CHECK-NEXT: 1|ChooseExpr|type=int[2]|category=lvalue|chosen=1
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|CompoundLiteralExpr|type=int[2]|category=lvalue
// CHECK-NEXT: 3|InitListExpr|type=int[2]|category=prvalue
// CHECK-NEXT: 4|IntegerLiteral|type=int|category=prvalue|value=1|first=0|last=0
// CHECK-NEXT: 4|ImplicitValueInitExpr|type=int|category=prvalue|first=1|last=1
// CHECK-NEXT: 2|IntegerLiteral|type=int|category=prvalue|value=0
// CHECK-NEXT: end|functions=0|declarations=2|nodes=15
