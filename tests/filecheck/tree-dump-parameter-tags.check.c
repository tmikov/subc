// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | grep -E '^(0|1\|(RecordDecl|FieldDecl|EnumConstantDecl)|2\|(RecordDecl|FieldDecl))\|' | sed -E 's/\|(file|type|desugared)=[^|]*//g' | %filecheck --match-full-lines %s
//
// A tag declared in the parameters of a type has a line, before what is declared with it, or in the
// structure it is a member's type in; of those in the parameters of a declared function only a
// structure or union without a name has one.
#line 1 "t.c"
typedef void Function(struct InTypedef *);
int (*pointer)(struct InPointer { int x; } *, enum { ONE });
void function(struct InFunction { void (*member)(struct InIt *); struct Too { int i; } *t; } *a);
void parameter(void (*direct)(struct InParameter *), int adjusted(struct InAdjusted *));
void (*returned(struct Own *))(struct InResult *);
int *(grouped)(struct InGrouped *);
struct Outer {
  int (*member)(struct InMember *);
};
void (*deep)(struct Deep { struct Inner { int i; } *inner; void (*member)(struct Deeper *); } *);
int listed(a) int a(struct InListed *); { return 0; }
void body(void) {
  void (*local)(struct InBlock *);
  void inBlock(int, void (*)(struct InBlockFunction *));
}
void unnamed(struct { struct { int z; } q; struct Named { int w; } r; } *a,
             union { int u; } b, enum { TWO } c);
int size = sizeof(int (*)(struct InTypeName *));
// CHECK: 0|RecordDecl|name=InTypedef|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 0|TypedefDecl|name=Function|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=InPointer|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 1|FieldDecl|name=x|decl={{[0-9]+}}
// CHECK-NEXT: 0|EnumDecl|decl={{[0-9]+}}|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=ONE|decl={{[0-9]+}}|value=0
// CHECK-NEXT: 0|VarDecl|name=pointer|decl={{[0-9]+}}
// CHECK-NEXT: 0|FunctionDecl|name=function|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=InParameter|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 0|RecordDecl|name=InAdjusted|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 0|FunctionDecl|name=parameter|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=InResult|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 0|FunctionDecl|name=returned|decl={{[0-9]+}}
// CHECK-NEXT: 0|FunctionDecl|name=grouped|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=Outer|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 1|RecordDecl|name=InMember|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 1|FieldDecl|name=member|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=Deep|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 1|RecordDecl|name=Inner|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 2|FieldDecl|name=i|decl={{[0-9]+}}
// CHECK-NEXT: 1|FieldDecl|name=inner|decl={{[0-9]+}}
// CHECK-NEXT: 1|RecordDecl|name=Deeper|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 1|FieldDecl|name=member|decl={{[0-9]+}}
// CHECK-NEXT: 0|VarDecl|name=deep|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=InListed|decl={{[0-9]+}}|tag=struct
// CHECK-NEXT: 0|FunctionDecl|name=listed|decl={{[0-9]+}}
// CHECK-NEXT: 0|FunctionDecl|name=body|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 1|RecordDecl|decl={{[0-9]+}}|tag=struct|complete=1
// CHECK-NEXT: 2|FieldDecl|name=z|decl={{[0-9]+}}
// CHECK-NEXT: 1|FieldDecl|name=q|decl={{[0-9]+}}
// CHECK-NEXT: 1|FieldDecl|name=r|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|decl={{[0-9]+}}|tag=union|complete=1
// CHECK-NEXT: 1|FieldDecl|name=u|decl={{[0-9]+}}
// CHECK-NEXT: 0|FunctionDecl|name=unnamed|decl={{[0-9]+}}
// CHECK-NEXT: 0|VarDecl|name=size|decl={{[0-9]+}}
// CHECK-NEXT: 0|RecordDecl|name=InTypeName|decl={{[0-9]+}}|tag=struct
// CHECK-NOT: {{.}}
