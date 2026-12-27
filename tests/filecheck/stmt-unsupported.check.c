// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What a body cannot have yet is one error where it starts, and is skipped; the other statements
// are parsed, and have the diagnostics of Clang.
// clang-format off
int i, j; typedef int T;
void a09(void) { switch (i) { case 1: j = 1; break; default: ; } 1 = 2; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:68: error: expression is not assignable{{$}}
void a10(void) { switch (i) j = 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expression is not assignable{{$}}
void a11(void) { switch i { } j = 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'switch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a12(void) { case 1: default: ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: 'default' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expression is not assignable{{$}}
void a13(void) { case i ? 1 : 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a14(void) { case 1 ... 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: ranges of 'case' are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a15(void) { L: M: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
void a16(void) { if (i) L: 1 = 2; else goto L; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void a17(void) { __asm__ volatile ("nop" : "=r" (i) : "r" (j)); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'asm' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expression is not assignable{{$}}
void a18(void) { __attribute__((unused)) ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: attributes on a statement are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
void a19(void) { i = ({ int x; x; }); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: statement expressions are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a20(void) { while (i) { goto L; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared label 'L'{{$}}
void a21(void) { if (i) switch (i) { } else 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: expression is not assignable{{$}}
void a22(void) { case 1 }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: expected statement{{$}}
void a23(void) { case }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: expected statement{{$}}
void a24(void) { default }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ':' after 'default'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: 'default' statement not in switch statement{{$}}
void a25(void) { switch ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'switch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a26(void) { goto }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier{{$}}
void a28(void) { L: }
void a29(void) { if (i) int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a30(void) { if (i) __attribute__((unused)) j = 2; else 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: attributes on a statement are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: expression is not assignable{{$}}
int kr(a) int a; { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: K&R-style function definitions are not supported yet{{$}}
// CHECK-NEXT: {{^}}END{{$}}
