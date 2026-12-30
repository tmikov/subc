// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -pedantic-errors %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What only -pedantic-errors makes an error leaves the program one that can be compiled: what is not
// reached is withheld after it. A warning that is an error by default does not.
// clang-format off
int a[0];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:7: error: zero size arrays are an extension{{$}}
void f1(int n) { ; return; n = n << 41; }
void f2(int n) { n = n << 40;; return; n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: shift count >= width of type{{$}}
void f3(int n) { int *p = n; return; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'; take the address with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: shift count >= width of type{{$}}
void f4(int n) { return; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
