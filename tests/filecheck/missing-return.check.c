// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Whether control comes to the end of a function that returns a value, or of one that does not
// return. The warnings are Clang's; where a line has none after it, none is given.
// clang-format off
typedef void NR(void) __attribute__((noreturn));
void die(void) __attribute__((noreturn)); int dii(int) __attribute__((noreturn)); extern NR *nrp;
void exit(int); void abort(void); void plain(void); int g(int);
void assert_fail(const char *) __attribute__((noreturn));
#define ASSERT(e) ((e) ? (void)0 : assert_fail(#e))
enum E { A, B, C };

// No `return` that is reached: on every way.
int a01(void) { }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: warning: non-void function does not return a value{{$}}
int a02(int n) { ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: non-void function does not return a value{{$}}
int a03(int n) { while (1) if (n) break; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: non-void function does not return a value{{$}}
int a04(int n) { for (; 1;) if (n) goto L; L:; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: non-void function does not return a value{{$}}
int a05(int n) { __builtin_assume(n > 0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: non-void function does not return a value{{$}}
int a06(int n) { (void)sizeof(dii(1)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: non-void function does not return a value{{$}}
int a07(int n) { while (0) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: non-void function does not return a value{{$}}
int a08(int n) { goto L; return 1; L:; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: non-void function does not return a value{{$}}
int a09(int n) { goto L; die(); L:; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: non-void function does not return a value{{$}}
int a10(int n) { plain(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: non-void function does not return a value{{$}}
int a11(int n) { void (*p)(void) = die; p(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: non-void function does not return a value{{$}}
int a12(int n) { switch (n) { return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: non-void function does not return a value{{$}}
int a13(int n) { if (sizeof(int) == 8) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: non-void function does not return a value{{$}}

// A `return`, or a call that does not return, is reached: on some.
int b01(int n) { if (n) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: non-void function does not return a value in all control paths{{$}}
int b02(int n) { if (n) die(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: non-void function does not return a value in all control paths{{$}}
int b03(int n) { goto M; L: return 1; M: if (n) goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: non-void function does not return a value in all control paths{{$}}
int b04(int n) { n = n || dii(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: non-void function does not return a value in all control paths{{$}}
int b05(int n) { n = n ? 1 : dii(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: non-void function does not return a value in all control paths{{$}}
int b06(int n) { if (n) { __builtin_unreachable(); } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: warning: non-void function does not return a value in all control paths{{$}}
int b07(int n) { do { if (n) continue; return 1; } while (0); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: warning: non-void function does not return a value in all control paths{{$}}
int b08(int n) { switch (n) { case 1: break; default: return 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: non-void function does not return a value in all control paths{{$}}
int b09(int n) { switch (n) { case 1: return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: non-void function does not return a value in all control paths{{$}}
int b10(int n) { ASSERT(n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-void function does not return a value in all control paths{{$}}
int b11(int n) { if (n) return 1; else if (n + 1) return 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: non-void function does not return a value in all control paths{{$}}
int b12(int n) { for (; n; --n) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: non-void function does not return a value in all control paths{{$}}

// The end is not reached.
int c01(int n) { while (1) switch (n) { case 1: break; } }
int c02(int n) { do { } while (1); }
int c03(int n) { L: goto L; }
int c04(int n) { while (exit(1), 1) ; }
int c05(int n) { while (die(), n) ; }
int c06(int n) { n = g(dii(1)) + g(2); }
int c07(int n) { int a[dii(1)]; }
int c08(int n) { n = n ? dii(1) : dii(2); }
int c09(int n) { n = 1 && dii(2); }
int c10(int n) { ASSERT(0); }
int c11(int n) { ((0) ? (void)0 : die()); }
int c12(int n) { switch (1) { case 1: return 1; } }
int c13(int n) { switch (n) { while (1) { default:; } } }
int c14(int n) { __builtin_assume(0 && n); }
int c15(int n) { for (;;) { if (n) return 1; ++n; } }
int c16(enum E e) { switch (e) { case A: return 1; case B: return 2; case C: return 3; } }
int c17(int n) { if (sizeof(int) == 4) return 1; else return 2; }
int c18(int n) { if (sizeof(int) == 4) return 1; }
int c19(int n) { do { return 1; } while (0); }
int c20(int n) { nrp(); }
int c21(int n) { (*nrp)(); }
int c22(int n) { ((NR *)plain)(); }
int c23(int n) { exit(1); }
int c24(int n) { abort(); }
int c25(int n) { __builtin_trap(); }
int c26(int n) { if (n) return 1; else return 2; }
int c27(int n) { if (n) return 1; goto L; L: { return 2; } }
int c28(int n) { switch (n) { case 1: return 1; default: return 2; } }
int c29(int n) { L: return 1; goto L; }
int c30(int n) { { ; return n; } }

// What returns a value: any type but `void`, qualified or named otherwise.
struct S { int m; } d01(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: non-void function does not return a value{{$}}
int (*d02(void))[3] { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: non-void function does not return a value{{$}}
_Complex double d03(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-void function does not return a value{{$}}
_Atomic int d04(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: non-void function does not return a value{{$}}
void (*d05(void))(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: non-void function does not return a value{{$}}
void *d06(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: non-void function does not return a value{{$}}
typedef void V; typedef int I;
V d07(void) { }
I d08(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: non-void function does not return a value{{$}}
void d09(void) { }
static inline int d10(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: non-void function does not return a value{{$}}
extern inline int d11(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: non-void function does not return a value{{$}}
int d12(void)
{
  if (g(1))
    return 1;
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: warning: non-void function does not return a value in all control paths{{$}}

// `main` returns 0; nothing else has the name.
int main(int argc, char **argv) { if (argc) return 1; }
int e01(void) { int main(int, char **); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: non-void function does not return a value{{$}}

// The place of the `}`, of a macro too, or written as a digraph.
int f01(void) <% %>
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: non-void function does not return a value{{$}}
#define BODY { }
int f02(void) BODY
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: expanded from macro 'BODY'{{$}}
#define FUNCTION(name) int name(void) { }
FUNCTION(f03)
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: note: expanded from macro 'FUNCTION'{{$}}

// Declared not to return, in any way and place; at a `return` it is said at once, reached or not.
_Noreturn void g01(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: function declared 'noreturn' should not return{{$}}
__attribute__((noreturn)) void g02(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: function declared 'noreturn' should not return{{$}}
extern NR g03; void g03(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: function declared 'noreturn' should not return{{$}}
void g04(void) __attribute__((noreturn)); void g04(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: function declared 'noreturn' should not return{{$}}
_Noreturn void g05(void); void g05(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: function declared 'noreturn' should not return{{$}}
void g06(void) { extern _Noreturn void g07(void); } void g07(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: warning: function declared 'noreturn' should not return{{$}}
_Noreturn int g08(int n) { if (n) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: function 'g08' declared 'noreturn' should not return{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: function declared 'noreturn' should not return{{$}}
_Noreturn int g09(int n) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: function 'g09' declared 'noreturn' should not return{{$}}
_Noreturn void g10(int n) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: function 'g10' declared 'noreturn' should not return{{$}}
_Noreturn void g11(int n) { die(); return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: function 'g11' declared 'noreturn' should not return{{$}}
_Noreturn void g12(int n) { return die(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: function 'g12' declared 'noreturn' should not return{{$}}
extern NR g13; void g13(void) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: function 'g13' declared 'noreturn' should not return{{$}}
_Noreturn int g14(int n) { if (n) return g(n << 40); n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: function 'g14' declared 'noreturn' should not return{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: warning: function declared 'noreturn' should not return{{$}}
_Noreturn void g15(void) { for (;;) ; }
_Noreturn void g16(void) { exit(1); }
_Noreturn int g17(int n) { while (1) { } }
void g18(void) { } void g18(void) __attribute__((noreturn));
void g19(void) { g18(); }
int g20(void) { g18(); }

// After what waited, and for each function by itself.
int h01(int n) { n = n << 40; if (n) return n << 40; n = n / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: warning: non-void function does not return a value in all control paths{{$}}
int h02(int n) { return n << 40; } int h03(int n) { } int h04(int n) { return n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: non-void function does not return a value{{$}}

// Definitions without a prototype.
int i01() { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: non-void function does not return a value{{$}}
int i02(n) int n; { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: warning: non-void function does not return a value{{$}}
int i03(n) int n; { if (n) return n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: non-void function does not return a value in all control paths{{$}}
_Noreturn void i04(n) int n; { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: function declared 'noreturn' should not return{{$}}

// In a function with an error, and in all after it, only what is said at once.
int j01(int n) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: non-void function does not return a value{{$}}
_Noreturn int j02(int n) { if (n) return nowhere; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'nowhere'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: warning: function 'j02' declared 'noreturn' should not return{{$}}
int j03(int n) { }
_Noreturn int j04(int n) { return n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: function 'j04' declared 'noreturn' should not return{{$}}
_Noreturn int j05(int n) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: function 'j05' declared 'noreturn' should not return{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: non-void function 'j05' should return a value{{$}}
_Noreturn void j06(int n) { return n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: function 'j06' declared 'noreturn' should not return{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: void function 'j06' should not return a value{{$}}
// CHECK-NEXT: {{^}}END{{$}}
