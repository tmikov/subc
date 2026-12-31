// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// After an error no function is analysed, and each warning is given, reached or not; those before it
// were judged at the end of their functions.
// clang-format off
void f1(int n) { n = n << 40; return; n = n << 41; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: warning: shift count >= width of type{{$}}
void f2(int n) { return; n = n << 40; n = nowhere; if (0) n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'nowhere'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: shift count >= width of type{{$}}
void f3(int n) { return; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
