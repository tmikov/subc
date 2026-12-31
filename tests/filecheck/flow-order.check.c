// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// At the closing brace: the labels that are not there, that the definition has no prototype, the
// jumps, and then what waited.
// clang-format off
void f1();
void f1(n) int n; { return; n = n << 40; goto L; goto M; { int a[n]; M:; } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:47: error: use of undeclared label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:35: warning: shift count >= width of type{{$}}
void f2(n) int n; { n = n << 40; n = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: warning: shift count >= width of type{{$}}
void f3(int n) { goto M; { int a[n]; M: n = n << 40; } goto L; n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: use of undeclared label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
