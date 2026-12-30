// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang gives no warning about what an expression does when it runs where control never comes. In
// each line one is given that is in reach, `n << 40`, and beside it what is not is `n << 41`.
// clang-format off
void die(void) __attribute__((noreturn)); int g(int), arr[4];
enum E { A, B };

// Each kind of warning that waits.
void a01(int n) { n = n << 40; return; n = n << 41; n = n >> -1; n = -1 << 1; n = n / 0; n %= 0; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: warning: shift count >= width of type{{$}}
void a02(int n) { arr[4] = n; return; arr[5] = n; arr[-1] = n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: array index 4 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:43: note: array 'arr' declared here{{$}}
void a03(int n, char c, float f) { c = 300; return; c = 301; f = 16777217; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
void a04(int n) { n, g(1); return; n, g(2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: left operand of comma operator has no effect{{$}}
void a05(int n, __builtin_va_list ap) { __builtin_va_arg(ap, char); return; __builtin_va_arg(ap, short); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: second argument to 'va_arg' is of promotable type 'char'; this va_arg has undefined behavior because arguments will be promoted to 'int'{{$}}
void a06(int n) { n = __atomic_load_n((int *)0, 0); return; n = __atomic_load_n((int *)0, 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: null passed to a callee that requires a non-null argument{{$}}
// One that does not wait is given.
void a07(int n) { return; n = 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}

// What ends the way: jumps, calls, loops without an end, conditions known before they run.
void b01(int n) { goto L; n = n << 41; L: n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: shift count >= width of type{{$}}
void b02(int n) { while (n) { break; n = n << 41; } for (;; n = n << 41) { n = n << 40; break; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: warning: shift count >= width of type{{$}}
void b03(int n) { n = n << 40; die(); n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: shift count >= width of type{{$}}
void b04(int n) { if (n) die(); else return; n = n << 41; }
void b05(int n) { if (n) die(); else n = n << 40; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: warning: shift count >= width of type{{$}}
void b06(int n) { while (1) n = n << 40; n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: shift count >= width of type{{$}}
void b07(int n) { while (1) if (n) break; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: shift count >= width of type{{$}}
void b08(int n) { if (0) n = n << 41; else n = n << 40; if (1) return; n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: shift count >= width of type{{$}}
void b09(int n) { if (sizeof(int) == 8) n = n << 41; if (sizeof(int) == 4) n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: warning: shift count >= width of type{{$}}
void b10(int n) { n = 1 ? n << 40 : n << 41; n = 0 ? n << 41 : n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: warning: shift count >= width of type{{$}}
void b11(int n) { do { continue; n = n << 41; } while (n << 40); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: shift count >= width of type{{$}}
void b12(int n) { switch (n) { n = n << 41; case 1: n = n << 40; break; n = n << 41; default:; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: shift count >= width of type{{$}}
void b13(int n) { switch (2) { case 1: n = n << 41; case 2: n = n << 40; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: shift count >= width of type{{$}}
int b14(enum E e, int n) { switch (e) { case A: return n << 40; case B: return 1; } return n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: shift count >= width of type{{$}}

// The operands of `&&` and `||`, and of an assignment, whose right side runs first.
void c01(int n) { (void)(0 && n << 41); (void)(1 && n << 40); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: shift count >= width of type{{$}}
void c02(int n) { (void)(1 || n << 41); (void)(0 || n << 40); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: shift count >= width of type{{$}}
void c03(int n) { if (n && !n) n = n << 41; else n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: shift count >= width of type{{$}}
void c04(int n) { if (n == 1 && n == 2) n = n << 41; if (n < 1 || n > 2) n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: warning: shift count >= width of type{{$}}
void c05(int n) { if (n || (die(), 1)) n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: shift count >= width of type{{$}}
void c06(int n) { if (n && (die(), 1)) n = n << 41; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: shift count >= width of type{{$}}
void c07(int n) { arr[n << 41] = (die(), 1); }
void c08(int n) { arr[n << 40] += (die(), n << 41); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: shift count >= width of type{{$}}

// Brought back by a jump to what is above it.
void d01(int n) { goto M; L: n = n << 40; return; M: n = n << 40; goto L; n = n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: warning: shift count >= width of type{{$}}
void d02(int n) { goto M; for (; n; n = n << 40) { n = n << 40; M:; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: shift count >= width of type{{$}}
void d03(int n) { goto M; { A: goto B; B: n = n << 40; return; C: n = n << 41; } M: goto A; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: shift count >= width of type{{$}}

// Reached in one place of a shared initializer; what is not run at all.
void e01(int n) { int a[3] = {[0 ... 2] = n << 40}; return; int b[3] = {[0 ... 2] = n << 41}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: shift count >= width of type{{$}}
void e02(int n) { n = _Generic(n, int: n << 40, default: n << 41); return; n = _Generic(n, int: n << 41); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: warning: shift count >= width of type{{$}}
void e03(int n) { (void)sizeof(int[n << 40]); return; (void)sizeof(int[n << 41]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: shift count >= width of type{{$}}
// Clang's graph does not have the bounds of what is no array: this one is given.
void e04(int n) { return; (void)sizeof(int (*)[n << 40]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}END{{$}}
