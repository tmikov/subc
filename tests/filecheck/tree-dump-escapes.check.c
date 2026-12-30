// RUN: %subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | tr '\t' '|' | %filecheck --match-full-lines %s
// RUN: test "$(%subc --target=x86_64-linux-gnu -w -fsyntax-only -Xsubc-dump-trees %s | LC_ALL=C tr -d '\t\n -~' | wc -c)" -eq 0
//
// Characters that would break a line of the dump of the trees, or that no reader of it can take as
// they are: a backslash is doubled, a tab, a newline and what is not printable ASCII are `\xHH`.
// The tabs between the parts of a line are shown as `|`. The second run removes the printable
// characters, the tabs and the newlines: nothing is left.
#line 1 "t\\\t\177\377.c"

// The code units of a string are numbers, whatever they are.
char zero[] = "a\0b";
char control[] = "\t\n\\\177";
char high[] = "\xffé";
int wide[] = L"\xffffffffé\0";
// CHECK: trees
// CHECK-NEXT: 0|VarDecl|name=zero|file=t\\\x09\x7f\xff.c|type=char[4]|decl=2
// CHECK-NEXT: 1|StringLiteral|type=char[4]|category=lvalue|units=61 00 62|init=char[4]
// CHECK-NEXT: 0|VarDecl|name=control|file=t\\\x09\x7f\xff.c|type=char[5]|decl=3
// CHECK-NEXT: 1|StringLiteral|type=char[5]|category=lvalue|units=09 0a 5c 7f|init=char[5]
// CHECK-NEXT: 0|VarDecl|name=high|file=t\\\x09\x7f\xff.c|type=char[4]|decl=4
// CHECK-NEXT: 1|StringLiteral|type=char[4]|category=lvalue|units=ff c3 a9|init=char[4]
// CHECK-NEXT: 0|VarDecl|name=wide|file=t\\\x09\x7f\xff.c|type=int[4]|decl=5
// CHECK-NEXT: 1|StringLiteral|type=int[4]|category=lvalue|units=ffffffff e9 00|prefix=L|init=int[4]

// The text of a type: the string in the `typeof` of a statement has the escapes of Clang's
// spelling, whose backslashes are doubled.
void types(void) {
  __typeof__("\0\t\n\\é x") *q;
}
// CHECK-NEXT: 0|FunctionDecl|name=types|file=t\\\x09\x7f\xff.c|type=void (void)|decl=6
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|DeclStmt
// CHECK-NEXT: 3|VarDecl|name=q|type=typeof ("\\000\\t\\n\\\\\\303\\251 x") *|decl=1
// CHECK-NEXT: 4|null

// The argument of an attribute.
int placed __attribute__((section("a b|\t\n\\é")));
// CHECK-NEXT: 0|VarDecl|name=placed|file=t\\\x09\x7f\xff.c|type=int|decl=7
// CHECK-NEXT: 1|null
// CHECK-NEXT: 1|Attr|name=section|argument=a b|\x09\x0a\\\xc3\xa9

// CHECK-NEXT: end|functions=1|declarations=6|nodes=16
// CHECK-NOT: {{.}}
