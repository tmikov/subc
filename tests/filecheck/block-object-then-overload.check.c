// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// An overloadable function after an object of a closed block is not the object: an error here, as it
// is without the attribute. Clang 18 says nothing.
// clang-format off
void f1(void) { extern int a; }
int a(int) __attribute__((overloadable));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:5: error: redefinition of 'a' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: previous definition is here{{$}}
void f2(void) { extern int b; }
void f3(void) { int b(int) __attribute__((overloadable)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: redefinition of 'b' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
