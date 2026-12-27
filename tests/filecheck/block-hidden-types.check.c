// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The type of a declaration that a name without linkage hides, or of a closed block, is not that of
// another one in a block (C11 6.2.7p4).
// clang-format off
extern int a1[3]; void f1(void) { int a1; { extern int a1[]; (void)sizeof(a1); } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:74: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
extern int a2[3]; void f2(void) { { extern int a2[]; (void)sizeof(a2); } }
extern int a3[3]; void f3(void) { typedef int a3; { extern int a3[]; (void)sizeof(a3); a3[1] = 0; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
int g4(); int g4(int); void f4(void) { int g4; { int g4(); g4(1, 2); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:15: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: warning: passing arguments to 'g4' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
int g5(int); void f5(void) { { int g5(); g5(1, 2); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: conflicting prototype is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: note: 'g5' declared here{{$}}
void f6(int a6) { { extern int a6[4]; } { extern int a6[]; (void)sizeof(a6); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
extern int a7[]; void f7(void) { int a7; { extern int a7[3]; { extern int a7[]; (void)sizeof(a7); } } } int b7 = sizeof(a7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:120: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
