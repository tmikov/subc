// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The type written after the name of an enumeration, as it is spelled, without its qualifiers, on
// each declaration of it. The tabs are shown as `|`.
#line 1 "t.c"
typedef unsigned char Byte;
enum Plain { P };
enum Named : Byte { N = 255 };
enum Forward : const short;
enum Forward : short { F };
enum : __typeof__(1ul) { A };
// CHECK: trees
// CHECK-NEXT: 0|TypedefDecl|name=Byte|file=t.c|type=unsigned char|decl=1
// CHECK-NEXT: 0|EnumDecl|name=Plain|file=t.c|decl=2|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=P|type=int|decl=3|value=0
// CHECK-NEXT: 0|EnumDecl|name=Named|file=t.c|decl=4|underlying=Byte|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=N|type=Byte|desugared=unsigned char|decl=5|value=255
// CHECK-NEXT: 0|EnumDecl|name=Forward|file=t.c|decl=6|underlying=short
// CHECK-NEXT: 0|EnumDecl|name=Forward|file=t.c|decl=6|previous=1|underlying=short|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=F|type=short|decl=7|value=0
// CHECK-NEXT: 0|EnumDecl|file=t.c|type=enum (unnamed enum at t.c:6:1)|decl=8|underlying=typeof (1UL)|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=A|type=typeof (1UL)|desugared=unsigned long|decl=9|value=0
// CHECK-NEXT: end|functions=0|declarations=6|nodes=10
