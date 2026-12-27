// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What a body cannot have yet is one error where it starts, and is skipped; the statements after it
// are parsed.
// clang-format off
int i, j; typedef int T;
void a09(void) { switch (i) { case 1: j = 1; break; default: ; } 1 = 2; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'switch' is not supported yet{{$}}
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
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: attributes on a statement are not supported yet{{$}}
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
void a28(void) { L: }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: labels are not supported yet{{$}}
void a29(void) { if (i) int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a30(void) { if (i) __attribute__((unused)) j = 2; else 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: attributes on a statement are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: expression is not assignable{{$}}
void a31(void) { int a[i], b = zz; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variable length arrays are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expression is not assignable{{$}}
void a32(void) { typedef int A[i]; int (*p)[i]; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length arrays are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: variable length arrays are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not assignable{{$}}
void a33(void) { int a[i / 0]; a[zz]; int b[(int)sizeof(int[j / 0])]; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: variable length arrays are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: variable length arrays are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: error: expression is not assignable{{$}}
int kr(a) int a; { 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: K&R-style function definitions are not supported yet{{$}}
// CHECK-NEXT: {{^}}END{{$}}
