// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What a body cannot have yet is one error where it starts, and is skipped; the statements after it
// are parsed.
// clang-format off
int i, j; typedef int T;
void a01(void) { int x = 1, y[] = {1; 2}; 1 = 2; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void a02(void) { T x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expression is not assignable{{$}}
void a03(void) { struct S { int a; int b; } s; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void a04(void) { __extension__ int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a05(void) { _Static_assert(0, ""); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a06(void) { void g(void) { 3 = 4; } i = 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void a07(void) { for (int x = 0, y = 1; i; j) 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: expression is not assignable{{$}}
void a08(void) { for (__attribute__((unused)) int x; i; j) 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: declarations in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: expression is not assignable{{$}}
void a09(void) { switch (i) { case 1: j = 1; break; default: ; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'switch' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: error: expression is not assignable{{$}}
void a10(void) { switch (i) j = 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'switch' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a11(void) { switch i { } j = 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'switch' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a12(void) { case 1: default: ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: 'default' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expression is not assignable{{$}}
void a13(void) { case i ? 1 : 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a14(void) { case 1 ... 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a15(void) { L: M: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: labels are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: labels are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: expression is not assignable{{$}}
void a16(void) { if (i) L: 1 = 2; else goto L; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: labels are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: 'goto' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: expression is not assignable{{$}}
void a17(void) { __asm__ volatile ("nop" : "=r" (i) : "r" (j)); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'asm' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expression is not assignable{{$}}
void a18(void) { __attribute__((unused)) ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: attributes in a function body are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
void a19(void) { i = ({ int x; x; }); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: statement expressions are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a20(void) { while (i) { goto L; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: 'goto' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a21(void) { if (i) switch (i) { } else 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: 'switch' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: expression is not assignable{{$}}
void a22(void) { case 1 }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' is not supported yet{{$}}
void a23(void) { case }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' is not supported yet{{$}}
void a24(void) { default }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'default' is not supported yet{{$}}
void a25(void) { switch }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'switch' is not supported yet{{$}}
void a26(void) { goto }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'goto' is not supported yet{{$}}
void a27(void) { int }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: declarations in a function body are not supported yet{{$}}
void a28(void) { L: }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: labels are not supported yet{{$}}
void a29(void) { if (i) int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
int kr(a) int a; { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: K&R-style function definitions are not supported yet{{$}}
// CHECK-NEXT: {{^}}END{{$}}
