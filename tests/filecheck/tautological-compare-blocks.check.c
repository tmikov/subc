// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warning about a block pointer compared with itself: for `==` and `!=` alone, as the
// others are an error. The diagnostics are Clang 18's.
// clang-format off
void (^b)(void), (^c)(void); struct S { void (^m)(void); } s;
void f(void) { (void)(b == b); (void)(b != b); (void)(b == c); (void)(s.m == s.m); (void)(b == 0); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: warning: self-comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}END{{$}}
