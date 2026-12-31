// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What follows the first expression of a `for` instead of its `;` is looked at if the expression
// could be parsed, even if converting its value is an error.
// clang-format off
void f1(int b) { register int a[2]; for (a b; b++) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:42: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: expression result unused{{$}}
void f2(int b) { register int a[2]; for (a; b; b++) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: expression result unused{{$}}
void f3(int b) { for (nope b; b; b++) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
// After an error in the initializer of an object the `)` of the `for` is not skipped.
void f4(int b) { for (int k = ) 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: expression is not assignable{{$}}
void f5(int b) { for (int k = b b[1]) 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: expression is not assignable{{$}}
void f6(int b) { for (int k = (1 +), m = ; b; ) 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
