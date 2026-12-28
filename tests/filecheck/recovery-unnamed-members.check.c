// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A member that an error leaves without a name is not an anonymous member: the names of its type
// are not found through it, nor suggested, also if its type is the one being defined.
// clang-format off
struct A { int foo; };
struct B { int u; struct A ) n; } b;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ';' at end of declaration list{{$}}
int b1 = sizeof(b.foo), b2 = sizeof(b.fop), b3 = __builtin_offsetof(struct B, foo);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: no member named 'foo' in 'struct B'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: no member named 'fop' in 'struct B'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: no member named 'foo' in 'B'{{$}}
struct C { int u; struct A : 3; } c;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: anonymous bit-field has non-integral type 'struct A'{{$}}
int c1 = sizeof(c.foo);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: no member named 'foo' in 'struct C'{{$}}
struct D { int u; struct D ) n; } d;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: field has incomplete type 'struct D'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: definition of 'struct D' is not complete until the closing '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: expected ';' at end of declaration list{{$}}
int d1 = sizeof(d.n), d2 = sizeof(d.uu), d3 = __builtin_offsetof(struct D, n);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: no member named 'n' in 'struct D'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: no member named 'uu' in 'struct D'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: no member named 'n' in 'D'{{$}}
struct E { int u; struct { int v; } ) n; } e;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected member name or ';' after declaration specifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected ';' at end of declaration list{{$}}
int e1 = sizeof(e.v);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: no member named 'v' in 'struct E'{{$}}
// The names of a real one are.
struct F { int u; struct { int bar; }; } f;
int f1 = sizeof(f.bar), f2 = sizeof(f.baz);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: no member named 'baz' in 'struct F'; did you mean 'bar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: 'bar' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
