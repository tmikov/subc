// RUN: %subc --target=x86_64-linux-gnu -c -Xsubc-layout-asserts -Xsubc-dump-trees -Xsubc-dump-decls %s | tr '\t' '|' | %filecheck --match-full-lines %s
// RUN: test "$(%subc --target=x86_64-linux-gnu -c -DBAD -Xsubc-dump-trees %s 2>/dev/null | wc -c)" -eq 0
// RUN: { ! %subc --target=x86_64-linux-gnu -c -DBAD -Xsubc-dump-trees -Xsubc-dump-decls %s 2>/dev/null; } | grep -c '^function f ' | grep -x 1
// RUN: test "$(%subc --target=x86_64-linux-gnu -c -Xsubc-token-stream -Xsubc-dump-trees %s | wc -c)" -eq 0
//
// The dump of the trees beside the other outputs, whatever the order of the options: that of the
// declarations comes first, whole, then the trees, then the layout assertions. After an error,
// though it is past the functions, nothing of the trees is written; the declarations are.
#line 1 "t.c"

int before;
int f(void) { return before; }
int between;
void g(void) { ; }
int after;
#ifdef BAD
undeclared bad;
#endif

// CHECK: var before 'int' external tentative {{.*}}
// CHECK-NEXT: function f 'int (void)' external definition {{.*}}
// CHECK-NEXT: {{ +}}compound
// CHECK-NEXT: {{ +}}return before 'int' <LValueToRValue 'int'>
// CHECK-NEXT: var between 'int' external tentative {{.*}}
// CHECK-NEXT: function g 'void (void)' external definition {{.*}}
// CHECK-NEXT: {{ +}}compound
// CHECK-NEXT: {{ +}}null
// CHECK-NEXT: var after 'int' external tentative {{.*}}
// CHECK-NEXT: trees
// CHECK-NEXT: 0|VarDecl|name=before|file=t.c|type=int|decl=1
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=f|file=t.c|type=int (void)|decl=2
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|ReturnStmt
// CHECK-NEXT: 3|ImplicitCastExpr|type=int|category=prvalue|cast=LValueToRValue
// CHECK-NEXT: 4|DeclRefExpr|type=int|category=lvalue|decl=1|declkind=VarDecl|name=before|decltype=int
// CHECK-NEXT: 0|VarDecl|name=between|file=t.c|type=int|decl=3
// CHECK-NEXT: 1|null
// CHECK-NEXT: 0|FunctionDecl|name=g|file=t.c|type=void (void)|decl=4
// CHECK-NEXT: 1|CompoundStmt
// CHECK-NEXT: 2|NullStmt
// CHECK-NEXT: 0|VarDecl|name=after|file=t.c|type=int|decl=5
// CHECK-NEXT: 1|null
// CHECK-NEXT: end|functions=2|declarations=5|nodes=14
// CHECK-NEXT: # 1 "subc-assertions"
