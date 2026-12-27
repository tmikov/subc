// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What Clang drops of the specifiers of an object with automatic storage duration.
// clang-format off
void f1(int n1) { _Thread_local int x1 = n1; _Thread_local const int y1 = 1; static int *p1 = &x1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: '_Thread_local' variables must have global storage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: '_Thread_local' variables must have global storage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:95: error: initializer element is not a compile-time constant{{$}}
void f2(void) { register int x2 __asm__("ebx"); int y2 __asm__("ebx"); static int z2 __asm__("ebx"); auto int w2 __asm__("ebx") = 1; register int v2 __asm__("ebx") = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: ignored asm label 'ebx' on automatic variable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:122: warning: ignored asm label 'ebx' on automatic variable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
