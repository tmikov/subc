// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The undeclared identifiers in the indexes of `__builtin_offsetof`: each is reported once, and
// where Clang reports it. `counter` is what `countr` and `cuonter` are corrected to; nothing is
// like `nopexx` or `zzyyww`.
// clang-format off
int counter; struct T { int a[10]; }; int garr[4]; int func(int); int func2(int, int);
// The start of an operator, up to its index.
#define OFF __builtin_offsetof(struct T, a
// An inner operator does not report what waits in the outer one; that ends the wait of both.
int a01 = OFF[countr + OFF[(nopexx)])]); int a02 = (1 = 2);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: expression is not assignable{{$}}
int a03 = OFF[countr + OFF[cuonter]) + (1 = 2)]); int a04 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: error: expression is not assignable{{$}}
int a05 = OFF[countr + OFF[(cuonter) + OFF[(nopexx) + countr])])]); int a06 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:82: error: expression is not assignable{{$}}
int a07 = OFF[OFF[countr]) + OFF[cuonter])]); int a08 = OFF[countr]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:13: note: expanded from macro 'OFF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:61: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:57: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:13: note: expanded from macro 'OFF'{{$}}
// Parentheses, subscripts and calls report what is in them, corrected or not, and nothing else.
int b01 = OFF[(countr) + (1 = 2)]); int b02 = OFF[countr + (cuonter) + (1 = 2)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:75: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:51: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:5: note: 'counter' declared here{{$}}
int b03 = OFF[countr + garr[cuonter]]); int b04 = OFF[countr + (nopexx)]); int b05 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:13: note: expanded from macro 'OFF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:65: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:55: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:89: error: expression is not assignable{{$}}
// Where nothing is left of an operand, the others are reported with it.
int c01 = OFF[(nopexx) + cuonter]); int c02 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: expression is not assignable{{$}}
int c03 = OFF[countr * 2 + (nopexx) * cuonter + countr]); int c04 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:49: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:72: error: expression is not assignable{{$}}
int c05 = OFF[countr ? (nopexx) : cuonter]); int c06 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: error: expression is not assignable{{$}}
int c07 = OFF[(nopexx) ? countr : cuonter]); int c08 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: error: expression is not assignable{{$}}
int c09 = OFF[countr ? cuonter : (nopexx)]); int c10 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: error: expression is not assignable{{$}}
int c11 = OFF[func2(countr, (nopexx)) + cuonter]); int c12 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-96]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: use of undeclared identifier 'cuonter'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:65: error: expression is not assignable{{$}}
int c13 = OFF[func(countr)[(nopexx)]]); int c14 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-103]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: error: expression is not assignable{{$}}
int c15 = OFF[func2(countr, 1 + (1 = ))]); int c16 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-108]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: expression is not assignable{{$}}
int c17 = OFF[countr = (nopexx)]); int c18 = OFF[countr ?: (nopexx)]); int c19 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-113]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-116]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:85: error: expression is not assignable{{$}}
enum { d01 = OFF[(nopexx) + zzyyww]) }; int d02[OFF[(nopexx) + countr]) + 1]; int d03 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'zzyyww'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-123]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:92: error: expression is not assignable{{$}}
int d04[] = {OFF[-(nopexx) + countr]), 1}; int d05 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'nopexx'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-128]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
