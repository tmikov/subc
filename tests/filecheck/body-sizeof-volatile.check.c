// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: warning: expression result unused; ' | %filecheck %s

// Clang gives the warning about a value of `volatile void` that is not used again with the operand
// of `sizeof`, whether the bound is constant or not. (So it does the one about the `*`, which subc
// gives once, and which is left out here.)

extern int i;
extern volatile void *vv;
extern void *q;
void f(int n, int (*p)[n]) {
  i = sizeof(int[(*vv, n)]);
  i = sizeof(int[(*vv, 3)]);
  i = sizeof(int[n][(*vv, 3)]);
  (void)(int (*)[(*vv, 3)])q;
  i = _Alignof(int[(*vv, 3)]);
  i = sizeof(p[(*vv, 1)]);
}
// CHECK: {{^}}{{.*}}:[[@LINE-7]]:19: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:19: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:19: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:19: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:22: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:22: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:19: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:21: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:17: warning: expression result unused; assign into a variable to force a volatile load{{$}}
// CHECK-NEXT: {{^}}END{{$}}
