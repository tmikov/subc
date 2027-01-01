// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Nothing is said of the value of an expression with an error in it; of one next to it, as without
// the error. The diagnostics are Clang 18's.
// clang-format off
struct S { int member; } s, *ps; struct A { int m[4]; }; struct Rec; extern struct Rec rec;
int i, foobar, arr[4], g(int), must(void) __attribute__((warn_unused_result));

void a01(void) { -g(1, 2); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: 'g' declared here{{$}}
void a02(void) { g(1, 2) == 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:24: note: 'g' declared here{{$}}
void a03(void) { g(1, 2), 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:24: note: 'g' declared here{{$}}
void a04(void) { 1, g(1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:24: note: 'g' declared here{{$}}
void a05(void) { i && zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a06(void) { i ? 1 : zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a07(void) { sizeof(zzzzzzzz) + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a08(void) { (int){zzzzzzzz}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a09(void) { i; zzzzzzzz; must(); i + 1; i == 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: ignoring return value of function declared with 'warn_unused_result' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: warning: expression result unused{{$}}
void a10(void) { must(zzzzzzzz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'zzzzzzzz'{{$}}
void a11(void) { (long)zzzzzzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'zzzzzzzz'{{$}}
// These errors leave an expression as it would be without them.
void a12(void) { 1 + noSuchFunction(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: call to undeclared function 'noSuchFunction'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: expression result unused{{$}}
void a13(void) { rec; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: incomplete type 'struct Rec' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:65: note: forward declaration of 'struct Rec'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: expression result unused{{$}}

// A name that is corrected: Clang makes the correction after it has asked for the value of the
// statement, but for the first name of the statement, and at the end of parentheses and brackets.
void b01(void) { 1 + foobaz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:8: note: 'foobar' declared here{{$}}
void b02(void) { foobaz + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: expression result unused{{$}}
void b03(void) { -foobaz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:8: note: 'foobar' declared here{{$}}
void b04(void) { 1 + (foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: expression result unused{{$}}
void b05(void) { 1 + arr[foobaz]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: expression result unused{{$}}
void b06(void) { 1 + g(foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:8: note: 'foobar' declared here{{$}}
void b07(void) { 1 + s.membr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:16: note: 'member' declared here{{$}}
void b08(void) { 1 + (ps->membr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: expression result unused{{$}}
void b09(void) { 1, foobaz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-74]]:8: note: 'foobar' declared here{{$}}
void b10(void) { foobaz, 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: warning: expression result unused{{$}}
void b11(void) { 1, (foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: warning: expression result unused{{$}}
void b12(void) { (foobaz, 1), 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: warning: expression result unused{{$}}
void b13(void) { 1 + __builtin_offsetof(struct A, m[(1, foobaz)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: warning: expression result unused{{$}}
// In a `for` it is made before in the first clause, but the operands of a comma are not asked
// again.
void c01(void) { for (1 + foobaz; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: expression result unused{{$}}
void c02(void) { for (1, foobaz; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-102]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: expression result unused{{$}}
void c03(void) { for ( ; ; 1 + foobaz) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-106]]:8: note: 'foobar' declared here{{$}}
void c04(void) { for ( ; ; foobaz) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-109]]:8: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
