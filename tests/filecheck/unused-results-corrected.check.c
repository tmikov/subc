// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is said of the left operand of a comma waits for the correction of a name in that comma
// alone, and Clang does not ask again: nothing is said then. The diagnostics are Clang 18's.
// clang-format off
struct S { int member; } s, *ps;
int foobar, arr[4], g(int), g2(int, int);

void d01(int n) { g2(foobaz, (n, 1)); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: left operand of comma operator has no effect{{$}}
void d02(int n) { n = foobaz + (n, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: left operand of comma operator has no effect{{$}}
int d03(int n) { return s.membr + (n, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: left operand of comma operator has no effect{{$}}
void d04(int n) { int z = s.membr + (n, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: left operand of comma operator has no effect{{$}}
void d05(int n) { n = s.membr ? (n, 1) : (n, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: left operand of comma operator has no effect{{$}}
void d06(int n) { g2(s.membr, (n, 1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: warning: left operand of comma operator has no effect{{$}}
void d07(int n) { s.membr && (n, g(1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: left operand of comma operator has no effect{{$}}
void d08(int n) { int a[2] = {foobaz, (n, 1)}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: left operand of comma operator has no effect{{$}}
void d09(int n) { if (s.membr == (n, 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: left operand of comma operator has no effect{{$}}
void d10(int n) { while (g(foobaz) + (n, 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-41]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: left operand of comma operator has no effect{{$}}
void d11(int n) { arr[s.membr] = (n, 1) + s.membr + (n, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-48]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:54: warning: left operand of comma operator has no effect{{$}}
void d12(int n) { n = (n, 1) + foobaz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: left operand of comma operator has no effect{{$}}
void d13(int n) { n = (g(n), (n, 1), foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: warning: left operand of comma operator has no effect{{$}}
void d14(int n) { n = (foobaz + (n, 1), 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: left operand of comma operator has no effect{{$}}
void e01(int n) { n = (foobaz, n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:5: note: 'foobar' declared here{{$}}
void e02(int n) { n = (n, foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-67]]:5: note: 'foobar' declared here{{$}}
void e03(int n) { n = (n, 2, foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: left operand of comma operator has no effect{{$}}
void e04(int n) { n = (g(foobaz), 2, 3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-74]]:5: note: 'foobar' declared here{{$}}
void e05(int n) { n = (n, g(1) + s.membr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:16: note: 'member' declared here{{$}}
void e06(int n) { n = (n ? s.membr : 1, n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-81]]:16: note: 'member' declared here{{$}}
void e07(int n) { g(1), n, g(s.membr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:16: note: 'member' declared here{{$}}
void e08(int n) { n = (int){foobaz} + (s.membr, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-86]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:16: note: 'member' declared here{{$}}
// An item of a brace-enclosed list is a place of its own.
void e09(int n) { (int){foobaz}, n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: warning: expression result unused{{$}}
void e10(int n) { n = ((int[]){[0] = s.membr, (n, 1)}, n, foobaz)[&n]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-99]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:48: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:24: warning: left operand of comma operator has no effect{{$}}
// Nothing waits for a name in the operand of `sizeof`, or in one that is not chosen.
void e11(int n) { __builtin_choose_expr(0, foobaz, n), n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-105]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: warning: expression result unused{{$}}
void e12(int n) { __builtin_choose_expr(1, foobaz, n), n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-110]]:5: note: 'foobar' declared here{{$}}
void e13(int n) { sizeof foobaz, n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-113]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: warning: expression result unused{{$}}
void e14(int n) { __builtin_choose_expr(1, n, s.membr), n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-119]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: warning: expression result unused{{$}}
// The names in the parentheses after a cast are corrected before the commas there are made.
void f01(void) { (void)(foobaz, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-124]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: warning: left operand of comma operator has no effect{{$}}
void f02(int n) { (void)(n, 1, foobaz, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-128]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: warning: left operand of comma operator has no effect{{$}}
void f03(int n) { n = foobaz + (int)(n, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-134]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: left operand of comma operator has no effect{{$}}
void f04(int n) { n = (int)(n, foobaz) + (n, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-138]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: left operand of comma operator has no effect{{$}}
void f05(int n) { n = (int)((n, s.membr), 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: no member named 'membr' in 'struct S'; did you mean 'member'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-144]]:16: note: 'member' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: left operand of comma operator has no effect{{$}}
// But after that where `.`, `->` or the arguments of a call follow.
void f06(int n) { n = (int)(foobaz, s).member; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-148]]:5: note: 'foobar' declared here{{$}}
void f07(int n) { n = (int)(n, 1, foobaz, ps)->member; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-151]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: left operand of comma operator has no effect{{$}}
void f08(int n) { n = (int)(foobaz, g)(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-155]]:5: note: 'foobar' declared here{{$}}
void f09(int n) { n = (int)(n, g)(foobaz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-158]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: left operand of comma operator has no effect{{$}}
void f10(int n) { n = (int)(foobaz, &n)[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-162]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: left operand of comma operator has no effect{{$}}
// A type of variable length is built again at the end of `sizeof`, with the corrected name.
void h01(int n) { n = sizeof(int[(foobaz, n)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-167]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: left operand of comma operator has no effect{{$}}
void h02(int n) { n = sizeof(int[(n, 2, foobaz)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-171]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: warning: left operand of comma operator has no effect{{$}}
void h03(int n) { n = sizeof(int[(foobaz == 1, n)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-177]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: use '=' to turn this equality comparison into an assignment{{$}}
void h04(int n) { int a[n][n]; n = sizeof(a[(foobaz, 1)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-182]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: left operand of comma operator has no effect{{$}}
void h05(int n) { n = _Alignof(int[(foobaz, n)]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-186]]:5: note: 'foobar' declared here{{$}}
void h06(int n) { int a[(foobaz, n)]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'foobaz'; did you mean 'foobar'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-189]]:5: note: 'foobar' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
