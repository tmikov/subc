// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Conditions that are constants for Clang and that subc does not compute: a call that only Clang
// folds, or a `long double` that the host has no type of. Control takes one of the two ways out of
// them, so that nothing is said of what is behind one of them; what is said of the rest does not
// depend on it. The diagnostics are Clang 18's.
// clang-format off
unsigned long strlen(const char *); int strcmp(const char *, const char *); struct S { char a[4]; } s; int gi;
extern int ga[9]; void die(void) __attribute__((noreturn));

// Values of the run.
int r01(int n) { if (__builtin_bitreverse8(n)) return 1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:58: warning: non-void function does not return a value in all control paths{{$}}
int r02(void) { while (strlen(s.a)) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: non-void function does not return a value in all control paths{{$}}
int r03(long double d) { if (d > 4.0L) ; else return 1; gi = gi << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: warning: non-void function does not return a value in all control paths{{$}}
int r04(int n) { n = strcmp(s.a, "GET") ? n << 40 : n << 41; return n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: warning: shift count >= width of type{{$}}
int r05(const char *p) { if (strlen(p) && 1) return 1; else if (strcmp("GET", p) || gi) return 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:99: warning: non-void function does not return a value in all control paths{{$}}

// Both ways out of the condition come here.
int b01(int n) { if (__builtin_bitreverse8(1)) n = 1; else n = 2; n = n << 40; if (n) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:97: warning: non-void function does not return a value in all control paths{{$}}
int b02(int n) { if (4.0L > 3.0L) { if (n) return 1; } n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: warning: non-void function does not return a value in all control paths{{$}}
int b03(int n) { n = strlen("four") ? 1 : 2; n = n << 40; (void)(4.0L > 3 && n); (void)(n || strlen("")); return n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:116: warning: shift count >= width of type{{$}}
int b04(int n) { if (n && 4.0L > 3) return 1; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: warning: non-void function does not return a value in all control paths{{$}}
int b05(int n) { if (__builtin_bitreverse8(1) && n) return 1; n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: warning: non-void function does not return a value in all control paths{{$}}
int b06(int n) { while (n) { if (4.0L > 3.0L) ; n = n << 40; } return n << 41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: warning: shift count >= width of type{{$}}
int b07(int n) { do { n = n << 40; } while (__builtin_bitreverse8(0)); return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: shift count >= width of type{{$}}

// What the other operand decides.
int o01(int n) { if (0 && 4.0L > 3) n = n << 40; if (4.0L > 3 || 1) return 1; n = n << 41; }
int o02(int n) { if (strlen("") && 0) return n << 40; else return 1; }

// The way that is not taken.
int f01(void) { if (__builtin_bitreverse8(1)) return 1; }
int f02(void) { while (__builtin_bitreverse8(1)) ; }
int f03(void) { do ; while (4.0L > 3.0L); }
int f04(void) { for (; strlen("four"); ) ; }
int f05(void) { if (!__builtin_bitreverse8(0)) return 1; }
int f06(int n) { if (__builtin_bitreverse8(1) || n) return 1; }
int f07(int n) { if (n || 4.0L > 3) return 1; }
int f08(int n) { if (!(n && strcmp("a", "a"))) return 1; }
int f09(int n) { return __builtin_bitreverse8(1) ? 1 : n << 40; }
int f10(int n) { return __builtin_bitreverse8(1) || n << 40; }
int f11(int n) { return strcmp("a", "a") && n << 40; }
int f12(int n) { return (4.0L > 3) ?: n << 40; }
int f13(int n) { if (n & __builtin_bitreverse8(0)) return n << 40; return 1; }
int f14(int n) { if (4.0L < 3.0L) { n = n << 40; if (n) n = n << 41; } return 1; }
int f15(int n) { a: if (__builtin_bitreverse8(1)) goto a; n = n << 40; }
int f16(void) { const int k = strlen("four"); static const long double d = 4.0L; if (k) return 1; }
int f17(int n) { static const long double d = 4.0L; const int k[2] = {d > 3, 1}; if (k[0]) return 1; }
int f18(void) { if (__builtin_constant_p(strlen("four"))) return 1; }
int f19(void) { __builtin_assume(__builtin_bitreverse8(0)); }
int f20(int n) { while (__builtin_object_size(&ga[n++], __builtin_bitreverse8(0))) ; }
int f21(int n) { if (4.0L > 3.0L ? 1 : n) return 1; }
int f22(int n) { if (strlen("four")) die(); else n = n << 40; }
_Noreturn void f23(void) { while (4.0L > 3) ; }
_Noreturn void f24(void) { if (4.0L > 3) die(); }
int last;
// CHECK-NEXT: {{^}}END{{$}}
