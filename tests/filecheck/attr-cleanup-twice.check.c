// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls -Xsubc-dump-trees %s | tr '\t' '|' | grep -E 'cleanup[|=]|name=(first|second)' | %filecheck --match-full-lines %s
//
// Two `cleanup` attributes on one object: Clang calls the function of the first one, wherever they
// are written, and its AST has an attribute with a function of its own for each.

void first(int *), second(int *);
// clang-format off
void f(void) {
  int a __attribute__((cleanup(first), cleanup(second)));
  __attribute__((cleanup(first))) int b __attribute__((cleanup(second)));
  int __attribute__((cleanup(second))) c __attribute__((cleanup(first))), d;
  int e __attribute__((cleanup(second))) __attribute__((unused, cleanup(first)));
}
// CHECK: {{ +}}var a 'int' none definition cleanup=first 9:7 size=4 align=4
// CHECK-NEXT: {{ +}}var b 'int' none definition cleanup=first 10:39 size=4 align=4
// CHECK-NEXT: {{ +}}var c 'int' none definition cleanup=second 11:40 size=4 align=4
// CHECK-NEXT: {{ +}}var d 'int' none definition cleanup=second 11:75 size=4 align=4
// CHECK-NEXT: {{ +}}var e 'int' none definition cleanup=second 12:7 size=4 align=4
// CHECK-NEXT: 0|FunctionDecl|name=first|file={{.*}}|type=void (int *)|decl=2
// CHECK-NEXT: 0|FunctionDecl|name=second|file={{.*}}|type=void (int *)|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=first|decl=2
// CHECK-NEXT: 4|Attr|name=cleanup|function=second|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=first|decl=2
// CHECK-NEXT: 4|Attr|name=cleanup|function=second|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=second|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=first|decl=2
// CHECK-NEXT: 4|Attr|name=cleanup|function=second|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=second|decl=3
// CHECK-NEXT: 4|Attr|name=cleanup|function=first|decl=2
// CHECK-NOT: {{.}}
