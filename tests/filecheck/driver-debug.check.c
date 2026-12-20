// RUN: %subc --debug -E %s 2>&1 >/dev/null | %filecheck %s
// RUN: %subc --debug -c %s 2>&1 | %filecheck %s

// --debug prints the tokens at their logical locations (as in diagnostics): with -E the
// preprocessor's (tok) other than white space and new-lines, with -c the token stream's (ctok).
// CHECK-NOT: WHITESPACE
// CHECK-NOT: EOL
// CHECK: {{^c?}}tok IDENT    at {{.*}}driver-debug.check.c: 12:  1: 'a'
// CHECK-NEXT: {{^c?}}tok IDENT    at foo.c: 20:  1: 'b'
// CHECK-NOT: WHITESPACE
typedef int a;
a
#line 20 "foo.c"
b /* c */;
