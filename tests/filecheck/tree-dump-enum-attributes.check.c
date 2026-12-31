// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
//
// The attributes of an enumeration that the warnings about a `switch` go by, in the dump of the
// trees; one whose argument is not supported is not there.
#line 1 "t.c"
enum __attribute__((flag_enum, enum_extensibility(open))) Flags { F1 = 1 };
enum __attribute__((enum_extensibility(foo))) Not { N1 };
// CHECK: trees
// CHECK-NEXT: 0|EnumDecl|name=Flags|file=t.c|decl=1|complete=1
// CHECK-NEXT: 1|Attr|name=flag_enum
// CHECK-NEXT: 1|Attr|name=enum_extensibility
// CHECK-NEXT: 1|EnumConstantDecl|name=F1|type=int|decl=2|value=1
// CHECK-NEXT: 0|EnumDecl|name=Not|file=t.c|decl=3|complete=1
// CHECK-NEXT: 1|EnumConstantDecl|name=N1|type=int|decl=4|value=0
// CHECK-NEXT: end|functions=0|declarations=2|nodes=6
