// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>&1; } | %filecheck %s

// Tentative definitions in the dump, completed at the end of the translation unit; the dump is
// written after errors too, to stdout after the diagnostics.

int a[];
int a[];
int twice = 1;
int twice = 2;
// CHECK: dump-tentative.check.c:[[@LINE-1]]:5: error: redefinition of 'twice'
static int x;
int x;
// CHECK: dump-tentative.check.c:[[@LINE-1]]:5: error: non-static declaration of 'x' follows static declaration
struct Never never;
// CHECK: dump-tentative.check.c:[[@LINE-8]]:5: warning: tentative array definition assumed to have one element
// CHECK: dump-tentative.check.c:[[@LINE-2]]:14: error: tentative definition has type 'struct Never' that is never completed

// CHECK: var a 'int[]' external tentative [[@LINE-12]]:5{{$}}
// CHECK-NEXT: var a 'int[1]' external tentative [[@LINE-12]]:5 size=4 align=4
// CHECK-NEXT: var twice 'int' external definition [[@LINE-12]]:5 size=4 align=4
// CHECK-NEXT:   init 1
// CHECK-NEXT: var twice 'int' external tentative invalid [[@LINE-13]]:5 size=4 align=4
// CHECK-NEXT: var x 'int' static internal tentative [[@LINE-12]]:12 size=4 align=4
// CHECK-NEXT: var x 'int' external tentative invalid [[@LINE-12]]:5 size=4 align=4
// CHECK-NEXT: struct Never 'struct Never' none [[@LINE-11]]:8 incomplete
// CHECK-NEXT: var never 'struct Never' external tentative invalid [[@LINE-12]]:14{{$}}
// CHECK-NOT: {{.}}
