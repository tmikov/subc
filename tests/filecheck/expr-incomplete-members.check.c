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
struct Anonymous { int a; union Un }; extern struct Anonymous a, *pa;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: field has incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:18: note: forward declaration of 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: warning: expected ';' at end of declaration list{{$}}
int find1 = sizeof(a.v);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: no member named 'v' in 'struct Anonymous'{{$}}
int find2 = sizeof(a.a);
int find3 = sizeof(pa->aa);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: no member named 'aa' in 'struct Anonymous'{{$}}
int find4 = __builtin_offsetof(struct Anonymous, v);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: no member named 'v' in 'Anonymous'{{$}}
struct Anonymous find5 = { .v = 1 };
struct Nested { struct { struct { struct In } }; int last; }; extern struct Nested n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:8: note: forward declaration of 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: warning: expected ';' at end of declaration list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: warning: expected ';' at end of declaration list{{$}}
int find6 = sizeof(n.v);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: no member named 'v' in 'struct Nested'{{$}}
int find7 = sizeof(n.last);
struct Nested find8 = { .v = 1 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: field designator 'v' does not refer to any field in type 'struct Nested'{{$}}
int offset1 = __builtin_offsetof(struct NoConst, i.a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: offsetof of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:8: note: forward declaration of 'struct In'{{$}}
int offset2 = __builtin_offsetof(struct ConstLast, i[1].a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: offsetof requires array type, 'int' invalid{{$}}
struct Element { int a; }; struct Flexible { int n; struct Element f[]; };
int offset3 = __builtin_offsetof(struct Flexible, f.a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: offsetof of incomplete type 'struct Element[]'{{$}}
int offset4 = __builtin_offsetof(struct Flexible, f[1].a);
int offset5 = __builtin_offsetof(struct Flexible, n.a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: offsetof requires struct, union, or class type, 'int' invalid{{$}}
// CHECK-NEXT: END
