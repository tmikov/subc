// RUN: %subc --debug %s 2>&1 | %filecheck %s

// A #line directive without a file name, followed by a spliced line.
// clang-format off

#line 10
int a\
b;
int c;
// Columns are 1-based, like those of diagnostics.
// CHECK: pplex-linedir-splice-debug.check.c: 10:  5: 'ab'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 11:  2: ';'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 12:  1: 'int'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 12:  5: 'c'

// A token from a macro expansion is followed by the location of the invocation. The line
// numbers are logical: the #line above made the line of the #define 21.
#define M x
int M;
// CHECK: {{^}}ctok IDENT    at {{.*}}pplex-linedir-splice-debug.check.c: 21: 11: 'x'
// CHECK-NEXT: macro invocation at {{.*}}pplex-linedir-splice-debug.check.c: 22:  5
