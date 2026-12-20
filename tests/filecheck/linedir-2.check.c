// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

// Test whether line directives actually work

"\x";
// CHECK:      {{.*}}.c:[[@LINE-1]]:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\x";
// CHECK-NEXT:  ^~

#line 100 "f1.c"
"\x";
// CHECK-NEXT: f1.c:100:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\x";
// CHECK-NEXT:  ^~

#line 150
"\xT";
// CHECK-NEXT: f1.c:150:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\xT";
// CHECK-NEXT:  ^~

#200
"\xY";
// CHECK-NEXT: f1.c:200:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\xY";
// CHECK-NEXT:  ^~

#20 "f2.c"
"\xZ";
// CHECK-NEXT: f2.c:20:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\xZ";
// CHECK-NEXT:  ^~

#line\
    33\
        "f3.c";
"\xG";

// CHECK-NEXT: f2.c:27:15: warning: extra tokens at end of #line directive
// CHECK-NEXT:         "f3.c";
// CHECK-NEXT:               ^
// CHECK-NEXT: f3.c:33:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\xG";
// CHECK-NEXT:  ^~
