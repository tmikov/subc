// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// What TreeDump.h says is not as in Clang's tree, or is in no line. The tabs are shown as `|`.
#line 1 "t.c"

typedef void Function(int n, int (*rows)[n]);
_Noreturn void stop(void);
void stop(void);
char braced[] = {"hi"};
int negative = '\xff';
enum { SIZE = sizeof(struct Inner { int m; }) };
void body(void) {
  (enum { AA })1;
  AA;
  enum { X = sizeof(struct NoLine { int m; }) };
}
int marked __asm__("label") __attribute__((unused));
// CHECK: trees
// CHECK-NEXT: 0|TypedefDecl|name=Function|file=t.c|type=void (int, int (*)[n])|decl=4
// CHECK-NEXT: 0|FunctionDecl|name=stop|file=t.c|type=void (void)|noreturn=1|decl=5
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=stop|file=t.c|type=void (void)|noreturn=1|decl=5|previous=1
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|VarDecl|name=braced|file=t.c|type=char[3]|decl=6
// CHECK-NEXT: 1|StringLiteral|type=char[3]|category=lvalue|units=68 69|init=char[3]
// CHECK-NEXT: 0|VarDecl|name=negative|file=t.c|type=int|decl=7
// CHECK-NEXT: 1|CharacterLiteral|type=int|category=prvalue|value=-1
// CHECK-NEXT: 0|EnumDecl|file=t.c|type=enum (unnamed enum at t.c:{{[0-9]+}}:1)|decl=8|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=SIZE|type=int|decl=9|value=4
// CHECK-NEXT: 0|RecordDecl|name=Inner|file=t.c|decl=10|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=m|type=int|decl=11
// CHECK-NEXT: 0|FunctionDecl|name=body|file=t.c|type=void (void)|decl=12
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|CStyleCastExpr|type=enum (unnamed enum at t.c:{{[0-9]+}}:4)|desugared=enum (unnamed at t.c:{{[0-9]+}}:4)|category=prvalue|cast=IntegralCast
// CHECK-NEXT: 3|IntegerLiteral|type=int|category=prvalue|value=1
// CHECK-NEXT: 2|DeclRefExpr|type=int|category=prvalue|decl=1|declkind=EnumConstantDecl|name=AA|decltype=int
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|EnumDecl|type=enum (unnamed enum at t.c:{{[0-9]+}}:3)|decl=2|complete=1
// CHECK-NEXT: 4|EnumConstantDecl|name=X|type=int|decl=3|value=4
// CHECK-NEXT: 0|VarDecl|name=marked|file=t.c|type=int|decl=13
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=unused
// CHECK-NEXT: 1|Attr|name=asm|argument=label
// CHECK-NEXT: end|functions=1|declarations=9|nodes=25
// CHECK-NOT: {{.}}
