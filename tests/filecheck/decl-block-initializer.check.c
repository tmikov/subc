// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// A block literal, a form that is not supported yet, in an initializer: it is reported and the rest
// of the initializer is skipped, but the object stays a valid definition, whose uses are checked.
// clang-format off
int a = ^{ return 1; }() + 1 2, b = 3 4;
char *p = &a;
int a;
int a = 5;

// CHECK: {{.*}}.c:6:9: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:6:38: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:7:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'int *'
// CHECK-NEXT: {{.*}}.c:9:5: error: redefinition of 'a'
// CHECK-NEXT: {{.*}}.c:6:5: note: previous definition is here
// CHECK-NOT: {{.}}
