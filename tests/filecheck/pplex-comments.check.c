// RUN: %subc -E %s | %filecheck %s

// Comments and line splices (C11 5.1.1.2 phases 2 and 3).
// clang-format off

// Adjacent comments are one white space, so this is a directive.
/*a*//*b*/#define X x_expanded
X
// CHECK: {{^}}x_expanded{{$}}

// A block comment starting on a spliced line and ending on a later line.
a1 \
/* c
d */ a2
a3
// CHECK: a1
// CHECK: a2
// CHECK: a3

// A splice between the '*' and the '/' closing a comment.
b1 /* c
*\
/ b2
b3
// CHECK: b1
// CHECK: b2
// CHECK: b3

// A comment spanning lines does not end a directive.
#define Y /* c
*/ y_expanded
Y
// CHECK: {{^}}y_expanded{{$}}
