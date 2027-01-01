// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang passes over what is in a macro for the side effects of an operand that is not evaluated: a
// conditional operator is where it starts, not where its `?` is, and a subscript where its array
// is. The diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
int n, a[4];
#define K 300
#define ID(x) x
#define Q ?
#define PP n++
#define LB [
#define A a
void a01(void) { (void)sizeof(K ?: (n++)); }
void a02(void) { (void)sizeof(300 ?: (n++)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a03(void) { (void)sizeof(K ? n : (n++)); }
void a04(void) { (void)sizeof(ID(n) ? n : (n++)); }
void a05(void) { (void)sizeof(K + n++); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a06(void) { (void)sizeof(n++ + K); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a07(void) { (void)sizeof(n ?: PP); }
void a08(void) { (void)sizeof(PP); }
void a09(void) { (void)sizeof((K ?: (n++))); }
void a10(void) { (void)sizeof(-(K ?: (n++))); }
void a11(void) { (void)_Generic(K ?: (n++), int: 1); }
void a12(void) { __typeof__(K ?: (n++)) k; (void)k; }
void a13(void) { __typeof__(n Q n : (n++)) k; (void)k; }
void a14(void) { (void)_Alignof(K ?: n++); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
void a15(void) { (void)sizeof(A[n++]); }
void a16(void) { (void)sizeof((n++)[A]); }
void a17(void) { (void)sizeof(K ? 1 : 2); }
void a18(void) { (void)sizeof(n Q n : (n++)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a19(void) { (void)sizeof(n Q : (n++)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a20(void) { (void)_Generic(n Q n : (n++), int: 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a21(void) { (void)sizeof(a LB n++]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void a22(void) { (void)sizeof(n++ LB a]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: END
