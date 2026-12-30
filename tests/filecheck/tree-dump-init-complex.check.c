// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// A list of a complex type has its two parts if two values are written, each with its place. One
// value is that of the whole, whose conversion makes the imaginary part. The tabs are shown as `|`.
#line 1 "t.c"
_Complex double parts = {1, 2.0};
_Complex double whole = {1.0};
_Complex double zero = {};
struct {
  _Complex float f[2];
} inside = {{{1.0f}, {}}};
// CHECK: trees
// CHECK-NEXT: 0|VarDecl|name=parts|file=t.c|type=_Complex double|decl=1
// CHECK-NEXT: 1|InitListExpr|type=_Complex double|category=prvalue
// CHECK-NEXT: 2|ImplicitCastExpr|type=double|category=prvalue|cast=IntegralToFloating|first=0|last=0
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|FloatingLiteral|type=double|category=prvalue|bits=4000000000000000|first=1|last=1
// CHECK-NEXT: 0|VarDecl|name=whole|file=t.c|type=_Complex double|decl=2
// CHECK-NEXT: 1|InitListExpr|type=_Complex double|category=prvalue
// CHECK-NEXT: 2|ImplicitCastExpr|type=_Complex double|category=prvalue|cast=FloatingRealToComplex
// CHECK-NEXT: 3|FloatingLiteral|type=double|category=prvalue|bits=3ff0000000000000
// CHECK-NEXT: 0|VarDecl|name=zero|file=t.c|type=_Complex double|decl=3
// CHECK-NEXT: 1|InitListExpr|type=_Complex double|category=prvalue
// CHECK-NEXT: 0|RecordDecl|file=t.c|type=struct (unnamed struct at t.c:4:1)|decl=4|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=f|type=_Complex float[2]|decl=5
// CHECK-NEXT: 0|VarDecl|name=inside|file=t.c|type=struct (unnamed struct at t.c:4:1)|desugared=struct (unnamed at t.c:4:1)|decl=6
// CHECK-NEXT: 1|InitListExpr|type=struct (unnamed struct at t.c:4:1)|desugared=struct (unnamed at t.c:4:1)|category=prvalue
// CHECK-NEXT: 2|InitListExpr|type=_Complex float[2]|category=prvalue
// CHECK-NEXT: 3|InitListExpr|type=_Complex float|category=prvalue|first=0|last=0
// CHECK-NEXT: 4|ImplicitCastExpr|type=_Complex float|category=prvalue|cast=FloatingRealToComplex
// CHECK-NEXT: 5|FloatingLiteral|type=float|category=prvalue|bits=3f800000
// CHECK-NEXT: 3|InitListExpr|type=_Complex float|category=prvalue|first=1|last=1
// CHECK-NEXT: end|functions=0|declarations=5|nodes=20
// CHECK-NOT: {{.}}
