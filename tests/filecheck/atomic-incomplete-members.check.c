// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Structures with a member of an atomic type of an incomplete type, an error at its declaration, and
// atomic structures with a member of an incomplete type: the walks over members stop at them.
// clang-format off
struct In; union Un;
struct Const { const int a; _Atomic struct In i; }; extern struct Const c1, c2;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:47: error: field has incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct In'{{$}}
int const1 = sizeof(c1 = c2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'c1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:26: note: data member 'a' declared const here{{$}}
int offset1 = __builtin_offsetof(struct Const, i.a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: offsetof of incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: forward declaration of 'struct In'{{$}}
struct Plain { int a; union Un }; extern _Atomic struct Plain p1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: field has incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:18: note: forward declaration of 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: warning: expected ';' at end of declaration list{{$}}
int find1 = sizeof(p1.v);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: no member named 'v' in 'struct Plain'{{$}}
int find2 = sizeof(p1.a);
// CHECK-NEXT: END
