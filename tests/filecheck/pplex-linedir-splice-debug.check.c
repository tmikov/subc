// RUN: %subc --debug %s 2>&1 | %filecheck %s

// A #line directive without a file name, followed by a spliced line.
// clang-format off

#line 10
int a\
b;
int c;
// CHECK: pplex-linedir-splice-debug.check.c: 10:  4: 'ab'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 11:  1: ';'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 12:  0: 'int'
// CHECK-NEXT: pplex-linedir-splice-debug.check.c: 12:  4: 'c'
