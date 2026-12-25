// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -pedantic-errors %s 2>&1; } | grep -E '^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 -pedantic-errors %s 2>&1; } | grep -E '^[^ ]+: (error|warning|note): ' | %filecheck %s

// Extension warnings that `-pedantic-errors` makes errors do not make an expression an error: the
// syntax errors after one that uses an invalid declaration are reported all the same.
// clang-format off
int x[-1];
int a1[] = {[x ... 2] = 1 2};
int a2[] = {[x] 1 2};
int a3 = _Generic(int, int: x) 5;

// CHECK: {{.*}}.c:7:7: error: 'x' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:8:16: error: use of GNU array range extension
// CHECK-NEXT: {{.*}}.c:8:27: error: expected '}'
// CHECK-NEXT: {{.*}}.c:8:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:9:17: error: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:9:19: error: expected '}'
// CHECK-NEXT: {{.*}}.c:9:12: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:10:19: error: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:10:31: error: expected ';' after top level declarator
// CHECK-NOT: {{.}}
