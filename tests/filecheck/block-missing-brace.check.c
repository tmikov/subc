// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A missing `}` makes the functions after it nested ones: one error for each, its body skipped;
// what is declared between them is checked.
// clang-format off
int before(void) { 1 = 2; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
void open(int i) { if (i) { i = 1;
int first(void) { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: function definition is not allowed here{{$}}
static int x = zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'zz'{{$}}
struct S { int a; } s;
void second(int a) { undeclared; { a = 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: function definition is not allowed here{{$}}
int third(void);
int fourth(void) { return first() + third() + s.b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: function definition is not allowed here{{$}}
// CHECK-NEXT: {{^}}{{.*}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:27: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:18: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
