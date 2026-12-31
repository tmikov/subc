// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/condition-warnings %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// An `else` that belongs to an `if` in another one without braces. The diagnostics are Clang 18's.
// clang-format off
#include <system-conditions.h>
int i, j, k, f(void);

void a01(void) { if (i) if (j) ; else ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:34: warning: add explicit braces to avoid dangling else{{$}}
void a02(void) { if (i) if (j) k = 1; else k = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: add explicit braces to avoid dangling else{{$}}
void a03(void) { if (i) { if (j) k = 1; else k = 2; } if (i) if (j) k = 1; else k = 2; else k = 3; }
void a04(void) { if (i) if (j) k = 1; else if (k) k = 2; else k = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: add explicit braces to avoid dangling else{{$}}
void a05(void) { if (i) k = 1; else if (j) k = 2; else k = 3; }
void a06(void) { if (i) k = 1; else if (j) if (k) k = 2; else k = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: add explicit braces to avoid dangling else{{$}}
void a07(void) { if (i) if (j) if (k) k = 1; else k = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: add explicit braces to avoid dangling else{{$}}
void a08(void) { if (i) if (j) if (k) k = 1; else k = 2; else k = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: add explicit braces to avoid dangling else{{$}}
void a09(void) { if (i) if (j) k = 1; else if (k) if (i) k = 2; else k = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: warning: add explicit braces to avoid dangling else{{$}}
void a10(void) { if (i) if (j) { } else { } if (i) if (j) { if (k) ; else ; } else { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: warning: add explicit braces to avoid dangling else{{$}}

// Through the statements it can be in.
void b01(void) { if (i) for (;;) if (j) k = 1; else k = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: add explicit braces to avoid dangling else{{$}}
void b02(void) { if (i) while (j) if (k) ; else ; if (i) while (j) for (;;) if (k) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:86: warning: add explicit braces to avoid dangling else{{$}}
void b03(void) { if (i) L: if (j) k = 1; else k = 2; if (i) while (j) M: if (j) k = 1; else k = 2; }
void b04(void) { for (;;) if (j) k = 1; else k = 2; }
void b05(void) { if (i) do if (j) k = 1; else k = 2; while (0); }
void b06(void) { if (i) switch (j) case 1: if (k) k = 1; else k = 2; }
void b07(void) { if (i) switch (j) if (k) k = 1; else k = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: add explicit braces to avoid dangling else{{$}}
void b08(void) { if (i) switch (j) default: if (k) k = 1; else k = 2; }
void b09(void) { if (i) if (j) L: if (k) ; else ; }
void b10(void) { if (i) L: if (j) if (k) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: add explicit braces to avoid dangling else{{$}}
void b11(void) { if (i) __attribute__((nomerge)) if (j) f(); else f(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: add explicit braces to avoid dangling else{{$}}
void b12(void) { if (i) while (j) if (k) ; else ; else ; if (i) while (j) if (k) ; else if (j) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:96: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:96: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:84: warning: add explicit braces to avoid dangling else{{$}}

// With the empty bodies: the `else` comes first.
void c01(void) { if (i) if (j) k = 1; else if (k) ; if (i) if (j) ; else if (k) ; else if (i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:95: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:95: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:69: warning: add explicit braces to avoid dangling else{{$}}
void c02(void) { if (i) if (j) ; if (k) ; else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: put the semicolon on a separate line to silence this warning{{$}}

// In macros.
#define ELSE else
#define IF if (i)
#define IF_ELSE(x) if (x) ; else
#define ID(x) x
#define BOTH if (i) if (j) ; else ;
#define IF_IN_BRACES(x, y) do { if (x) { y; } } while (0)
void d01(void) { IF IF ; ELSE ; IF IF_ELSE(j) ; BOTH ID(if (i) if (j) ; else ;) }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: warning: add explicit braces to avoid dangling else{{$}}
void d02(void) { if (i) if (j) ; SYS_ELSE ; SYS_IF(i) SYS_IF(j) ; else ;
  if (i) IF_IN_BRACES(j, k = 1); else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: add explicit braces to avoid dangling else{{$}}
// CHECK-NEXT: {{^}}END{{$}}
