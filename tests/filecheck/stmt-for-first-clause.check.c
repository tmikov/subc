// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What follows the first expression of a `for` instead of its `;` is looked at if the expression
// could be parsed, even if converting its value is an error.
// clang-format off
void f1(int b) { register int a[2]; for (a b; b++) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:42: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expected ';' in 'for' statement specifier{{$}}
void f2(int b) { register int a[2]; for (a; b; b++) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: address of register variable requested{{$}}
void f3(int b) { for (nope b; b; b++) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
