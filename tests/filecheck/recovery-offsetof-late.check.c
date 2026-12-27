// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The undeclared identifiers in the indexes of a `__builtin_offsetof` of which nothing is left for
// another reason: Clang reports them at the end of the file, without the corrections it has for
// them, but for those of a place in it that has ended.
// clang-format off
int counter; struct T { int a[10]; int b[3][3]; };
// The start of an operator, up to its index.
#define OFF __builtin_offsetof(struct T, a
int e01 = __builtin_offsetof(struct T, nosuch[countr + 1]); int e02 = (1 = 2);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:11: error: no member named 'nosuch' in 'T'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: error: expression is not assignable{{$}}
int e03 = __builtin_offsetof(struct T, a[countr + 2].); int e04 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: error: expression is not assignable{{$}}
int e05 = __builtin_offsetof(struct T, a[countr + 3][(nopexx)]); int e06 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: error: expression is not assignable{{$}}
int e07 = __builtin_offsetof(struct T, a[countr + 4][(cuonter)] 3); int e08 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:82: error: expression is not assignable{{$}}
// With the operator, though not all of it is right.
int e09 = OFF[countr); int e10 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:13: note: expanded from macro 'OFF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:37: error: expression is not assignable{{$}}
int e11 = __builtin_offsetof(struct T, b[1 = 2][countr]); int e12 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: error: expression is not assignable{{$}}
int e13 = __builtin_offsetof(struct T, b[countr][(1 = 2)]); int e14 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: error: expression is not assignable{{$}}
// The end of the file.
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:47: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:42: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:42: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:42: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
