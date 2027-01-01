// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A pointer to a function beside a `void *` that may be a null pointer constant, as the integer in
// it is a constant for Clang and not computed by subc: with zero there is no extension in it. The
// diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
unsigned long strlen(const char *); void fn(void); void *vp; int gi;

// Clang has the warnings of f03 here.
void f01(void) { if (fn == (void *)(strlen("abc") - 3)) gi = 1; }
void f02(const char *s) { if (fn == (void *)(strlen(s) - 3)) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *'){{$}}
void f03(void) { if (fn == (void *)0) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: comparison of function 'fn' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: prefix with the address-of operator to silence this warning{{$}}
void f04(void) { if (fn == (void *)4) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *'){{$}}
void f05(void) { if (fn == vp) gi = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *'){{$}}
// CHECK-NEXT: END
