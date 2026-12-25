// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Structures and unions with a member of an incomplete type, an error at its declaration, after which
// the structure is used: the walks over the members of members stop at such a member.
// clang-format off
struct In; union Un;
struct Const { const int a; struct In i; }; extern struct Const c1, c2;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:39: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct In'{{$}}
int const1 = sizeof(c1 = c2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'c1' with const-qualified data member 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:26: note: data member 'a' declared const here{{$}}
struct ConstLast { struct In i[2]; union Un u; struct { union Un v; const int b; } n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: array has incomplete element type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: forward declaration of 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: field has incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:18: note: forward declaration of 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:66: error: field has incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:18: note: forward declaration of 'union Un'{{$}}
extern struct ConstLast l1, l2;
int const2 = sizeof(l1 = l2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: cannot assign to variable 'l1' with nested const-qualified data member 'b'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:79: note: nested data member 'b' declared const here{{$}}
struct NoConst { int a; struct In i; union Un; }; extern struct NoConst n1, n2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:8: note: forward declaration of 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: declaration does not declare anything{{$}}
int const3 = sizeof(n1 = n2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: END
