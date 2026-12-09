// RUN: %subc --debug -E %s 2>&1 >/dev/null | %filecheck %s
// RUN: %subc --debug -c %s 2>&1 | %filecheck %s

// --debug prints the tokens other than white space and new-lines, in -E and -c modes alike,
// at their logical locations (as in diagnostics).
// CHECK-NOT: WHITESPACE
// CHECK-NOT: EOL
// CHECK: tok IDENT    at {{.*}}driver-debug.check.c: 11:  1: 'a'
// CHECK-NEXT: tok IDENT    at foo.c: 20:  1: 'b'
// CHECK-NOT: WHITESPACE
a
#line 20 "foo.c"
b /* c */
