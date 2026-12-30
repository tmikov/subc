// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// Members have numbers, those of tags that have no line and of the built-in records too; the tags
// of a declaration list have lines, before the function; labels have their attributes. The tabs
// are shown as `|`.
#line 1 "t.c"

struct Same {
  int a;
};
int shadowed(void) {
  struct Same {
    int a;
  } same = {2};
  return same.a;
}
int parameter(struct Hidden {
  int a, b;
} *p) {
  return p->b + p->a + p->b;
}
int builtIn(__builtin_va_list list) {
  return list->gp_offset + list->fp_offset + list->gp_offset;
}
union Any {
  int i;
  float f;
} any = {.f = 1};
int listed(a, b, c, d) struct Outer {
  struct Inner {
    int i;
  } inner;
  int (*of)(struct InPrototype *);
} a;
enum { LISTED } b;
struct Outer *c;
struct Forward *d;
{
  return a.inner.i;
}
void labels(void) {
none:
marked:
  __attribute__((unused, cold)) goto none;
}
// CHECK: trees
// CHECK-NEXT: 0|RecordDecl|name=Same|file=t.c|decl=15|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=a|type=int|decl=16
// CHECK-NEXT: 0|FunctionDecl|name=shadowed|file=t.c|type=int (void)|decl=17
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|RecordDecl|name=Same|decl=1|tag=struct|complete=1
// CHECK-NEXT: 4|FieldDecl|name=a|type=int|decl=2
// CHECK-NEXT: 3|VarDecl|name=same|type=struct Same|decl=3
// CHECK-NEXT: 4|InitListExpr|type=struct Same|category=prvalue
// CHECK-NEXT: 5|IntegerLiteral|type=int|category=prvalue|value=2
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|MemberExpr|type=int|category=lvalue|name=a|index=0|decl=2
// CHECK-NEXT: 5|DeclRefExpr|type=struct Same|category=lvalue|decl=3|declkind=VarDecl|name=same|decltype=struct Same
// CHECK-NEXT: 0|FunctionDecl|name=parameter|file=t.c|type=int (struct Hidden *)|decl=18
// CHECK-NEXT: 1|ParmVarDecl|name=p|type=struct Hidden *|decl=5
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|BinaryOperator|type=int|category=prvalue|op=+
// CHECK-NEXT: 4|BinaryOperator|type=int|category=prvalue|op=+
// CHECK-NEXT: 5|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|MemberExpr|type=int|category=lvalue|name=b|arrow=1|index=1|decl=4
// CHECK-NEXT: 7|ImplicitCastExpr|type=struct Hidden *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 8|DeclRefExpr|type=struct Hidden *|category=lvalue|decl=5|declkind=ParmVarDecl|name=p|decltype=struct Hidden *
// CHECK-NEXT: 5|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|MemberExpr|type=int|category=lvalue|name=a|arrow=1|index=0|decl=6
// CHECK-NEXT: 7|ImplicitCastExpr|type=struct Hidden *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 8|DeclRefExpr|type=struct Hidden *|category=lvalue|decl=5|declkind=ParmVarDecl|name=p|decltype=struct Hidden *
// CHECK-NEXT: 4|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 5|MemberExpr|type=int|category=lvalue|name=b|arrow=1|index=1|decl=4
// CHECK-NEXT: 6|ImplicitCastExpr|type=struct Hidden *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 7|DeclRefExpr|type=struct Hidden *|category=lvalue|decl=5|declkind=ParmVarDecl|name=p|decltype=struct Hidden *
// CHECK-NEXT: 0|FunctionDecl|name=builtIn|file=t.c|type=int (struct __va_list_tag *)|decl=19
// CHECK-NEXT: 1|ParmVarDecl|name=list|type=struct __va_list_tag *|decl=8
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 4|BinaryOperator|type=unsigned int|category=prvalue|op=+
// CHECK-NEXT: 5|BinaryOperator|type=unsigned int|category=prvalue|op=+
// CHECK-NEXT: 6|ImplicitCastExpr|type=unsigned int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 7|MemberExpr|type=unsigned int|category=lvalue|name=gp_offset|arrow=1|index=0|decl=7
// CHECK-NEXT: 8|ImplicitCastExpr|type=struct __va_list_tag *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 9|DeclRefExpr|type=struct __va_list_tag *|category=lvalue|decl=8|declkind=ParmVarDecl|name=list|decltype=struct __va_list_tag *
// CHECK-NEXT: 6|ImplicitCastExpr|type=unsigned int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 7|MemberExpr|type=unsigned int|category=lvalue|name=fp_offset|arrow=1|index=1|decl=9
// CHECK-NEXT: 8|ImplicitCastExpr|type=struct __va_list_tag *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 9|DeclRefExpr|type=struct __va_list_tag *|category=lvalue|decl=8|declkind=ParmVarDecl|name=list|decltype=struct __va_list_tag *
// CHECK-NEXT: 5|ImplicitCastExpr|type=unsigned int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 6|MemberExpr|type=unsigned int|category=lvalue|name=gp_offset|arrow=1|index=0|decl=7
// CHECK-NEXT: 7|ImplicitCastExpr|type=struct __va_list_tag *|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 8|DeclRefExpr|type=struct __va_list_tag *|category=lvalue|decl=8|declkind=ParmVarDecl|name=list|decltype=struct __va_list_tag *
// CHECK-NEXT: 0|RecordDecl|name=Any|file=t.c|decl=20|tag=union|complete=1
// CHECK-NEXT: 1|FieldDecl|name=i|type=int|decl=21
// CHECK-NEXT: 1|FieldDecl|name=f|type=float|decl=22
// CHECK-NEXT: 0|VarDecl|name=any|file=t.c|type=union Any|decl=23
// CHECK-NEXT: 1|InitListExpr|type=union Any|category=prvalue|field=f|decl=22
// CHECK-NEXT: 2|ImplicitCastExpr|type=float|category=prvalue|cast=IntegralToFloating
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 0|RecordDecl|name=Outer|file=t.c|decl=24|tag=struct|complete=1
// CHECK-NEXT: 1|RecordDecl|name=Inner|decl=25|tag=struct|complete=1
// CHECK-NEXT: 2|FieldDecl|name=i|type=int|decl=10
// CHECK-NEXT: 1|FieldDecl|name=inner|type=struct Inner|decl=11
// CHECK-NEXT: 1|RecordDecl|name=InPrototype|decl=26|tag=struct
// CHECK-NEXT: 1|FieldDecl|name=of|type=int (*)(struct InPrototype *)|decl=27
// CHECK-NEXT: 0|EnumDecl|file=t.c|type=enum (unnamed enum at t.c:{{[0-9]+}}:1)|decl=28|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=LISTED|type=int|decl=29|value=0
// CHECK-NEXT: 0|RecordDecl|name=Forward|file=t.c|decl=30|tag=struct
// CHECK-NEXT: 0|FunctionDecl|name=listed|file=t.c|type=int (struct Outer, unsigned int, struct Outer *, struct Forward *)|decl=31
// CHECK-NEXT: 1|ParmVarDecl|name=a|type=struct Outer|decl=12
// CHECK-NEXT: 1|ParmVarDecl|name=b|type=enum (unnamed enum at t.c:{{[0-9]+}}:1)|desugared=enum (unnamed at t.c:{{[0-9]+}}:1)|decl=32
// CHECK-NEXT: 1|ParmVarDecl|name=c|type=struct Outer *|decl=33
// CHECK-NEXT: 1|ParmVarDecl|name=d|type=struct Forward *|decl=34
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|MemberExpr|type=int|category=lvalue|name=i|index=0|decl=10
// CHECK-NEXT: 5|MemberExpr|type=struct Inner|category=lvalue|name=inner|index=0|decl=11
// CHECK-NEXT: 6|DeclRefExpr|type=struct Outer|category=lvalue|decl=12|declkind=ParmVarDecl|name=a|decltype=struct Outer
// CHECK-NEXT: 0|FunctionDecl|name=labels|file=t.c|type=void (void)|decl=35
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|LabelStmt|label=13|name=none
// CHECK-NEXT: 3|LabelStmt|label=14|name=marked
// CHECK-NEXT: 4|Attr|name=unused
// CHECK-NEXT: 4|GotoStmt|label=13|name=none
// CHECK-NEXT: end|functions=5|declarations=11|nodes=84
// CHECK-NOT: {{.}}
